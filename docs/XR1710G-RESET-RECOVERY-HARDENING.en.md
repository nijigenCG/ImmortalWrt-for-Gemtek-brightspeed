# XR1710G · MT7996 and NPU recovery (H01b)

[简体中文](XR1710G-RESET-RECOVERY-HARDENING.md) · **English** · [Index](README.en.md)

Four changes on top of `3c7eba3a` raised the mt76 package release from 10 to 11.

1. `9999m` schedules NPU RX queues after successful NPU reinitialization while allowing early MCU polling.
2. `9999n` requires a successful NPU stop before reclaiming TX tokens and resetting DMA. It tracks partial failures and leaves queues stopped after ten unsuccessful recovery attempts.
3. `9999o` escalates L1 handshake timeouts, watchdog requests and NPU recovery failures to full reset after balancing workers and NAPI.
4. `9999p` locks the wiphy before the device mutex and releases both on normal and escalation paths.

## Slot B trial

The AP reached health mask 287 in 62 seconds with 35 associated clients. NAPI affinity remained on CPU2/3. Neither PCIe root reported AER. The OnePlus 13 used channel 37 at 320 MHz to a 10 GbE NAS. Each four-stream test ran for ten seconds after a two-second warm-up.

| Case | Receiver Mbps | Retransmits | PER | BA miss | 200+ | CPU sum | IPI1 | MCS / width | Delay / UDP |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :--- |
| **`DL_BE_1`** | **`2886.7`** | 50 | `1.76%` | 9 | `50.60%` | `17.1%` | `6,414` | MCS 9 / 320M | — |
| **`DL_VO_ping`** | **`2939.2`** | 150 | `1.82%` | 38 | **`67.64%`** | `18.6%` | `6,922` | MCS 9 / 320M | VO med `11.12` / p95 **`17.67 ms`** |
| **`MIXED_BE_VO_UDP`** | **`2709.8`** | 86 | `3.00%` | 22 | `57.58%` | `19.3%` | `8,117` | MCS 9–10 / 320M | VO med `12.81` / p95 `23.19 ms`; UDP `80.01M`, jitter `0.034 ms`, loss `2.212%` |
| **`UL_BE`** | **`1612.1`** | 26 | `3.67%` | 141 | `0.00%` | `10.1%` | `10,950` | MCS 9–10 / 320M | — |

This checks normal operation after boot. It does not exercise every recovery branch. The W02 scheduling bundle showed no repeatable latency benefit and downloads fell to 2.12–2.28 Gbps. The earlier H01a bundle showed probe delays or a TXFREE warning and poor throughput. Neither bundle was adopted as tested.
