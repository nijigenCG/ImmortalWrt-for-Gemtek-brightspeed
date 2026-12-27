# XR1710G `20261227-21d922f5` — NPU RX A-MSDU Idle Generational Ageout (`9999zzr`) Verification Report

[简体中文](XR1710G-20261227-21d922f5-NPU-AMSDU-AGEOUT.zh.md) · **English** · [Index](README.en.md)

- **Firmware Version**: `20261227-21d922f5` (`2026-12-27-local-21d922f5c4`, commit `21d922f5c4149f3ea6b57510e9aea0fbfc6d977a`)
- **Kernel / Driver**: Linux `6.18.60`, `mt76 PKG_RELEASE=17` (`9999zzr-wifi-mt76-npu-amsdu-idle-ageout.patch`)
- **Single-Slot `.itb` SHA-256**: `555b5b75bfaf3ca09a4af700f7261e4b8eaf7dee8e3e605414d0031a9396d660`
- **Dual-Slot `ab1.tar` SHA-256**: `c111e3acd5b6af17ed84afb7908ca7e26f441631fe3b92fdb7401a326f382219`

## 1. Root Cause & Calibration

Under Airoha AN7581 NPU + PPE hardware flow offload, single-subframe or host-routed packets sharing an A-MSDU whose trailing subframes are offloaded by PPE can remain parked in `phy->rx_amsdu[MT_RXQ_NPU0/1].head` until a later host-visible packet arrives, creating `100–1043 ms` latency spikes on low-rate host-bound ICMP/TCP traffic.

- **Empirical Gate-1 Calibration (W53 / Q23)**: Across `311,644` real 6 GHz host-only multi-subframe A-MSDU subframes on XR1710G, `21.75%` (`67,767`) legitimately spanned NAPI polls, and **100% completed within `1.767 ms`** (`>5 ms: 0`).
- **Design (`9999zzr`)**: Idle-only (`done < budget`), generation-checked `hrtimer` ageout exclusively on `MT_RXQ_NPU0/1`, defaulting to `npu_amsdu_ageout_us=8000` (`4.53×` safety margin). Zero `mt76_dev`/`mt76_phy` struct ABI changes, zero `mt76.symvers` diff, preserves full CCMP PN replay checking, CVE-2020-26145 protection, A-MSDU reassembly, and NPU/PPE hardware offload.

## 2. 300+300 Low-Rate TCP (`TCP_NODELAY`) Same-Boot On/Off Test (W56)

Same confirmed Slot A boot (`connected time = 1793 s`, zero reassociations), OnePlus 13 screen-off `Dozing`, 6 GHz ch37 `6135 MHz / 320 MHz / 30 dBm`, concurrent `4 × 400 Mbps` PPE-bound TCP upload to `fnOS` (10GbE), 6 alternating rounds (`ON/OFF/OFF/ON/ON/OFF` × 104 HTTP/1.1 PUT 43-byte records = 300 steady-state non-first records per state, timed on phone `wlan0` via `tcpdump`):

| Metric (300 steady-state / 312 total incl. connect) | `OFF (0 µs)` (R2/R3/R6) | `ON (8000 µs)` (R1/R4/R5) | Delta |
| --- | ---: | ---: | ---: |
| Pre-write → `wlan0` RX `p50` | `106.97 ms` | **`25.12 ms`** | **`-76.5%`** |
| Pre-write → `wlan0` RX `p95` | `352.23 ms` | **`34.04 ms`** | **`-90.3%`** |
| Pre-write → `wlan0` RX `p99` | `361.86 ms` | **`38.51 ms`** | **`-89.4%`** |
| Pre-write → `wlan0` RX `max` | `601.25 ms` | **`40.89 ms`** | **`-93.2%`** |
| Pre-write `> 100 ms` (steady-state / all 312) | `154/300 (51.33%)` / `163/312` | **`0/300 (0.00%)`** / **`0/312`** | **`-100.0%`** |
| `wlan0` TX → `wlan0` RX `p50 / p95 / max` | `90.29 / 335.81 / 584.46 ms` | **`11.43 / 15.03 / 26.15 ms`** | **`p95 -95.5%`** |
| Background `4×400 Mbps` PPE UL / total retx | `1591.7–1607.1 Mbps` / `76` | **`1599.6–1600.0 Mbps` / `57`** | Similar throughput |
| `npu1` `flushed` / `gen_skipped` delta | `0 / 0` | **`+374 / +4`** | Observed releases |

## 3. 6 GHz 30 s & 600 s Steady-State Throughput Regression (W56)

- **30 s Steady-State (`-O 2 -t 30`)**:
  - 6 GHz DL P4 (`8000 µs`, 2×30 s): **`3100.02 Mbps`** (`0/60 <2G`, `26.7–59.5 retx/GiB`).
  - 6 GHz DL P8 (`8000 µs`, 3×30 s): **`3087.99 Mbps`** (spread `2.95%`), adjacent `0 µs` control **`3142.59 Mbps`** (`-0.43%` vs adjacent ON `3128.94 Mbps`).
  - 6 GHz UL P4 / P8 (`8000 µs`, 2×30 s each): **`2342.70 / 2736.09 Mbps`** (1 s peak `3116.5 Mbps`, `0/60 <2G`, `8.0–13.6 retx/GiB`).
- **600 s Continuous 6 GHz DL P8 Soak (`ageout_us=8000`)**:
  - Receiver mean: **`3116.93 Mbps`** (`217.72 GiB`), **`min1 = 2926.6 Mbps`**, **`max1 = 3280.5 Mbps`**, **`0 / 600` seconds `< 2 Gbps`**.
  - Last minute vs first minute: **`-1.51%`** (`3149.2 → 3101.7 Mbps`), `105.29 retx/GiB`.
  - Timer activity during the test: only `45` idle timer arms across the entire 600 s multi-gigabit soak (`0.075/s`, `flushed=+20`, `gen_skipped=+8`).
  - Invariants: `AER_ALL_ZERO`, zero `dmesg` warnings, `cooling_device0/1/2 = 0/0/0` (`54/53/63°C`), `health.mask = 287`, `wdt_ok = true`, confirmed on production Slot A (Slot B holds untouched standby `20261225-4280407a`).
