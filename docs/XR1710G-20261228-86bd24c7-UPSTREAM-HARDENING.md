# [VETOED / REVERTED] XR1710G `20261228-86bd24c7` — Upstream `mt76` Hardening & NCT7802 RTD2 Fix

> **STATUS: WITHDRAWN & REVERTED ON `master` (2026-12-28); `20261227-749c083d` RETAINED AS PRODUCTION CANDIDATE (NOT YET PERFORMANCE-FROZEN).**
> Same-position 320 MHz testing against predecessor `20261227-749c083d` showed lower throughput on `20261228-86bd24c7` in several scenarios:
> - Equal-wait (+120 s) 6 GHz DL P8: `2,447.7 / 2,913.2 Mbps` on `86bd24c7` vs `3,272.8 Mbps` (`B3`) and `3,708.8 Mbps` (`C5` 3× soft reboots) on `749c083d` (note: mirrored steady-state 6 GHz DL P8 was close on both builds: `3,213.2 / 3,251.6` vs `3,207.4 / 3,190.8 Mbps`).
> - 6 GHz DL P4: `2,930.8–2,958.5 Mbps` across 3 windows on `86bd24c7` vs `3,183.6–3,282.7 Mbps` on `749c083d`.
> - Mirrored 6 GHz UL P8: `1,848.1 Mbps` mean on `86bd24c7` vs `2,254.9 Mbps` mean on `749c083d` (3× post-reboot UL P8 on `749c083d` was `1,846.3 Mbps`).
> - While not every difference can yet be attributed to a single specific patch in `86bd24c`, per our zero-regression policy `86bd24c` remains reverted on `master`, GitHub Latest points to **`xr1710g-pure-ap-ab-20261227-749c083d`**, and the `20261228-86bd24c7` releases remain demoted to `[VETOED]` prerelease.
>
> **Independent Audit Status for Production Candidate `20261227-749c083d` (Not Released as Performance-Frozen)**:
> - **Condition 1 (6 GHz sustained DL) — NOT PASSED**: Mirrored G1/G2 `3,207.4 / 3,190.8 Mbps` passed short-run entry gates; same-day W65 600 s soak passed (`3,486.83 Mbps`, `3/600 <2G`, `+0.07%`), but same-day C1 600 s soak failed gates (`3,315.78 Mbps`, `7/600 <2G` vs limit `≤6`, `-15.44%` last-vs-first minute vs limit `≤10%`); independent next-day repeat and deeper rate/thermal attribution remain open.
> - **Condition 2 (5 GHz DL & tx_fail bursts) — NOT PASSED**: P8 DL `1,188.54 Mbps` (`8/87 <1G` vs `0/87` limit) and P4 DL `1,539.64 Mbps`; 4 non-zero `tx_fail` windows (`+248 / +6,074 / +749 / +6,296`, spanning up to `39–66 s` post-assoc) plus low steady-state DL with `0` new `tx_fail` (`1,173.7 / 1,374.2 Mbps`) require separate investigation.
> - **Condition 3 (Dual-band UL) — NOT PASSED**: 5 GHz UL P8 mean `1,712.79 Mbps` lacked server-side per-second RX confirmation (`0/87` was phone TX-side); 6 GHz UL P8 (`2,131.9 / 2,378.0 Mbps`, post-reboot `1,846.3 Mbps`) exceeded `2,100` but did not reach `2,400 Mbps`.
> - **Condition 4 (Latency & Compatibility) — INCOMPLETE EVIDENCE**: Latency samples passed (`p95 = 9.06–19.29 ms`, `0/2,400 >100 ms`), but matched per-run background throughput logs were missing; 11/42 clients were `<1 h` connected and explicit iPhone / representative IoT application checks remain open.
> - **Condition 5 (Reboots & Long-Run Stability) — INCOMPLETE EVIDENCE**: 3× controlled soft reboots passed health checks (`80.0 s` to `health.mask=287`, `AER=0`, `6G DL P8 = 3,708.76 Mbps`), but an earlier boot (`B1`) hit `mt7996_mac_tx_free` at `48.118 s` with `853.38 Mbps` DL P8 (tracked as an open reliability event requiring reproduction/root-cause); physical cold-boot baseline and 24/72 h soaks remain deferred.

---

- **Release (Vetoed)**: `20261228-86bd24c7` (`2026-12-28-local-86bd24c7cd`, `mt76 PKG_RELEASE=19`, commit `86bd24c`)
- **Checksums**:
  - Dual-slot A/B signed bundle (`.tar`): `8813de95b97d9706c58acf922c6397cfd80b1d7c6ced2d96b82e395bf554b5f1`
  - Single-slot sysupgrade (`.itb`): `a1b20ee4c84d2f641d01c911f6d89de88686c2b549279e00e8a73e4128f62211`

## Included Upstream Fixes (Zero Struct ABI Change)

1. **`9999zzs` (`openwrt/mt76 2c2df658`)**: Take remaining `wcid`s off `phy->tx_list` under `phy->tx_lock` at reset (prevents list corruption on station teardown across hardware reset).
2. **`9999zzt` (`openwrt/mt76 112d59c5`)**: Take remaining `wcid`s off `dev->sta_poll_list` under `sta_poll_lock` at reset.
3. **`9999zzu` (`openwrt/mt76 50935bd3`)**: Skip `RX_FLAG_FAILED_FCS_CRC` frames in `mt76_check_sta()` so corrupted frames do not pollute station signal/PS state.
4. **`9999zzv` (`openwrt/mt76 2ca4d428`)**: Guard `WARN_ON_ONCE(!wcid)` before dereferencing `wcid` in `mt76_tx()`.
5. **`9999zzw` (`openwrt/mt76 dd132254`)**: Reject NPU TX frames exceeding the 13-bit `NPU_TX_DMA_DESC_LEN_MASK` (`8191 B`) with `-EMSGSIZE` instead of silently truncating length.
6. **`9999zzx` (`openwrt/mt76 7fa1dcfd`)**: Write host TXD for VLAN-tagged 802.3 frames in `mt7996_tx_prepare_skb()` so SDO preserves VLAN/DSCP TID mapping during L2 bridging.
7. **Gemtek XR1710G DTS (`openwrt/openwrt 6189edf2`)**: Disable unwired `nct7802` `channel@2` (RTD2) in `an7581-xr1710g.dts` and `an7581-gemtek-xr1710g-ubi.dts` (and in `fit_a`/`fit_b`/`fdt-1` DTBs), eliminating the live `temp2_input = 127875 (127.875 °C) / temp2_fault = 1` sensor fault.

## Hardware Verification on Production XR1710G

- **Next-Day 600 s Continuous 6 GHz Soak on Predecessor `20261227-749c083d` (W65, after 14.5 h uptime)**:
  - **`3,486.83 Mbps`** mean across `600 s` (`243.55 GiB`, 1 s peak **`3,712.9 Mbps`**, `p50 = 3,537.7 Mbps`, `<2G = 3/600 = 0.50%`, last-vs-first minute **`+0.07%`**), `0` warnings, `AER_ALL_ZERO`, `npu1 armed=fired=28,225` exact conservation.
- **Slot A Trial → Confirmed Verification on `20261228-86bd24c7` (W66, Slot B `749c083d` preserved as standby)**:
  - **NCT7802 RTD2 fault eliminated**: `temp2_input` (`127875`) and `temp2_fault` (`1`) gone; `temp1_input` (`51.6 °C`, `fault=0`) and `temp4_input` (`48.0 °C`) healthy.
  - **300+300 Low-Rate TCP (`TCP_NODELAY`) Same-Boot A/B/A**: `OFF (0 µs)` `p95 = 334.80 ms`, `>100 ms = 128/300 (42.67%)` → **`ON (8000 µs)` `p95 = 27.39 ms (-91.8%)`** (wire `15.91 ms, -95.1%`), **`>100 ms = 0/300 (0.00%)`**, strict 6-round flip (`0/37/53/0/0/38`).
  - **6 GHz DL P8**: 1 s peak **`3,677.6 Mbps`** (3-round mean `3,006.38 Mbps`); IPv6 BBR P4 `3,034.15 Mbps` (`0/20 <2G`).
  - **Invariants**: `npu1 armed=fired=1,332` (`369 + 13 + 950`) exact conservation, `dmesg` **0 warnings**, `AER_ALL_ZERO`, `cooling = 0/0/0`, `health.mask = 287`, `wdt_ok = true`, `lan2 = 10000Mb/s`, 38/5/1 tri-band clients healthy.
