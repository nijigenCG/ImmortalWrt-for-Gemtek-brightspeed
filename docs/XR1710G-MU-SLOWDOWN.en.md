# XR1710G · Persistent 5 GHz slowdown with two clients

[简体中文](XR1710G-MU-SLOWDOWN.md) · **English** · [Index](README.en.md)

On 13 December 2026 we tested a OnePlus 13 and a Mac on the same 160 MHz 5 GHz BSS (channel 44). Both sometimes fell to MCS 2 as multi-user TX counters rose. A new association also experienced low rates. The Pure-AP NPU profile sets `dl_ofdma=0` to mitigate this failure. We did not see a consistent single-client peak gain on healthy links.

## Reproduction and results

A 10 GbE NAS sent UDP to each client, first at 9 Mbps with 450-byte packets for about 30 seconds, then at 3 Mbps with 240-byte packets for about 26 seconds. We compared four-stream phone downloads before and after the load and measured a separate overlapping phone and Mac download. Combined figures sum adjacent receive windows. All throughput figures below are Mbps.

| Stage | DL OFDMA | UDP per client | MU counter | Phone DL | Combined DL |
|---|---|---|---|---:|---:|
| A1, 5 GHz restart | On | 9 Mbps | 43 → 128 | 293 | 295 |
| A2, reboot | On | 9 Mbps | 0 → 117 | 297 | 291 |
| B1, first init | Off | 9 Mbps | 0 → 0 | 1582 | 966 |
| A3, clients rejoined | On | 9 Mbps | 0 → 0 | 1702 | 1137 |
| A4，5 GHz restart | On | 9 Mbps | 0 → 0 | 1669 | 1115 |
| A4，same association | On | 3 Mbps | 0 → 36 | 323 | 310 |
| B2，5 GHz restart | Off | 9 Mbps | 36 → 36 | 1279 | 1088 |
| B2，same association | Off | 3 Mbps | 36 → 36 | 1306 | 965 |

A4 and B2 ran on the same boot and module at median signal levels of −50 and −51 dBm. After the 3 Mbps load all 23 A4 rate samples showed MCS 2. B2 had a median of MCS 9. The 9 Mbps load did not always trigger multi-user transmissions. Counters include other clients and cannot identify the firmware cause.

## Scope and trade-off

The parameter affects station setup on all three bands. Dense deployments may lose downlink scheduling efficiency. Uplink OFDMA, transmit power, bandwidth and calibration were unchanged. Check `/sys/module/mt7996e/parameters/dl_ofdma` for `N`. To restore the upstream default on a supporting build, remove just that module option and reboot normally. Do not unload the running driver.

This was a module trial. The 6 GHz check covered one client only. No 2.4 GHz throughput, dense-client or day-long validation was performed. A boot-time TXFREE warning had no established connection to the slowdown.
