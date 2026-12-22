# Realtek 10GbE PHY 补丁固件解码（`rtl8261n.bin` / `rtl8264b.bin`）

Gemtek XR1710G 配备两颗 **Realtek RTL8261BE/N 10GbE PHY**（`wan` 与 `lan2`）。Linux 6.18.60 驱动 `drivers/net/phy/realtek/phy_patch_rtl826x.c` 在 PHY 初始化时直接加载 `/lib/firmware/rtl8261n.bin`（镜像中同时内置四口同系 `rtl8264b.bin`）。

---

## 一、二进制格式说明（非 CPU 指令，100% 确定性解码）

两份文件均**未加密且不含独立 CPU 机器码**，而是严格按 **10 字节定长小端结构体** `struct rtlgen_hwpatch`（定义见 `drivers/net/phy/realtek/phy_patch.h`）排列的 MDIO / MMD / SerDes 硬件寄存器补丁序列：

```c
struct rtlgen_hwpatch {
    uint8_t  patch_op;   /* 操作码：PHY / PHY_WAIT / PHY_WAIT_NOT / PHYOCP / PHYOCP_BC62 / TOP / PSDS0 / DELAY_MS */
    uint8_t  portmask;   /* 端口掩码（单口 PHY 常见 0xff） */
    uint16_t pagemmd;    /* 页号或 SerDes page（小端） */
    uint16_t addr;       /* 页内偏移或 OCP 16-bit 寄存器地址（小端） */
    uint8_t  msb;        /* 位掩码高位 [msb:lsb] */
    uint8_t  lsb;        /* 位掩码低位 */
    uint16_t data;       /* 写入/等待值（移位 data << lsb，小端） */
} __packed;
```

其中 `RTK_PATCH_OP_PHY` / `PHY_WAIT` / `PHY_WAIT_NOT` 的 MMD 寄存器换算规则与 `rtl826x_mmd_convert(page, addr)` 一致：
- `addr < 16` → `0xA400 + (page * 2)`（`MDIO_MMD_VEND2`）
- `16 <= addr < 24` → `(16 * page) + ((addr - 16) * 2)`（`MDIO_MMD_VEND2`）
- `addr >= 24` → `0xA430 + ((addr - 24) * 2)`（`MDIO_MMD_VEND2`）
- `RTK_PATCH_OP_TOP` → `(pagemmd * 8) + (addr - 16)`（`MDIO_MMD_VEND1`）
- `RTK_PATCH_OP_PSDS0` → 通过 `MDIO_MMD_VEND1` 寄存器 `0x141/0x142/0x143` 间接读写 SerDes `(page, reg)`。

---

## 二、解码统计与文件索引

| 文件 | 大小 | SHA-256（前 16 位） | 总记录数 | 操作码分布 | 解码伪 C 源码 |
| :--- | ---: | :--- | ---: | :--- | :--- |
| `rtl8261n.bin`（XR1710G 实配） | 14,370 B | `ae1963b2a84a17ea` | **1,437** | `PHYOCP`: 1,298 · `PSDS0`: 92 · `TOP`: 28 · `PHY`: 15 · `PHY_WAIT`: 2 · `PHY_WAIT_NOT`: 2 | [`rtl8261n_decoded.c`](rtl8261n_decoded.c) |
| `rtl8264b.bin`（四口同系） | 21,700 B | `7a0bcf605739d6f7` | **2,170** | `PHYOCP`: 2,024 · `PSDS0`: 92 · `TOP`: 29 · `PHY`: 18 · `PHY_WAIT`: 3 · `PHY_WAIT_NOT`: 3 · `PHYOCP_BC62`: 1 | [`rtl8264b_decoded.c`](rtl8264b_decoded.c) |
