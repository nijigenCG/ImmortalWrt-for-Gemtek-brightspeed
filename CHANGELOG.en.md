# Changelog

[简体中文](CHANGELOG.md) · **English** · [Documentation](docs/README.en.md)

## 1 January 2027

- `ab4b55cd` (`20270101-ab4b55cd-wa-ps-msdu`, `mt76` r20) adds `9999zzzd`, issuing MT7996 WA's native `MCU_WA_EXT_CMD(0x0f)` during firmware init (cold boot and L2 SER recovery) when Airoha NPU offload is active to raise `g_u4PerPsStaMaxMsduNum` from `128` to `2048` (zero WA binary patching; Plan B `5.5 ms` PLE sampling verified `38.0%–42.1%` peak under dual-STA overlapping sleep and `3.9–4.2 ms` / `0.0%` loss on a concurrent interactive STA).
- [Silicon diagnosis, threshold sweep & production re-test](docs/XR1710G-20270101-ab4b55cd-WA-PS-MSDU.md): eliminates `WA StaRec PsCtrl` (`TXFREE STAT=2`) burst drops during 5/6 GHz background scans and micro-sleeps (`10,240–15,788 → 0`, `-100%`), lifts 6 GHz scan-window throughput **`+16.38%–+28.40%`** (`min_1s` `+71.2%–+141.5%`, `retx/GiB` `-69.5%–-82.6%`), keeps steady 6 GHz DL at `3,528–3,567 Mbps` and 6 GHz UL at `1,954.30 Mbps` (`+7.66%`) with 36 2.4 GHz IoT clients healthy and 0 AER / 0 `dmesg` warnings. Promoted to production on Slot B and published as a signed AB1 release (Slot A keeps `20261230-f1eb1e5d` intact).

## 30–31 December 2026

- `f1eb1e5d` (`20261230-f1eb1e5d-absorb-yyh`, `mt76` r19) absorbs the MT7996 RV32IMAC 4-overlay WM framework (`bf_muru`, `rro_ba_fix`, `pp_ctrl_guard`, `dpd_restore_fix`), AN7581 `npu-txbufid` 26→56 KiB overrun fix, 16,384 NPU HW token pool, dual-PPE egress MTU, and 12 `mt76` fixes from `YYH2913/openwrt@47ba4879`, while retaining our AB1 dual-slot safety stack, `bridger` eBPF, and 8 ms 3-state atomic NPU A-MSDU ageout FSM.
- [Same-day 24-run comparison and 12-run cool production re-test](docs/XR1710G-20261230-f1eb1e5d-ABSORB-YYH.md): 6 GHz DL rose to `3,630.26 Mbps` (`+9.51%`, eliminating `1.65 Gbps` stalls), cool-state 6 GHz UL reached `2,115.53 Mbps` (`+11.21%`, retries `-56%`), 5 GHz UL rose to `1,403.06–1,508.70 Mbps` (`+15.35%–+24.04%`), and 10/10 boots logged 0 `mt7996_mac_tx_free` / 0 AER. Promoted to production on Slot A and published as a signed AB1 dual-slot release.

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
