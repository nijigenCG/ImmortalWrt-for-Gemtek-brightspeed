# MediaTek MT7996 (Eagle) Wi-Fi 7 固件头部、分段映射与 EEPROM 解码

---

## 一、为何无法离线反编译 MT7996 `WM / WA / DSP / ROM-Patch` 源码

对 `/lib/firmware/mediatek/mt7996/` 下的全部 4 个可执行固件逐段解析（对应 `mt76_connac_mcu.h` 的 `mt76_connac2_fw_trailer` / `mt76_connac2_fw_region` / `mt76_connac2_patch_hdr` / `mt76_connac2_patch_sec`），核实**全部 19 个载荷分段均启用了芯片内硬件密钥 AES 加密**：

| 固件文件 | 大小 | 编译日期 | 分段数 | 加密标志 | 全文件 Shannon 熵 | 可逆向范围 |
| :--- | ---: | :---: | ---: | :--- | :---: | :--- |
| `mt7996_wm.bin`（主无线 MAC / 速率控制 / 调度核） | 2,666,168 B | `20260721003035` | 9 | 全 9 段 `feature_set & 0x01`（`DL_MODE_ENCRYPT`） | `7.9999 bits/B` | 仅明文 Trailer 与 9 段内存加载映射 |
| `mt7996_wa.bin`（无线辅助收发 / PLE / 卸载核） | 510,064 B | `20260721002917` | 3 | 全 3 段 `feature_set & 0x01` | `7.9996 bits/B` | 仅明文 Trailer 与 3 段内存加载映射 |
| `mt7996_dsp.bin`（三频基带 DSP 核） | 192,688 B | `20260721002848` | 6 | 全 6 段 `feature_set & 0x01` | `7.9970 bits/B` | 仅明文 Trailer 与 6 段内存加载映射 |
| `mt7996_rom_patch.bin`（ROM 补丁） | 37,216 B | `20260721003041a` | 1 | `sec_key_idx = 0x01000000`（AES 加密） | `7.9930 bits/B` | 仅 160 B 明文头与 1 段加载映射（`0x00900000`） |

芯片启动时由 MT7996 ROM/安全引擎使用片内熔丝密钥解密加载至片内 SRAM/ILM/DLM；在无原厂私钥或硬件调试口的前提下，离线反汇编密文仅会得到无意义随机指令。因此本目录严格只输出**100% 真实可验证的明文头部、19 段加载地址空间表与未加密 EEPROM 模板解码**，不做任何虚假“反编译”。

---

## 二、内存加载地址空间总览（基于明文段表）

- **ROM Patch**：`0x00900000`（`37,056 B`）
- **WM（Wi-Fi MCU）**：
  - 片内快 SRAM / ILM：`0x00404000`、`0x00407200`、`0x00916400`、`0x0220e800`
  - 大容量外部/共享 DRAM 映像：`0xe0031800`、`0xe005c400`、`0xe0088000`（`736 KB`）、`0xe013bc00`（`799 KB`）、`0xe01fec00`（`512 KB`）
- **WA（Wi-Fi Accelerator）**：`0x10000000`（`107 KB`）、`0x10200000`（`385 KB`）、`0xe0000000`（`18 KB`）
- **DSP（三频 6 段对称布局）**：Band 0 `0x86000000 / 0x86200000`、Band 1 `0x86400000 / 0x86600000`、Band 2 `0x86800000 / 0x86a00000`（每频段各 `58,256 B` 代码 + `5,840 B` 数据）

---

## 三、文件索引

- [`firmware_regions.csv`](firmware_regions.csv)：`wm` / `wa` / `dsp` / `rom_patch` 全部 19 段的文件偏移、加载地址、长度、加密标志与段级 Shannon 熵值。
- [`firmware_headers_decoded.c`](firmware_headers_decoded.c)：按 `mt76_connac2_fw_region` 与 `mt76_connac2_patch_sec` 结构体解码的完整明文头源码。
- [`eeprom_decoded.c`](eeprom_decoded.c)：`mt7996_eeprom.bin` 与 `mt7996_eeprom_2i5i6i.bin`（`7,680 B`）按 `mt7996/eeprom.h` 解码的芯片 ID、默认 MAC、三频 TX/RX 天线路径与流数配置（`4/4/4` TX、`4/4/5` RX）、2G/5G/6G `TX0` 基准功率表、非零区间索引及两模板 `1,783` 字节差异样本。（注：XR1710G 实机射频校准存储在设备出厂 `factory` 分区，此处为镜像自带的上游默认回退模板。）
