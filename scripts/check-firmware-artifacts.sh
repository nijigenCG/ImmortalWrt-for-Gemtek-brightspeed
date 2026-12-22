#!/usr/bin/env bash

set -Eeuo pipefail

usage() {
	cat >&2 <<'EOF'
usage: check-firmware-artifacts.sh --config <file> --directory <target-dir>
EOF
	exit 2
}

config_file=""
target_dir=""

while (( $# > 0 )); do
	case "$1" in
		--config)
			(( $# >= 2 )) || usage
			config_file="$2"
			shift 2
			;;
		--directory)
			(( $# >= 2 )) || usage
			target_dir="$2"
			shift 2
			;;
		*)
			usage
			;;
	esac
done

[[ -f "$config_file" && -d "$target_dir" ]] || usage

devices=()
while IFS= read -r symbol; do
	symbol="${symbol%=y}"
	devices+=("${symbol##*_DEVICE_}")
done < <(
	grep -E '^CONFIG_(TARGET_airoha_an7581_DEVICE|TARGET_DEVICE_airoha_an7581_DEVICE)_(gemtek_(xr1710g(-ubi)?|xg2010g(-2g)?-ubi)|nokia_xg-040g-md-ubi)=y$' \
		"$config_file" || true
)

(( ${#devices[@]} > 0 )) || {
	echo "no supported Gemtek firmware profile is selected in $config_file" >&2
	exit 1
}

verify_itb_rootfs() {
	local image="$1"
	local script_dir repo_root unsquashfs=""
	script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
	repo_root="$(cd "$script_dir/.." && pwd)"

	for cand in \
		"$PWD/staging_dir/host/bin/unsquashfs4" \
		"$repo_root/staging_dir/host/bin/unsquashfs4" \
		"$(command -v unsquashfs4 2>/dev/null || true)" \
		"$(command -v unsquashfs 2>/dev/null || true)"; do
		if [[ -n "$cand" && -x "$cand" ]]; then
			unsquashfs="$cand"
			break
		fi
	done

	python3 - "$image" "$unsquashfs" <<'PYEOF'
import os
import struct
import subprocess
import sys
import tempfile
import zlib

FDT_MAGIC = 0xd00dfeed
FDT_BEGIN_NODE = 1
FDT_END_NODE = 2
FDT_PROP = 3
FDT_NOP = 4
FDT_END = 9


def align4(x: int) -> int:
    return (x + 3) & ~3


def find_fit_rootfs(data: bytes) -> bytes:
    if len(data) < 40:
        raise SystemExit("FAIL: FIT image too small")
    (
        magic,
        totalsize,
        off_struct,
        off_strings,
        _off_memrsv,
        _version,
        _last_comp,
        _boot_cpuid,
        size_strings,
        size_struct,
    ) = struct.unpack_from(">10I", data, 0)
    if magic != FDT_MAGIC:
        raise SystemExit(f"FAIL: invalid FDT magic 0x{magic:08x}")
    if totalsize > len(data) or off_struct + size_struct > totalsize:
        raise SystemExit("FAIL: malformed FDT header bounds")

    strings = data[off_strings : off_strings + size_strings]
    cur = off_struct
    end = off_struct + size_struct
    stack = []
    props = {}

    while cur < end:
        token = struct.unpack_from(">I", data, cur)[0]
        cur += 4
        if token == FDT_BEGIN_NODE:
            nul = data.index(b"\x00", cur)
            name = data[cur:nul].decode("ascii", errors="replace")
            cur = align4(nul + 1)
            stack.append(name)
        elif token == FDT_END_NODE:
            if stack:
                stack.pop()
        elif token == FDT_PROP:
            plen, nameoff = struct.unpack_from(">II", data, cur)
            cur += 8
            pval = data[cur : cur + plen]
            cur = align4(cur + plen)
            snul = strings.index(b"\x00", nameoff)
            pname = strings[nameoff:snul].decode("ascii", errors="replace")
            path = "/" + "/".join(p for p in stack if p)
            if path == "/images/rootfs-1":
                props[pname] = pval
        elif token == FDT_NOP:
            continue
        elif token == FDT_END:
            break
        else:
            raise SystemExit(f"FAIL: unexpected FDT token {token} at 0x{cur - 4:x}")

    if "data" in props:
        return props["data"]
    if "data-size" not in props:
        raise SystemExit("FAIL: /images/rootfs-1 missing data/data-size")
    size = int.from_bytes(props["data-size"], "big")
    if "data-position" in props:
        pos = int.from_bytes(props["data-position"], "big")
    elif "data-offset" in props:
        pos = align4(totalsize) + int.from_bytes(props["data-offset"], "big")
    else:
        raise SystemExit("FAIL: /images/rootfs-1 missing data-position/data-offset")
    if pos + size > len(data):
        raise SystemExit(f"FAIL: /images/rootfs-1 out of bounds ({pos}+{size} > {len(data)})")
    return data[pos : pos + size]


def check_squashfs_xz_no_bcj(sq: bytes) -> tuple[int, int]:
    if len(sq) < 106:
        raise SystemExit("FAIL: rootfs-1 smaller than SquashFS superblock")
    magic, _inodes, _mkfs_time, block_size, _frags, comp_id, _blog, flags = (
        struct.unpack_from("<4sIIIIHHH", sq, 0)
    )
    if magic != b"hsqs":
        raise SystemExit(f"FAIL: rootfs-1 is not SquashFS (magic={magic!r})")
    if comp_id != 4:
        raise SystemExit(f"FAIL: expected XZ SquashFS (comp_id=4), got {comp_id}")
    if not (flags & 0x0200):
        raise SystemExit(f"FAIL: SquashFS NO_XATTRS flag not set (flags=0x{flags:x})")
    if flags & 0x0400:
        _dict_sz, filt_mask = struct.unpack_from("<II", sq, 98)
        if filt_mask != 0:
            raise SystemExit(f"FAIL: SquashFS XZ comp_opts BCJ filter mask non-zero (0x{filt_mask:x})")

    xz_magic = b"\xfd7zXZ\x00"
    pos = 0
    streams = 0
    lzma2_hits = 0

    def read_vli(buf: bytes, o: int) -> tuple[int | None, int]:
        val, shift = 0, 0
        while o < len(buf):
            b = buf[o]
            o += 1
            val |= (b & 0x7F) << shift
            if not (b & 0x80):
                return val, o
            shift += 7
        return None, o

    while True:
        idx = sq.find(xz_magic, pos)
        if idx < 0 or idx + 24 > len(sq):
            break
        pos = idx + 1
        flags_b = sq[idx + 6 : idx + 8]
        crc_stored = struct.unpack_from("<I", sq, idx + 8)[0]
        if flags_b[0] != 0 or (flags_b[1] & 0xF0) != 0:
            continue
        if (zlib.crc32(flags_b) & 0xFFFFFFFF) != crc_stored:
            continue
        streams += 1
        bh_off = idx + 12
        bh_enc = sq[bh_off]
        if bh_enc == 0:
            continue
        bh_size = (bh_enc + 1) * 4
        if bh_off + bh_size > len(sq):
            continue
        bh = sq[bh_off : bh_off + bh_size]
        bh_crc = struct.unpack_from("<I", bh, bh_size - 4)[0]
        if (zlib.crc32(bh[:-4]) & 0xFFFFFFFF) != bh_crc:
            continue
        bflags = bh[1]
        n_filters = (bflags & 0x03) + 1
        cur = 2
        if bflags & 0x40:
            _, cur = read_vli(bh, cur)
        if bflags & 0x80:
            _, cur = read_vli(bh, cur)
        for _ in range(n_filters):
            fid, cur = read_vli(bh, cur)
            psz, cur = read_vli(bh, cur)
            if fid is None or psz is None:
                raise SystemExit(f"FAIL: truncated XZ filter header at 0x{idx:x}")
            cur += psz
            if fid == 0x21:
                lzma2_hits += 1
            elif fid in (0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A):
                raise SystemExit(
                    f"FAIL: forbidden XZ BCJ filter 0x{fid:02x} in rootfs-1 at 0x{idx:x}"
                )
            else:
                raise SystemExit(
                    f"FAIL: unexpected XZ filter 0x{fid:02x} in rootfs-1 at 0x{idx:x}"
                )

    if streams == 0 or lzma2_hits == 0:
        raise SystemExit(f"FAIL: no valid XZ LZMA2 streams found (streams={streams})")
    return streams, lzma2_hits


def main() -> int:
    image, unsquashfs = sys.argv[1], sys.argv[2]
    data = open(image, "rb").read()
    rootfs = find_fit_rootfs(data)
    streams, lzma2 = check_squashfs_xz_no_bcj(rootfs)

    root_status = "skipped (unsquashfs4 not found)"
    if unsquashfs:
        fd, tmp_sq = tempfile.mkstemp(prefix="xr-check-rootfs-", suffix=".sq")
        try:
            with os.fdopen(fd, "wb") as f:
                f.write(rootfs)
            out = subprocess.check_output([unsquashfs, "-lln", tmp_sq], text=True)
            root_entry = None
            for line in out.splitlines():
                head, sep, item = line.partition("squashfs-root")
                if sep and item == "":
                    cols = head.split()
                    root_entry = (cols[0], cols[1])
                    break
            if root_entry != ("drwxr-xr-x", "0/0"):
                raise SystemExit(
                    f"FAIL: rootfs-1 '/' mode/owner is {root_entry!r}, expected ('drwxr-xr-x', '0/0')"
                )
            root_status = f"root='/' {root_entry[0]} {root_entry[1]}"
        finally:
            if os.path.exists(tmp_sq):
                os.unlink(tmp_sq)

    print(
        f"Rootfs gate PASS ({os.path.basename(image)}): "
        f"{root_status}, XZ streams={streams}, LZMA2={lzma2}, BCJ=0"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
PYEOF
}

failed=0
for device in "${devices[@]}"; do
	image="$(find "$target_dir" -maxdepth 1 -type f \
		-name "*-${device}-squashfs-sysupgrade.itb" -size +0c -print -quit)"
	if [[ -z "$image" ]]; then
		echo "missing sysupgrade ITB for selected device $device in $target_dir" >&2
		failed=1
	elif ! verify_itb_rootfs "$image"; then
		echo "rootfs verification failed for $image" >&2
		failed=1
	else
		echo "Firmware artifact verified: $image"
	fi
done

(( failed == 0 )) || exit 1
