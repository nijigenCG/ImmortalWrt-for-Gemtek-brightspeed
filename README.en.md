# ImmortalWrt for Gemtek XR1710G — Pure-AP Wi-Fi 7 Baseline

**English** · [简体中文 →](README.md)

[![Build Status](https://img.shields.io/github/actions/workflow/status/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/build-firmware.yml?branch=master&label=Build)](https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/actions/workflows/build-firmware.yml)
[![Upstream](https://img.shields.io/badge/upstream-immortalwrt-blue)](https://github.com/immortalwrt/immortalwrt)
[![Kernel](https://img.shields.io/badge/kernel-6.18.60-red)](https://www.kernel.org/)
![SoC](https://img.shields.io/badge/SoC-Airoha%20AN7581-orange)
[![License](https://img.shields.io/badge/license-GPL--2.0-green)](https://spdx.org/licenses/GPL-2.0-only.html)

## Overview

This project independently maintains **ImmortalWrt Pure-AP Wi-Fi 7 firmware** for the **Gemtek XR1710G**, focusing on high-throughput wired and wireless Layer 2 bridging with low CPU usage. The device combines an Airoha AN7581 quad-core A53, MediaTek MT7996 tri-band Wi-Fi 7, and dual 10GbE RTL8261BE. This repository provides firmware releases, source code, seed configs, benchmarks, and flashing instructions.

The project builds on a Linux `6.18.60` baseline (commit `475b6b67ca`), maintaining Pure-AP configuration (`1710-ap-only.config`), hardware offload, wireless driver fixes, and stability improvements.

Prebuilt firmware & checksums are published under [Releases](https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/releases):
- **Latest Dual-Slot A/B Signed Bundle (Recommended, requires [`XR1710G-AB-Uboot v1.0.0`](https://github.com/nijigenCG/XR1710G-AB-Uboot/releases/tag/v1.0.0))**: [`xr1710g-pure-ap-ab-20261222-52803aed`](https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/releases/tag/xr1710g-pure-ap-ab-20261222-52803aed) (`.tar` `SHA256: 277b43392b8b5d824a7e08d0b0ae646c9c7cdfe84807e117850c2b83eba6e6d1`).
- **Latest Single-Slot `sysupgrade` Image (Stock single-slot U-Boot, with `fwtool` metadata)**: [`xr1710g-pure-ap-20261222-52803aed`](https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/releases/tag/xr1710g-pure-ap-20261222-52803aed) (`.itb` `SHA256: b4fd7eab320baaf64f448dbd0a01ea530691822774a9548f941f2c85226a07b9`).

- **Kept for maximum L2 AP bridge performance**:
  - Airoha **NPU (`0.1111`)** + **PPE / PPE2 / L2B** hardware offload with **`bridger`** eBPF bridge acceleration (`cls_bpf`, `cls_flower`, `act_vlan`).
  - Tri-band MT7996 Wi-Fi 7 (`2.4G / 5G 160 MHz / 6G 320 MHz EHT`, `wpad-mesh-mbedtls`, `luci-app-mlo`) with full `30 dBm` 6 GHz TX power, runtime **`npu_tx_band_map`** (`0=stock`, `1=6G->PCIe0`, `2=5G+6G->PCIe0` Gen3 x2 `15.752 Gb/s`), and Phase G EHT320 BF/HE/RC fixes.
  - Lightweight UI & hardware utilities (`luci-base` + Bootstrap, `uhttpd` HTTP `:80`, `dropbear` SSH `:22`, minimal `firewall4`, Airoha fan/NPU/recovery LuCI apps) plus `iperf3`, `ethtool-full`, `iw`, `tcpdump`, and `i2c-tools`.
- **Permanently removed**: `ppp*`, `dnsmasq*`, `odhcpd*`, `kmod-nft-fullcone`, `luci-app-firewall`, `kmod-nf-nathelper`, `luci-theme-argon`, `ruby`, and all VPN/proxy/DDNS/UPnP router bloat.

## Iteration Roadmap & Phase-by-Phase Summary

Every driver or platform change is isolated, trial-booted on the spare A/B slot, hardware-verified via A/B/A testing, and merged only when it proves measurable gains or zero-regression root-cause fixes (rejected or falsified candidates—such as `P01a/b`, `N01a`, `W02`, `H01a`, and `L01-diag` HW-RRO `flush_timeout=128/32/8`—are kept out of `master`).

| Stage / Commit | Core Optimizations & Root-Cause Fixes | Hardware-Verified Gains (OnePlus 13 ↔ 10GbE `fnOS`) | Report |
| :--- | :--- | :--- | :--- |
| **Phase B v2 → Phase G** | Keep Airoha NPU/PPE + `bridger` eBPF L2 offload; add `npu_tx_band_map=2` (5G+6G → PCIe0 Gen3 x2 `15.75 Gbps`); fix EHT320 BF/HE/RC; isolate 6G eBF MCS 7 stall | 6 GHz DL jumps from `1.1–1.5 Gbps` (87%–94% CPU without `bridger`) to **`2.78–3.05 Gbps`** (`~1%` CPU), UL **`2.25 Gbps`** | [BENCHMARK_REPORT.md](docs/BENCHMARK_REPORT.md) |
| **Phase J v2 / v3** | Bake `npu_tx_band_map=2`, 4-core IRQ split, 5G ch `44` & default 5G/6G TX BF off; unpack `128/129/132/134` + 24 upstream `mt76` fixes; zero-error `procd` WDT; RTL8261BE `ethtool -S` | 6 GHz P1 **`3092 Mbps`** (0 retx), P16 **`3497 Mbps`** (1s peak `3649`), zero boot `dmesg` errors; eliminates overnight MCS 2/7 Sounding stalls | [BENCHMARK_REPORT.md](docs/BENCHMARK_REPORT.md) |
| **MU Mitigation + 6G Discovery** (`35267a92` / `588609d`) | Default `dl_ofdma=0` on NPU Pure-AP builds; enable firmware-offloaded 6 GHz `unsol_bcast_probe_resp_interval=20` TU | Prevents persistent 5 GHz MCS 2 collapse after multi-client small-packet bursts; faster passive 6 GHz SSID discovery | [XR1710G-MU-SLOWDOWN.md](docs/XR1710G-MU-SLOWDOWN.md) |
| **`7c3da86a`** | `MT_RXQ_NPU1` `defer_hard_irqs=1` + `gro_flush_timeout=20µs`; WTBL wrap guard; `tx_retries`/`tx_failed` fix; coalesce tri-band `ALL_STA_INFO` polls; 6G FILS/UBPR tag fix | AP-local UL `NPU1` IRQs **`-99.94%`**, avg AP CPU **`-40.5%`**; `mt7996e` polling IRQs **`-30% to -40%`** | [`7c3da86a`](https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/commit/7c3da86a) |
| **`7868b954`** | Kernel `9999-41` (`NPU_IRQ_RX_MASK(q)` fix preventing cross-queue W1C IRQ clearing) + zero-overhead `ba_state` / `txs_samples` / `RC-SMPS` diagnostics | Same-position `A1→B1→A2`: 6G DL median **`+215 to +298 Mbps`** (`3037 Mbps`, 0 dips/90s), 5G DL **`+257 to +362 Mbps`** (`1540 Mbps`), `NPU0` IRQs **`-31% to -43%`** | [XR1710G-NPU-RX-IRQ-BENCHMARK.md](docs/XR1710G-NPU-RX-IRQ-BENCHMARK.md) |
| **`3c7eba3a`** (**M1 + M6**) | `packet-steering.sh` co-locates `napi/phy0-0` `idx=8/9` with `mt76-npu.0/1` IRQs on `CPU2/CPU3`; upstream `9999j/k/l` fix A-MPDU base `0xa24`, 64-bit PER, device-wide A-MSDU | Equal-weighted `B1→A→B2`: 6G DL **`IPI1` -90.3%** (`81,110.5 → 7,870.7`), UL **`IPI1` -61.1%** (`24,372.5 → 9,492`), net 4-core DL CPU **`-11.8%`** (`19.23% → 16.97%`, `CPU3 13.18%→1.27%` migrating to `CPU2 4.02%→13.70%`), flat throughput (`-0.31% / +0.57%`); restores 16-bucket aggregation (`200+` 46%–68%) and chip-wide A-MSDU telemetry | [XR1710G-NPU-NAPI-AFFINITY-AND-STATS.md](docs/XR1710G-NPU-NAPI-AFFINITY-AND-STATS.md) |
| **`8bb54d61`** (**M2**) | `9999m`–`9999p`: defer NPU NAPI schedule until rebind, fail-closed NPU stop check, L1 SER abort/escalate to full reset, hold `wiphy_lock` across L1 SER | Zero datapath overhead; Slot B DL `2939.2 Mbps` (`200+` 67.6%); concurrent `TOS 0xb8` ping under `2.6–3.2 Gbps` DL: 50/50 0% loss, med **`5.59 ms` / p95 `10.44 ms`** (controlled fault-injection recovery test pending) | [XR1710G-RESET-RECOVERY-HARDENING.md](docs/XR1710G-RESET-RECOVERY-HARDENING.md) |
| **`ce0bee53`** (Slot A Standby Baseline) | 8 surgical upstream `openwrt/mt76` fixes (`9999q`–`9999x`: thermal `throttle1`, survey step clamp, WA QoS map sync, dual-size `ADM_STAT`, preserve `vow_atf`, WA `0x7e0` guard, post-install `hw_key_idx`, BF slot release) | `checkpatch` 0 errors/0 warnings; Slot A **overnight soak `22h 26m+`** (`AER=0/0`, zero runtime drops/warnings; occasional boot-time `mt7996_mac_tx_free+0x76c` `WARN_ON_ONCE` audited in `T02` as benign upstream 64B bring-up event). C01 10s DL P8 `3661.9` / UL `2221.3 Mbps`; 2026-12-21 fixed-position 30s baseline DL P4 **`2934–2949`** / P8 **`3048–3100 Mbps`** | [XR1710G-UPSTREAM-MT7996-HARDENING.md](docs/XR1710G-UPSTREAM-MT7996-HARDENING.md) |
| **`387653bd`** (Slot B Standby Baseline) | **`C02` Batch 1 (4 zero-hot-path upstream fixes, `9999y`–`9999zb`, `PKG_RELEASE=13`)**: thermal sysfs mutex, probe-fail hardware teardown, NPU RX init-fail DMA/NAPI cleanup, first-fragment Ethernet header length guard + **`scripts/check-firmware-artifacts.sh` CI rootfs gate** (`0755 0/0` + XZ zero-BCJ) | `checkpatch` 0 errors/0 warnings; `mt76.ko` `.text` unchanged; Slot B prod confirm: DL P8 **`3333.5`** / UL P8 **`2859.9 Mbps`** (`0xb8` 0% loss, 3-radio thermal write-back OK, `AER=0/0`, zero warnings on that boot); **Slot B `387653bd` exploratory `W05` 600s soak** (`ph -40 / AP -52 dBm`, pre-checks `2946–2972 Mbps` < 3000 gate): **`2952.34 Mbps`** (`206.22 GiB`, `65.9 retx/GiB`, first→last min `-0.97%`, `0/600` seconds `<2500 Mbps`, Band 2 `HW PER 1.19%`, `200+ 77.8%`, chip-wide `7-MSDU 99.0%`, `0xb8 200/200` 0% loss, `phy0.2 58→65°C` `throt=0`) | [XR1710G-UPSTREAM-MT7996-HARDENING.md](docs/XR1710G-UPSTREAM-MT7996-HARDENING.md) |
| **`52803aed`** (**Current Prod Baseline, Slot A Confirmed**) | **`C02b + C02c` (4 upstream dup-WTBL & peer NSS/LDPC fixes, `9999zc`–`9999zf`, `PKG_RELEASE=14`)**: set dup WTBL range via `MT7996_WTBL_SIZE` after reset, keep station WCIDs out of dup WTBL, clamp HE/EHT MCS maps to peer `rx_nss`, mask LDPC bits in STA rec TLVs (`2ca4d4280c` deferred) | `checkpatch` 0 errors/0 warnings; `mt76.ko` & `mt76-connac-lib.ko` `.text` byte-identical; isolated Slot A trials (`C02b` DL `2905.7` / UL `2452.5`; `C02c` stationary DL `3300.6` `0xb8 39/40` `2.5%` loss `max 51.6 ms` / UL `2291.4` `30/30`); Slot A 10s confirm (`3020.94 / 2403.95 Mbps`, round 6; 5621 retx later traced via `logcat` to 10s lockscreen `screen_toggled:0` RTO); **2026-12-23 `9h 03m` overnight zero-drop + zero-screen-event retest**: `DL P8` 3×30s **`2897.1 / 2925.2 / 2979.6 Mbps`** (`64.5–80.9 retx/GiB`, `0xb8 120/120` 0% loss) & **Slot A exploratory 600s soak** `2719.71 Mbps` (`189.97 GiB`, `87.5 retx/GiB`, `0xb8 300/300` 0% loss, `0x00 p95 229–231 ms`, min 7–8 `NSS 1` dip self-recovered to `2965/2913 Mbps`, `AER=0/0`, zero warnings on current boot); Slot B clean `387653bd` standby (tri-band TX power `28/30/30 dBm`) | [XR1710G-UPSTREAM-MT7996-HARDENING.md](docs/XR1710G-UPSTREAM-MT7996-HARDENING.md) |

**Roadmap Status**: **Phase 1** (`M1` telemetry + native NTP 90% · `M2` reset/recovery hardening 🔄 60%, all 8 `C02` safety fixes `9999y`–`9999zf` landed; cross-version boot `T02` `TX_FREE` warning remains open P0, controlled fault-injection pending) → **Phase 2** (`M3` A-MPDU/BA 🔄 80%, Slot B `2952.3` & Slot A `2719.7 Mbps` exploratory 600s soaks done, `L01-diag` falsified · `M4` RA/MCS/BF 🔄 45%, position-sensitivity observed, same-firmware round-trip distance & safe BF recovery pending · `M5` VoW/QoS & non-PPE latency 🔄 70%, `9999b` retained, 200 ms non-PPE tail unresolved & non-Qualcomm client check pending) → **Phase 3** (`M6` NPU/PPE/WDMA 80% · `M7` PCIe/QDMA/memory 50% · `M8` firmware audit 65%, `0.1111` Core 3/4/5/6 disassembled; `2026-01-30` NPU & `20260721` WM latest) → **Phase 4** (`M9` RF/thermal, Win11 `Q02` 5 GHz matrix when awake & non-Qualcomm Wi-Fi 7 client 45% · `M10` dual-slot soak & rolling releases 65%, Slot A `52803aed` confirmed prod `9h+` clean overnight, Slot B clean `387653bd` standby, CI `0755`+zero-BCJ gate live).

## Comparative Benchmark Summary (OnePlus 13 6 GHz `320 MHz` ↔ 10GbE `fnOS`)

See the full analysis, Phase G PCIe0 & 6 GHz eBF A/B experiments, and server tuning notes in [docs/BENCHMARK_REPORT.md](docs/BENCHMARK_REPORT.md).

| Firmware | Kernel | `bridger` L2 Offload | 6 GHz Power / Key Tuning | `ppe_bnd` Entries | AP CPU (`cpu0` / Peak) | DL `P1` / `P4` / `P16` (Mbps) | UL `P1` / `P4` / `P16` (Mbps) |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **Pure-AP (`Phase J v2`)** | `6.18.60` | **Enabled** | **`30.00 dBm`** / `map=2`, **4-core IRQ**, **6G `eBF=0` built-in** | **`4 ~ 34`** | **`~1%`** (zero `dmesg` errors) | **`3092`** (`CUBIC`) / **`3193`** (`P8:` **`3448`**) / **`3497`** (`1s:` **`3649`**) | — / **`3124`** / **`3312`** (`P8`, `1s:` **`3622`**) |
| **Pure-AP (`Phase G`)** | `6.18.60` | **Enabled** | **`30.00 dBm`** / `npu_tx_band_map=2`, `radio2 eBF=0` | **`4 ~ 34`** | **`~1%`** | `1890` / **`2780~3050`** / **`2819~3050`** | — / **`2245`** (`MCS 10`) / — |
| **Pure-AP (`Phase B v2`)** | `6.18.60` | **Enabled** | `30.00 dBm` / `-42 dBm` | `4 ~ 34` | `0.46% ~ 1.62%` (`12.5%`) | `1793` / `2364~2453` / `2633~2713` | `1594` / `1808~1848` / `1890~1914` |
| **YYH (`xr1710g_260831`)** | `6.18.44` | Missing | `30.00 dBm` | `0` | `86.7% ~ 94.0%` | `42` / `1400` / `1457` | `793` / `775` / `793` |
| **`xmiqz` LEDE (`R26.11.6`)** | `6.18.60` | Missing | Locked to **`12.00 dBm`** / `-58 dBm` | `0` | `74.4% ~ 94.2%` | `44` / `1066` / `924` (`1145`) | `792` / `808` / `799` |

## Key Source Changes over Baseline `475b6b67ca`

### Pure-AP startup and wireless forwarding (partially tested)

- **MT7996 upstream Batch 3 dup-WTBL & peer NSS/LDPC hardening (`9999zc`–`9999zf`, Slot A confirmed in production)**. `mt76` (`PKG_RELEASE=14`) backports four individually Slot A–tested upstream `openwrt/mt76` fixes: `9999zc` (`2640e666bd`, set duplicate WTBL range using `MT7996_WTBL_SIZE` after reset), `9999zd` (`7b0f303b12`, keep station WCIDs out of the duplicate WTBL range while preserving PPE binding), `9999ze` (`dd70a38d1f`, limit HE/EHT MCS maps to peer `rx_nss`), and `9999zf` (`4fe0a8453c`, mask LDPC bits in `mt7996_mcu_sta_{ht,vht,he}_tlv` while keeping `he_ldpc` active across all three bands). Upstream `2ca4d4280c` (`tx.c` hot-path `WARN_ON_ONCE`) is deferred (`mt76.ko` and `mt76-connac-lib.ko` `.text` byte-identical). Following 10s bidirectional Slot A confirmation (`3020.94 / 2403.95 Mbps`) and `9h 03m` overnight zero-drop stability, 2026-12-23 zero-screen-event retesting verified `DL P8` 3×30s `2897.1 / 2925.2 / 2979.6 Mbps` (`64.5–80.9 retx/GiB`, `0xb8 120/120` 0% loss) and an exploratory 600s Slot A soak at `2719.71 Mbps` (`189.97 GiB`, `87.5 retx/GiB`, `0xb8 300/300` 0% loss, `0x00 p95 229–231 ms`, `AER=0/0`, zero warnings on current boot; tri-band TX power remains `28/30/30 dBm`; controlled reset recovery and OMN tests remain pending). Slot B stays untouched as clean `387653bd`. See [docs/XR1710G-UPSTREAM-MT7996-HARDENING.md](docs/XR1710G-UPSTREAM-MT7996-HARDENING.md).
- **MT7996 upstream Batch 2 safety hardening (`9999y`–`9999zb`) & CI rootfs gate (Slot B hardware-verified & confirmed in production)**. `mt76` (`PKG_RELEASE=13`) backports four zero-hot-path upstream `openwrt/mt76` fixes: `9999y` (`6e50dcb862`, hold `dev->mt76.mutex` across `mt7996_mcu_set_thermal_protect()` in `hwmon` store), `9999z` (`53797392c9`, stop hardware and reclaim NAPI/MCU/tokens/DMA/RRO on probe failure, adapted to local patch `132` bitfield `hw_init_done`), `9999za` (`c876420450`, init TX NAPI before NPU RX queues and clean up DMA/RX NAPIs on NPU RX queue init failure), and `9999zb` (`025dd5b2d9`, check `skb_headlen` in `mt76_connac2_reverse_frag0_hdr_trans()` before `skb_pull`/`skb_push`). `scripts/check-firmware-artifacts.sh` now enforces SquashFS XZ zero-BCJ streams and `root='/' drwxr-xr-x 0/0` on every `.itb`. Production Slot B confirmation verified `3333.5 Mbps` DL / `2859.9 Mbps` UL, `0%` `0xb8` ping loss, 3-radio thermal write-back OK, `AER = 0/0`, and zero `dmesg` warnings, keeping Slot A untouched as clean `ce0bee53`. See [docs/XR1710G-UPSTREAM-MT7996-HARDENING.md](docs/XR1710G-UPSTREAM-MT7996-HARDENING.md).
- **MT7996 / NPU reset and recovery path hardening (Slot B hardware-verified, zero regression)**. `mt76` (`PKG_RELEASE=11`) adds four recovery-path hardening patches: `9999m` (defer NPU RX NAPI polling during full reset until `__mt7996_npu_hw_init()` succeeds), `9999n` (require confirmed `__mt7996_npu_hw_stop()` before reclaiming TX tokens/DMA rings and fail closed on retry exhaustion), `9999o` (adapted from upstream `0508c864`: abort stalled L1 SER handshakes/NPU re-init failures cleanly, balance NAPI/worker, and escalate to full reset without racing `dump_work`), and `9999p` (adapted from upstream `e246c9cd25`: hold `wiphy_lock(hw->wiphy)` ahead of `dev->mt76.mutex` across L1 SER recovery and unlock symmetrically on abort/restart). Live Slot B 6 GHz 320 MHz testing verified `2886.7 / 2939.2 Mbps` DL (`200+` aggr `67.6%`, `PER 1.76%–1.82%`, `VO ping p95 17.67 ms`, `IPI1 6.4k–8.1k`), `AER = 0/0`, and zero `dmesg` warnings. See [docs/XR1710G-RESET-RECOVERY-HARDENING.md](docs/XR1710G-RESET-RECOVERY-HARDENING.md).
- **MT7996 upstream control-path, thermal, and reliability hardening (Slot A hardware-verified + 22h+ overnight soak)**. `mt76` (`PKG_RELEASE=12`) backports eight zero-hot-path upstream `openwrt/mt76` fixes: `9999q` (thermal duty unsolicited event so `hwmon throttle1` reflects actual throttling), `9999r` (clamp negative 32-bit TX time survey steps), `9999s` (wait for WA `SET_QOS_MAP` answer across L1 SER), `9999t` (handle both `ADM_STAT` entry sizes), `9999u` (preserve `vow_atf` across full reset), `9999v` (guard WA `0x7e0` command length limit), `9999w` (store `hw_key_idx` only after successful `SET_KEY`), and `9999x` (release BF sounding slots on STA disassociation and bandwidth resend). C01 10s candidate runs hit `3469.6 / 3631.7 / 3661.9 Mbps` DL (peak `3693.1 Mbps`, `0xb8` ping 35/35 0% loss, med `9.92` / p95 `16.36 ms`) and `2221.3 Mbps` UL; prod promotion 10s runs measured `2036.9` (`PER 7.08%`, `0xb8` ping 34/35 = 2.9% loss) / `3126.0` DL and `1999.8 Mbps` UL; 2026-12-21 fixed-position 30s baseline (5 scan-free runs) sustained `2934–2949` (P4) / `3048–3100 Mbps` (P8) with `22h 26m+` overnight soak, `AER = 0/0`, and zero `dmesg` warnings. See [docs/XR1710G-UPSTREAM-MT7996-HARDENING.md](docs/XR1710G-UPSTREAM-MT7996-HARDENING.md).
- **NPU threaded-NAPI CPU affinity alignment and MT7996 TX stats fixes (A/B/A hardware-verified)**. `airoha-an7581-mt7996-board` (`PKG_RELEASE=4`) updates `packet-steering.sh` to sort `napi/phy*` workers numerically and co-locate `MT_RXQ_NPU0/1` (`idx=8/9` of 16) with their `mt76-npu.0/1` hard IRQs on `CPU2` / `CPU3` (falling back safely to round-robin if topology differs), cutting equal-weighted `B1 → A → B2` 6 GHz 10GbE `IPI1` wakeups by **90.3%** on DL (`81,110.5 → 7,870.7`) and **61.1%** on UL (`24,372.5 → 9,492`), reducing net 4-core DL AP CPU by **11.8%** (`19.23% → 16.97%`, with `CPU3 13.18%→1.27%` migrating to `CPU2 4.02%→13.70%`), and keeping throughput flat (`-0.31% / +0.57%`). `mt76` (`PKG_RELEASE=10`) backports three upstream MT7996 telemetry fixes: `9999j` (`6ffd8c22`, fix `MT_TX_AGG_CNT` base to `MIB_TRDR0` and print all 16 debugfs buckets), `9999k` (`c461841f`, widen TX MPDU/A-MSDU MIB counters to 64-bit and fix PER), and `9999l` (`6df73b95`, track clear-on-read PLE A-MSDU counters per device). See [docs/XR1710G-NPU-NAPI-AFFINITY-AND-STATS.md](docs/XR1710G-NPU-NAPI-AFFINITY-AND-STATS.md).
- **Airoha NPU RX IRQ mask fix and zero-overhead MT7996 diagnostics (A/B/A hardware-verified)**. Adds kernel patch `target/linux/airoha/patches-6.18/9999-41-net-airoha-npu-acknowledge-only-requested-wlan-rx-irq.patch` (upstream netdev backport: mask `REG_IRQ_STATUS` with `NPU_IRQ_RX_MASK(q)` in `airoha_npu_wlan_irq_status_get()` so servicing queue 0 does not W1C-clear queue 1's pending interrupt) and three zero-datapath-overhead `mt76` (`PKG_RELEASE=9`) diagnostic patches: `9999g` (rate-limited warnings on failed slow-path RC/SMPS MCU updates), `9999h` (read-only per-station debugfs `ba_state`), and `9999i` (read-only per-station debugfs `txs_samples`). Same-position 10GbE `A1 → B1 → A2` crossover benchmarks with OnePlus 13 measured 6 GHz DL median `2739 / 2822 → 3037 Mbps` (0 dips across 90s), 5 GHz DL `1283 / 1178 → 1540 Mbps` with `-31%` to `-43%` `NPU0` IRQs, and zero UL/AP-local regressions. See [docs/XR1710G-NPU-RX-IRQ-BENCHMARK.md](docs/XR1710G-NPU-RX-IRQ-BENCHMARK.md).
- **MT7996 / NPU RX, polling, and telemetry fixes (hardware-verified)**. `mt76` (`PKG_RELEASE=8`) adds five individually hardware-tested patches: (1) enable NAPI `defer_hard_irqs=1` and `gro_flush_timeout=20000 ns` on MT7996 `MT_RXQ_NPU1` (-99.94% AP-local UL NPU1 IRQs, -40.5% avg AP CPU); (2) re-select the WTBL window and re-read on backwards airtime deltas to eliminate false 32-bit wraparound jumps; (3) stop counting successful `tx_retries` as `tx_failed`; (4) coalesce redundant tri-band device-wide `ALL_STA_INFO` MCU polls to ~500 ms (-30% to -40% `mt7996e` IRQs); (5) derive 6 GHz in-band discovery `tx_type` from the template actually built when FILS/UBPR change flags arrive together.
- **6 GHz unsolicited broadcast Probe Response (`unsol_bcast_probe_resp_interval=20`)**. `wifi-scripts` adds the `unsol_bcast_probe_resp_interval` (`0..20` TUs) UCI option and defaults it to `20` TUs on visible transmitting 6 GHz AP BSSes when the driver advertises `NL80211_EXT_FEATURE_UNSOL_BCAST_PROBE_RESP` (firmware-offloaded on MT7996, with the RNR active bit set on co-located bands) to speed up 6 GHz passive discovery. Hidden SSIDs, non-transmitted MBSSID BSSes, and raw `fils_discovery_max_interval` overrides are respected without conflict; set `unsol_bcast_probe_resp_interval='0'` in UCI to disable.
- **Persistent 5 GHz slowdown**. XR1710G Pure-AP builds with NPU support load `mt7996e` with `dl_ofdma=0`. This avoids a reproduced MCS 2 slowdown after concurrent small-packet downloads. It disables downlink OFDMA on all three bands and may reduce scheduling efficiency in dense deployments. Uplink OFDMA, channel widths, and transmit power are unchanged. See [docs/XR1710G-MU-SLOWDOWN.md](docs/XR1710G-MU-SLOWDOWN.md).
- Pure-AP loads `mt7996e` with `npu_tx_band_map=2` so 5 GHz and 6 GHz use PCIe0 before `bridger` starts. The `rc.local` fallback remains for older module settings.
- NPU RX delivers packets in batches per NAPI poll. Packets reaching the CPU use a 32-bit hash for RPS while the PPE keeps the original flow index. Fully offloaded traffic bypasses this step.
- The driver notifies the NPU when a single-link station disconnects. The updated `bridger` removes stale forwarding rules. The `mt76` backports cover power-save polling, MLO link changes, and 6 GHz discovery frames.
- If a Pure-AP upgrade restores `/etc/config/wireless`, the board defaults leave saved radio settings in place. Fresh installs still use 5 GHz channel 44, EHT160, and 30 dBm.

### Earlier changes

1. **Kernel & `mt76` Build Fixes (`9999-16`, `126`, `9995`)**: Adds missing forward declaration for `airoha_ppe_flow_stats_available()` in `airoha_ppe_debugfs.c` and fixes patch `126`/`9995` hunk formatting.
2. **Pure-AP Dependency Decoupling (`1710-ap-only.config`)**: Switches `default-settings` to `+luci-base`, removes `kmod-nft-fullcone` from `firewall4`, disables broken `argon` footer patch, and enables `iperf3`.
3. **MT7996 Phase B Controls & EHT320 Fixes (`9996`, `9997`)**: Adds live debugfs switches `sku_power_ctrl` / `bf_backoff_ctrl`, fixes `mt7996_mcu_sta_bfer_eht()` 320 MHz sounding dim shift (`<< 2`), and raises `max_amsdu_num` from `8` to `31`.
4. **MT7996 Phase G PCIe0 NPU Map & EHT320 BF/HE/RC Fixes (`9998`, `9999`)**: Adds runtime `npu_tx_band_map` (`0=stock`, `1=6G->PCIe0`, `2=5G+6G->PCIe0` Gen3 x2 `15.752 Gb/s`), fixes `mt7996_mcu_sta_bfer_eht()` BW320→BW160 fallthrough + clamping + `ng16`/`codebook`, adds `BW320` case in `mt7996_mcu_sta_he_tlv()`, syncs `STA_REC_BF` in `mt7996_mcu_add_rate_ctrl()`, and logs concise `STA_REC_BF` diagnostics.

## Flashing & Pure-AP Setup Guide

### 1. Fresh Install Defaults (`sysupgrade -n` / Clean Flash)

| Item | Default Value | Notes |
| :--- | :--- | :--- |
| **Management Address** | `http://192.168.50.1` | Static `192.168.50.1/24` (netmask `255.255.255.0`), hostname `XR1710G`, SSH `:22` |
| **Username / Password** | `root` / *(empty)* | Blank password works for both LuCI and SSH on first boot; set a password immediately |
| **Default Port Layout** | LAN: `lan2`, `lan3`, `lan4` (`br-lan`)<br>WAN: `wan` (DHCP client) | Firewall rejects WAN input by default; connect via `lan2`/`lan3`/`lan4` or default Wi-Fi first |
| **DHCP Server** | **Removed (`dnsmasq`/`odhcpd` omitted)** | Clients will **not** receive an IP automatically on first boot; set a static IP (`192.168.50.x/24`) on your PC/phone |
| **Default Wi-Fi (Country `US`)** | 2.4 GHz: **`ImmortalWrt-2G`** (`WPA2-PSK`, `HE20`, auto ch, `28 dBm`)<br>5 GHz: **`ImmortalWrt-5G`** (`WPA2/WPA3`, `EHT160`, ch `44`, `30 dBm`, TX `VHT/HE/EHT BF=0`)<br>6 GHz: **`ImmortalWrt-6G`** (`WPA3-SAE`, `EHT320`, ch `37`, `30 dBm`, TX `eBF=0`) | **Default Wi-Fi password for all 3 bands: `12345678`**; change SSIDs and passphrases after login |

> **First-Boot Connection Tip**: Because `dnsmasq` and `odhcpd` are removed by design, assign a static IP such as `192.168.50.10` / `255.255.255.0` on your PC or phone, connect to `lan2`/`lan3`/`lan4` (or one of the default Wi-Fi networks above), and open `http://192.168.50.1` or `ssh root@192.168.50.1`.

### 2. Configuring as a 4-Port L2 Pure AP

1. **Set a root password** (`System → Administration` in LuCI or `passwd` over SSH).
2. **Bridge all 4 Ethernet ports (`lan2`, `lan3`, `lan4`, `wan`) into `br-lan`** and remove the standalone `wan`/`wan6` interfaces so both 10GbE ports and both 1GbE ports act as a single L2 switch/AP bridge.
3. **Move `lan` onto your main router's subnet** (static IP + gateway + DNS pointing to your main router, or `proto='dhcp'`), then update your Wi-Fi SSIDs and passwords (keep 6 GHz `radio2` TX Beamformer disabled to avoid overnight EHT Sounding stalls).

Example SSH one-shot setup (main router `192.168.3.1`, AP management IP `192.168.3.4/24`):

```sh
passwd
uci -q del_list network.@device[0].ports='wan'
uci add_list network.@device[0].ports='wan'
uci -q delete network.wan
uci -q delete network.wan6
uci set network.lan.proto='static'
uci -q delete network.lan.ipaddr
uci add_list network.lan.ipaddr='192.168.3.4/24'
uci -q delete network.lan.netmask
uci set network.lan.gateway='192.168.3.1'
uci -q delete network.lan.dns
uci add_list network.lan.dns='192.168.3.1'
uci commit network
/etc/init.d/network restart
```

Then revert your PC back to DHCP and plug either 10GbE port (`wan` or `lan2`) into your upstream router/switch. In **Phase J v3**, `npu_tx_band_map=2`, 4-core GICv3 IRQ affinity (`/etc/rc.local`), 5 GHz `radio1` (`ch 44`, `30 dBm`, TX `VHT/HE/EHT BF=0`, `background_radar=0`), and 6 GHz `eBF=0` are baked in and activate automatically on cold boot.

### 3. Partition Compatibility & Cross-Flashing

Standard `gemtek,xr1710g` builds, this Pure-AP baseline (`gemtek,xr1710g`), `YYH` (`gemtek,xr1710g-ubi`), and `xmiqz` LEDE share the identical SPI-NAND UBI 2.0 layout (`ubi` at `0x00700000`, size `0x1b700000`, 439 MiB). When switching across variants with a different `board_name`, flash cleanly with:

```sh
sysupgrade -F -v -n /tmp/immortalwrt-nijigencg-20261126-pure-ap-phasej-v2-airoha-an7581-gemtek_xr1710g-squashfs-sysupgrade.itb
```

After reboot, follow steps 1 and 2 above to connect via static IP `192.168.50.x/24` and complete Pure-AP onboarding.

## Build & Pre-Flash Verification

> **POSIX Filesystem Requirement**: Always build on a standard POSIX filesystem (native `ext4` or an `ext4` loopback image), never on ACL-clamped NAS mounts (`trimacl` forcing `0700`), or rootfs binaries (`ubusd`, `libc.so`, etc.) will fail on boot.

```bash
git clone https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed.git
cd ImmortalWrt-for-Gemtek-brightspeed
./scripts/feeds update -a
./scripts/feeds install -a
FEED_PATCHES_STRICT=1 bash scripts/select-feed-providers.sh
FEED_PATCHES_STRICT=1 bash scripts/apply-feed-patches.sh

cp 1710-ap-only.config .config
make defconfig
bash scripts/set-build-version.sh .config
make download -j$(nproc)
make -j$(nproc) world
```

Verify `rootfs-1` permissions (`0755`/`0644`, zero `0700` dirs) via `unsquashfs4 -ll`, boot-test userspace in QEMU `aarch64`, and validate `/sbin/sysupgrade -T` before flashing.

## Credits & License

- [ImmortalWrt](https://github.com/immortalwrt/immortalwrt) & [OpenWrt](https://openwrt.org/)
- License: [GPL-2.0-only](https://spdx.org/licenses/GPL-2.0-only.html), inherited from ImmortalWrt.
