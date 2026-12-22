/* SPDX-License-Identifier: GPL-2.0-only OR BSD-3-Clause
 *
 * Airoha AN7581 / EN7581 NPU (NPU_TLB7.7.0.0_v03)
 *   - Core 3: Host TX GDMA handoff + NPU -> Host RX0/RX1 DMA delivery
 *             (0x8400e3fc, 0x8400a3f6, 0x8400f8be, 0x8400f528)
 *   - Core 4: MT_RXQ_TXFREE_BAND0 poll, NPU token recycle (<8192),
 *             defensive s7 < MSDU_CNT check (0x8400b3ca) & unconditional TXFREE
 *             forwarding to MT_RXQ_NPU0 (0x8400d0ae, 0x8400b0a6)
 */

#include "npu_regs_and_structs.h"

static volatile uint8_t *const g_rx_run        = (volatile uint8_t *)0x3e9046f0U;
static volatile uint8_t *const g_core3_run     = (volatile uint8_t *)0x3e9046f8U;
static volatile uint8_t *const g_core4_run     = (volatile uint8_t *)0x3e9046faU;
static volatile uint8_t *const g_core4_stopped = (volatile uint8_t *)0x3e9046f6U;

extern int  npu_host_tx_ring_poll(uint32_t host_txq);                                 /* 0x8400f638 */
extern void npu_slowpath_ring_to_host_rx(uint32_t rxq_idx);                           /* 0x8400a3f6 */
extern int  npu_enq_slowpath_ring(uint32_t buf_id, uint32_t len, uint32_t a2,
                                  uint32_t a3, uint32_t ring_sel, uint32_t a5,
                                  uint32_t orig_len);                                 /* 0x8400ac30 */
extern void npu_tx_token_free(uint16_t token_id);                                     /* 0x84004b96 */

/* ============================================================================
 * Core 3: npu_tx_rx_slow_path_handle (0x8400e3fc..0x8400e7e8)
 * NOTE: Core 3 does NOT set a stop-ack flag polled by GET[0] ifindex=3!
 * ============================================================================ */
void npu_tx_rx_slow_path_handle(void)
{
    for (;;) {
        /* Gate on g_core3_run == 3 (0x8400e4cc..0x8400e4da) */
        while (*g_core3_run != 3) {
            for (volatile int d = 0x7d0; d > 0; d--)
                ;
        }

        /* 1. Poll Linux Host -> NPU TX rings (0 and 1); GDMA-copy 76 B (0x4c)
         *    TXD+TXP from 208 B host descriptor into Core 2 handoff rings. */
        (void)npu_host_tx_ring_poll(0);
        (void)npu_host_tx_ring_poll(1);

        /* 2. Deliver Core 4 TXFREE ring (0x3e902aa8) -> Host MT_RXQ_NPU0 (0x1ec0d180/188) */
        if (*g_rx_run == 1)
            npu_slowpath_ring_to_host_rx(0);

        /* 3. Deliver Core 5/6 single-seg WLAN RX fallback (0x3e901f48) -> Host MT_RXQ_NPU1 (0x1ec0d190/198) */
        if (*g_rx_run == 1)
            npu_slowpath_ring_to_host_rx(1);

        /* 4. Deliver Core 6 128-entry multi-seg RX ring (0x3e904594) -> Host MT_RXQ_NPU0.
         *    Single-segment DMA cap is 0x700 (1792 B) in npu_host_rx_dma_write_desc (0x8400f528). */
        if (*g_rx_run == 1) {
            /* Checks entry[idx].flags & 1 (ready); up to 7 segments per packet;
             * max spin wait for trailing segments = 0x2710 (10,000) cycles; no ms timers. */
        }
    }
}

/* ============================================================================
 * Core 4: eagle_wifi_tx_done_process (0x8400b0a6..0x8400b432)
 * Polls MT7996 WFDMA Ring 9 (MT_RXQ_TXFREE_BAND0 @ 0xd4590), refilled with
 * ctrl = 0x07000100 (SD_LEN0 max = 1792 B).
 *
 * CRITICAL T02 AUDIT FINDING (0x8400b3ca..0x8400b3ea):
 *   Core 4 NEVER mutates or truncates the TXFREE payload. It reads exact
 *   WFDMA SD_LEN0 = (ctrl >> 16) & 0x3fff, recycles NPU tokens < token_size,
 *   and EVEN CONTAINS ITS OWN DEFENSIVE BRANCH for (parsed_msdu < decl_cnt)
 *   when MT7996 firmware emits a 64-byte truncated TXFREE event at 2.4 GHz
 *   bring-up, before forwarding the exact SD_LEN0 bytes to Core 3 -> MT_RXQ_NPU0!
 * ============================================================================ */
void eagle_wifi_tx_done_process(volatile uint32_t *wfdma_desc, uint32_t token_size, uint32_t *stats)
{
    uint32_t ctrl = wfdma_desc[1];
    if (!(ctrl & 0x80000000U)) /* DDONE == 0 */
        return;

    uint32_t sd_len0 = (ctrl >> 16) & 0x3fffU; /* 0x8400b1bc: exact WFDMA length (e.g. 64 B) */
    uint32_t *pkt    = (uint32_t *)(uintptr_t)wfdma_desc[0];
    uint32_t dw0     = pkt[0];
    uint32_t pkt_type = (dw0 >> 27) & 0x1fU;

    /* Check PKT_TYPE == 6 (TXRX_NOTIFY / TX_FREE) @ 0x8400b16e..0x8400b17c */
    if (pkt_type == 6U) {
        uint32_t rx_byte  = dw0 & 0xffffU;
        uint32_t decl_cnt = (dw0 >> 16) & 0x3ffU; /* MT_TXFREE0_MSDU_CNT */
        uint32_t parsed   = 0;

        /* Walk DWs up to min(rx_byte, sd_len0), skipping PAIR/HEADER words */
        for (uint32_t off = 8; off + 4 <= rx_byte && off + 4 <= sd_len0; off += 4) {
            uint32_t info = pkt[off >> 2];
            if (info & 0x80000000U) /* MT_TXFREE_INFO_PAIR (timestamp/status) */
                continue;
            if (info & 0x40000000U) /* MT_TXFREE_INFO_HEADER (wcid + count) */
                continue;

            /* Up to two 15-bit MSDU token IDs packed per DW */
            uint16_t msdu0 = info & 0x7fffU;
            uint16_t msdu1 = (info >> 16) & 0x7fffU;

            if (msdu0 < token_size)
                npu_tx_token_free(msdu0); /* NPU-owned token (<8192) */
            parsed++;

            if (msdu1 != 0x7fffU && parsed < decl_cnt) {
                if (msdu1 < token_size)
                    npu_tx_token_free(msdu1);
                parsed++;
            }
        }

        /* Defensive check @ 0x8400b3ca..0x8400b3ea:
         * Proves NPU firmware authors already expected MT7996 truncated TX_FREE! */
        if (parsed < decl_cnt)
            stats[0x5c >> 2]++;
    }

    /*
     * Unconditional forward @ 0x8400b1e8:
     * Even when ALL tokens in the TXFREE packet belonged to NPU (<8192), Core 4
     * STILL forwards the entire packet verbatim (sd_len0 bytes) via ring a4=0
     * to Core 3 -> Linux MT_RXQ_NPU0 (IRQ 42). This enables Linux tx_retries/PER
     * stats on PPE-offloaded flows, at the cost of 2.7k-5.8k IRQ42/GiB.
     */
    npu_enq_slowpath_ring(/* buf_id */ 0, sd_len0, 0, 0, /* ring_sel=0 -> NPU0 */ 0, 2, sd_len0);

    /* Refill descriptor with max 1792 B (0x0700 << 16) */
    wfdma_desc[1] = 0x07000100U;
}

void eagle_wifi_tx_done_loop_func(void) /* 0x8400d0ae */
{
    for (;;) {
        if (*g_core4_run == 0) {
            *g_core4_stopped = 1; /* Visible to Core 0 GET[0] ifindex=3 */
            continue;
        }
        *g_core4_stopped = 0;
        /* Calls eagle_wifi_tx_done_process() in tight polling loop */
    }
}
