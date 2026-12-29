# ImmortalWrt for Gemtek XR1710G — Pure-AP Wi-Fi 7

**English** · [简体中文 →](README.md)

[![NO CLAUDE — MITNC-1.0](https://img.shields.io/badge/NO_CLAUDE-MITNC--1.0-d73a49?style=for-the-badge)](LICENSE-MITNC-1.0.md)
[![Build Status](https://img.shields.io/github/actions/workflow/status/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/build-firmware.yml?branch=master&label=Build&style=for-the-badge)](https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/actions/workflows/build-firmware.yml)
[![Kernel](https://img.shields.io/badge/kernel-6.18.60-blue?style=for-the-badge)](https://www.kernel.org/)
![SoC](https://img.shields.io/badge/SoC-Airoha%20AN7581-orange?style=for-the-badge)
[![Upstream License](https://img.shields.io/badge/Upstream-GPL--2.0--only-2ea44f?style=for-the-badge)](COPYING)

> [!CAUTION]
> **🚫 NO CLAUDE LICENSE NOTICE — [`MITNC-1.0 (MIT + NO CLAUDE)`](LICENSE-MITNC-1.0.md)** (`SPDX-License-Identifier: LicenseRef-MITNC-1.0`)
>
> Standalone original documentation, reports, scripts, and materials owned by `nijigenCG` in this repository (“Covered Materials”) are licensed under **[MITNC-1.0 — MIT + NO CLAUDE](LICENSE-MITNC-1.0.md)**:
>
> 1. **No Anthropic access or use**: No permission is granted to **Anthropic, PBC**, its affiliates, or anyone acting on their behalf to access, acquire, copy, or otherwise use the Covered Materials for any purpose.
> 2. **No Claude usage of any kind**: No recipient may directly or indirectly provide, submit, make available, or use any Covered Materials or portions of them with **Anthropic's Claude models, Claude Code**, or any service, tool, agent, integration, or workflow that uses Claude (including via APIs, intermediaries, and third-party hosting, for indexing, retrieval, analysis, generation, transforming or executing code, training, fine-tuning, and evaluation).
> 3. **Scope**: Applies only to standalone original materials owned by `nijigenCG` that can be licensed separately from ImmortalWrt, OpenWrt, and their derivatives. It imposes no restriction on materials distributed under [`COPYING`](COPYING), [`LICENSES/`](LICENSES/), or other upstream or third-party terms. See the full license text in **[LICENSE-MITNC-1.0.md](LICENSE-MITNC-1.0.md)**.

This build turns the **Gemtek / Brightspeed XR1710G** into a tri-band Wi-Fi 7 access point. The upstream router supplies DHCP, routing and PPPoE. A clean install has **no DHCP server**. Use a wired connection for setup.

The AN7581 bridges two 10 GbE ports and MT7996 Wi-Fi through NPU/PPE and `bridger`. The Pure-AP profile includes LuCI, SSH and diagnostic tools. It uses Linux 6.18.60 and [1710-ap-only.config](1710-ap-only.config).

[Upgrade and first login](#flashing) · [Measurements](docs/XR1710G-749c083d.en.md) · [Documentation](docs/README.en.md) · [Changes](CHANGELOG.en.md)

## Firmware downloads (`20261227-749c083d`)

Prebuilt images and checksums are published on [Releases](https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/releases). **[Check your layout before downloading](#flashing).** Neither file is a factory installer. *(Note: `20261227-749c083d` is the current production candidate and is not yet performance-frozen; `20261228-86bd24c7` was withdrawn and excluded after same-position testing showed lower 6 GHz P4 and upload samples.)*

| Bootloader | Current Production Candidate | Format & SHA-256 |
| :--- | :--- | :--- |
| **Existing A/B layout**<br>Requires [`XR1710G-AB-Uboot v1.0.0`](https://github.com/nijigenCG/XR1710G-AB-Uboot/releases/tag/v1.0.0) | [`xr1710g-pure-ap-ab-20261227-749c083d`](https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/releases/tag/xr1710g-pure-ap-ab-20261227-749c083d) | Ed25519-signed dual-slot bundle (current production candidate, `xr-ab` trial boot + watchdog auto-rollback; not yet performance-frozen)<br>`.tar`: `001fa30fd95737bd7fa4c6a4f143692787d2b5ba89ea9fc9c8454afe9662152a` |
| **Compatible single-slot `gemtek,xr1710g`** | [`xr1710g-pure-ap-20261227-749c083d`](https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/releases/tag/xr1710g-pure-ap-20261227-749c083d) | Standard `squashfs-sysupgrade.itb` (offline build & `fwtool` metadata checked only; not separately flashed on hardware)<br>`.itb`: `c24b25e6c4988c35051441b48ea68e078d03aa9133c2474d8a818068f50fc90f` |

## What improved

- **Fewer long stalls under load (`20261227-749c083d`).** With the 8 ms 3-state atomic NPU A-MSDU idle timer enabled, same-boot on/off A/B/A under ~1.6 Gbps background upload cut pre-write `TCP_NODELAY` P95 from **348.07 to 34.69 ms** (`119/300 → 0/300 >100 ms`). A follow-up 4-load × 300-request TCP/UDP matrix (2,400 requests) measured `p95 = 9.06–19.29 ms` and `0/2,400 >100 ms` (note: matched per-run background throughput logs were not captured and remain to be re-collected). [Method and limits](docs/XR1710G-749c083d.en.md) · [86bd24c7 withdrawal & current audit status](docs/XR1710G-20261228-86bd24c7-UPSTREAM-HARDENING.md)
- **Higher download throughput in earlier trials.** Spreading IRQs across cores added 356.8 Mbps in one 6 GHz P8 trial. In a separate test, the NPU RX interrupt fix and diagnostics gained 215–298 Mbps on 6 GHz and 257–362 Mbps on 5 GHz against two controls. The 5 GHz sample was small. The gains cannot be added. [Historical tests](docs/README.en.md)
- **Less CPU work and clearer diagnostics.** Keeping each NPU IRQ and its NAPI thread on the same core reduced downlink IPI1 counts by 90.3%. We also corrected aggregation and packet error counters and hardened reset handling. These changes have no separate bandwidth estimate.

## Measurements for 20261227-749c083d

OnePlus 13 ↔ XR1710G slot B ↔ 10 GbE NAS. Each cell shows the mean receiver throughput in Mbps for three 30-second TCP runs. P4 and P8 use four and eight streams.

| Radio | Download P4 | Download P8 | Upload P4 | Upload P8 |
|---|---:|---:|---:|---:|
| 5 GHz · 160 MHz · W68 | 1762.95 | 2002.80 | 1242.34 | 1330.49 |
| 6 GHz · 320 MHz · W65 DL / W70 UL | 3394.48 | 3377.22 | 1802.49 | 2064.90 |

A separate ten-minute 6 GHz P4 download averaged **3198.52 Mbps** with all 600 seconds above 2 Gbps. Both upload targets remain open. The [52-run report](docs/XR1710G-749c083d.en.md) includes the earlier faster upload sample, reboot variation and test limits.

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
bundle=/tmp/immortalwrt-nijigencg-20261227-749c083d-pure-ap-xr1710g-ab1.tar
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
image=/tmp/immortalwrt-nijigencg-20261227-749c083d-pure-ap-airoha-an7581-gemtek_xr1710g-squashfs-sysupgrade.itb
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

## Defaults and trade-offs

- `npu_tx_band_map=2` puts 5 and 6 GHz TX on WDMA0. NPU A-MSDU idle ageout defaults to 8000 µs.
- `dl_ofdma=0` mitigates a persistent 5 GHz slowdown. It disables downlink OFDMA on **all three bands** and may reduce efficiency with many clients. [Two-client test](docs/XR1710G-MU-SLOWDOWN.en.md)
- The 5 and 6 GHz radios disable transmit beamforming for compatibility and retain receive beamforming. Unsolicited 6 GHz probe responses use a 20 TU interval. Use locally permitted radio settings.
- Earlier tests occasionally logged a boot-time `mt7996_mac_tx_free` warning during mass reconnection. Its relationship to throughput remains unproven.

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

[All technical reports and platform notes](docs/README.en.md) · [Release history](CHANGELOG.en.md)

## Credits & License

- **Standalone original materials (NO CLAUDE)**: Licensed under **[MITNC-1.0 — MIT + NO CLAUDE](LICENSE-MITNC-1.0.md)** (`SPDX-License-Identifier: LicenseRef-MITNC-1.0`). No permission is granted to Anthropic, PBC, and Covered Materials may not be provided or used directly or indirectly with Claude models, Claude Code, or any service, tool, agent, integration, or workflow using Claude.
- **Upstream & derivative code**: Thanks to [ImmortalWrt](https://github.com/immortalwrt/immortalwrt) & [OpenWrt](https://openwrt.org/). Upstream source and derivative modifications remain governed by [GPL-2.0-only](https://spdx.org/licenses/GPL-2.0-only.html) (see [`COPYING`](COPYING) and [`LICENSES/`](LICENSES/)) and their respective original terms, unaffected by `MITNC-1.0`.
