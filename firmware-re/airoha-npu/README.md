# Airoha AN7581 / EN7581 NPU RV32IMC 固件逆向与伪 C 还原

- **目标固件**：`en7581_MT7996_npu_rv32.bin`（版本号 `NPU_TLB7.7.0.0_v03` / 驱动读出 `0.1111`，加载基址 `0x84000000`，`122,336 B`，SHA-256 `e743d1b59a9ca6d043e38ff71075e8d28702a104b94abb17a4035514efda4643`）
- **基线对照**：`en7581_npu_rv32.bin`（`120,272 B`，SHA-256 `6e7b9cb9769398d5...`），已用同套脚本反汇编至 [`en7581_npu_rv32.S`](en7581_npu_rv32.S) 便于差异比对。
- **数据初值段**：`en7581_MT7996_npu_data.bin`（`3,084 B`）与 `en7581_npu_data.bin`（`3,100 B`），解码见 [`en7581_npu_data_decoded.c`](en7581_npu_data_decoded.c)。

---

## 一、8 核 RV32 流水线分工（与实机 `/sys/kernel/debug/airoha_npu/info` PC 一一对应）

```text
                       ┌──────────────────────────┐
                       │ Core 0 (0x84000164)      │
                       │ 邮箱控制 / SRAM 分配 / ISR │
                       └────────────┬─────────────┘
                                    │ 启停标志 (0x3e9046ec..46fa)
 ┌──────────────────────────────────┼───────────────────────────────────┐
 │ TX 数据面                        │ RX (HW-RRO) + TXFREE 完成面        │
 │                                  │                                   │
 │ PPE CDM4 WDMA0/1 (1024 desc)     │ MT7996 RRO IND_CMD & MSDU PG      │
 │   + Core 3 Host-TX (GDMA 76B)    │          ↓                        │
 │          ↓                       │ Core 6 (part1, 0x8400cd1a)        │
 │ Core 2 (0x8400ec48) [唯一TX写者] │   ├─ 异常/ForceCPU/0x400 → NPU1   │
 │   ├─ TX0: PCIe0 Ring18 (512)     │   ├─ 多段(2..7段) → NPU0           │
 │   └─ TX2: PCIe2 Ring21 (1024)    │   └─ 正常单段 → 2048环(0x3e901f3c) │
 │                                  │          ↓                        │
 │ MT7996 TXFREE_BAND0 (0xd4590)    │ Core 5 (part2, 0x8400cb0e)        │
 │          ↓                       │   ├─ RRO bit1==1 → PPE CDM4 (2048)│
 │ Core 4 (0x8400d0ae)              │   └─ RRO bit1==0 → 512环(3e901f48)│
 │   ├─ Token < 8192 本地回收        │          ↓                        │
 │   └─ 全量 TXFREE → 512环(2aa8)   │ Core 3 (0x8400e3fc)               │
 │          └───────────────────────┼──→ 0x8400f8be(a2=0) → MT_RXQ_NPU0 │
 │                                  └──→ 0x8400f8be(a2=1) → MT_RXQ_NPU1 │
 │                                                                      │
 │ Core 1 (0x8400cdc6): HW-RRO RX 缓冲池持续补包                         │
 │ Core 7 (0x8400e808): SRv6/VXLAN/TR471 隧道桥接（Pure-AP 下空闲）      │
 └──────────────────────────────────────────────────────────────────────┘
```

---

## 二、经指令级反汇编证实的六大关键工程结论

1. **Eagle 固件无软件 BA 重排与 `flushone`/`flushall` 定时器**：
   - `SET[4]` (`ba_win_size`, `0x8400dcee`)、`SET[10]` (`flushone`, `0x8400db46`)、`SET[11]` (`flushall`, `0x8400db32`)、`SET[16]` (`bar_info`, `0x8400dcda`)、`SET[18]` (`band0_oncpu`, `0x8400dcc0`) 均为 5 指令空桩，直接打印 `"not support"` 或 `"return due to no BA"` 返回。
2. **`SET[6]`（`WLAN_FUNC_SET_WAIT_DEL_STA`）在 Eagle 上实为写死表 `_icv_err_mbox_handle`**：
   - 入口 `0x8400fe1c → 0x8400deb0` 仅操作位于 `0x3e902ac0` 的 `icv_err_tbl`，全固件 37,130 条指令中无任何数据面核心读取该表；Linux 传入 `band_idx=2`（6 GHz）时为纯打印 NO-OP。
3. **WFDMA TX 环长硬编码与 Core 2 退避阈值**：
   - `TX0`（PCIe0 Ring 18 `0xd4420`，在 XR1710G `npu_tx_band_map=2` 下承载 5G+6G）硬编码 `512` 描述符（`0x200` / 掩码 `0x1ff` / `0x2000 B` SRAM）；`TX2`（PCIe2 Ring 21 `0xd8450`）硬编码 `1024` 描述符。禁止仅在 Linux 侧修改环长。
   - Core 2 在 `free_desc <= 129 (0x81)` 时自旋 `1,000` 周期，`<= 5` 时自旋 `5,000` 周期。
4. **停机握手 `GET[0] (ifindex=3)` 仅检查 Core 1 / Core 2 / Core 4**：
   - `0x8400d80e` 仅检查 `0x3e9046e8`（Core 1）、`0x3e9046f7`（Core 2）与 `0x3e9046f6`（Core 4），**不检查 Core 3/5/6**，且 Core 5 主循环启动后不再重检 `0x3e9046f0`。这也是 `9999m`/`9999n` 复位加固的直接硬件依据。
5. **Core 4 全量透传 TXFREE 与 `0x8400b3ca` 截断防御分支（`T02` 审计）**：
   - Core 4（`0x8400b0a6..0x8400b432`）回收 `< token_size (8192)` 的 NPU Token 后不改写载荷，原样按 WFDMA `SD_LEN0`（单段上限 `1792 B`）透传给 Core 3 → `MT_RXQ_NPU0`（IRQ 42），且在 `0x8400b3ca..0x8400b3ea` 自身包含 `s7 < MSDU_CNT` 防御分支，证明 MT7996 启动期 64 字节截断 `TX_FREE` 事件源自 MT7996 芯片/固件而非 NPU 截断。
6. **Core 6 / Core 5 无线 RX 流水线零 L3/L4 协议解析**：
   - Core 6 仅看 MT7996 `msdu_pg` 描述符 `word1[15:14] == 1` 置位 `bit 1`；Core 5 按 `bit 1` 立即送 PPE CDM4（`0x840091b4`）或 512 项慢路径环（`0x8400ac30` → Core 3 → `MT_RXQ_NPU1`）。注：2026-12-22 `Q01/Q02` 实机并发探针已发现 5G/6G 满载下非 PPE 上行包在 AP 共享非 PPE 接收路径（含 `MT_RXQ_NPU1` / `9999b`）存在 1 包滞留现象，待维护窗口针对 `MT_RXQ_NPU1` 中断与 `9999b` 做 A/B 验证。

---

## 三、文件说明

- **完整带标注反汇编**：[`en7581_MT7996_npu_rv32.S`](en7581_MT7996_npu_rv32.S) · [`en7581_npu_rv32.S`](en7581_npu_rv32.S)
- **符号、字符串与映射表**：[`functions.csv`](functions.csv) · [`strings.txt`](strings.txt) · [`core-and-mailbox-map.csv`](core-and-mailbox-map.csv) · [`hif-txd-and-ring-map.csv`](hif-txd-and-ring-map.csv)
- **数据初值段解码**：[`en7581_npu_data_decoded.c`](en7581_npu_data_decoded.c)
- **核心伪 C 还原**：
  - [`pseudo-c/npu_regs_and_structs.h`](pseudo-c/npu_regs_and_structs.h)
  - [`pseudo-c/core0_mbox_and_dispatch.c`](pseudo-c/core0_mbox_and_dispatch.c)
  - [`pseudo-c/core1_core2_tx_and_refill.c`](pseudo-c/core1_core2_tx_and_refill.c)
  - [`pseudo-c/core3_core4_slowpath_txfree.c`](pseudo-c/core3_core4_slowpath_txfree.c)
  - [`pseudo-c/core5_core6_rx_rro_pipeline.c`](pseudo-c/core5_core6_rx_rro_pipeline.c)
