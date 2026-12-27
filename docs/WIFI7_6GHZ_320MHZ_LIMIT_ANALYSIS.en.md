# XR1710G · Interpreting 6 GHz throughput at 320 MHz

[简体中文](WIFI7_6GHZ_320MHZ_LIMIT_ANALYSIS.md) · **English** · [Index](README.en.md)

The Phase J result of 3.42 Gbps describes one test. We withdraw the earlier 85% utilization estimate and prediction of less than 5% headroom because the PHY table was incorrect. A [later eight-stream test](XR1710G-20261226-4280407a-BENCHMARK.en.md) reached 3639.04 Mbps under different conditions.

## Test and PHY calculation

A OnePlus 13 used two spatial streams on channel 37 with a 10 GbE peer at −7 to −9 dBm. After IRQ distribution, P8 download reached 3418.73 Mbps and upload was around 2700 Mbps. Recorded TX airtime was 80.2% and MPDU retries were 5.39%.

For an unpunctured 320 MHz channel with two spatial streams and a 0.8 µs guard interval, multiply 3920 data subcarriers by bits per subcarrier, coding rate and two streams, then divide by 13.6 µs per symbol. The [R&S data rate table](https://rs-nc.rohde-schwarz.com/en/products/wireless-lan/wi-fi-data-rates/) gives the peak gross rate.

| MCS | QAM | Code rate | Mbps |
|---|---:|---:|---:|
| 11 | 1024 | 5/6 | 4803.9 |
| 12 | 4096 | 3/4 | 5188.2 |
| 13 | 4096 | 5/6 | 5764.7 |

MCS 11 accounted for about 66% of rate samples, MCS 10 for 18% and MCS 12 for 11%. Frame sizes, airtime, contention, acknowledgments and retries affect delivered throughput. These samples cannot establish an efficiency ceiling.

## Historical decisions

Phase G combined a different TX mapping with beamforming changes. In a separate trial IRQ distribution increased P8 download from 3061.93 to 3418.73 Mbps. Disabling airtime fairness, reducing transmit power or changing power controls did not improve that result. See [historical trials](BENCHMARK_REPORT.en.md) and [current measurements](XR1710G-749c083d.en.md). Single-client trials cannot predict aggregate throughput across clients.
