# XR1710G · NPU NAPI affinity and MT7996 statistics

[简体中文](XR1710G-NPU-NAPI-AFFINITY-AND-STATS.md) · **English** · [Index](README.en.md)

## N01b · Reducing cross-core work

On the four-core XR1710G, IRQs for NPU0 and NPU1 ran on CPU2 and CPU3, while round-robin assignment placed the corresponding NAPI threads on CPU3 and CPU1. The board steering logic now pairs each thread with its IRQ when it recognizes the expected 16-thread topology. Otherwise it retains round-robin placement.

We compared original, paired and restored placement within one boot using 6 GHz at 320 MHz and `iperf3 -P 4 -t 15 -O 2`. A OnePlus 13 reached a NAS over 10 GbE.

| Stage | Receiver Mbps | TCP retransmits | IRQ 42 | IPI1 | CPU sum (cores 2 / 3) | Loaded ping median / P95 ms | PCIe AER |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **`B1` original DL** (3 runs) | `2933.5 / 2993.9 / 2991.7` | `66 / 179 / 208` | `8288 / 8063 / 7781` | `80,086 / 81,455 / 80,655` | `18.4% / 19.6% / 18.7%` (`4.0 / 13.1`) | `265.74 / 280.65` | `0` |
| **`A` `N01b` DL** (3 runs) | **`2997.6 / 2987.1 / 2951.1`** | **`64 / 78 / 47`** | `7905 / 8234 / 8372` | **`7,395 / 7,823 / 8,394`** (**`-90.3%`**) | **`16.0% / 17.4% / 17.5%`** (`13.7 / 1.3`) | **`258.69 / 275.88`** | `0` |
| **`B2` restored DL** (3 runs) | `3004.2 / 3009.2 / 2995.3` | `44 / 138 / 131` | `8088 / 8244 / 8097` | `81,260 / 81,845 / 81,362` | `18.8% / 21.5% / 18.4%` (`4.0 / 13.3`) | `266.09 / 282.95` | `0` |
| **`B1` original UL** (2 runs) | `1861.9 / 1836.4` | `21 / 35` | `6954 / 6944` | `24,677 / 24,771` | `5.8% / 6.9%` | — | `0` |
| **`A` `N01b` UL** (2 runs) | **`1869.0 / 1874.3`** | `33 / 27` | `6929 / 7120` | **`9,490 / 9,494`** (**`-61.6%`**) | `6.1% / 6.7%` | — | `0` |
| **`B2` restored UL** (2 runs) | `1910.9 / 1835.2` | `27 / 32` | `6783 / 7003` | `23,376 / 24,666` | `6.3% / 5.8%` | — | `0` |

Downlink IPI1 counts fell by about 90.3% and uplink counts by 61.6% relative to B1. Summed CPU usage fell during downloads. Download throughput stayed close to 3 Gbps.

## D01 · Reading the counters correctly

- `9999j` moves the A-MPDU base from `0xa28` to `0xa24` and reports all 16 bins.
- `9999k` widens MPDU and A-MSDU counters to 64 bits and handles zero attempts when reporting PER.
- `9999l` reads chip-wide clear-on-read PLE counters once under the device mutex.

During one 2844.2 Mbps download, single frames represented 3.42% and bins 200–247 together represented 45.80%. The seven-MSDU share of 99.55% covered the entire device. The old single-frame interpretation is invalid. Moving Ethernet processing, extending the TXFREE mask and deferring NPU0 IRQs did not demonstrate further gains in these trials.
