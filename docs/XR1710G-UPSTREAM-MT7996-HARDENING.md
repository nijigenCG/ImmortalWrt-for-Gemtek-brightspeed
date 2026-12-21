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
