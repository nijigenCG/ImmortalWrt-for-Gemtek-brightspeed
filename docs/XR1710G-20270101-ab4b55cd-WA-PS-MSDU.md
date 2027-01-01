# XR1710G 20270101-ab4b55cd-wa-ps-msdu Verification & Regression Report

[简体中文](XR1710G-20270101-ab4b55cd-WA-PS-MSDU.zh.md) · **English** · [Documentation](README.en.md)

- **Build Version**: `20270101-ab4b55cd-wa-ps-msdu` (`build=ab-prod-v1`, Linux 6.18.60, `mt76` r20, Pure-AP Dual-Slot AB1)
- **Core Code Commit**: `ab4b55cd` (strict single-variable `mt7996e.ko` update on top of `20261230-f1eb1e5d-absorb-yyh`: adds `9999zzzd-wifi-mt76-mt7996-raise-wa-ps-sta-msdu-limit-for-npu.patch`; all other 1,817 rootfs entries, kernel, DTBs, WM/WA firmware, `mt76.ko`, and `mt76-connac-lib.ko` remain bit-for-bit identical)
- **Status**: Passed all 4 AB1 offline gates, 12/12 `mt7996-fw` unit tests, on-device `xr-ab verify`, cold-boot Trial Slot B WA SRAM readback verification, same-day `128 → 512 → 1024 → 2048 → 128` sweep, and full Slot B scan/steady/UL regression tests. Promoted via `xr-ab confirm` to production **Confirmed Slot B** (Slot A retains `20261230-f1eb1e5d-absorb-yyh` intact as immediate fallback).

---

## 1. Root Cause & Native Driver Fix

### 1. Silicon Root Cause (`TXFREE STAT=2` / `Due to StaRec PsCtrl`)

Under Airoha AN7581 NPU + PPE hardware TX offload, unicast frames bypass `mac80211` software PS buffering and stream directly from PPE/NPU into MT7996 WA and PLE at up to `3.7 Gbps` (`~310,000 MSDU/s`).

RV32IMAC/AndesV5 disassembly of `mt7996_wa.bin` (`20260721`) paired with live SRAM counter inspection (`/sys/kernel/debug/ieee80211/phy0/mt76/regidx`/`regval`) proved:

1. WA defaults its global per-PS-STA buffer cap `g_u4PerPsStaMaxMsduNum` (SRAM `0x102004c4`, low 16 bits) to **`128` MSDUs**, which is copied into each station's `StaRec.u2MaxPsPktNum` on join and reloaded on `PS_SYNC`.
2. At `1.5–3.7 Gbps`, `128` MSDUs represent only **`0.4–1.0 ms`** of airtime. Whenever an active high-rate client briefly sets `PM=1` (e.g., `10–40 ms` off-channel background scan dwell or micro-sleep), WA's `StaRec PsCtrl` path (drop counter `0x1020fc54`) discards thousands of frames with `TXFREE STAT=2` without transmitting them over the air (`sta tx_failed`), collapsing TCP cwnd by `>90%`.
3. Same-day conservation proof (5 GHz DL 20s): `TCP retransmits (9,901) == sta tx_failed (+9,206) + NPU alloc_fail (+695)`, and WA `0x1020fc54 (Due to StaRec PsCtrl) = +9,209 == 0x1020fca8 (WA total drop)` — 100% attributable to this cap.

### 2. Zero-Firmware-Patch Driver Fix (`9999zzzd`)

`mt7996_wa.bin` natively exposes **`MCU_WA_EXT_CMD(0x0f)`** (`cid=0xed`, `ext_cid=0x0f`, payload `{ __le16 per_ps_sta_max_msdu; __le16 flush_thld_ps_total_msdu; }`, writing the low 16 bits of `0x102004c4` via `nds.shgp` without disturbing upper bits).

- `9999zzzd-wifi-mt76-mt7996-raise-wa-ps-sta-msdu-limit-for-npu.patch` (`checkpatch.pl --strict`: `0 errors / 0 warnings / 0 checks`, clean under `-Werror`) invokes `MCU_WA_EXT_CMD(0x0f)` from `mt7996_mcu_init_firmware()` whenever `is_mt7996() && mt76_npu_device_active()`, raising the cap to **`2048`** automatically on both cold boot and L2 SER recovery.
- **Safety bound**: `2048` absorbs transient `PM=1` micro-sleeps and scan dwells with zero drops while still bounding any deeply sleeping station to **27.0%** of MT7996's `7,592`-page PLE HIF pool (`5,544+` pages / 73% free for all other stations), with zero closed-source WA binary patching.

---

## 2. Offline Gates & Cold-Boot Silicon Verification

- **Offline Gates (All PASS)**:
  - `mt7996-fw/tests/test_suite.py`: `12/12 PASS`.
  - Strict single-variable parity: only `/lib/modules/6.18.60/mt7996e.ko` (`75a3f76c...`) and version metadata changed; `mt76.ko`, `mt76-connac-lib.ko`, `mt7996_wm.bin`, `mt7996_wa.bin`, and all other 1,817 paths are bit-for-bit identical to `20261230-f1eb1e5d`.
  - AB1 4-gate check: `1,820` paths metadata-identical (`/` `drwxr-xr-x 0/0`), `225` XZ streams `0` BCJ, `fit_a`/`fit_b` `23,904,256 B` 4K-aligned with `npu-txbufid@90c00000 = 0xe000`, 4× Ed25519 verify + on-device `xr-ab verify` PASS.
- **Trial & Production Slot B Cold-Boot Readback**:
  - `REG 0x102004c4 = 0x00010800` (native `2048`, upper `0x0001` intact); active STAs `StaRec+24 = 0x003f0800`.
  - All 4 WM overlays (`BFM1`/`RRO2`/`PPC1`/`DPD1`), `NPU 0x1e900bc0 = 0x4000` (16K tokens), TX `28/30/30 dBm`, BF `0` on 5/6 GHz, 8/8 NPU cores (`mailbox_timeouts=0`), `bridger`, `27–28` PPE binds, `health.mask=287`, `AER_NZ=0`, `DMESG_WARN=0`.
  - Global `REG 0x1020fc54` (`Due to StaRec PsCtrl`) remained **`0x00000000`** across boot, 36 2.4 GHz IoT + 5/6 GHz clients, and all stress runs.

---

## 3. Live Single-Variable Benchmarks & Production Re-Test (2027-01-01)

Topology: OnePlus 13 ↔ XR1710G Pure-AP dual-slot ↔ 10 GbE NAS, `iperf3 -P 8 -J` (unrounded receiver Mbps).

### 1. Monotonic Threshold Sweep (Slot A `f1eb1e5d`, 6 GHz DL 20s, real background scans at `t=5s, 12s`)

| Run | `PerPsStaMaxMsduNum` | Rx (Mbps) | Steady `s2..20` | `min_1s` Floor | `WA PsCtrl` Drop | `sta tx_failed` | `TCP retx/GiB` | `PLE HIF` Peak |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| `scan_A1_128` | `128` | `1,639.58` | `1,555.64` | `276.9` | `+10,240` | `+10,240` | `2,975.6` | `3,814 / 7,592` |
| `scan_B_512` | `512` | `1,680.20` | `1,607.72` | `396.4` | `+3,720` | `+3,720` | `1,896.9` | `3,425 / 7,592` |
| `scan_C_1024` | `1024` | `1,646.79` | `1,656.20` | `469.8` | `+965` | `+965` | `1,067.6` | `3,577 / 7,592` |
| **`scan_D_2048`** | **`2048`** | **`2,224.21`** | **`2,171.96`** | **`682.5`** | **`0 (-100%)`** | **`0 (-100%)`** | **`1,110.9`** | **`3,371 / 7,592`** |
| `scan_A2_128` | `128` | `1,824.79` | `1,731.40` | `288.3` | `+15,788` | `+15,788` | `4,319.0` | `3,260 / 7,592` |

- Against the `128` baseline mean (`1,732.19 Mbps`, `min_1s 282.6`, `ps_drop +13,014`), `2048` lifted scan-window throughput by **`+28.40%` (`+492.02 Mbps`)**, raised `min_1s` by **`+141.5%`**, cut `TCP retx/GiB` by **`-69.5%`**, eliminated `StaRec PsCtrl` drops (`-100%`), and kept peak `PLE HIF` lower (`44.4%`).

### 2. Native Slot B Verification & Confirmed Production Re-Test (`20270101-ab4b55cd-wa-ps-msdu`)

| Scenario | Slot A Control (`128`) | Slot B Native (`2048`) | Delta / Notes |
|---|---:|---:|---|
| **6 GHz DL + Real Scans (`t=5,12s`, 20s)** | mean `1,732.19` (`1639.6/1824.8`, `M12`) | **mean `2,016.00`** (`1799.2 / 2087.2 / 2161.7`, `M11`) | **`+16.38%` (steady `+21.86%`)**, `min_1s +71.2%`, `ps_drop 13,014→0 (-100%)`, `retx/GiB -82.6%` |
| **6 GHz DL Steady No-Scan (20s, n=3 prod)** | `3,566.72` (C16 mean) / `3,636.23` (`M12`) | **median `3,528.12`** (mean `3,539.23`, `3567.3/3522.3/3528.1`, `M11`) | Zero regression; `min_1s 3,109–3,315 Mbps`; `ps_drop=0`, `txf=0`, `PLE ≤ 51.1%` |
| **6 GHz UL (15s, same-hour control)** | mean `1,829.73` (`1791.1/1868.3`, retx `241`) | **median `1,954.30`** (mean `1,969.87`, `1944.0/2011.3/1954.3`, retx `201`) | **`+7.66%`**, retx `-16.7%`, `ps_drop=0`, zero regression |
| **5 GHz DL Early-Assoc Natural `PM=1` (20s)** | `1,306.30` (`M11`, `ps=+13,068`) / `704.60` (`M5`, `ps=+3,531`) | **`1,378.18`** (`M11`, `ps=0`) / **`763.94–786.84`** (`M5`, `ps=0`) | `ps_drop` eliminated (`-100%`), `retx/GiB -66%..-91%`, matched-MCS **`+8.4%..+11.7%`** |

### 3. Candidates Evaluated and Rejected in This Cycle (Not Merged)

- **NPU HW Token `18K` (`0x4800`)**: Matched same-commit `16K → 18K → 16K` A/B/A showed `-2.95%` 6 GHz DL (`-3.59%` steady), `+141.3%` TCP retransmits, `+41.8%` NPU `alloc_fail`, `+2.87 ms` RTT P95, and `-25%` SW tokens. Rejected; `16K` retained.
- **WA RED (`wa_red=1`)**: Regressed 6 GHz throughput and increased packet drops; kept disabled (`0`).
