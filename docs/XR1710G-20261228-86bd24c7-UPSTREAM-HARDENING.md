# [VETOED / REVERTED] XR1710G `20261228-86bd24c7` — Upstream `mt76` Hardening & NCT7802 RTD2 Fix

> **STATUS: FORMALLY VETOED & REVERTED ON `master` (2026-12-28).**
> Symmetric same-position 320 MHz A/B arbitration against predecessor `20261227-749c083d` confirmed reproducible 6 GHz throughput regression on `20261228-86bd24c7`:
> - Equal-wait (+120 s) 6 GHz DL P8: `2,447.7 / 2,913.2 Mbps` on `86bd24c7` vs `3,272.8 Mbps` (and `3,708.8 Mbps`, 0.92% spread across 3× soft reboots) on `749c083d` (`-11.0%` to `-25.2%`).
> - 6 GHz DL P4: `2,930.8–2,958.5 Mbps` across 3 independent windows on `86bd24c7` vs `3,183.6–3,282.7 Mbps` on `749c083d` (`-8.2%` to `-11.9%`).
> - Mirrored 6 GHz UL P8: `1,848.1 Mbps` mean on `86bd24c7` vs `2,254.9 Mbps` mean on `749c083d` (`-18.0%`).
>
> Per our zero-regression release policy, `86bd24c` has been cleanly reverted on `master`, GitHub Latest has been restored to **`xr1710g-pure-ap-ab-20261227-749c083d`**, and the `20261228-86bd24c7` releases have been demoted to prerelease/deprecated.
>
> **Production Freeze Verification Summary for `20261227-749c083d`**:
> - 6 GHz DL P8: mirrored G1/G2 `3,207.4 / 3,190.8 Mbps` (`0/180 <2G`), next-day 600 s soak `3,486.83 Mbps` (`0.50% <2G`, `+0.07%` trend) & second 600 s soak `3,315.78 Mbps` (`1.17% <2G`, `-15.44%` late-minute dip at `65 °C` noted transparently).
> - 5 GHz UL P8: `1,712.79 Mbps` (`0/87 <1G` PASS); 5 GHz DL (`1,188.5 / 1,539.6 Mbps`) and full-group 6 GHz UL (`2,131.9 / 2,378.0 Mbps`) gaps remain documented.
> - Multi-load 2,400-request latency matrix (`idle / 1.6G UL / 1.6G DL / 1.6G bidir` × 300 TCP + 300 UDP, pre-write timed): **8/8 PASS** (`p95 = 9.06–19.29 ms`, `0/2,400 >100 ms`, `0` timeouts, `npu1 armed=fired=4,024`).
> - 3× controlled soft reboots: **3/3 `80.0 s` to `health.mask=287`**, `AER=0`, `0` real kernel warnings, `6G DL P8 = 3,708.76 Mbps` (`0.92%` spread). Physical cold-boot and 24/72 h soaks remain deferred per user schedule.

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
