/* SPDX-License-Identifier: GPL-2.0-only OR BSD-3-Clause
 *
 * Airoha AN7581 / EN7581 NPU (NPU_TLB7.7.0.0_v03)
 *   - Core 1: HW-RRO MSDU / RX buffer ring refill (0x8400cdc6)
 *   - Core 2: Sole MT7996 WFDMA TX writer, HIF_TXD_V2_1 builder & spin-wait
 *             backpressure loop (0x8400ec48, 0x8400e87a, 0x8400f1ea)
 */

#include "npu_regs_and_structs.h"

static volatile uint8_t  *const g_core1_active  = (volatile uint8_t *)0x3e9046e8U;
static volatile uint8_t  *const g_core1_run     = (volatile uint8_t *)0x3e9046ecU;
static volatile uint8_t  *const g_core2_stopped = (volatile uint8_t *)0x3e9046f7U;
static volatile uint8_t  *const g_core2_run     = (volatile uint8_t *)0x3e9046f9U;

extern int  npu_ppe_wdma_rx_dequeue(uint32_t wdma_idx, uint32_t max_burst, void *batch); /* 0x84009da4 */
extern void eagle_host_tx_handoff_drain(uint32_t ring_idx);                              /* 0x8400e87a */
extern uint16_t npu_tx_token_alloc(void);

static inline void npu_busy_spin(uint32_t iters)
{
    for (volatile uint32_t i = 0; i < iters; i++) {
        /* tight delay loop */
    }
}

/* ============================================================================
 * Core 1: eagle_handle_rro_refill_msdu_ring (0x8400cdc6)
 * ============================================================================ */
void eagle_handle_rro_refill_msdu_ring(void)
{
    for (;;) {
        if (*g_core1_run == 0) {
            *g_core1_active = 0; /* Visible to Core 0 GET[0] ifindex=3 */
            continue;
        }
        *g_core1_active = 1;

        /*
         * Continuously replenish MT7996 HW-RRO RX data rings (RRO0=1536, RRO2=1024)
         * and MSDU PG rings (2G/5G/6G) with free DRAM buffers from the RX pool.
         */
    }
}

/* ============================================================================
 * Core 2 Template Init: eagle_init_hif_txd_v2_1_templates (0x8400ee10)
 * Called via SET[21] (npu_set_tx_ring_buf_space_phy_base_eagle @ 0x8400ef36).
 * ============================================================================ */
void eagle_init_hif_txd_v2_1_templates(struct eagle_hif_txd_v2_1 *pool, uint32_t ring_idx)
{
    /* Hardcoded slot counts matching GET[4]: TX0=512 (0x200), TX2=1024 (0x400) */
    uint32_t nslots = (ring_idx == 0) ? NPU_TX0_RING_SIZE : NPU_TX2_RING_SIZE;

    for (uint32_t i = 0; i < nslots; i++) {
        pool[i].dw0  = 0x00100000U;
        pool[i].dw31 = 0x00010000U;
    }
}

/* ============================================================================
 * Core 2 Hot Path: eagle_submit_wfdma_tx_desc (0x8400f1ea..0x8400f3de)
 * Translates one Airoha PPE CDM4 WDMA packet into a 128-byte HIF_TXD_V2_1
 * and submits it to MT7996 WFDMA TX Ring 18 (TX0, 512) or Ring 21 (TX2, 1024).
 * ============================================================================ */
int eagle_submit_wfdma_tx_desc(uint32_t ring_idx,
                               uint32_t cdm4_t1,
                               uint32_t cdm4_t3,
                               uint32_t pkt_dma_addr,
                               uint32_t pkt_len,
                               struct eagle_hif_txd_v2_1 *txd,
                               volatile uint32_t *wfdma_desc)
{
    /* Extract metadata written by Linux airoha_ppe.c:552-559:
     *   t1[24:14] = wcid, t1[29:26] = qos_tid (0/BE from PPE), t3[31:24] = bss_idx */
    uint32_t wcid    = (cdm4_t1 >> 14) & 0x7ffU;
    uint32_t qos_tid = (cdm4_t1 >> 26) & 0xfU;
    uint32_t bss_idx = (cdm4_t3 >> 24) & 0xffU;
    uint32_t t3_msb  = (cdm4_t3 >> 31) & 0x1U;
    uint16_t token   = npu_tx_token_alloc(); /* [0 .. token_size-1] (0..8191) */

    /* Spin until target MT7996 WFDMA descriptor DMA_DONE == 1 (up to 1000 x 10000 cycles) */
    for (uint32_t outer = 0; outer < 1000U; outer++) {
        if (wfdma_desc[1] & 0x80000000U) /* DMA_DONE */
            break;
        npu_busy_spin(10000U);
    }

    /* Populate HIF_TXD_V2_1 (single MSDU; MT7996 WA/PLE applies STA_REC_HW_AMSDU) */
    txd->dw8  = ((uint32_t)token << 16) | 0x00000180U | (t3_msb << 2);
    txd->dw9  = 0x00210000U | (qos_tid << 8) | bss_idx;
    txd->dw10 = (wcid << 16) | 0x00000008U;
    txd->dw12 = pkt_dma_addr;
    txd->dw13 = pkt_len & 0x0fffU;

    /* Submit 128-byte TXD to MT7996 WFDMA TX descriptor */
    wfdma_desc[0] = (uint32_t)(uintptr_t)txd;
    wfdma_desc[1] = 0x40800000U; /* LAST_SEC0 | SD_LEN0 = 128 B; clears DMA_DONE */

    /* Ring wrap mask is HARDCODED: 0x1ff for TX0 (PCIe0), 0x3ff for TX2 (PCIe2) */
    (void)ring_idx;
    return 0;
}

/* ============================================================================
 * Core 2 Main Loop: eagle_band0_band1_tx_fast_path (0x8400ec48..0x8400ee08)
 * Sole writer to both MT7996 WFDMA TX rings (eliminates Core 2/Core 3 races).
 * ============================================================================ */
void eagle_band0_band1_tx_fast_path(void)
{
    uint32_t free_desc_tx0 = NPU_TX0_RING_SIZE;
    uint32_t free_desc_tx2 = NPU_TX2_RING_SIZE;

    for (;;) {
        if (*g_core2_run != 3) {
            *g_core2_stopped = 1; /* Visible to Core 0 GET[0] ifindex=3 */
            continue;
        }
        *g_core2_stopped = 0;

        /* 1. Drain Core 3 -> Core 2 Host-TX handoff rings (0x3e902acc / 0x3e9021e8) */
        eagle_host_tx_handoff_drain(0);
        eagle_host_tx_handoff_drain(2);

        /* 2. Drain PPE CDM4 WDMA0 (5G+6G under npu_tx_band_map=2) -> TX0 (512 desc) */
        if (free_desc_tx0 > 6U) {
            uint32_t cap = (free_desc_tx0 - 6U < 128U) ? (free_desc_tx0 - 6U) : 128U;
            npu_ppe_wdma_rx_dequeue(0, cap, 0);
        }
        if (free_desc_tx0 <= CORE2_CRIT_FREE_THRESH) {
            /* Hard backpressure stall @ 0x8400ecba / 0x8400edb8 */
            npu_busy_spin(CORE2_CRIT_FREE_SPIN);
            /* refresh free_desc_tx0 from PCIe0 Ring 18 dma_idx */
        } else if (free_desc_tx0 <= CORE2_LOW_FREE_THRESH) {
            /* Aggressive spin threshold on 512-desc TX0 (>382 in-flight WFDMA desc) */
            npu_busy_spin(CORE2_LOW_FREE_SPIN);
            /* refresh free_desc_tx0 from PCIe0 Ring 18 dma_idx */
        }

        /* 3. Drain PPE CDM4 WDMA1 (2.4G under npu_tx_band_map=2) -> TX2 (1024 desc) */
        if (free_desc_tx2 > 6U) {
            uint32_t cap = (free_desc_tx2 - 6U < 128U) ? (free_desc_tx2 - 6U) : 128U;
            npu_ppe_wdma_rx_dequeue(1, cap, 0);
        }
    }
}
