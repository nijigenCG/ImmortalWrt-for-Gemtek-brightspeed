# Gemtek XR1710G MT7996 / NPU 复位与恢复路径加固（`H01b`）

**简体中文** · [English](XR1710G-RESET-RECOVERY-HARDENING.en.md) · [文档索引](README.md)

本文档记录在基线 `3c7eba3a` 上合入的四项 MT7996 + Airoha NPU 复位/异常恢复加固补丁（`mt76` `PKG_RELEASE 10 -> 11`），以及同轮 Slot B 实机零回归验证与淘汰项留档。

## 1. 合入补丁明细（均位于异常恢复路径，稳态零额外开销）

1. **`9999m`（`R03`）**：`mt7996_mac_restart()` 在整芯片复位重装固件与重新绑定 NPU 环之前提前调度所有 host RX NAPI，可能过早开启 NPU RX 中断；改为保持 NAPI 开关对称，并将 `MT_RXQ_NPU0/1` 的显式 `napi_schedule()` 延后至 `__mt7996_npu_hw_init()` 成功之后（保留 MCU RX 队列早期轮询）。
2. **`9999n`（`R02`）**：在回收 TX token 与复位 DMA 环前强制要求 `__mt7996_npu_hw_stop()` 成功；记录 `npu_needs_stop` 以覆盖部分重绑失败后的重试；若 10 次全复位均失败则保持队列停止并 fail-closed，避免在 NPU 仍持有环时释放内存。
3. **`9999o`（`R01`，适配上游 `0508c864`）**：L1 SER 任一握手阶段超时、看门狗请求全复位或 NPU 恢复失败时立即中止 L1 流程，经 `abort`/`restart` 平衡 NAPI 与 `tx_worker` 后升级至 `R02` 整芯片全复位；并避免 `reset_work` 抢跑 `dump_work`。
4. **`9999p`（上游 `e246c9cd25` 适配）**：在 L1 SER 恢复路径按 `wiphy_lock(hw->wiphy) -> dev->mt76.mutex` 锁序加锁，并在正常返回与 `restart:` 升级路径对称解锁，保护 `mt7996_update_beacons()` 与活动接口链路遍历（已核实 backports 7.2 `ieee80211_iterate_interfaces()` 仅持 `iflist_mtx`，无重入死锁风险）。

## 2. 离线与 Slot B 实机零回归验证

- **静态与编译校验**：`checkpatch.pl` 0 errors / 0 warnings；OpenWrt 官方 `package/kernel/mt76/compile` 零警告通过，相比 `3c7eba3a` 仅 `mt7996e.ko` 变更（符号增量仅 `+ U cancel_work`），`mt76.ko` 与 `mt76-connac-lib.ko` 逐字节不变。
- **Slot B（`--mode trial`）实机环境**：Gemtek XR1710G（`192.168.3.4`，`lan2` 10GbE，`28/30/30 dBm`，`dl_ofdma=0`，`npu_tx_band_map=2`，5G/6G BF 关闭）、`fnOS`（`192.168.3.2`，10GbE）、一加 13（6 GHz 信道 37 / `320 MHz`，手机接收 `RSSI -35 dBm`）。
- **启动与硬件不变量**：62 秒就绪，`xr-ab` 健康掩码 `287`，三频在线（2.4G 33 / 5G 1 / 6G 1），`N01b` NPU NAPI 同核亲和 100% 保持（`CPU2 / CPU3`），温控 `throttle1 = 0`，双 PCIe 根端口 `AER = 0 / 0`，满载前后 `dmesg` **零内核告警与异常**。

| 6 GHz 320 MHz 用例（`-P 4 -t 10 -O 2`） | 实收吞吐 (Mbps) | 重传 | PER | BA miss | `200+` 占比 | 4 核 CPU | `IPI1` | 主导 MCS / BW | 时延 / VO UDP |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :--- |
| **`DL_BE_1`** | **`2886.7`** | 50 | `1.76%` | 9 | `50.60%` | `17.1%` | `6,414` | MCS 9 / 320M | — |
| **`DL_VO_ping`** | **`2939.2`** | 150 | `1.82%` | 38 | **`67.64%`** | `18.6%` | `6,922` | MCS 9 / 320M | VO med `11.12` / p95 **`17.67 ms`** |
| **`MIXED_BE_VO_UDP`** | **`2709.8`** | 86 | `3.00%` | 22 | `57.58%` | `19.3%` | `8,117` | MCS 9–10 / 320M | VO med `12.81` / p95 `23.19 ms`; UDP `80.01M`, 抖动 `0.034 ms`, 丢包 `2.212%` |
| **`UL_BE`** | **`1612.1`** | 26 | `3.67%` | 141 | `0.00%` | `10.1%` | `10,950` | MCS 9–10 / 320M | — |

## 3. 同轮实机淘汰 / 暂缓项（未合并主干）

- **`W02`（VoW DWRR Quantum 反转 `c5c4b803` + `d07864a6` + `407a77ce47`）**：无混杂 A/B/A 对照中 `AC_VO` 时延/抖动/丢包均无收益（原版 `vow_atf=1` 已将满载 `VO` 时延隔离至 ~10–12 ms），且两轮实测均出现 6 GHz 下行 `2.12–2.28 Gbps` 退化，淘汰不采纳。
- **`H01a`（8 项上游合包）**：Slot B 两轮验证分别出现 `probe` 阻塞 `+17.5s` / `MCS 7`（`v1`）与启动期 `mt7996_mac_tx_free+0x76c` 内核 `WARNING` + `915–1104 Mbps` 短 PPDU 退化（`v2`），回滚原版即刻恢复 `2855 / 2947 Mbps` 零告警，暂不采纳。
