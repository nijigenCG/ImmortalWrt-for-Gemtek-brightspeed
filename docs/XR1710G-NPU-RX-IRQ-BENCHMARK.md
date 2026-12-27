# XR1710G Airoha NPU RX IRQ 掩码修复与零开销无线诊断实测对照

**简体中文** · [English](XR1710G-NPU-RX-IRQ-BENCHMARK.en.md) · [文档索引](README.md)

2026-12-18。基底 `7c3da86a`（Linux 6.18.60，MT7996 `20260721`，NPU `0.1111`），万兆有线上联 `lan2`（`10000Mb/s Full`），Pure-AP 双槽 A/B 环境（Slot A 保持原版 `7c3da86a` 不动，Slot B 刷入候选包，完成同机位 `A1 → B1 → A2` 三段交叉复核）。

两组基线的开机时长和 5 GHz 信道不同。5 GHz 回切后仅一轮完整下行，差值用于描述该组合的现场表现，不能视为单项补丁的保证收益。

## 1. 改动清单

1. **内核补丁 `9999-41`（`F`，核心根因修复）** — `target/linux/airoha/patches-6.18/9999-41-net-airoha-npu-acknowledge-only-requested-wlan-rx-irq.patch`
   - 移植上游 netdev 修复（Yanghan Ye，`Fixes: 03b7ca3ee5e1`）：在 `drivers/net/ethernet/airoha/airoha_npu.c` 的 `airoha_npu_wlan_irq_status_get()` 中将 `return val;` 改为 `return val & NPU_IRQ_RX_MASK(q);`。
   - 原实现返回整个 `REG_IRQ_STATUS` 寄存器，当队列 0 服务中断并回写 W1C 应答时，会把队列 1 正在挂起的中断位一并误清。
2. **`mt76` 补丁 `9999g`（`I`，慢路径报错日志）** — `package/kernel/mt76/patches/9999g-mt7996-report-failed-rc-and-smps-updates.patch`
   - 在慢路径 `mt7996_mac_sta_rc_work()` 中检查 `mt7996_mcu_add_rate_ctrl()` 与 `mt7996_mcu_set_fixed_field()` 返回值，失败时按速率限制打印 `RC wcid=...` / `SMPS wcid=...` 告警，不触碰数据面热路径。
3. **`mt76` 补丁 `9999h`（`J`，只读 `ba_state` 诊断）** — `package/kernel/mt76/patches/9999h-mt7996-debugfs-expose-ba-state.patch`
   - 新增每终端只读 debugfs 文件 `ba_state`（非阻塞 `mutex_trylock`），输出各链路 `wcid`、`hw_amsdu` 及已协商 TX/RX Block Ack 窗口与 A-MSDU 状态，零数据面开销。
4. **`mt76` 补丁 `9999i`（`C`，只读 `txs_samples` 诊断）** — `package/kernel/mt76/patches/9999i-mt7996-debugfs-expose-station-txs-samples.patch`
   - 新增每终端只读 debugfs 文件 `txs_samples`（RCU + `READ_ONCE()`），直接导出驱动已有的每链路 TXS `bw_mhz` / `mcs` / `nss` 直方图，无额外轮询与数据面开销。

## 2. 测试环境与对照设计

- **AP**：Gemtek XR1710G（`192.168.3.4`），`lan2` 万兆接入交换机，三频发射功率 `28/30/30 dBm`，`dl_ofdma=0`，`npu_tx_band_map=2`。
- **有线对端**：`fnOS`（`192.168.3.2`，10GbE，TCP `bbr + fq + 16 MiB` 缓冲）。
- **无线客户端**：一加 13（`PJZ110`，Wi-Fi 7 2×2 MIMO），固定机位（6 GHz 信号 `-56/-57 dBm`，5 GHz 信号 `-49/-50 dBm`）。
- **三段交叉顺序**：
  - **`A1`**：Slot A 原版 `7c3da86a`（开机约 20 小时，5G `ch44 5220 MHz / 160 MHz`，6G `ch37 6135 MHz / 320 MHz`）。
  - **`B1`**：Slot B 候选 `F + J/I/C`（经 `xr-ab` 验签刷写并 60 秒自动转正，刚开机约 2 分钟，5G `ch48 5240 MHz / 160 MHz`，6G `ch37 6135 MHz / 320 MHz`）。
  - **`A2`**：回切未动过的 Slot A 原版 `7c3da86a`（刚开机约 2 分钟，与 `B1` 同开机时长、同 5G `ch48 5240 MHz` 与 6G `ch37 6135 MHz`）。
- **每阶段 15 轮压测**：6G `fnOS` DL（P4 30s×3）、6G `fnOS` UL（P4 30s×3）、6G AP 本机 UL（P4 20s×3）、5G `fnOS` DL（P4 30s×3）、5G `fnOS` UL（P4 30s×3），同步采集 AP `/proc/stat`、`/proc/interrupts`（`npu0`/`npu1`/`mt7996e`/`eth0`）、`iw survey dump`、`iw station dump`、负载 Ping 及 `B1` 的 `ba_state` / `txs_samples`。

## 3. `A1 → B1 (F+J/I/C) → A2` 实测数据

### 3.1 吞吐与稳定性对照（Mbps，中位值及各有效轮次）

| 场景（4 流 TCP） | `A1` 基线（20h） | `B1` 候选（**`F+J/I/C`**，2m） | `A2` 回切基线（2m） | 变化结论 |
| :--- | :--- | :--- | :--- | :--- |
| **6G `fnOS` DL** (30s×3) | **2739.0**<br>(`2739.0 / 2747.3 / 2738.1`)<br>`min1=2491–2620` | **3037.0**<br>(`3025.7 / 3037.0 / 3056.0`)<br>`min1=2872–3012`, `max1=3094` | **2821.8**<br>(`2821.8 / 2933.8 / 2228.3`)<br>`min1=1911 / 2776 / 1092` | **本组提高 `+215 ~ +298 Mbps`**；B1 连续 90s 零掉速，A2 同开机时长同 MCS 9 下 2/3 轮骤降 |
| **5G `fnOS` DL** (30s) | **1282.6**<br>(`1347.6 / 1217.6`)<br>`min1=869–1037` | **1539.5**<br>(`1573.2 / 1505.8`)<br>`min1=1044–1207`, `max1=1758` | **1177.6**<br>(`1177.6`)<br>`min1=374` | **本组提高 `+257 ~ +362 Mbps`**，且 NPU0 中断大降 |
| **6G `fnOS` UL** (30s×3) | **1416.4**<br>(`1322.9 / 1429.6 / 1416.4`) | **1462.9**<br>(`1462.9 / 1462.0 / 1517.2`)<br>`min1=1335–1373` | **1477.4**<br>(`1574.8 / 1477.4 / 1443.7`) | 持平无回退，B1 下界更稳 |
| **5G `fnOS` UL** (30s) | **886.2**<br>(`873.4 / 898.9`) | **893.2**<br>(`853.6 / 932.8`)<br>`max1=1033.5` | **902.9**<br>(`821.9 / 908.8 / 902.9`) | 持平无回退，B1 NPU0 中断与 AP CPU 更低 |
| **6G AP 本机 UL** (20s×3) | **775.1**<br>(`777.6 / 683.3 / 775.1`) | **780.2**<br>(`778.5 / 781.1 / 780.2`) | **778.9**<br>(`778.7 / 778.9 / 781.2`) | 持平无回退，B1 三轮无掉速 |

*注：一加 13 在 5G SSID `DOTA2` 上存在约每 45 秒一次的 Android 主动重连探测，导致 `A1`/`B1`/`A2` 均有部分 5G 轮次中断；上表仅统计未断链的完整 30 秒有效轮次。*

### 3.2 NPU 中断与 CPU 对照

| 指标（中位值） | `A1` 基线（20h） | `B1` 候选（**`F+J/I/C`**，2m） | `A2` 回切基线（2m） | 说明 |
| :--- | ---: | ---: | ---: | :--- |
| **5G `fnOS` DL · `NPU0` IRQ / 30s** | `39,398` | **`22,580`** | `32,759` | **较 `A1` -43%，较同信道 `A2` -31%** |
| **5G `fnOS` UL · `NPU0` IRQ / 30s** | `28,871` | **`25,614`** | `40,668` | **较 `A1` -11%，较 `A2` -37%**；AP CPU `1.5% / 2.0–2.2%` 低于 `A2 1.8–2.3% / 2.8–3.5%` |
| **6G `fnOS` DL · `NPU0` IRQ / 30s** | `14,615` | **`14,813`** | `22,429` | 同开机时长下显著低于 `A2`（-34%） |
| **6G AP 本机 UL · `NPU1` IRQ / 20s** | `1,141` | **`909`** | `1,022` | 保持 `9999b` 收益并略有下降 |
| **6G AP 本机 UL · 峰值单核 CPU** | `75.9%` | `62.5%` | `63.5%` | `B1` 与 `A2` 一致，确认属「刚开机 vs 运行 20h」差异，**不归因于补丁 `F`** |

## 4. `J / C / I` 现场诊断结论

- **`J`（`ba_state`）**：一加 13 在 6G 与 5G 全程 15 轮保持 `link=0 wcid=29 hw_amsdu=1`、`tx tid=0/7 win=512 amsdu=1`、`rx tid=0 win=512 amsdu=0`，**排除** `hw_amsdu=0` 永久清零假设（普通 VHT 客户端按预期为 `hw_amsdu=0, win=64`）。
- **`C`（`txs_samples`）**：
  - 6G DL：`320 MHz` **99.9%**、`NSS 2` **99.7%**、`MCS 9` **97–99%**。
  - 5G DL：`160 MHz` **99.5%**（`8316/8351`、`9096/9148`）、`NSS 2` **99.9%**、`MCS 10–12` **91–94%**，**排除** AP 端速率/带宽塌缩；晚间 5G 下行与凌晨极限（~1.88 Gbps）的差距来自邻道空口碰撞与重传（`tx_failed=3733–4146`）。
- **`I`（`RC`/`SMPS` 告警）**：15 轮全量压测 `dmesg` 记录 **`0` 条** `RC wcid=` / `SMPS wcid=` 错误，**排除**静默 MCU 速率控制更新失败。
