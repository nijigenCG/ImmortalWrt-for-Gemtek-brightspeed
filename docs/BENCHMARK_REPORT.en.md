# XR1710G · Historical firmware and IRQ comparisons

[简体中文](BENCHMARK_REPORT.md) · **English** · [Index](README.en.md)

These November 2026 measurements used a OnePlus 13 and a 10 GbE peer across a pure Layer 2 bridge. Different kernels, power settings, signal levels and packages prevent attributing the full difference to a single component. The figures apply only to the tested builds.

| Firmware | 6 GHz P4 download Mbps | P4 upload Mbps | Observed PPE bindings |
|---|---:|---:|---:|
| Pure-AP Phase G | 2780.21–3049.98 | 2245.39 | 4–34 |
| Pure-AP Phase B v2 | 2364.49–2452.98 | 1808.16–1847.91 | 4–34 |
| YYH 260831 | 1399.61 | 775.13 | 0 |
| xmiqz LEDE R26.11.6 | 1066.38 | 808.47 | 0 |

Pure-AP retained bridge acceleration with `bridger` and PPE. Phase G mapped 5 GHz and 6 GHz TX to PCIe0 and addressed a rate drop observed with explicit beamforming. Other builds showed high CPU load and no matching hardware bindings. LEDE used 12 dBm in this test.

## Phase J · Same-position P8 trial

| Setting | Download Mbps | Upload Mbps | MPDU retry rate |
|---|---:|---:|---:|
| IRQs on CPU0 | 3061.93 | 2725.68 | 6.33% |
| IRQs distributed | 3418.73 | 2700.70 | 5.39% |
| Distributed, ATF off | 3376.83 | 2682.68 | 5.44% |
| Distributed, 24 dBm | 2924.48 | 2693.85 | 5.86% |
| Distributed, 20 dBm | 3249.21 | 2706.10 | 6.45% |
| Distributed, 24 dBm with power controls changed | 3259.84 | 2675.38 | 8.15% |

Distribution added 356.8 Mbps in this download trial. Upload did not improve. Testing against the AP itself also exercises its CPU as an endpoint. Later congestion-control trials used the NAS to measure bridging. Interpret older aggregation data in light of the [counter corrections](XR1710G-NPU-NAPI-AFFINITY-AND-STATS.en.md). The [current report](XR1710G-749c083d.en.md) uses a different build.

Verify the [flash layout](../README.en.md#flashing) independently. The existence of these tests does not establish image compatibility.
