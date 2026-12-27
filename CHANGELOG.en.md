# Changelog

[简体中文](CHANGELOG.md) · **English** · [Documentation](docs/README.en.md)

## 27 December 2026

- `21d922f5` added an idle check on both NPU RX queues. The host can now release an aggregate when PPE forwards later subframes. The default is 8000 µs.
- `749c083d` coordinates timer callbacks and rearming with three atomic states, counts callbacks and improves cleanup. The [upgrade guide](README.en.md#flashing) covers the two separate image layouts.
- [Same-build on/off tests](docs/XR1710G-749c083d.en.md) showed about 90% lower low-rate TCP P95 under load. Upload throughput still varied on both bands.

## 25 December 2026

`41f8ddf`, `0874ae2` and `4280407` addressed high-rate reporting in iwinfo, build artifact checks, driver concurrency and NPU, PPE and DMA cleanup. They also updated userspace components and LuCI wireless status queries. [Previous benchmark](docs/XR1710G-20261226-4280407a-BENCHMARK.en.md)

## 18–22 December 2026

Fixed cross-queue IRQ acknowledgment, paired NPU interrupts with NAPI threads and corrected A-MPDU bins, shared A-MSDU counters and error-rate overflow. Hardened reset, thermal reporting, station tables and rate negotiation. Added root filesystem mode and compression checks. [Individual reports](docs/README.en.md)

## November to mid-December 2026

Pure-AP retained hardware bridging, changed the 5/6 GHz TX path and distributed IRQs. For compatibility the profile disables transmit beamforming on 5/6 GHz. The NPU build disables downlink OFDMA across three bands to mitigate persistent 5 GHz slowdowns after small-packet traffic. [Trade-offs](docs/XR1710G-MU-SLOWDOWN.en.md)

## Earlier platform changes

The [Chinese archive](CHANGELOG.md#2026-10-08) retains the detailed history for multiple profiles.

- **8 October** — Updated to Linux 6.18.54 and made fragment-list GRO opt-in on Airoha to address routed IPTV multicast loss.
- **28 September–1 October** — Updated XG2010G ONU and IPTV packaging, removed initramfs from that profile and corrected FIT sizing checks.
- **23 September** — Updated to Linux 6.18.52. Revised 10 GbE link setup, PHY teardown, board defaults, LuCI and mesh support. Separated XR1710G and XG2010G build selections.
- **14 September** — Enlarged selected RX rings and refreshed Airoha patches.
- **7–8 September** — Updated ucode sleeps, version metadata, LuCI, MT7996 power reporting and Realtek PHY integration.
- **31 August** — Revised USXGMII and SerDes setup, MIB counts, GPIO and PPE classification.
- **20 August** — Integrated the XR1710G Linux 6.18 baseline and restored build version metadata.
