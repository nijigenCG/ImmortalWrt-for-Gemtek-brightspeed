# XR1710G documentation

[简体中文](README.md) · **English** · [Upgrade and setup](../README.en.md#flashing) · [Changelog](../CHANGELOG.en.md)

Use the [flash layout checks](../README.en.md#flashing) to choose an image. For measured speeds start with the production report. Historical companion pages summarize the tests. Follow the language link on each page for the original tables and patch details.

## Pure-AP reports

- [Latest production · 20270101-ab4b55cd WA StaRec PsCtrl fix & regression report](XR1710G-20270101-ab4b55cd-WA-PS-MSDU.md)
- [Previous production · 20261230-f1eb1e5d YYH 261227 absorption, comparison & cool re-test](XR1710G-20261230-f1eb1e5d-ABSORB-YYH.md)
- [Previous production · 749c083d 52 runs, latency, reboots and open targets](XR1710G-749c083d.en.md)
- [8 ms idle release v2 · timer states and latency control](XR1710G-20261227-749c083d-NPU-AMSDU-AGEOUT-V2.md)
- [Idle release v1 · why some aggregates span polls](XR1710G-20261227-21d922f5-NPU-AMSDU-AGEOUT.md)
- [Previous build 4280407a · both bands, ping and retries](XR1710G-20261226-4280407a-BENCHMARK.en.md)
- [RX IRQ mask · control runs and sample sizes](XR1710G-NPU-RX-IRQ-BENCHMARK.en.md)
- [NAPI affinity · cross-core work and corrected counters](XR1710G-NPU-NAPI-AFFINITY-AND-STATS.en.md)
- [5 GHz slowdown · cost of disabling downlink OFDMA](XR1710G-MU-SLOWDOWN.en.md)
- [MT7996 and NPU · reset order and failure handling](XR1710G-RESET-RECOVERY-HARDENING.en.md)
- [Upstream fixes · thermal reporting, WTBL, NSS and LDPC](XR1710G-UPSTREAM-MT7996-HARDENING.md)
- [Historical builds · bridge offload and IRQ distribution](BENCHMARK_REPORT.en.md)
- [6 GHz rates · PHY versus TCP throughput](WIFI7_6GHZ_320MHZ_LIMIT_ANALYSIS.en.md)

[Individual run data (CSV)](XR1710G-749c083d-runs.csv) · [Firmware reference archive (Chinese)](../firmware-re/README.md)

## Related platform notes

These older notes cover several devices and profiles. Check the named kernel and board before applying their conclusions. Pure-AP leaves PPPoE termination to the upstream router. XG-PON and analogue voice belong to other profiles.

- [Transparent bridges · native L2B versus routed flowtables](airoha-bridge-flowtable-offload.md) · 中文
- [Downstream PPPoE · encapsulation and MTU](airoha-ppe-pppoe-bridge-offload.md) · 中文
- [Bridged PPPoE · historical kernel options and checks](airoha-bridge-pppoe-offload-verification.md) · 中文
- [AN7581 CPU clocks · retaining boot firmware settings](an7581-cpu-clock-policy.md) · 中文
- [XG-PON · repeated interrupts and RX recovery timing](pon-rx-stall-recovery-20261108.md) · 中文
- [Router builds · missing default route after PPPoE connects](pppd-tdb-script-child-use-after-free.md) · 中文
- [XG2010G · two sockets sharing one analogue line](xg2010g-voice-debug.md) · English
