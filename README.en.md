# ImmortalWrt for Gemtek XR1710G — Pure-AP Wi-Fi 7

**English** · [简体中文 →](README.md)

[![Build Status](https://img.shields.io/github/actions/workflow/status/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/build-firmware.yml?branch=master&label=Build)](https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/actions/workflows/build-firmware.yml)
[![Kernel](https://img.shields.io/badge/kernel-6.18.60-blue)](https://www.kernel.org/)
![SoC](https://img.shields.io/badge/SoC-Airoha%20AN7581-orange)
[![License](https://img.shields.io/badge/license-GPL--2.0-green)](https://spdx.org/licenses/GPL-2.0-only.html)

An independently maintained **ImmortalWrt Pure-AP Wi-Fi 7 firmware** for the **Gemtek / Brightspeed XR1710G** (Airoha AN7581 quad-core A53 + MediaTek MT7996 tri-band Wi-Fi 7 + dual 10GbE RTL8261BE), built on Linux `6.18.60` (`1710-ap-only.config`).

**Design Goal**: Maximum-throughput, low-CPU wired ↔ wireless Layer 2 bridging—leaving routing, DHCP, PPPoE, and VPNs to your upstream main router:
- **Hardware Offload & Wi-Fi 7 Kept**: Airoha NPU (`0.1111`) + PPE / L2B + `bridger` eBPF L2 bridge acceleration; tri-band MT7996 Wi-Fi 7 (2.4 GHz / 5 GHz `160 MHz` / 6 GHz `320 MHz`, `28 / 30 / 30 dBm` TX power); cold-boot `npu_tx_band_map=2` (5G + 6G on PCIe0 Gen3 x2) with 4-core IRQ & NPU NAPI CPU co-location; lightweight LuCI (Bootstrap), SSH, Airoha fan/NPU apps, and `iperf3` / `ethtool-full` / `iw` / `tcpdump`.
- **Router Bloat Removed**: `dnsmasq*`, `odhcpd*`, `ppp*`, `kmod-nft-fullcone`, `luci-app-firewall`, `luci-theme-argon`, `ruby`, and all VPN/proxy/DDNS/UPnP packages are permanently omitted to prevent DHCP conflicts and background noise.

---

## Latest Releases (`20261225-4280407a`)

Prebuilt images and checksums are published on [Releases](https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/releases). Choose the image matching your bootloader:

| Bootloader | Latest Release | Format & SHA-256 |
| :--- | :--- | :--- |
| **Dual-Slot A/B U-Boot (Recommended)**<br>Requires [`XR1710G-AB-Uboot v1.0.0`](https://github.com/nijigenCG/XR1710G-AB-Uboot/releases/tag/v1.0.0) | [`xr1710g-pure-ap-ab-20261225-4280407a`](https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/releases/tag/xr1710g-pure-ap-ab-20261225-4280407a) | Ed25519-signed dual-slot bundle (`xr-ab` trial boot + watchdog auto-rollback)<br>`.tar`: `bef1170e861b03d22eaa76a1ddabf385d66526c4dd16ad5e11d4a97caa25483d` |
| **Stock / Community Single-Slot U-Boot** | [`xr1710g-pure-ap-20261225-4280407a`](https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/releases/tag/xr1710g-pure-ap-20261225-4280407a) | Standard `squashfs-sysupgrade.itb` (with `fwtool` metadata)<br>`.itb`: `480ce87edf1cdb92aa872473806a9edee78af90592ef043f440455730912212c` |

---

## Benchmark Results (`20261225-4280407a`)

Path: OnePlus 13 (`PJZ110`, Wi-Fi 7 2×2, `Dozing` zero screen-toggle events) ↔ XR1710G (Pure-AP Slot B) ↔ `fnOS` (10 GbE, `iperf3 -O 2`, dedicated port `5211`). Full 20-round dual-side report: [docs/XR1710G-20261226-4280407a-BENCHMARK.md](docs/XR1710G-20261226-4280407a-BENCHMARK.md).

| Band (Width / TX Power) | Workload | Mean (Mbps) | 1s Peak (Mbps) | Concurrent VO `0xb8` (p50 / p95) | AP CPU Avg / Peak Core | HW PER |
| :--- | :--- | ---: | ---: | :--- | ---: | ---: |
| **6 GHz** (ch37 `320 MHz` / `30 dBm`) | **DL P4 / P8** (3×30s each) | **3629.8 / 3639.0** | **3801.0** | `10.9–11.5 / 19.8–21.6 ms` | `5.0% / 18.1%` | `0.8–2.6%` |
| **6 GHz** (`Dozing`) | **UL P4 / P8** (2×30s each) | **1619.0 / 1869.6** | **2435.0** | `6.4–7.3 / 12.1–12.2 ms` | `1.8% / 4.2%` | `0.9–2.4%` |
| **5 GHz** (ch44 `160 MHz` / `30 dBm`) | **DL P4 / P8** (3×30s each) | **1393.2 / 1350.0** (clean `1443–1461`) | **1537.4** | `12.0–12.5 / 25.6–26.9 ms` | `2.8% / 8.6%` | `3.0–3.9%` |
| **5 GHz** (`Dozing`) | **UL P4 / P8** (2×30s each) | **1213.7 / 1288.9** | **1549.8** | `8.4–14.0 / 15.8–57.8 ms` | `1.8% / 3.7%` | `3.6–6.0%` |

- Across all 20 rounds: `0` reassociations, `AER = 0/0`, zero `dmesg` warnings, post-load radio temperatures `52 / 50 / 51°C` (`throt = 0`).
- **Why `bridger` + PPE matters**: In historical cross-firmware comparisons ([docs/BENCHMARK_REPORT.md](docs/BENCHMARK_REPORT.md)), router builds without `bridger` L2 offload had `ppe_bind = 0`, saturated `cpu0` at `87%–94%`, and stalled around `1.1–1.5 Gbps` on 6 GHz; Pure-AP hardware offload more than doubles throughput at `2%–5%` total AP CPU.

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
| **Repo-Wide Hardening** (**`20261225-4280407a`**, Latest) | 34 staged hardware-confirmed fixes across kernel/driver/userspace + 3-line native `luci-app-mlo` RPC fix: 32-bit `iwinfo` bitrate, fail-closed CI gate, `mt76` WCID-RCU ordering & RX/NPU/DMA/IRQ/LED unwind fixes, mainline Airoha NPU/PPE & `devcoredump` backports, `rpcd`/`fstools`/`ucode` lifetime fixes | 6G DL **`3639 Mbps`** (1s peak `3801`), 5G DL **`1443–1461 Mbps`** steady-state; confirmed on prod Slot B, `AER=0/0`, zero warnings | [2026-12-26 Benchmark](docs/XR1710G-20261226-4280407a-BENCHMARK.md) |

---

## Flashing & Pure-AP Setup

> **Before You Flash**
> 1. Both image types target devices **already running UBI 2.0 OpenWrt / ImmortalWrt** (`ubi` at `0x00700000`, `439 MiB`). **Do not** upload `.itb` or `.tar` directly in stock Brightspeed/Gemtek factory firmware UI.
> 2. **Never mix single-slot and dual-slot images**:
>    - Devices running [`XR1710G-AB-Uboot v1.0.0`](https://github.com/nijigenCG/XR1710G-AB-Uboot/releases/tag/v1.0.0) must **only** flash signed `*-xr1710g-ab1.tar` bundles via LuCI or `xr-ab` (**never** run single-slot `sysupgrade` on an A/B device).
>    - Devices on stock/community single-slot U-Boot must **only** flash `*-squashfs-sysupgrade.itb`. To migrate from single-slot to dual-slot A/B (requires initial backup of `mtd0..3`, `factory`, `provisioning`; never modify `mtd0..2`), follow [`XR1710G-AB-Uboot/docs/INSTALL.md`](https://github.com/nijigenCG/XR1710G-AB-Uboot/blob/main/docs/INSTALL.md).

### 1. Flashing Firmware

#### Option A: Dual-Slot A/B U-Boot (Recommended, Auto-Rollback)

Verify `SHA256SUMS` locally after downloading `*-xr1710g-ab1.tar`, then upgrade via LuCI or SSH:

- **Method 1: LuCI Web UI (Recommended)**
  1. Open **System → A/B Dual-Slot Upgrade**.
  2. Keep the default **60s health auto-confirm / auto-rollback** policy and config preservation, upload `*-xr1710g-ab1.tar`, verify the target slot & SHA-256, and confirm reboot. The new slot auto-confirms after 60s of passing all 6 health checks (mounts, tri-band Wi-Fi, NPU, uplink, SSH, LuCI), or rolls back automatically via watchdog on failure.

- **Method 2: SSH (`xr-ab`)**
  Upload `*-xr1710g-ab1.tar` to `/tmp/` (**bundle path first, flags after**):
  ```sh
  xr-ab status
  xr-ab verify /tmp/immortalwrt-*-xr1710g-ab1.tar
  # Auto-confirm after 60s healthy boot (recommended):
  xr-ab stage /tmp/immortalwrt-*-xr1710g-ab1.tar --mode auto --keep-config 1
  xr-ab reboot

  # Or manual trial mode: use --mode trial, then after verification run:
  # xr-ab confirm     # (or xr-ab rollback)
  ```
  > **Note**: If the current boot started in `--mode trial` and was confirmed via `xr-ab confirm`, reboot once into the confirmed slot before staging another upgrade. If both slots ever fail to boot, U-Boot falls back to **R1 Web Rescue** (connect PC directly to **LAN3**, set static IP `192.168.255.2/24`, visit `http://192.168.255.1/` or run `xr1710g-rescue.sh/.ps1`).

#### Option B: Stock / Community Single-Slot U-Boot (`sysupgrade`)

Standard `gemtek,xr1710g`, `YYH` (`gemtek,xr1710g-ubi`), and `xmiqz` LEDE share the identical SPI-NAND UBI 2.0 layout. Upload `*-squashfs-sysupgrade.itb` to `/tmp/` and validate first:
```sh
sha256sum /tmp/immortalwrt-*-squashfs-sysupgrade.itb
sysupgrade -T /tmp/immortalwrt-*-squashfs-sysupgrade.itb
```
- **Upgrade within this series (keep Pure-AP config)**: upload in LuCI (`System → Backup / Flash Firmware`) or run:
  ```sh
  sysupgrade -v /tmp/immortalwrt-nijigencg-20261225-4280407a-pure-ap-airoha-an7581-gemtek_xr1710g-squashfs-sysupgrade.itb
  ```
- **Cross-flash from YYH / LEDE (clean config recommended to avoid router-config conflicts)**:
  ```sh
  sysupgrade -b /tmp/old-config-backup.tar.gz
  sysupgrade -F -v -n /tmp/immortalwrt-nijigencg-20261225-4280407a-pure-ap-airoha-an7581-gemtek_xr1710g-squashfs-sysupgrade.itb
  ```

### 2. First-Boot Onboarding (4-Port L2 Pure AP)

Because `dnsmasq` and `odhcpd` are omitted by design, **no DHCP server runs on first boot** (`sysupgrade -n` or `--keep-config 0`):

| Item | Fresh Install Default |
| :--- | :--- |
| Management / Login | `http://192.168.50.1` (SSH `:22`), user `root`, **empty password** (set immediately) |
| Default Ports | `lan2`/`lan3`/`lan4` in `br-lan`; `wan` standalone (connect via `lan2`–`lan4` or default Wi-Fi first) |
| Default Wi-Fi (`US`) | `ImmortalWrt-2G` / `ImmortalWrt-5G` (ch44 `160 MHz`) / `ImmortalWrt-6G` (ch37 `320 MHz`), passphrase **`12345678`** |

1. Assign a static IP (`192.168.50.10 / 255.255.255.0`) on your PC/phone and connect to `lan2`–`lan4` or default Wi-Fi.
2. Bridge all 4 ports (`wan`, `lan2`, `lan3`, `lan4`) into `br-lan` and move `lan` onto your main router's subnet (example: router `192.168.3.1`, AP `192.168.3.4/24`):
   - **LuCI**: open `http://192.168.50.1` (blank password) → `System → Administration` (set `root` password) → `Network → Interfaces` (delete `wan` & `wan6`) → `Devices` (edit `br-lan` and add `wan`) → edit `lan` to a static IP on your main router's subnet (with gateway/DNS) or DHCP client, then save & apply.
   - **SSH** (`ssh root@192.168.50.1`):
     ```sh
     passwd
     uci -q del_list network.@device[0].ports='wan'
     uci add_list network.@device[0].ports='wan'
     uci -q delete network.wan
     uci -q delete network.wan6
     uci set network.lan.proto='static'
     uci set network.lan.ipaddr='192.168.3.4/24'
     uci -q delete network.lan.netmask
     uci set network.lan.gateway='192.168.3.1'
     uci -q delete network.lan.dns
     uci add_list network.lan.dns='192.168.3.1'
     uci set network.lan.delegate='0'
     uci commit network && /etc/init.d/network restart
     ```
     *(Or set `network.lan.proto='dhcp'` and delete `ipaddr/netmask/gateway/dns` for DHCP management.)*
3. Update Wi-Fi SSIDs/passphrases in LuCI (`Network → Wireless`, keeping 5G/6G TX Beamformer disabled), switch your PC back to DHCP, and plug either 10GbE port (`wan` or `lan2`) into your upstream router/switch.

**Quick Post-Setup Verification**:
```sh
ethtool lan2 | grep -E 'Speed|Link detected'          # Or ethtool wan if uplinked on wan; expect 10000Mb/s Full
iw dev phy0.2-ap0 info | grep -E 'channel|txpower'    # Expect 320 MHz / 30 dBm
wc -l /sys/kernel/debug/ppe/bind                      # Expect > 0 under active traffic
```

---

## Known Notes & Behavior

- **Built-in defaults**: `npu_tx_band_map=2` (5G/6G on PCIe0), `dl_ofdma=0` (mitigates 5 GHz multi-client small-packet MCS 2 lock; adjustable in `/etc/modules.d/mt7996e`), 5G/6G TX Beamformer off by default, and 6 GHz unsolicited broadcast Probe Response (`20 TU`; disable via `unsol_bcast_probe_resp_interval='0'`).
- **Tracked items**:
  1. Under heavy load, PPE-offloaded flows and `TOS 0xb8` (VO) probes stay low-latency (`p50 ~11 ms` / `p95 ~20 ms`), while non-PPE best-effort (`TOS 0x00`) traffic still exhibits a `~200 ms` p95 tail.
  2. Occasional single boot-time `WARN_ON_ONCE` in `mt7996_mac_tx_free` during 2.4 GHz bring-up when many IoT clients reconnect simultaneously; steady-state queues and throughput remain unaffected.

---

## Build & Offline Artifact Gate

> **POSIX Filesystem Required**: Always clone and build on a standard POSIX filesystem (native `ext4` or an `ext4` loopback image), never on ACL-clamped NAS mounts forcing `0700` permissions.

```bash
git clone https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed.git
cd ImmortalWrt-for-Gemtek-brightspeed
./scripts/feeds update -a && ./scripts/feeds install -a
FEED_PATCHES_STRICT=1 bash scripts/select-feed-providers.sh
FEED_PATCHES_STRICT=1 bash scripts/apply-feed-patches.sh

cp 1710-ap-only.config .config
make defconfig
make download -j$(nproc)
make -j$(nproc) world

# Offline artifact gate: rootfs 0755 0/0, SquashFS XZ zero-BCJ, fwtool metadata
scripts/check-firmware-artifacts.sh --config 1710-ap-only.config
```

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
