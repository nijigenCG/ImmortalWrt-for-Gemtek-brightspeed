# XR1710G `20261227-749c083d` — NPU A-MSDU Idle Ageout v2 (3-State Atomic FSM) Verification

[简体中文](XR1710G-20261227-749c083d-NPU-AMSDU-AGEOUT-V2.zh.md) · **English** · [Index](README.en.md)

- **Release**: `20261227-749c083d` (`2026-12-27-local-749c083d91`, `mt76 PKG_RELEASE=18`, commit `749c083`)
- **Patch**: `package/kernel/mt76/patches/9999zzr-wifi-mt76-npu-amsdu-idle-ageout.patch` (upgraded to v2 3-state atomic FSM)
- **Checksums**:
  - Dual-slot A/B signed bundle (`.tar`): `001fa30fd95737bd7fa4c6a4f143692787d2b5ba89ea9fc9c8454afe9662152a`
  - Single-slot sysupgrade (`.itb`): `c24b25e6c4988c35051441b48ea68e078d03aa9133c2474d8a818068f50fc90f`

## Key Changes (v1 `21d922f5` → v2 `749c083d`)

1. **3-State Atomic FSM (`IDLE=0 → ARMED=1 → FIRED=2 → IDLE=0`)**: Eliminates the ordering window between `pending_flush` and `hrtimer_active()` during callback scheduling vs. re-arming.
2. **Busy-path change**: Replaces the per-poll `atomic_xchg()` with a single acquire read (`atomic_read_acquire()`).
3. **Quiescent snapshot check**: Adds `atomic64_t fired` to `npu_amsdu_ageout_stats` (`armed == fired == flushed + gen_skipped + empty_skipped`).
4. **Teardown Hardening**: Cancels the ageout `hrtimer` in `mt76_npu_queue_cleanup()` immediately after `netif_napi_del()`, in addition to `mt76_npu_rx_irq_release()` and `mt76_npu_deinit()`.
5. **Build checks**: `checkpatch.pl` 0 errors / 0 warnings, `EXTRA_CFLAGS="-Werror"` zero warnings, `mt76.symvers` byte-identical, all 4 offline artifact gates (`0755 0/0`, `225 XZ / 0 BCJ`, FIT 4K align, Ed25519) passed.

## Hardware Verification on Production XR1710G (Slot B Trial → Confirmed)

- **300+300 Low-Rate TCP (`TCP_NODELAY`) Same-Boot On/Off Test** (concurrent `4×400 Mbps` PPE UL background, OnePlus 13 `Dozing` 6 GHz):
  - **`OFF (0 µs)`**: pre-write `p50 = 24.31 ms`, **`p95 = 348.07 ms`**, `max = 598.59 ms`, **`>100 ms = 119/300 (39.67%)`** (`tx→rx p95 = 330.70 ms`).
  - **`ON (8000 µs)`**: pre-write `p50 = 22.59 ms`, **`p95 = 34.69 ms (-90.0%)`**, `max = 45.16 ms`, **`>100 ms = 0/300 (0.00%)`** (`tx→rx p95 = 14.85 ms, -95.5%`), ON/OFF/OFF/ON/ON/OFF over six rounds (`0 / 47 / 40 / 0 / 0 / 32`).
- **6 GHz 30 s Throughput Regression (`ageout_us=8000`)**:
  - **6 GHz UL P8**: **`2704.60 Mbps`** (`2708.81 / 2700.39 Mbps`, 1 s peak **`3193.5 Mbps`**, `0/60 <2G after warm-up`, `0.31%` spread).
  - **6 GHz UL P4**: **`2298.51 Mbps`** (`2281.86 / 2315.17 Mbps`).
  - **6 GHz DL P8**: R1 **`2996.38 Mbps`** (`npu1 armed=+6`), IPv6 BBR P4 **`2811.39 Mbps`**.
- **Observed counters after the trial**:
  - `npu1 armed=510 == fired=510 == flushed(328) + gen_skipped(14) + empty_skipped(168)` (100% exact conservation).
  - `dmesg` zero warnings, `AER_ALL_ZERO`, `cooling = 0/0/0` (`51/50/58 °C`), `health.mask = 287`, `wdt_ok = true`, `lan2 = 10000Mb/s`, 37/4/1 tri-band clients healthy.

The switch comparison measures the effect of enabling ageout on v2. It does not isolate a v1-to-v2 gain. Phone interface TX-to-RX includes the peer. The P8 upload sample above spans two runs. [Later tests](XR1710G-749c083d.en.md) found lower rates. Counters may differ while a timer is pending or during teardown.
