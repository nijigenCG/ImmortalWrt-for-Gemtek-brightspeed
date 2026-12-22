/*
 * MediaTek MT7996 (Eagle) Wi-Fi 7 Firmware Plaintext Headers & Region Descriptors
 * IMPORTANT: All 19 payload sections across wm/wa/dsp/rom_patch carry hardware AES
 * encryption flags (feature_set & 0x01 / sec_key_idx & 0x01000000) with Shannon
 * entropy 7.993-8.000 bits/byte. Only the plaintext header/trailer metadata and
 * load-address memory map can be decoded offline; ciphertext cannot be decompiled.
 */

#include <stdint.h>

/* === mt7996_wm.bin (2666168 B, SHA-256: 99020e57ff91fdee09b833f9d35f97ff70722d0ef32fa8b02f70c8d3c6f95592, entropy: 7.9999 bits/B) === */
/* trailer: chip_id=0x16 eco=0x00 n_region=9 fmt_ver=2 fmt_flag=0x01 fw_ver="____000000" build_date="20260721003035" crc=0x1df04002 */
static const struct mt76_connac2_fw_region mt7996_wm_bin_regions[9] = {
    /* [0] file_off=0x000000 ent=7.9988 enc=1 */ { .addr = 0x00916400U, .len = 0x021910U, .feature_set = 0x21U, .type = 0x00U, .decomp_len = 0x000000U, .decomp_crc = 0x00000000U },
    /* [1] file_off=0x021910 ent=7.9944 enc=1 */ { .addr = 0x00407200U, .len = 0x007fd0U, .feature_set = 0x01U, .type = 0x00U, .decomp_len = 0x000000U, .decomp_crc = 0x00000000U },
    /* [2] file_off=0x0298e0 ent=7.9997 enc=1 */ { .addr = 0xe0088000U, .len = 0x0b3bd0U, .feature_set = 0x01U, .type = 0x00U, .decomp_len = 0x000000U, .decomp_crc = 0x00000000U },
    /* [3] file_off=0x0dd4b0 ent=7.9998 enc=1 */ { .addr = 0xe013bc00U, .len = 0x0c2fd0U, .feature_set = 0x01U, .type = 0x00U, .decomp_len = 0x000000U, .decomp_crc = 0x00000000U },
    /* [4] file_off=0x1a0480 ent=7.9997 enc=1 */ { .addr = 0xe01fec00U, .len = 0x07cfd0U, .feature_set = 0x01U, .type = 0x00U, .decomp_len = 0x000000U, .decomp_crc = 0x00000000U },
    /* [5] file_off=0x21d450 ent=7.9983 enc=1 */ { .addr = 0x0220e800U, .len = 0x01c3d0U, .feature_set = 0x01U, .type = 0x00U, .decomp_len = 0x000000U, .decomp_crc = 0x00000000U },
    /* [6] file_off=0x239820 ent=7.9867 enc=1 */ { .addr = 0x00404000U, .len = 0x0031d0U, .feature_set = 0x01U, .type = 0x00U, .decomp_len = 0x000000U, .decomp_crc = 0x00000000U },
    /* [7] file_off=0x23c9f0 ent=7.9986 enc=1 */ { .addr = 0xe005c400U, .len = 0x023bd0U, .feature_set = 0x01U, .type = 0x00U, .decomp_len = 0x000000U, .decomp_crc = 0x00000000U },
    /* [8] file_off=0x2605c0 ent=7.9990 enc=1 */ { .addr = 0xe0031800U, .len = 0x02a6d0U, .feature_set = 0x01U, .type = 0x00U, .decomp_len = 0x000000U, .decomp_crc = 0x00000000U },
};

/* === mt7996_wa.bin (510064 B, SHA-256: 06106c918866c7ae3da47b27223da17030212a1a4adcb5c23871325291d06448, entropy: 7.9996 bits/B) === */
/* trailer: chip_id=0x00 eco=0x00 n_region=3 fmt_ver=2 fmt_flag=0x01 fw_ver="____000000" build_date="20260721002917" crc=0x43f3584d */
static const struct mt76_connac2_fw_region mt7996_wa_bin_regions[3] = {
    /* [0] file_off=0x000000 ent=7.9983 enc=1 */ { .addr = 0x10000000U, .len = 0x01a0d0U, .feature_set = 0x01U, .type = 0x00U, .decomp_len = 0x000000U, .decomp_crc = 0x00000000U },
    /* [1] file_off=0x01a0d0 ent=7.9995 enc=1 */ { .addr = 0x10200000U, .len = 0x05e090U, .feature_set = 0x01U, .type = 0x00U, .decomp_len = 0x000000U, .decomp_crc = 0x00000000U },
    /* [2] file_off=0x078160 ent=7.9891 enc=1 */ { .addr = 0xe0000000U, .len = 0x004650U, .feature_set = 0x01U, .type = 0x00U, .decomp_len = 0x000000U, .decomp_crc = 0x00000000U },
};

/* === mt7996_dsp.bin (192688 B, SHA-256: 7c4d3854fbac6a09b511a5894dbad84c1a09327d98732ddf078fe62a472d228d, entropy: 7.9971 bits/B) === */
/* trailer: chip_id=0x00 eco=0x00 n_region=6 fmt_ver=2 fmt_flag=0x01 fw_ver="____000000" build_date="20260721002848" crc=0x37036578 */
static const struct mt76_connac2_fw_region mt7996_dsp_bin_regions[6] = {
    /* [0] file_off=0x000000 ent=7.9974 enc=1 */ { .addr = 0x86000000U, .len = 0x00e390U, .feature_set = 0x01U, .type = 0x00U, .decomp_len = 0x000000U, .decomp_crc = 0x00000000U },
    /* [1] file_off=0x00e390 ent=7.9692 enc=1 */ { .addr = 0x86200000U, .len = 0x0016d0U, .feature_set = 0x01U, .type = 0x00U, .decomp_len = 0x000000U, .decomp_crc = 0x00000000U },
    /* [2] file_off=0x00fa60 ent=7.9974 enc=1 */ { .addr = 0x86400000U, .len = 0x00e390U, .feature_set = 0x01U, .type = 0x00U, .decomp_len = 0x000000U, .decomp_crc = 0x00000000U },
    /* [3] file_off=0x01ddf0 ent=7.9692 enc=1 */ { .addr = 0x86600000U, .len = 0x0016d0U, .feature_set = 0x01U, .type = 0x00U, .decomp_len = 0x000000U, .decomp_crc = 0x00000000U },
    /* [4] file_off=0x01f4c0 ent=7.9974 enc=1 */ { .addr = 0x86800000U, .len = 0x00e390U, .feature_set = 0x01U, .type = 0x00U, .decomp_len = 0x000000U, .decomp_crc = 0x00000000U },
    /* [5] file_off=0x02d850 ent=7.9692 enc=1 */ { .addr = 0x86a00000U, .len = 0x0016d0U, .feature_set = 0x01U, .type = 0x00U, .decomp_len = 0x000000U, .decomp_crc = 0x00000000U },
};

/* === mt7996_rom_patch.bin (37216 B, SHA-256: 12e3b4cbb49bd175f8ef9be82f2bb36af47c441a645cc0be790b1f979fbae400, entropy: 7.9934 bits/B) === */
/* hdr: build_date="20260721003041a" platform="ALPS" hw_sw=0x8a108a10 patch_ver=0xffffffff subsys=0x00000004 n_region=1 */
static const struct mt76_connac2_patch_sec mt7996_rom_patch_sections[1] = {
    /* [0] ent=7.9950 enc=1 */ { .type = 0x00030002U, .offs = 0xa0U, .size = 0x90c0U, .info = { .addr = 0x00900000U, .len = 0x90c0U, .sec_key_idx = 0x01000000U, .align_len = 0x0U } },
};

