# XR1710G · NPU RX interrupt handling and station diagnostics

[简体中文](XR1710G-NPU-RX-IRQ-BENCHMARK.md) · **English** · [Index](README.en.md)

On 18 December 2026 we compared slot A (`7c3da86a`) with slot B and then returned to A. The OnePlus 13 stayed in place and used four TCP streams to a 10 GbE NAS. A1 had run for 20 hours. B1 and A2 were about two minutes into boot. The 5 GHz channel changed from 44 to 48 after A1. The 6 GHz radio stayed on channel 37.

## Changes tested together

The old interrupt handler could acknowledge a pending interrupt on another queue. Patch `9999-41` masks the status with `NPU_IRQ_RX_MASK(q)` before acknowledgment. The candidate also reported rate-control and SMPS update failures and exposed read-only `ba_state` and `txs_samples` diagnostics.

| Median Mbps | A1 | B1 | A2 | Complete runs |
|---|---:|---:|---:|---|
| 6 GHz download | 2739.0 | 3037.0 | 2821.8 | 3 / 3 / 3 |
| 5 GHz download | 1282.6 | 1539.5 | 1177.6 | 2 / 2 / 1 |
| 6 GHz upload | 1416.4 | 1462.9 | 1477.4 | 3 / 3 / 3 |
| 5 GHz upload | 886.2 | 893.2 | 902.9 | 2 / 2 / 3 |
| 6 GHz upload to AP | 775.1 | 780.2 | 778.7 | 3 / 3 / 3 |

The 30-second NAS download medians exceeded the two controls by 215–298 Mbps on 6 GHz and 257–362 Mbps on 5 GHz. Reconnections interrupted several 5 GHz tests, leaving one complete A2 download. The estimates describe this bundle and setup. Upload showed no consistent gain. The AP endpoint used 20 seconds.

Median 5 GHz download NPU0 interrupts fell from 39,398 and 32,759 in the controls to 22,580. The phone negotiated TX BA windows of 512 and enabled hardware A-MSDU. TX samples showed 320 MHz on 6 GHz and 160 MHz on 5 GHz over 99% of the time. There were no rate-control or SMPS warnings in the observed runs. A negotiated window alone cannot establish actual aggregation depth.
