# XR1710G 硬件闭源固件逆向反汇编与结构解码归档（`firmware-re/`）

本目录收录 **Gemtek XR1710G Pure-AP（AN7581 + MT7996 + 双 RTL8261BE 10GbE）** 镜像 `/lib/firmware/` 中涉及的全部硬件闭源固件的反汇编、核心伪 C 还原、寄存器补丁解码与分段头部解析，用于驱动开发、故障排障与性能审计参考。

> **技术边界说明**：
> - **未加密可执行代码**（Airoha AN7581 NPU `RV32IMC`）：提供完整带符号/字符串/MMIO 标注的汇编 `.S`、函数与字符串索引表，以及 8 核核心数据面/控制面手工级伪 C 还原（`pseudo-c/`）。
> - **未加密硬件寄存器补丁序列**（Realtek `rtl8261n.bin` / `rtl8264b.bin`）：并非 CPU 机器码，已按 Linux 内核 `phy_patch_rtl826x.c` 100% 解码为可读的 MDIO/MMD/SerDes C 伪执行序列。
> - **硬件密钥 AES 加密固件**（MediaTek `mt7996_wm.bin` / `wa.bin` / `dsp.bin` / `rom_patch.bin`）：全部 19 个代码段均经芯片内部密钥加密（Shannon 熵值 `7.993–8.000 bits/B`），物理/数学上不可离线反编译，本目录收录其完整明文头部、分段加载地址布局与 `mt7996_eeprom*.bin` 模板解码。
> - 本目录仅存放纯文本逆向源码/汇编/映射表，不包含原厂二进制 `.bin` / `.elf` 文件。

---

## 一、全部硬件固件总清单与可逆向状态

| 子目录 | 原固件文件 | 大小 | SHA-256（前 16 位） | 格式 / 架构 | 加密状态 | 本目录产出 |
| :--- | :--- | ---: | :--- | :--- | :---: | :--- |
| [`airoha-npu/`](airoha-npu/) | `en7581_MT7996_npu_rv32.bin` | 122,336 B | `e743d1b59a9ca6d0` | RISC-V `RV32IMC` (`0.1111` / `NPU_TLB7.7.0.0_v03`) | **未加密** | 全量带标注汇编 `.S`（37,130 行 / 408 函数）+ 5 份核心伪 C + 45 邮箱与环映射表 |
| [`airoha-npu/`](airoha-npu/) | `en7581_npu_rv32.bin` | 120,272 B | `6e7b9cb9769398d5` | RISC-V `RV32IMC`（通用基线版） | **未加密** | 全量带标注汇编 `.S`（36,612 行，供与 MT7996 版 diff） |
| [`airoha-npu/`](airoha-npu/) | `en7581_MT7996_npu_data.bin` / `en7581_npu_data.bin` | 3,084 / 3,100 B | `61a75afb052feed2` / `0e742e7bef0d8f4c` | NPU SRAM `.data` 初始段 | **未加密** | 32 位字表、嵌入式字符串与差异解码（`en7581_npu_data_decoded.c`） |
| [`realtek-phy/`](realtek-phy/) | `rtl8261n.bin` | 14,370 B | `ae1963b2a84a17ea` | 1,437 × 10B `struct rtlgen_hwpatch`（XR1710G 实配双 10GbE PHY） | **未加密（配置表）** | 100% 完整 MDIO/MMD/SerDes 伪 C 序列（`rtl8261n_decoded.c`） |
| [`realtek-phy/`](realtek-phy/) | `rtl8264b.bin` | 21,700 B | `7a0bcf605739d6f7` | 2,170 × 10B `struct rtlgen_hwpatch`（四口同系 PHY） | **未加密（配置表）** | 100% 完整 MDIO/MMD/SerDes 伪 C 序列（`rtl8264b_decoded.c`） |
| [`mediatek-mt7996/`](mediatek-mt7996/) | `mt7996_wm.bin` | 2,666,168 B | `99020e57ff91fdee` | 9 段 ConnaC2/3 FW（`20260721003035`） | **全段 AES 加密** (`ent 8.000`) | 明文 Trailer + 9 段加载地址/标志表（`firmware_headers_decoded.c`） |
| [`mediatek-mt7996/`](mediatek-mt7996/) | `mt7996_wa.bin` | 510,064 B | `06106c918866c7ae` | 3 段 WA FW（`20260721002917`） | **全段 AES 加密** (`ent 8.000`) | 明文 Trailer + 3 段加载地址/标志表 |
| [`mediatek-mt7996/`](mediatek-mt7996/) | `mt7996_dsp.bin` | 192,688 B | `7c4d3854fbac6a09` | 6 段 DSP FW（`20260721002848`） | **全段 AES 加密** (`ent 7.997`) | 明文 Trailer + 6 段加载地址/标志表 |
| [`mediatek-mt7996/`](mediatek-mt7996/) | `mt7996_rom_patch.bin` | 37,216 B | `12e3b4cbb49bd175` | 1 段 ROM Patch（`20260721003041a` / `ALPS`） | **AES 加密** (`ent 7.993`) | 明文 Patch Header + 段表 |
| [`mediatek-mt7996/`](mediatek-mt7996/) | `mt7996_eeprom.bin` / `mt7996_eeprom_2i5i6i.bin` | 7,680 B | `86611acc8560d05a` / `22f5caa4400963ec` | 默认射频校准模板（非代码） | **未加密（数据表）** | Chip ID / MAC / WIFI_CONF / TX0 功率基表与差异解码（`eeprom_decoded.c`） |

---

## 二、目录结构导航

```text
firmware-re/
├── README.md
├── airoha-npu/
│   ├── README.md                              # 8 核架构、停机握手、HIF_TXD_V2_1、TX0/TX2 硬编码与关键发现
│   ├── core-and-mailbox-map.csv               # 8 核入口 + 11 GET / 34 SET 邮箱映射
│   ├── hif-txd-and-ring-map.csv               # CDM4 -> HIF_TXD_V2_1 逐位映射与环/退避/Token 边界
│   ├── functions.csv                          # 408 个识别函数的地址、大小、调用次数与字符串引用
│   ├── strings.txt                            # .rodata 全量 367 条字符串及代码交叉引用
│   ├── en7581_MT7996_npu_rv32.S               # MT7996 版 NPU 完整带标注 RV32IMC 反汇编
│   ├── en7581_npu_rv32.S                      # 通用基线版 NPU 完整带标注 RV32IMC 反汇编
│   ├── en7581_npu_data_decoded.c              # NPU SRAM 数据初始段解码与差异
│   └── pseudo-c/                              # 核心 8 核/邮箱/收发/TXFREE 逐地址伪 C 还原
│       ├── npu_regs_and_structs.h
│       ├── core0_mbox_and_dispatch.c
│       ├── core1_core2_tx_and_refill.c
│       ├── core3_core4_slowpath_txfree.c
│       └── core5_core6_rx_rro_pipeline.c
├── realtek-phy/
│   ├── README.md                              # Realtek 10GbE PHY 10B 补丁记录格式与 MMD 映射说明
│   ├── rtl8261n_decoded.c                     # rtl8261n.bin 全量 1,437 条 MDIO/SerDes 伪 C 序列
│   └── rtl8264b_decoded.c                     # rtl8264b.bin 全量 2,170 条 MDIO/SerDes 伪 C 序列
└── mediatek-mt7996/
    ├── README.md                              # 加密实证、19 段内存加载布局与 EEPROM 说明
    ├── firmware_regions.csv                   # wm/wa/dsp/rom_patch 全量 19 段汇总 CSV
    ├── firmware_headers_decoded.c             # 明文头部/Trailer 与段描述符 C 结构体解码
    └── eeprom_decoded.c                       # 默认 EEPROM 模板字段解码与差异表
```
