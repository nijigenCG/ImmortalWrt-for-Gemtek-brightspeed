# ImmortalWrt for Gemtek XR1710G — Pure-AP Wi-Fi 7

**English** · [简体中文 →](README.md)

[![Build Status](https://img.shields.io/github/actions/workflow/status/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/build-firmware.yml?branch=master&label=Build)](https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/actions/workflows/build-firmware.yml)
[![Kernel](https://img.shields.io/badge/kernel-6.18.60-blue)](https://www.kernel.org/)
![SoC](https://img.shields.io/badge/SoC-Airoha%20AN7581-orange)
[![License](https://img.shields.io/badge/license-GPL--2.0-green)](https://spdx.org/licenses/GPL-2.0-only.html)

An independently maintained **ImmortalWrt Pure-AP Wi-Fi 7 firmware** for the **Gemtek / Brightspeed XR1710G** (Airoha AN7581 quad-core A53 + MediaTek MT7996 tri-band Wi-Fi 7 + dual 10GbE RTL8261BE), built on Linux `6.18.60` (`1710-ap-only.config`).

**Design Goal**: Maximum-throughput, low-CPU wired ↔ wireless Layer 2 bridging—leaving routing, DHCP, PPPoE, and VPNs to your upstream main router:
- **Hardware Offload & Wi-Fi 7 Kept**: Airoha NPU (`0.1111`) + PPE / L2B + `bridger` eBPF L2 bridge acceleration; tri-band MT7996 Wi-Fi 7 (2.4 GHz / 5 GHz `160 MHz` / 6 GHz `320 MHz`, `28 / 30 / 30 dBm` TX power); cold-boot `npu_tx_band_map=2` (5G + 6G NPU TX on PCIe0 Gen3 x2) with 4-core IRQ & NPU NAPI CPU co-location; lightweight LuCI (Bootstrap), SSH, Airoha fan/NPU apps, and `iperf3` / `ethtool-full` / `iw` / `tcpdump`.
- **Router Bloat Removed**: `dnsmasq*`, `odhcpd*`, `ppp*`, `kmod-nft-fullcone`, `luci-app-firewall`, `luci-theme-argon`, `ruby`, and all VPN/proxy/DDNS/UPnP packages are permanently omitted to prevent DHCP conflicts and background noise.

---

## Latest Releases (`20261227-749c083d`)

Prebuilt images and checksums are published on [Releases](https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/releases). **[Check your layout before downloading](#flashing).** Neither file is a factory installer.

| Bootloader | Latest Release | Format & SHA-256 |
| :--- | :--- | :--- |
| **Existing A/B layout**<br>Requires [`XR1710G-AB-Uboot v1.0.0`](https://github.com/nijigenCG/XR1710G-AB-Uboot/releases/tag/v1.0.0) | [`xr1710g-pure-ap-ab-20261227-749c083d`](https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/releases/tag/xr1710g-pure-ap-ab-20261227-749c083d) | Ed25519-signed dual-slot bundle (`xr-ab` trial boot + watchdog auto-rollback)<br>`.tar`: `001fa30fd95737bd7fa4c6a4f143692787d2b5ba89ea9fc9c8454afe9662152a` |
| **Compatible single-slot `gemtek,xr1710g`** | [`xr1710g-pure-ap-20261227-749c083d`](https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/releases/tag/xr1710g-pure-ap-20261227-749c083d) | Standard `squashfs-sysupgrade.itb` (with `fwtool` metadata)<br>`.itb`: `c24b25e6c4988c35051441b48ea68e078d03aa9133c2474d8a818068f50fc90f` |

---

## Benchmark Results (`20261225-4280407a`)

Path: OnePlus 13 (`PJZ110`, Wi-Fi 7 2×2, `Dozing` zero screen-toggle events) ↔ XR1710G (Pure-AP Slot B) ↔ `fnOS` (10 GbE, `iperf3 -O 2`, dedicated port `5211`). DL / UL refer to phone download / upload with 4 or 8 parallel TCP streams (P4 / P8). Report for the 20 completed runs: [docs/XR1710G-20261226-4280407a-BENCHMARK.md](docs/XR1710G-20261226-4280407a-BENCHMARK.md).

| Band (Width / TX Power) | Workload | Mean (Mbps) | 1s Peak (Mbps) | Concurrent `0xb8` (p50 / p95) | AP CPU mean range / peak core | HW PER |
| :--- | :--- | ---: | ---: | :--- | ---: | ---: |
| **6 GHz** (ch37 `320 MHz` / `30 dBm`) | **DL P4 / P8** (3×30s each) | **3629.8 / 3639.0** | **3801.0** | `10.9–11.5 / 19.8–21.6 ms` | `5.0–5.2% / 18.1%` | `0.8–2.6%` |
| **6 GHz** (`Dozing`) | **UL P4 / P8** (2×30s each) | **1619.0 / 1869.6** | **2435.0** | `6.4–7.3 / 12.1–12.2 ms` | `1.8–1.9% / 4.2%` | `0.9–2.4%` |
| **5 GHz** (ch44 `160 MHz` / `30 dBm`) | **DL P4 / P8** (3×30s each) | **1393.2 / 1350.0** | **1537.4** | `12.0–12.5 / 25.6–26.9 ms` | `2.7–3.0% / 8.6%` | `3.0–3.9%` |
| **5 GHz** (`Dozing`) | **UL P4 / P8** (2×30s each) | **1213.7 / 1288.9** | **1549.8** | `8.4–14.0 / 15.8–57.8 ms` | `1.8% / 3.7%` | `3.6–6.0%` |

- Across the 20 completed runs: `0` reassociations, `AER = 0/0`, zero `dmesg` warnings, post-load radio temperatures `52 / 50 / 51°C` (`throt = 0`).
- **Why `bridger` + PPE matters**: In historical cross-firmware comparisons ([docs/BENCHMARK_REPORT.md](docs/BENCHMARK_REPORT.md)), router builds without `bridger` L2 offload had `ppe_bind = 0`, saturated `cpu0` at `87%–94%`, and stalled around `1.1–1.5 Gbps` on 6 GHz; this run showed PPE bindings and about 5% total AP CPU on 6 GHz downloads. Other build differences prevent isolating one component’s contribution.

---

## Evolution & Key Milestones

Every change is isolated, trial-booted on the spare A/B slot, hardware-verified, and merged only on measurable gain or zero-regression root-cause fixes.

| Stage / Milestone | Key Changes | Verified Outcome | Report |
| :--- | :--- | :--- | :--- |
| **Phase B → G** | Airoha NPU/PPE + `bridger` L2 offload; `npu_tx_band_map=2` (5G+6G on PCIe0 Gen3 x2 `15.75 Gbps`); EHT320 BF/HE/RC fixes & 6G eBF MCS 7 root-cause | 6 GHz DL jumped from `1.1–1.5 Gbps` (`~90%` CPU) to **`2.78–3.05 Gbps`** (`~1%` CPU) | [BENCHMARK_REPORT.md](docs/BENCHMARK_REPORT.md) |
| **Phase J v2 / v3** | Cold-boot `npu_tx_band_map=2`, 4-core IRQ split, 5G ch `44` & default 5G/6G TX BF off; unpacked `128/129/132/134` + 24 upstream `mt76` fixes; `procd` WDT coordination; RTL8261BE `ethtool -S` | Eliminated overnight 5G/6G Sounding stalls; zero boot `dmesg` errors; 10GbE GDM telemetry | [BENCHMARK_REPORT.md](docs/BENCHMARK_REPORT.md) |
| **MU Mitigation + 6G Discovery** (`35267a92` / `588609d`) | Default `dl_ofdma=0` on NPU Pure-AP builds; firmware-offloaded 6 GHz unsolicited broadcast Probe Response (`20 TU`) | Prevents persistent 5 GHz MCS 2 collapse after multi-client small-packet bursts; faster 6 GHz discovery | [XR1710G-MU-SLOWDOWN.md](docs/XR1710G-MU-SLOWDOWN.md) |
| **NPU IRQ & Affinity** (`7c3da86a` / `7868b954` / `3c7eba3a`) | `MT_RXQ_NPU1` deferred IRQs; coalesced `ALL_STA_INFO` polls; `NPU_IRQ_RX_MASK(q)` cross-queue W1C fix (`9999-41`); NPU NAPI / IRQ co-location on `CPU2/3`; 16-bucket A-MPDU & 64-bit PER fixes | A/B/A 6G DL **`+215 to +298 Mbps`**, 5G DL **`+257 to +362 Mbps`**; DL `IPI1` **`-90.3%`**, 4-core CPU **`-11.8%`** | [IRQ Report](docs/XR1710G-NPU-RX-IRQ-BENCHMARK.md) · [Affinity Report](docs/XR1710G-NPU-NAPI-AFFINITY-AND-STATS.md) |
| **Reset & Upstream MT7996 Hardening** (`8bb54d61` → `52803aed`) | 20 surgical upstream `mt76` reset/thermal/probe-teardown/dup-WTBL/NSS/LDPC fixes (`9999m`–`9999zf`); `scripts/check-firmware-artifacts.sh` CI gate (`0755 0/0` + XZ zero-BCJ) | Near-zero `0xb8` packet loss under full load; exploratory 600s soaks passed (`2952` / `2720 Mbps`, `throt=0`) | [Reset Hardening](docs/XR1710G-RESET-RECOVERY-HARDENING.md) · [Upstream Hardening](docs/XR1710G-UPSTREAM-MT7996-HARDENING.md) |
| **Repo-Wide Hardening** (`20261225-4280407a`) | 34 staged hardware-confirmed fixes across kernel/driver/userspace + 3-line native `luci-app-mlo` RPC fix: 32-bit `iwinfo` bitrate, fail-closed CI gate, `mt76` WCID-RCU ordering & RX/NPU/DMA/IRQ/LED unwind fixes, mainline Airoha NPU/PPE & `devcoredump` backports, `rpcd`/`fstools`/`ucode` lifetime fixes | 6G DL **`3639 Mbps`** (1s peak `3801`), 5G DL P4 / P8 means **`1393 / 1350 Mbps`**; confirmed on prod Slot B, `AER=0/0`, zero warnings | [2026-12-26 Benchmark](docs/XR1710G-20261226-4280407a-BENCHMARK.md) |
| **NPU A-MSDU Idle Ageout v2** (`20261227-21d922f5` → **`20261227-749c083d`**, Latest) | Hardened `mt76/9999zzr` to v2 3-state atomic FSM (`PKG_RELEASE=18`, `IDLE→ARMED→FIRED→IDLE`): eliminates re-arm race, replaces hot-path `atomic_xchg()` with a single `atomic_read_acquire()`, adds `fired` conservation counter, cancels timer in `mt76_npu_queue_cleanup()`; default `8000 µs`, zero ABI change | 300+300 low-rate TCP (`TCP_NODELAY`) same-boot A/B/A: `p95` **`348.1 → 34.7 ms (-90.0%)`** (wire `14.85 ms, -95.5%`), `>100 ms` **`39.7% → 0.00%`**; 6G UL P8 `2705 Mbps` (`0/64 <2G`, peak `3193.5`), DL P8 `2996 Mbps`; `npu1 armed=fired=510` exact conservation, zero `dmesg` warnings | [W56](docs/XR1710G-20261227-21d922f5-NPU-AMSDU-AGEOUT.md) · [W62 v2](docs/XR1710G-20261227-749c083d-NPU-AMSDU-AGEOUT-V2.md) |

---

<a id="flashing"></a>
## Flashing & Pure-AP Setup

### 1. Identify the running system and flash layout

**For XR1710G units already running compatible OpenWrt / ImmortalWrt only.** Never upload either package through the Brightspeed / Gemtek factory UI. Connect over wired SSH and run these read-only checks:

```sh
cat /tmp/sysinfo/board_name
cat /proc/mtd
for p in /sys/class/mtd/mtd[0-9]*; do
    [ "$(cat "$p/name")" = ubi ] && cat "$p/offset" "$p/size"
done
ubinfo -a
command -v xr-ab && xr-ab status
df -h /tmp
```

| What you find | Which procedure to use |
| --- | --- |
| Completed `ab1` migration, `fit_a/data_a` and `fit_b/data_b` volumes, and a running slot identified by `xr-ab status` | **A**, signed `.tar` only. The `fit` volume holds R1 rescue. Never use single-slot sysupgrade. |
| `gemtek,xr1710g` with a single `fit`, no A/B volumes, and `ubi` after `chainloader` at offset `7340032` (`0x00700000`), size `460324864` (439 MiB) | **B**, `.itb` only. |
| `gemtek,xr1710g-ubi`, a `bl2` + `ubi` layout, conflicting results or unknown layout | **Stop.** The [other UBI profile](target/linux/airoha/image/an7581.mk) starts UBI at `0x00020000`. This single-slot release declares only `gemtek,xr1710g` and `compat_version=1.0`. A YYH or LEDE label alone cannot establish compatibility. |

First-time A/B migration requires serial access, a secondary bootloader and UBI volume changes. Review the [bootloader installation guide](https://github.com/nijigenCG/XR1710G-AB-Uboot/blob/main/docs/INSTALL.md) and verify offline partition backups and a working serial recovery path first. The upgrade bundle alone cannot migrate a device.

**For both paths**, back up settings to your computer, check free space in `/tmp` and keep power and Ethernet connected. Compare the package SHA-256 with the table above or the matching release checksums (`SHA256SUMS` for A/B, `sha256sums` for single-slot). Use `shasum -a 256 filename` or PowerShell `Get-FileHash filename -Algorithm SHA256` on the computer. Stop on any error. For SSH upgrades, upload the original file from the computer with `scp -O filename root@AP_ADDRESS:/tmp/` (modern OpenSSH to Dropbear). Run the following sections separately on the AP.

### A. Existing dual-slot installation

- Check `xr-ab status` for `mounts_ok=true`, `env.valid=true`, `env.agreed=true`, `in_trial=false` and matching `running_slot` and `env.confirmed`. Resolve pending trials first. If `promoted_this_boot=true` after either automatic or manual confirmation, reboot into the confirmed slot before another upgrade or switch.
- **Staging overwrites the standby image and its overlay.** Only selected settings migrate. This build disables `sysupgrade`. From your computer, save UCI settings with `ssh root@AP_ADDRESS 'tar -C / -czf - etc/config' > xr-config.tgz`. Check and protect the archive and back up custom files separately.
- **LuCI** → System → A/B Dual-Slot Upgrade. The defaults are automatic confirmation and configuration migration. Upload the `.tar`, verify the target slot and version, then approve the write and reboot. LuCI and `verify` show the **target FIT** digest. Check the whole archive separately.
- **SSH** users can upload the intact bundle to `/tmp/` and verify its signature, target and version:

```sh
bundle=/tmp/immortalwrt-nijigencg-20261225-4280407a-pure-ap-xr1710g-ab1.tar
sha256sum "$bundle"
xr-ab verify "$bundle"
```

After checking the archive digest and successful verification, run in the same SSH session:

```sh
xr-ab stage "$bundle" --mode auto --keep-config 1 && xr-ab reboot
```

**Reconnect after reboot and run `xr-ab status`.** The trial lasts up to 180 seconds from boot. Automatic confirmation requires 60 consecutive healthy seconds. Checks cover mounts, free space, all three radios forwarding on the bridge, NPU, `br-lan` IPv4 with a forwarding wired link, SSH on 22, LuCI on HTTP 80 and the watchdog. Disabled radios, changed ports or Wi-Fi-only access may trigger rollback. For defaults, select `--keep-config 0`, connect directly to LAN and use the address in section 2.

- For manual acceptance, replace `--mode auto` with `--mode trial` before staging. During the trial, test connectivity and request confirmation with `xr-ab confirm` or abandon it with `xr-ab rollback`. A `queued=true` response means the request is pending.
- Check the expected `release` and `running_slot`, `in_trial=false`, `env.agreed=true` and `env.confirmed` matching the target. A timeout normally returns to the previous slot. Verify the actual version. If R1 rescue has started, connect directly to LAN3, set `192.168.255.2/24` and visit <http://192.168.255.1/>. Bootloader damage or kernel hangs may still require serial recovery.

### B. Compatible single-slot installation

Run `sysupgrade -b /tmp/old-config.tar.gz` on the AP. **Download and inspect the backup** before reboot clears `/tmp`. For same-series upgrades you can use LuCI → System → Backup / Flash Firmware, upload the `.itb` and keep settings after validation. For SSH, upload to `/tmp/` and run:

```sh
image=/tmp/immortalwrt-nijigencg-20261225-4280407a-pure-ap-airoha-an7581-gemtek_xr1710g-squashfs-sysupgrade.itb
sha256sum "$image"
sysupgrade -T "$image"
```

Only after verifying the hash, layout and successful image test, choose **one** command in the same shell. Never override a failed check with `-F` or the UI. Single-slot installations have no A/B rollback.

- Same series, keep settings with `sysupgrade -v "$image"`.
- Clean installation from a compatible build, erase settings with `sysupgrade -n -v "$image"`.

Wait for reboot. Reconnect at the old address if keeping settings or follow section 2 for defaults. Check `cat /etc/openwrt_release`.

### 2. First boot as a pure AP

A clean installation has no DHCP server. Disconnect the upstream network, connect directly to `lan2`, `lan3` or `lan4` (`wan` is separate), and set your computer to `192.168.50.10/24`. Sign in at <http://192.168.50.1/> as `root` with a blank password and set one immediately. Under Network → Wireless, change the publicly known default passphrase `12345678` on all three SSIDs (`ImmortalWrt-2G` / `ImmortalWrt-5G` / `ImmortalWrt-6G`). Select your local country and permitted bands. Defaults are `US`, 5 GHz channel 44 / 160 MHz and 6 GHz channel 37 / 320 MHz.

Replace the example gateway `192.168.3.1` and unused AP address `192.168.3.4/24` outside the DHCP pool with your own. To keep `wan` separate, skip the port merge.

- **LuCI** → Network → Interfaces. Delete the `wan` and `wan6` interfaces. Under Devices add `wan` to `br-lan`. Set a static address, mask, gateway and DNS on `lan`. You can add a temporary address on the new subnet to your computer first. Save, apply and confirm at the new address before LuCI reverts the change.
- **SSH** via `ssh root@192.168.50.1`. Check `uci show network` first. Use the example only on fresh defaults after verifying `network.@device[0].name='br-lan'`. The first four lines merge the ports. Use LuCI for custom configurations or a different device order.

```sh
uci -q del_list 'network.@device[0].ports=wan'
uci add_list 'network.@device[0].ports=wan'
uci -q delete network.wan
uci -q delete network.wan6
uci set network.lan.proto='static'
uci set network.lan.ipaddr='192.168.3.4'
uci set network.lan.netmask='255.255.255.0'
uci set network.lan.gateway='192.168.3.1'
uci -q delete network.lan.dns
uci add_list network.lan.dns='192.168.3.1'
uci set network.lan.delegate='0'
uci commit network && /etc/init.d/network restart
```

The old session will disconnect. Connect **one uplink** using `lan2` or a bridged `wan`. Return the computer to DHCP, verify that it gets a lease from the upstream router and log in at the new AP address. If using DHCP for management, find and reserve the AP lease on the router.

```sh
ethtool lan2 | grep -E 'Speed|Duplex|Link detected'
iw dev phy0.2-ap0 info | grep -E 'channel|txpower'
wc -l /sys/kernel/debug/ppe/bind
```

Use `ethtool wan` for a WAN uplink. Speed and duplex depend on both link partners. Radio settings depend on local limits. Check PPE entries during sustained wired-to-wireless traffic. Zero entries at idle are normal, and unrelated entries cannot establish offload for a particular flow.

---

## Known Notes & Behavior

- **Built-in defaults**: `npu_tx_band_map=2` (5G/6G on PCIe0), `dl_ofdma=0` (mitigates 5 GHz multi-client small-packet MCS 2 lock; adjustable in `/etc/modules.d/mt7996e`), 5G/6G TX Beamformer off by default, and 6 GHz unsolicited broadcast Probe Response (`20 TU`; disable via `unsol_bcast_probe_resp_interval='0'`).
- **Tracked items**:
  1. Under load, mean per-run ping p95 ranged from 12.1 to 57.8 ms for `0xb8` and 159.0 to 237.7 ms for `0x00`. TOS alone cannot identify the hardware queue or offload path.
  2. Occasional single boot-time `WARN_ON_ONCE` in `mt7996_mac_tx_free` during 2.4 GHz bring-up when many IoT clients reconnect simultaneously; steady-state queues and throughput remain unaffected.

---

## Build & Offline Artifact Gate

This builds the **single-slot image**. Signed A/B bundles require the separate [A/B project](https://github.com/nijigenCG/XR1710G-AB-Uboot). See the [CI workflow](.github/workflows/build-firmware.yml) for Linux build dependencies.

> **POSIX Filesystem Required**: Always clone and build on a standard POSIX filesystem (native `ext4` or an `ext4` loopback image), never on ACL-clamped NAS mounts forcing `0700` permissions.

```bash
set -e
git clone https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed.git
cd ImmortalWrt-for-Gemtek-brightspeed
./scripts/feeds update -a
./scripts/feeds install -a
bash scripts/fix-stale-golang-host.sh
FEED_PATCHES_STRICT=1 bash scripts/select-feed-providers.sh
FEED_PATCHES_STRICT=1 bash scripts/apply-feed-patches.sh

cp 1710-ap-only.config .config
make defconfig
make download -j$(nproc)
make -j$(nproc) world

# Rootfs mode/owner and XZ filters. Inspect fwtool metadata separately.
out=bin/targets/airoha/an7581
bash scripts/check-firmware-artifacts.sh --config .config --directory "$out"
staging_dir/host/bin/fwtool -i - "$out"/*-gemtek_xr1710g-squashfs-sysupgrade.itb
```

Use a clean output directory with one matching image. Check `supported_devices` for `gemtek,xr1710g`.

## Technical Docs

- [2026-12-26 Benchmark (`20261225-4280407a`)](docs/XR1710G-20261226-4280407a-BENCHMARK.md)
- [Cross-Firmware Benchmark & Phase G Analysis](docs/BENCHMARK_REPORT.md)
- [5 GHz Multi-Client MCS 2 Mitigation](docs/XR1710G-MU-SLOWDOWN.md)
- [NPU RX IRQ Mask Fix A/B/A Benchmark](docs/XR1710G-NPU-RX-IRQ-BENCHMARK.md)
- [NPU NAPI CPU Affinity & MT7996 Stats](docs/XR1710G-NPU-NAPI-AFFINITY-AND-STATS.md)
- [MT7996 / NPU Reset & L1 SER Hardening](docs/XR1710G-RESET-RECOVERY-HARDENING.md)
- [Upstream MT7996 Hardening Batches](docs/XR1710G-UPSTREAM-MT7996-HARDENING.md)

## Credits & License

[ImmortalWrt](https://github.com/immortalwrt/immortalwrt) & [OpenWrt](https://openwrt.org/) · Licensed under [GPL-2.0-only](https://spdx.org/licenses/GPL-2.0-only.html).
