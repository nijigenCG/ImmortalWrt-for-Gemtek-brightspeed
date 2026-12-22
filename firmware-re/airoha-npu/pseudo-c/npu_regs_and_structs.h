/* SPDX-License-Identifier: GPL-2.0-only OR BSD-3-Clause
 *
 * Airoha AN7581 / EN7581 NPU (NPU_TLB7.7.0.0_v03 / drv ver 0.1111)
 * Reconstructed Hardware MMIO, SRAM Globals, Ring Layouts & Descriptor Structs
 *
 * Provenance: Static reverse-engineering of en7581_MT7996_npu_rv32.bin
 *   (122,336 B, SHA-256: e743d1b59a9ca6d043e38ff71075e8d28702a104b94abb17a4035514efda4643)
 * cross-checked against Linux 6.18.60 airoha_npu.c / airoha_ppe.c and mt76/mt7996.
 */

#ifndef __AIROHA_EN7581_MT7996_NPU_REGS_H__
#define __AIROHA_EN7581_MT7996_NPU_REGS_H__

#include <stdint.h>
#include <stdbool.h>

/* ============================================================================
 * 1. MMIO Register Bases (Airoha AN7581 SoC + PCIe MT7996 WFDMA)
 * ============================================================================ */

/* Host <-> NPU RX DMA rings (Core 3 writes, Linux mt76_npu_rx_poll() consumes) */
#define MMIO_NPU_HOST_RX0_BASE          0x1ec0d180U  /* MT_RXQ_NPU0 (IRQ 42): TXFREE + multi-seg RX */
#define MMIO_NPU_HOST_RX0_CIDX          0x1ec0d188U  /* 512 descriptors x 24 B (mask 0x1ff) */
#define MMIO_NPU_HOST_RX1_BASE          0x1ec0d190U  /* MT_RXQ_NPU1 (IRQ 43): single-seg WLAN RX */
#define MMIO_NPU_HOST_RX1_CIDX          0x1ec0d198U  /* 512 descriptors x 24 B (mask 0x1ff) */

/* Airoha FE / PPE CDM4 & WDMA offload interfaces */
#define MMIO_FE_PPE_CDM4_TX             0x1fb5080cU  /* Core 5 -> PPE offload (2048 entries, mask 0x7ff) */
#define MMIO_FE_PPE_WDMA0_RX            0x1fb50908U  /* PPE -> Core 2 TX0 fast-path (1024 entries) */
#define MMIO_FE_PPE_WDMA1_RX            0x1fb50918U  /* PPE -> Core 2 TX2 fast-path (1024 entries) */

/* MT7996 WFDMA offsets bound via SET[19] / SET[0] */
#define MT7996_WFDMA_TX_RING18_OFF      0x000d4420U  /* PCIe0 Gen3 x2: NPU TX0 (hardcoded 512 desc) */
#define MT7996_WFDMA_TXFREE_BAND0_OFF   0x000d4590U  /* PCIe0: MT_RXQ_TXFREE_BAND0 polled by Core 4 */
#define MT7996_WFDMA_TX_RING21_OFF      0x000d8450U  /* PCIe2 Gen2 x1: NPU TX2 (hardcoded 1024 desc) */

/* ============================================================================
 * 2. Hardcoded Ring Geometry & Backpressure Constants
 * ============================================================================ */

#define NPU_TX0_RING_SIZE               512U         /* 0x200 / mask 0x1ff (0x2000 B SRAM) @ 0x8400d8c4 */
#define NPU_TX2_RING_SIZE               1024U        /* 0x400 / mask 0x3ff (0x4000 B SRAM) @ 0x8400d8dc */
#define NPU_HOST_RX_RING_SIZE           512U         /* 0x200 / mask 0x1ff @ 0x8400f920, 0x8400f9c6 */
#define NPU_CORE6_TO_CORE5_SIZE         2048U        /* 0x800 x 16 B @ 0x8400c992 */
#define NPU_SLOWPATH_RING_SIZE          512U         /* single-seg TXFREE (a4=0) & RX1 (a4=1) */
#define NPU_MULTISEG_RING_SIZE          128U         /* 0x80 multi-seg RX fallback -> MT_RXQ_NPU0 */
#define NPU_HOST_TX_HANDOFF_SIZE        512U         /* Core 3 -> Core 2 GDMA handoff ring */
#define NPU_MAX_SINGLE_SEG_DMA_LEN      1792U        /* 0x700 B cap in Core 4/Core 3 @ 0x8400f546 */
#define NPU_TX_TOKEN_MAX_FW_LIMIT       28672U       /* 0x7000 max accepted by SET[33] @ 0x8400dfb0 */
#define NPU_TX_TOKEN_DEFAULT_LINUX      8192U        /* MT7996_HW_TOKEN_SIZE (host owns 8192..16383) */

/* Core 2 WFDMA TX backpressure thresholds (verified @ 0x8400ecba..0x8400edf0) */
#define CORE2_LOW_FREE_THRESH           129U         /* 0x81: triggers 1,000-cycle spin */
#define CORE2_LOW_FREE_SPIN             1000U        /* 0x3e8 */
#define CORE2_CRIT_FREE_THRESH          5U           /* triggers 5,000-cycle spin */
#define CORE2_CRIT_FREE_SPIN            5000U        /* 0x1388 */

/* ============================================================================
 * 3. NPU SRAM Shared State & Inter-Core Flags (0x3e90xxxx)
 * ============================================================================ */

struct npu_sram_globals {
    /* Verified exact SRAM addresses (access via volatile pointers in firmware) */
    uint32_t core6_to_core5_ring_ptr;   /* 0x3e901f3c: 2048 x 16 B ring */
    uint32_t slowpath_rx1_ring_ptr;     /* 0x3e901f48: 512-entry -> MT_RXQ_NPU1 */
    uint32_t host_tx2_handoff_ptr;      /* 0x3e9021e8: 512-entry Core 3 -> Core 2 (TX2) */
    uint32_t tx2_cidx;                  /* 0x3e9021f4: returned by GET[0] ifindex=2 */
    uint8_t  is_force_to_cpu;           /* 0x3e902a78: SET[12], forces Core 6 RX -> NPU1 */
    uint32_t txfree_rx0_ring_ptr;       /* 0x3e902aa8: 512-entry Core 4 -> Core 3 -> NPU0 */
    uint32_t icv_err_tbl_ptr;           /* 0x3e902ac0: WRITE-ONLY dead table (SET[6]) */
    uint32_t host_tx0_handoff_ptr;      /* 0x3e902acc: 512-entry Core 3 -> Core 2 (TX0) */
    uint32_t tx0_cidx;                  /* 0x3e903978: returned by GET[0] ifindex=0 */
    uint32_t multiseg_rx0_ring_ptr;     /* 0x3e904594: 128-entry multi-seg -> NPU0 */
    uint32_t mt_rro_ack_sn_ctrl_mmio;   /* 0x3e904610: bound via SET[19] ifindex=3 */

    /* Stop / Resume handshake flags (controlled by SET[24] case 4 & case 7) */
    uint8_t  host_ring0_reload;         /* 0x3e9046e0 */
    uint8_t  host_ring1_reload;         /* 0x3e9046e1 */
    uint16_t core6_to_core5_cidx;       /* 0x3e9046e2 */
    uint16_t core6_to_core5_pidx;       /* 0x3e9046e4 */
    uint8_t  core1_active;              /* 0x3e9046e8: polled by GET[0] ifindex=3 */
    uint8_t  core1_run;                 /* 0x3e9046ec: cleared on stop */
    uint8_t  rx_run;                    /* 0x3e9046f0: checked by Core 6 / Core 3 (NOT re-checked in Core 5 main loop!) */
    uint8_t  stop_req;                  /* 0x3e9046f5: set to 1 by SET[24] case 4 */
    uint8_t  core4_stopped;             /* 0x3e9046f6: polled by GET[0] ifindex=3 */
    uint8_t  core2_stopped;             /* 0x3e9046f7: polled by GET[0] ifindex=3 */
    uint8_t  core3_run;                 /* 0x3e9046f8: cleared on stop */
    uint8_t  core2_run_state;           /* 0x3e9046f9: 3 = running, cleared on stop */
    uint8_t  core4_run;                 /* 0x3e9046fa: cleared on stop */
    uint32_t pcie2_tx21_mmio;           /* 0x3e9046fc: SET[19] ifindex=2 */
    uint32_t pcie0_tx18_mmio;           /* 0x3e904700: SET[19] ifindex=0 */
};

/* ============================================================================
 * 4. Descriptor Structures (HIF_TXD_V2_1, WFDMA, Host NPU RX DMA)
 * ============================================================================ */

/* 128-byte HIF_TXD_V2_1 built by Core 2 (0x8400ee10 template + 0x8400f1ea hot path) */
struct eagle_hif_txd_v2_1 {
    uint32_t dw0;       /* 0x00: 0x00100000 (template) */
    uint32_t dw1_7[7];  /* 0x04..0x1c */
    uint32_t dw8;       /* 0x20: (token_id << 16) | 0x00000180 | ((cdm4_t3 >> 31) << 2) */
    uint32_t dw9;       /* 0x24: 0x00210000 | (qos_tid << 8) | bss_idx  (0x21 = V2_1) */
    uint32_t dw10;      /* 0x28: (wcid << 16) | 0x00000008 */
    uint32_t dw11;      /* 0x2c */
    uint32_t dw12;      /* 0x30: single-MSDU physical DMA address */
    uint32_t dw13;      /* 0x34: pkt_len & 0x0fff */
    uint32_t dw14_30[17];
    uint32_t dw31;      /* 0x7c: 0x00010000 (template) */
};

/* Core 3 -> Linux Host NPU RX DMA descriptor (24 bytes; matches airoha_offload.h) */
struct npu_host_rx_dma_desc {
    uint32_t ctrl;      /* bit0=DONE, [14:1]=CUR_LEN, [28:15]=LEN, bit29=LAST */
    uint32_t info;      /* [15:0]=FOE_ID, [20:16]=CRSN, [25:21]=SRC_PORT, [31:28]=PKT_COUNT */
    uint32_t addr;      /* Host page_pool DMA address */
    uint32_t meta[3];   /* SID / FRAG_TYPE / PRIORITY / RADIO_ID / VAP_ID / FRAME_TYPE */
};

/* Core 6 -> Core 5 internal 16-byte HW-RRO handoff entry */
struct eagle_rro_pipe_entry {
    uint32_t dma_addr;  /* DRAM packet buffer physical address */
    uint32_t flags;     /* bit0=drop/err, bit1=PPE_FASTPATH_ELIGIBLE (from msdu_pg word1[15:14]==1),
                         * [14:3]=pkt_len, [23:17]=hdr_offset_words */
    uint16_t buf_id;    /* MT7996 RRO RX buffer ID */
    uint16_t rsv;
    uint32_t meta;
};

#endif /* __AIROHA_EN7581_MT7996_NPU_REGS_H__ */
