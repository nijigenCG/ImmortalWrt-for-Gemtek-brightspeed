# XR1710G Upstream MT7996 Correctness, Thermal & Control-Path Hardening (`9999q`–`9999x`)

This batch backports eight surgical, zero-hot-path upstream `openwrt/mt76` fixes onto `mt76` (`PKG_RELEASE=12`), all confined to `mt7996e.ko` (MCU/control/init/teardown paths; `mt76.ko` and `mt76-connac-lib.ko` disassembly unchanged, `0` undefined symbol delta):

| Patch | Upstream Commit | Summary |
|---|---|---|
| `9999q` | `d60b677dde` | Route unsolicited `MCU_UNI_EVENT_THERMAL` (tag `0x6`, event `0x6`) so `hwmon throttle1` reflects actual firmware thermal TX duty throttling. |
| `9999r` | `ff973dda0f` | Clamp negative 32-bit firmware `UNI_MIB_TX_TIME` steps (spatial-reuse subtraction) to prevent `+2^32` channel survey jumps in `cc_tx`/`cc_busy`. |
| `9999s` | `56a25d2fe0` | Wait for WA MCU acknowledgment in `mt7996_mcu_set_qos_map()` so an L1 SER cannot silently drop the DSCP-to-AC map protecting `AC_VO` latency. |
| `9999t` | `958ba9ab89` | Detect standard vs extended `UNI_ALL_STA_TXRX_ADM_STAT` entry stride from event length to avoid corrupting other stations' byte counters. |
| `9999u` | `407a77ce47` | Initialize `dev->vow_atf_en = true` once at registration so full chip resets preserve runtime `vow_atf` configuration. |
| `9999v` | `2b14fbaf23` | Refuse MCU commands exceeding WA's `0x7e0`-byte limit (and align `MT7996_MAX_BSS_OFFLOAD_SIZE`) to prevent silent WA drops, buffer leaks, and timeout resets. |
| `9999w` | `51b4f07132` | Store `wcid->hw_key_idx` only after a successful `SET_KEY` MCU command so failed key installs never leave stale key indices. |
| `9999x` | `813b56d152` + `be7aa9d476` | Release firmware BF sounding slots on STA disassociation and before channel-switch `STA_REC_BF` resends, preventing PFMU slot exhaustion over long uptime. |

## Live Slot A (`--mode trial`) Hardware Verification on XR1710G

- **Invariants**: `checkpatch.pl` 0 errors / 0 warnings; baseline `DISASM DIFF = 0`; `health.mask = 287`; `N01b` NPU NAPI affinity (`CPU2`/`CPU3`), `txpower = 28/30/30 dBm`, `vow_atf = 1`, `hwmon throttle1 = 0`, monotonic 6 GHz channel survey, `AER = 0/0`, and zero runtime `dmesg` warnings during/after full load.
- **2026-12-22 Boot-Time Warning Disclosure (`T02` Audit)**: While the initial trial boot showed `0` kernel warnings, subsequent production cold boots of `ce0bee53` (as well as earlier baseline `20261218-7868b954`) occasionally emit a single boot-time `WARN_ON_ONCE` at `mt7996_mac_tx_free+0x76c/0x890 [mt7996e]` (`~78–181 ms` after 2.4 GHz `phy0.0-ap0` enters forwarding while 36 IoT STAs reconnect). Register forensics (`len = 64 B`, `wcid = NULL`, HW tokens `< 8192`) and NPU RV32 `0.1111` Core 3/4 disassembly (Core 4 itself includes a defensive `s7 < MSDU_CNT` branch at `0x8400b3ca`) rule out `patch 126`, `patch 913` linearization, and NPU truncation, attributing the event to an upstream MT7996 bring-up truncated `TX_FREE` event; steady-state queues remain completely clean (`MAIN0/1/2 hw-queued = 0`, `PLE free pages = 0x1ffc`, `aql_pending = 0`), with zero subsequent warnings and no causal link to 6 GHz throughput.
- **6 GHz 320 MHz (`-t 10 -O 2`, OnePlus 13 ↔ 10 GbE NAS)**:
  - `DL -P 4`: **`3469.6 Mbps`** (peak `3687.9 Mbps`, `200+` `47.6%`, PLE 7-MSDU `99.60%`, `IPI1 8.7k`).
  - `DL -P 4` + concurrent `VO (TOS 0xb8)` Ping: **`3631.7 Mbps`** (peak `3693.1 Mbps`, `200+` `59.0%`, `VO` Ping `n=35`, `0%` loss, med **`9.92 ms`**, p95 **`16.36 ms`**).
  - `DL -P 8`: **`3661.9 Mbps`** (peak `3689.4 Mbps`, `PER 1.85%`, `BA miss = 2`, `200+` `60.35%`, PLE 7-MSDU `99.73%`).
  - `UL -P 8`: **`2221.3 Mbps`** (peak `2506.3 Mbps`, `PER 1.65%`, AP 4-core CPU `7.9%`).

---

## Batch 2 (`9999y`–`9999zb`, `PKG_RELEASE=13`): Thermal Mutex, Probe/NPU-DMA Teardown & First-Fragment RX Safety

This second surgical upstream `openwrt/mt76` batch backports four low-risk safety and error-path fixes onto `mt76` (`PKG_RELEASE 12 -> 13`), touching zero steady-state data hot paths (`mt76.ko` untouched; `mt76-connac-lib.ko` 99/99 exported symbol CRC match; `mt7996e.ko` zero compiler warnings):

| Patch | Upstream Commit | Summary |
|---|---|---|
| `9999y` | `6e50dcb862` | Hold `dev->mt76.mutex` across `mt7996_mcu_set_thermal_protect()` in `mt7996_thermal_temp_store()` so concurrent `hwmon` writes or `mt7996_run()` cannot interleave disable/enable commands. |
| `9999z` | `53797392c9` | Stop hardware (disable NAPIs, exit MCU, reclaim TX tokens/DMA, free RRO page maps/buffers) when `mt7996_init_hardware()` or `mt7996_register_device()` fails, adapted to local patch `132` (`dev->recovery.hw_init_done = false`). |
| `9999za` | `c876420450` | Initialize TX NAPI before `mt7996_npu_rx_queues_init()`, and disable RX NAPIs + clean up DMA on NPU RX queue init failure (`mt7996_dma_rx_napi_disable()`). |
| `9999zb` | `025dd5b2d9` | Guard `mt76_connac2_reverse_frag0_hdr_trans()` with `skb_headlen(skb) < hdr_offset + sizeof(*eth_hdr)` before `skb_pull()`/`skb_push()` to prevent panic on truncated fragmented RX frames (`marked for stable`). |

### Live Slot B (`--mode trial`) Hardware Verification & `9999b` A/B/A Clearance (2026-12-22)

- **Invariants (`9999y`–`9999zb`)**: `checkpatch.pl` 0 errors / 0 warnings on all 4 patches; 4-gate AB1 verification (`root='/' 0755 0/0`, SquashFS XZ `0 BCJ`, 4K-aligned FIT CRC32+SHA256+DTB, Ed25519 readback); live Slot B `health.mask = 287`, `lan2 10000Mb/s`, `AER = 0/0`, `dmesg` 0 warnings, `irq42 = CPU2` / `irq43 = CPU3`, `txpower = 28/30/30 dBm`, `implicit_txbf = 0`, `bf_backoff_ctrl = 1`, all 3 bands associated (`27 / 2 / 1` STAs).
- **Thermal mutex write-back (`9999y`)**: `temp1_max` (`120000`) and `temp1_crit` (`110000`) write-back verified on all three radios (`mt7996_phy0.0`, `mt7996_phy0.1`, `mt7996_phy0.2`) with zero deadlock and `throttle1 = 0`.
- **6 GHz 320 MHz zero-regression (`-P 8 -O 2`, OnePlus 13 ↔ 10 GbE `fnOS`)**:
  - `DL -P 8 (20s)`: **`3287.0 Mbps`** (`1s 2899..3474 Mbps`, `retx = 524`, matching fresh-boot Slot A `ce0bee53` `3329.7 Mbps` within `-1.28%`); concurrent `TOS 0xb8` Ping `45/45` (`0%` loss, `p50 10.6 / p95 23.4 / max 30.6 ms`, `0 >50 ms`).
  - `UL -P 8 (15s)`: **`2192.79 Mbps`** (`1s 1837..2832 Mbps`, `retx = 126`); concurrent `TOS 0xb8` Ping `45/45` (`0%` loss, `p50 9.49 / p95 17.6 / max 18.6 ms`, `0 >50 ms`).
- **Companion `9999b` A/B/A & NPU RX DMA trace (`Q01/Q02` follow-up)**: Live `devmem` register sniping (`0x1ec0d030/038/198/19c`) plus zero-reboot Slot B A/B/A toggling (`A1 ON → B1 OFF → A2 ON → B2 both OFF`) proved `MT_RXQ_NPU1` (`q=20`) drains cleanly 150–374 times/s throughout the 200 ms non-PPE `ICMP 0x00` stall and carries `ICMP 0x00`, `ICMP 0xb8`, `UDP`, and unbound `TCP` with identical DMA metadata (`q=20`, `srcp=23 PPE`, `crsn=14 HIT_UNBIND`). Turning `9999b` off degraded latency (`p95 221 / max 352 ms`) and increased `NPU1` IRQs by `+28%`; `9999b` is cleared and retained.

---

## Batch 3 (`9999zc`–`9999zf`, `PKG_RELEASE=14`): Duplicate WTBL Boundary/Reset & Peer NSS/LDPC Negotiation

This third surgical upstream `openwrt/mt76` batch backports the verified `C02b` (WTBL + PPE offload limit) and `C02c` (peer `rx_nss` / AP LDPC capability masking) pairs onto `mt76` (`PKG_RELEASE 13 -> 14`), all confined to `mt7996e.ko` (`mt76.ko` and `mt76-connac-lib.ko` `.text` unchanged; `2ca4d4280c` in `mt76_tx` hot path intentionally omitted):

| Patch | Upstream Commit | Summary |
|---|---|---|
| `9999zc` | `2640e666bd` | Re-send `mt7996_mcu_set_dup_wtbl()` during `mt7996_mac_restart()` full chip resets so firmware reload does not leave duplicate WTBL disabled (and gate `is_mt7990()` inside `mt7996_mcu_set_dup_wtbl()`). |
| `9999zd` | `7b0f303b12` | Align duplicate WTBL base with firmware (`min(MT7996_WTBL_STA + 1, 0x400) - 80`) and enforce `mt7996_wtbl_sta_limit()` in WCID allocation and `mt7996_net_fill_forward_path()` so station WCIDs never collide with the duplicate WTBL range. |
| `9999ze` | `dd70a38d1f` | Clamp peer HE and EHT MCS/NSS maps to `link_sta->rx_nss` so Operating Mode Notification stream limits propagate to firmware. |
| `9999zf` | `4fe0a8453c` | Mask LDPC bits in `STA_REC_HT`, `STA_REC_VHT`, and `STA_REC_HE_V2` against AP `link_conf->{ht,vht,he}_ldpc` (adapted to local patch `9999` in `mt7996_mcu_add_rate_ctrl()`). Pre-audit verified `iw phy0 info`, `hostapd_eid_he_capab()`, and `mac80211/cfg.c` keep `he_ldpc` set across 2.4/5/6 GHz. |

### Single-Variable Slot A (`--mode trial`) Verification & `W03`/`W05` 600s Soak (2026-12-22)

- **`C02b` (`9999zc`+`9999zd`) isolated Slot A trial**: 40 tri-band STAs (`37/1/2`) reconnected, active PPE offload `ppe_bind_6g = 18→26`, 6 GHz `DL -P 8 = 2905.7 Mbps` (peak `3008`, `0xb8` `40/40` 0% loss `p50 13.7 / p95 25.3 ms`), `UL -P 8 = 2452.5 Mbps` (`0xb8` `30/30` 0% loss), `AER = 0/0`, `dmesg` 0 warnings.
- **`C02c` (`9999ze`+`9999zf`) stationary Slot A trial** (`ph_rssi = -40 dBm / AP -52 dBm`): 39 tri-band STAs (`34/3/2`), active `ppe_bind_6g = 17→25`, **6 GHz `DL -P 8 = 3300.6 Mbps`** (peak `3524.0 Mbps`, **`EHT-MCS 11 4803.8 MBit/s`** confirming `he_ldpc` active), `UL -P 8 = 2291.4 Mbps` (peak `2866`, `0xb8` `30/30` 0% loss `p50 8.17 / p95 26.7 ms`), `AER = 0/0`, `dmesg` 0 warnings.
- **Companion `W03` & `W05` 600s healthy steady-state soak (`387653bd` Slot B, `-40 / AP -52 dBm`)**: Moving out of `-17 dBm` extreme near-field saturation eliminated sustained collapse (`3×30s DL P8 = 2955.4 Mbps`, `0.90%` drift), and continuous 600s `DL -P 8` sustained **`2952.34 Mbps`** (`206.22 GiB`, first-to-last 60s `-0.97%`, **`0/600` seconds `< 2500 Mbps`**, `HW PER = 1.19%`, `200+` A-MPDU `77.77%`, `PLE 7-MSDU 98.98%`, `EHT-MCS 9` locked, `0xb8` `200/200` 0% loss, `phy0.2 58→65°C` `throt = 0`, 0 reassociations, `AER = 0/0`, 0 `dmesg` warnings).
- **Production Slot A confirmation (`20261222-52803aed`, `xr-ab confirm` complete, Slot B untouched clean `20261222-387653bd`)**: Official OpenWrt `mt76` build (`mt76.ko` & `mt76-connac-lib.ko` `.text` byte-identical, `symvers` identical) verified on Slot A with `health.mask = 287`, `lan2 10000Mb/s`, `irq42=2 / irq43=3`, `implicit_txbf=0 / bf_backoff=1`, 3-radio thermal write-back OK, 6 GHz `DL -P 8 = 3020.94 Mbps` (peak `3398.0`, `ppe_6g = 2→18`, `0xb8` `30/30` 0% loss `p50 12.8 / p95 27.9 / max 48.1 ms`, `gt50 = 0`), `UL -P 8 = 2403.95 Mbps` (peak `2756.0`, `retx = 47`, `ppe_6g = 10→26`, `0xb8` `25/25` 0% loss `p50 11.4 / p95 29.4 ms`, `gt50 = 0`), `AER = 0/0`, zero `dmesg` warnings.
