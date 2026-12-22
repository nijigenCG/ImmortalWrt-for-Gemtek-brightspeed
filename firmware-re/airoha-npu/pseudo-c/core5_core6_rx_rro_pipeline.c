/* SPDX-License-Identifier: GPL-2.0-only OR BSD-3-Clause
 *
 * Airoha AN7581 / EN7581 NPU (NPU_TLB7.7.0.0_v03)
 *   - Core 6: eagle_handle_ind_cmd_ring_part1 (0x8400cd1a -> 0x8400c284)
 *   - Core 5: eagle_handle_ind_cmd_ring_part2 (0x8400cb0e)
 *
 * Verified properties (M8 full instruction audit):
 *   1. ZERO Ethernet / IPv4 / IPv6 / TCP / UDP / ICMP header parsing in NPU RX!
 *   2. ZERO millisecond-scale timers or SW BA reorder buffers on Eagle!
 *   3. Fast-path vs CPU slow-path decision is strictly driven by MT7996 HW-RRO
 *      msdu_pg descriptor word1[15:14] == 1 (sets bit 1 in Core 6 -> Core 5 ring).
 */

#include "npu_regs_and_structs.h"

static volatile uint8_t *const g_rx_run        = (volatile uint8_t *)0x3e9046f0U;
static volatile uint8_t *const g_is_force_cpu  = (volatile uint8_t *)0x3e902a78U;

extern int  npu_ppe_cdm4_tx_submit(uint16_t buf_id, uint32_t len, uint32_t dma_addr, uint32_t flags); /* 0x840091b4 */
extern int  npu_enq_slowpath_ring(uint32_t buf_id, uint32_t len, uint32_t a2,
                                  uint32_t a3, uint32_t ring_sel, uint32_t a5,
                                  uint32_t orig_len);                                                 /* 0x8400ac30 */
extern void npu_rx_bufid_free(uint16_t buf_id);                                                       /* 0x84004ce0 */
extern void npu_printf(const char *fmt, ...);                                                         /* 0x840048f4 */

/* ============================================================================
 * Core 6: eagle_handle_ind_cmd_ring_part1 (0x8400cd1a -> 0x8400c284)
 * Polls MT7996 HW-RRO IND_CMD & MSDU_PG rings (already BA-reordered by MT7996).
 * ============================================================================ */
void eagle_rro_ind_cmd_poll_one(const uint32_t *msdu_pg_desc,
                                uint32_t seg_count,
                                struct eagle_rro_pipe_entry *pipe_ring,
                                uint16_t *pidx,
                                uint32_t pkt_pool_base)
{
    /* Verified @ 0x8400c56e..0x8400c5e4 */
    uint32_t word1  = msdu_pg_desc[1]; /* +0x04 */
    uint32_t word3  = msdu_pg_desc[3]; /* +0x0c */
    uint16_t buf_id = (uint16_t)(msdu_pg_desc[4] & 0xffffU); /* +0x10 */

    /* Compute DRAM packet address from buf_id * 2048 (slli a1, a0, 0xb) */
    uint32_t dma_addr = (pkt_pool_base | 0x40000000U) + ((uint32_t)buf_id << 11);

    /* Pack Core6->Core5 descriptor flags WITHOUT reading packet payload */
    uint32_t flags = 0;
    uint32_t pkt_len = (word1 >> 16) & 0x3fffU;
    flags |= (((word1 >> 30) ^ 1U) & 1U);            /* bit0: error/status */
    flags |= (pkt_len << 3);                         /* [16:3]: length */
    flags |= ((word3 >> 23) & 4U);                   /* bit2 */

    /* Exact PPE eligibility test @ 0x8400c5bc..0x8400c5da:
     * Only msdu_pg word1[15:14] == 1 sets bit 1 (and extracts 7-bit hdr offset). */
    if (((word1 >> 14) & 3U) == 1U) {
        uint32_t hdr_off = (word1 >> 4) & 0x7fU;
        flags |= 2U;                                 /* bit1 = PPE_FASTPATH_ELIGIBLE */
        flags |= (hdr_off << 17);
    }

    /* Multi-segment fallback (>1 seg, <=7 segs -> MT_RXQ_NPU0; >7 dropped) */
    if (seg_count > 1U) {
        if (seg_count <= 7U) {
            /* Enqueue into 128-entry multi-seg ring 0x3e904594 -> Core 3 -> MT_RXQ_NPU0 */
        } else {
            npu_rx_bufid_free(buf_id);
        }
        return;
    }

    /* Single-segment exception / isForceToCpu / 0x400 flag -> MT_RXQ_NPU1 directly */
    uint32_t top4 = word1 & 0xf0000000U;
    if (top4 == 0x10000000U || top4 == 0x20000000U || *g_is_force_cpu != 0 || (word1 & 0x400U)) {
        if (npu_enq_slowpath_ring(buf_id, pkt_len, 0, 0, /* ring_sel=1 -> NPU1 */ 1, 2, pkt_len) != 0)
            npu_rx_bufid_free(buf_id);
        return;
    }

    /* Normal single-segment packet -> 2048-entry Core6->Core5 ring (0x3e901f3c) */
    uint16_t slot = *pidx & (NPU_CORE6_TO_CORE5_SIZE - 1U);
    pipe_ring[slot].dma_addr = dma_addr;
    pipe_ring[slot].flags    = flags;
    pipe_ring[slot].buf_id   = buf_id;
    *pidx = (*pidx + 1U) & (NPU_CORE6_TO_CORE5_SIZE - 1U);
}

/* ============================================================================
 * Core 5: eagle_handle_ind_cmd_ring_part2 (0x8400cb0e..0x8400cd18)
 * NOTE: After startup init, Core 5 main loop does NOT re-check g_rx_run (0x3e9046f0);
 *       it simply drains Core6->Core5 ring 0x3e901f3c until empty.
 * ============================================================================ */
void eagle_handle_ind_cmd_ring_part2(struct eagle_rro_pipe_entry *pipe_ring,
                                     volatile uint16_t *pidx,
                                     volatile uint16_t *cidx,
                                     uint32_t *stats,
                                     uint32_t pkt_pool_base)
{
    for (;;) {
        if (*cidx == *pidx)
            continue;

        struct eagle_rro_pipe_entry e = pipe_ring[*cidx & (NPU_CORE6_TO_CORE5_SIZE - 1U)];
        *cidx = (*cidx + 1U) & (NPU_CORE6_TO_CORE5_SIZE - 1U);
        stats[0x138 >> 2]++;

        /* Verified @ 0x8400cc84: andi a5, a3, 2 */
        if (e.flags & 2U) {
            /* Fast path: submit to Airoha FE/PPE CDM4 (0x1fb5080c, 2048 entries).
             * If CDM4 free < 10, npu_ppe_cdm4_tx_submit spins at most 5 x 300 cycles (<100 us)
             * and returns non-zero on failure. */
            uint32_t hdr_bytes = (e.flags >> 16) & 0xfeU;
            uint32_t pkt_len   = ((e.flags >> 3) & 0x3fffU) - hdr_bytes;
            uint32_t dma_addr  = (pkt_pool_base | 0x40000000U) + 0x80U + hdr_bytes + ((uint32_t)e.buf_id << 11);

            if (npu_ppe_cdm4_tx_submit(e.buf_id, pkt_len, dma_addr, 0) != 0)
                npu_rx_bufid_free(e.buf_id);
        } else {
            /* Slow path: enqueue into 512-entry ring 0x3e901f48 -> Core 3 -> Linux MT_RXQ_NPU1 */
            uint32_t pkt_len = (e.flags >> 3) & 0x3fffU;
            stats[0x140 >> 2]++;
            if (npu_enq_slowpath_ring(e.buf_id, pkt_len, 0, 0, /* ring_sel=1 -> NPU1 */ 1, 2, pkt_len) != 0) {
                npu_rx_bufid_free(e.buf_id);
                npu_printf("enq slow path faill\n"); /* 0x8401c70c */
            }
        }
    }
}
