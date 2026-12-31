# XR1710G 20261230-f1eb1e5d-absorb-yyh Verification & Benchmark Report

[简体中文](XR1710G-20261230-f1eb1e5d-ABSORB-YYH.zh.md) · **English** · [Documentation](README.en.md)

- **Build Version**: `20261230-f1eb1e5d-absorb-yyh` (`build=ab-prod-v1`, Linux 6.18.60, Pure-AP Dual-Slot AB1)
- **Core Code Commit**: `f1eb1e5d` (absorbing wireless/NPU/PPE/WM improvements from [`YYH2913/openwrt@47ba487930dbe9357abd3435edb696f73e199cfe`](https://github.com/YYH2913/openwrt/tree/47ba487930dbe9357abd3435edb696f73e199cfe) with full upstream authorship preserved, on top of our AB1 dual-slot safety, watchdog, `bridger` eBPF, and Pure-AP base)
- **Status**: Passed all 8 offline gates, first-boot hardware/firmware invariant audit, 24-run same-day Slot B vs Trial Slot A comparison, clean `xr-ab confirm` promotion to production (`confirmed=a`, Slot B retaining `20261227-749c083d` as intact fallback), and 12-run cool-state confirmed-production re-test. Across **10 Slot A boots**, `dmesg` recorded **0 `mt7996_mac_tx_free` warnings, 0 PCIe AER errors, and 0 WARN/BUG traces**.

---

## 1. Absorbed Changes & Preserved Base

1. **MT7996 RV32IMAC WM Firmware Overlay Framework (`package/kernel/mt76/mt7996-fw/`, `mt76` r19)**
   - Compiles 4 production C overlays with `clang` RISC-V 32 (`rv32imac`) into the existing `20260721` `mt7996_wm.bin` and recomputes all 9 PDA MISR sections plus Trailer CRC32 (`0xec86f49f`); `mt7996_wa.bin` remains bit-exact.
   - **`bf_muru` (`BFM1` @ `0xe01fd280`)**: Fixes `openwrt/mt76#1220` EHT MU-MIMO isolation, stale `fgSU_MU`/`ndp_rate` after group teardown, and EHT `muruDelStaRec` counter leaks.
   - **`rro_ba_fix` (`RRO2` @ `0xe01fd294`)**: Adds `WM_HAL_STATUS_PENDING` polling and timeout protection to `_whRroDeleteBaAll`.
   - **`pp_ctrl_guard` (`PPC1` @ `0xe01fd2ac`)**: Clamps `FORCE_BITMAP` to `DISABLE` on empty puncture bitmaps in `UNI_CMD_PP_EN_CTRL`.
   - **`dpd_restore_fix` (`DPD1` @ `0xe01fd2c4`)**: Synchronizes `WM_CAL_CTRL_CUR_BAND` and remaps PA5/PA6 MemDPD LUTs on restore.
2. **AN7581 NPU Reserved-Memory Overrun Fix, 16,384 HW Token Pool & Dual-PPE Egress MTU**
   - Expands `npu-txbufid@90c00000` from `0x6800` (26 KiB) to **`0xe000` (56 KiB)** and shifts `npu-ba` to `0x90c0e000` in `an7581-npu-wlan.dtsi` and AB1 `A.dtb`/`B.dtb`, preventing NPU boot-time zeroing of `0xe000` bytes from overwriting the first `0x7800` bytes of `npu-ba`; enforced in both `airoha_npu` (`939`) and `mt76` (`9999zzza`).
   - `9999zzzb` doubles the NPU HW token pool from 8,192 to **16,384** whenever `tx-pkt >= 32 MiB` (XR1710G reserves 64 MiB).
   - `9999-74` (adapted to 6.18.60 preserving `AIROHA_DEV_F_PON` and `PPPOE_SES_HLEN`) programs egress MTU across all PPE instances (`PPE0`/`PPE1`) and the GDM2 loopback slot.
3. **12 `mt76` Driver Enhancements**
   - Updates `9993` (fixes EHT320 `ucVhtOpMode` 320→160 MHz clamp) and adds `9999zzs` (`MODE_EHT` rate control), `9999zzt` (2.4 GHz legacy rate mask), `9999zzu` (160 MHz BF dims on 320 MHz), `9999zzv` (peer-bounded TX A-MSDU limit), `9999zzw` (skip NPU-owned `TXFREE`/RRO rings on cold boot & L1 SER, eliminating boot-time `mt7996_mac_tx_free`), `9999zzx` (secondary-band TXFREE IRQ masks), `9999zzy` (DFS online DPD calibration), `9999zzz` (host-side `force_bitmap_ctrl=0` when unpunctured), `9999zzza`/`9999zzzb` (NPU checks & 16K tokens), and `9999zzzc` (`max_ppdu_us` debugfs knob, default `0`/uncapped).
4. **Preserved Pure-AP & AB1 Safety Stack**
   - Keeps `xr-ab`, `xr-trial`, Ed25519 verification, `airoha_wdt.trial_arm`, 8-core NPU health check, `bridger` eBPF L2 offload, `luci-app-xr-ab`, `luci-app-mlo`, `npu_tx_band_map=2`, `dl_ofdma=0`, and `9999zzr` 8 ms 3-state atomic NPU A-MSDU ageout FSM.

---

## 2. Offline Gates & Live Hardware Verification

- **Offline Gates (All PASS)**: `mt7996-fw/tests/test_suite.py` (`12/12 PASS`); `120/120` rootfs `.ko` ABI check (4,262 imports, `0` unresolved); AB1 4-gate check (1,820 metadata entries exact, 225 XZ streams `0` BCJ, `fit_a`/`fit_b` `23,904,256 B` 4K-aligned with DTB checks, 4× Ed25519 verify) and QEMU `xr-ab-aarch64-static verify` positive/negative checks.
- **Live Silicon & Firmware Telemetry**:
  - Verified `npu-txbufid@90c00000 = 56 KiB`, `npu-ba@90c0e000 = 2048 KiB`, `npu-txpkt = 64 MiB`, 8 active NPU cores (`0.1111`, `mailbox_timeouts=0`), `bridger` active, and `19–38` active `/sys/kernel/debug/ppe/bind` entries during traffic.
  - Direct MT7996 RAM reads (`regidx`/`regval`) verified all 4 WM overlays live: `BFM1` (`0xe01fd280`, `0xe01fd284: 0→1` on 6 GHz and `0→2` + `0xe01fd290: 0→1` on multi-STA 5 GHz), `RRO2` (`0xe01fd294`), `PPC1` (`0xe01fd2ac`, `calls=4, clamped=0`), and `DPD1` (`0xe01fd2c4`).
  - **10/10 Slot A boots** recorded **0 `mt7996_mac_tx_free` warnings, 0 PCIe AER errors, and 0 WARN/BUG**.

---

## 3. Live AP-Bridge Measurements (2026-12-31, OnePlus 13 ↔ XR1710G ↔ 10 GbE NAS)

Conditions: screen awake + `cmd wifi force-hi-perf-mode enabled`, `iperf3 -P 8 -t 20 -O 2 -J`, 3 runs per group, unrounded receiver-side Mbps.

### Same-Day Trial Comparison (Confirmed Slot B `20261227-749c083d` vs Trial Slot A `20261230-f1eb1e5d`)

| Scenario | Slot B Median (Runs) | Trial Slot A Median (Runs) | Median Delta (%) | 1s Min–Max (Slot B vs Slot A) | AP CPU / Retx Median |
|---|---:|---:|---:|---|---|
| **6 GHz DL** (`ch37 320 MHz`) | `3,315.08` (`3315/3293/3420`) | **`3,630.26`** (`3630/3674/3382`) | **`+315.18 (+9.51%)`** | `1,652.7–3,570.7` → **`3,077.8–3,787.7`** | `4.69%` vs `4.78–5.14%` / `4366` vs `5989` |
| **5 GHz UL** (`ch44 160 MHz`) | `1,216.30` (`1200/1216/1223`) | **`1,403.06`** (`1403/1413/1307`) | **`+186.76 (+15.35%)`** | `1,028.8–1,765.2` → **`994.0–1,835.5`** | `1.46%` vs `1.55%` / `182` → **`107` (-41%)** |
| **5 GHz DL** (`ch44 160 MHz`) | `1,457.00` (`1359/1460/1457`) | `1,392.77` (`1300/1393/1600`) | `-64.23 (-4.41%)` / mean `+0.38%` | `475.0–1,545.6` → **`628.1–1,866.6`** | `2.59%` vs `2.56%` / `4060` vs `6586` |
| **6 GHz UL** (`ch37 320 MHz`) | `1,902.34` (`1927/1901/1902`) | `1,747.97` (`1823/1748/1727`)* | `-154.37 (-8.11%)*` | `1,284.5–2,151.9` → `638.2–2,330.1` | `1.71%` vs `1.72%` / `216` vs `206` |

> \*Trial `6 GHz UL` ran at the tail of ~20 min continuous high-throughput testing; cool-state production re-testing below confirmed no firmware regression.

### Cool-State Confirmed Production Re-Test (Confirmed Slot A `20261230-f1eb1e5d`, zero reboots)

After cooling the phone to `20.2 °C`, `6 GHz UL` was executed first on confirmed Slot A, followed by `6 GHz DL`, `5 GHz DL`, and `5 GHz UL`:

| Scenario | Prod Slot A Median / Mean | Individual Runs (Mbps) | vs Slot B Control | 1s Min–Max | Retx Median | Phone Temp / RSSI / Active STAs |
|---|---:|---|---:|---|---:|---|
| **6 GHz UL** (`ch37 320 MHz`) | **`2,115.53`** / `2,154.48` | `2241.47 / 2115.53 / 2106.44` | **`+213.19 (+11.21%)`** | `1,167–2,394` | **`95` (-56%)** | `20.2–20.6 °C` · `-59..-60 dBm` · 1 STA |
| **6 GHz DL** (`ch37 320 MHz`) | **`3,450.03`** / `3,447.35` | `3398.13 / 3493.91 / 3450.03` | **`+134.95 (+4.07%)`** | `1,725–3,689` | `7,301` | `20.6–21.1 °C` · `-59 dBm` · 1 STA |
| **5 GHz UL** (`ch44 160 MHz`) | **`1,508.70`** / `1,500.99` | `1460.15 / 1534.11 / 1508.70` | **`+292.40 (+24.04%)`** | `823–2,095` | **`83` (-54%)** | `21.8–22.4 °C` · `-47 dBm` · 7 STAs |
| **5 GHz DL** (`ch44 160 MHz`) | `1,158.95` / `1,176.52` | `1052.57 / 1158.95 / 1318.03` | `-298.05 (-20.46%)`† | `512–1,580` | `4,517` | `21.1–21.8 °C` · `-41..-48 dBm` · **7 STAs (`r1/r3` 40 MHz CCA fallback)** |

> †Seven active home clients shared 5 GHz during the noon re-test, triggering 40 MHz CCA fallback on `r1`/`r3`; under lighter contention (`r3` earlier), the same image reached `1,599.77 Mbps` (1s peak `1,866.6 Mbps`).

---

## 4. Scope & Open Items

- This release publishes the verified **AB1 dual-slot signed `.tar`** only; single-slot `.itb` was not separately built or hardware-tested (`xr1710g-pure-ap-20261227-749c083d` remains the latest single-slot build).
- Continuous 24/72-hour soak and physical power-cycle cold-boot records on the newly promoted Slot A remain to be accumulated in normal production operation.
