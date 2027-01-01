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

[Upgrade and first login](#flashing) · [Latest Measurements](docs/XR1710G-20270101-ab4b55cd-WA-PS-MSDU.md) · [Documentation](docs/README.en.md) · [Changes](CHANGELOG.en.md)

## Firmware downloads (`20270101-ab4b55cd-wa-ps-msdu`)

Prebuilt images and checksums are published on [Releases](https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/releases). **[Check your layout before downloading](#flashing).** Neither file is a factory installer. *(Note: `20270101-ab4b55cd-wa-ps-msdu` completed monotonic threshold sweep, cold-boot WA SRAM verification, production promotion on Slot B, and full steady/scan/UL regression re-tests; `20261228-86bd24c7` remains withdrawn.)*

| Bootloader | Current Release | Format & SHA-256 |
| :--- | :--- | :--- |
| **Existing A/B layout**<br>Requires [`XR1710G-AB-Uboot v1.0.0`](https://github.com/nijigenCG/XR1710G-AB-Uboot/releases/tag/v1.0.0) | [`xr1710g-pure-ap-ab-20270101-ab4b55cd`](https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/releases/tag/xr1710g-pure-ap-ab-20270101-ab4b55cd) | Ed25519-signed dual-slot production bundle (native `MCU_WA_EXT_CMD(0x0f)` `128→2048` WA PS MSDU fix on top of `f1eb1e5d`; 0 `TXFREE`/AER)<br>`.tar`: `ab23482925c202af613d0aafdb2ba3a10f9c396f4a672fc6dffd135ad94b8775` |
| **Compatible single-slot `gemtek,xr1710g`** | [`xr1710g-pure-ap-20261227-749c083d`](https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/releases/tag/xr1710g-pure-ap-20261227-749c083d) | Standard `squashfs-sysupgrade.itb` (`20261230-f1eb1e5d` single-slot `.itb` not built separately; single-slot units stay on `749c083d`)<br>`.itb`: `c24b25e6c4988c35051441b48ea68e078d03aa9133c2474d8a818068f50fc90f` |

## What improved

- **Eliminates MT7996 WA `StaRec PsCtrl` (`TXFREE STAT=2`) burst drops under NPU offload (`20270101-ab4b55cd-wa-ps-msdu`).** Uses WA's native `MCU_WA_EXT_CMD(0x0f)` to raise the per-PS-STA MSDU cap from `128` to `2048` when Airoha NPU offload is active (zero WA binary patching; `5.5 ms` PLE sampling verified `38.0%–42.1%` peak under dual-STA overlapping sleep and `3.9–4.2 ms` / `0.0%` loss on a concurrent interactive STA). Eliminates scan-window drops (`10,240–15,788 → 0`, `-100%`), lifts 6 GHz scan throughput **`+16.38%–+28.40%`** (`min_1s` **`+71.2%–+141.5%`**, `retx/GiB` **`-69.5%–-82.6%`**), and maintains `3,528–3,567 Mbps` steady 6 GHz DL and `1,954.30 Mbps` 6 GHz UL (`+7.66%`). [Verification report](docs/XR1710G-20270101-ab4b55cd-WA-PS-MSDU.md)
- **Absorbed YYH 261227 wireless/NPU/WM stack and eliminated boot-time `TXFREE` & NPU overrun (`20261230-f1eb1e5d-absorb-yyh`).** Added the MT7996 RV32IMAC 4-overlay WM framework (`bf_muru`/`rro_ba_fix`/`pp_ctrl_guard`/`dpd_restore_fix`), AN7581 `npu-txbufid` 26→56 KiB overrun fix, 16,384 NPU HW token pool, dual-PPE egress MTU, and 12 `mt76` patches. Same-day testing lifted 6 GHz DL from `3,315.08` to **`3,630.26 Mbps` (`+9.51%`)** while eliminating `1.65 Gbps` mid-stream dips, boosted 5 GHz UL to **`1,403.06–1,508.70 Mbps` (`+15.35%–+24.04%`, retries `-41%` to `-54%`)**, raised cool-state 6 GHz UL to **`2,115.53 Mbps` (`+11.21%`, retries `-56%`)**, and logged **0 `mt7996_mac_tx_free`** across 10/10 boots. [Full report](docs/XR1710G-20261230-f1eb1e5d-ABSORB-YYH.md)
- **Fewer long stalls under load (`20261227-749c083d`, retained).** With the 8 ms 3-state atomic NPU A-MSDU idle timer enabled, same-boot on/off A/B/A under ~1.6 Gbps background upload cut pre-write `TCP_NODELAY` P95 from **348.07 to 34.69 ms** (`119/300 → 0/300 >100 ms`). [Method and limits](docs/XR1710G-749c083d.en.md)
- **Earlier IRQ, RX mask, and NAPI affinity gains** remain carried forward in this baseline. [Historical tests](docs/README.en.md)

## Measurements for `20261230-f1eb1e5d-absorb-yyh` (2026-12-31)

OnePlus 13 (screen awake + `hi-perf`) ↔ XR1710G dual-slot ↔ 10 GbE NAS, `iperf3 -P 8 -t 20 -O 2`, 3-run receiver median (Mbps):

| Band & Direction | Slot B Control (`749c083d`) | Slot A Same-Day Trial (`f1eb1e5d`) | Slot A Cool Production Re-Test (`f1eb1e5d`) | Key Notes |
|---|---:|---:|---:|---|
| 6 GHz DL · 320 MHz | 3,315.08 | **3,630.26** (`+9.51%`) | **3,450.03** (`+4.07%`, `-59 dBm`) | Zero `1.65G` stalls; 1s peak `3,788 Mbps`; AP CPU `4.78–5.57%` |
| 6 GHz UL · 320 MHz | 1,902.34 | 1,747.97 (warm phone tail) | **2,115.53** (`+11.21%`, `-59 dBm`) | Peak run `2,241 Mbps`; TCP retries `-56%` |
| 5 GHz UL · 160 MHz | 1,216.30 | **1,403.06** (`+15.35%`) | **1,508.70** (`+24.04%`, 7 STAs) | Retries `-41%` to `-54%`; 1s peak `2,095 Mbps` |
| 5 GHz DL · 160 MHz | 1,457.00 | 1,392.77 (mean `1,430.90`) | 1,158.95 (7 STAs / 40 MHz CCA) | Lighter-contention `r3` reached `1,599.77 Mbps` (peak `1,867`) |

See the [full 36-run report](docs/XR1710G-20261230-f1eb1e5d-ABSORB-YYH.md) for per-run metrics, live WM telemetry, and caveats; see [XR1710G-749c083d.en.md](docs/XR1710G-749c083d.en.md) for the previous 52-run baseline.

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
bundle=/tmp/immortalwrt-nijigencg-20270101-ab4b55cd-wa-ps-msdu-pure-ap-xr1710g-ab1.tar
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
- `20261230-f1eb1e5d` skips NPU-owned `TXFREE`/RRO rings on cold boot and reset (`9999zzw`), recording 0 `mt7996_mac_tx_free` warnings across 10/10 hardware boots.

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
- **Upstream & derivative code**: Thanks to [ImmortalWrt](https://github.com/immortalwrt/immortalwrt), [OpenWrt](https://openwrt.org/), and [YYH2913/openwrt](https://github.com/YYH2913/openwrt) (the MT7996 RV32 WM overlay framework and related wireless/NPU/PPE fixes absorbed in `20261230-f1eb1e5d` retain all original authorship). Upstream source and derivative modifications remain governed by [GPL-2.0-only](https://spdx.org/licenses/GPL-2.0-only.html) (see [`COPYING`](COPYING) and [`LICENSES/`](LICENSES/)) and their respective original terms, unaffected by `MITNC-1.0`.
