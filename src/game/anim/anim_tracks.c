/* Initializes the 0x1170-byte GS DMA/GIF post-processing packet buffer inside MichAnimWorld. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif
#include "game_protos.h"
#include "anim/anim_tracks.h"

static void anim_tracks_write_scissor_pair(u64 *dst, u64 *second_dst)
{
    Core_ProcessStep_082(dst, -16, -1, 0);
    dst[1] = ANIM_GS_VIF_DIRECT_02;
    dst[4] = (dst[4] & (~ANIM_GS_LOW_NIBBLE_MASK)) | 2ULL;

    Core_ProcessStep_082(second_dst, 0, 0, 0);
    second_dst[1] = ANIM_GS_VIF_DIRECT_02;
    second_dst[4] = (second_dst[4] & (~ANIM_GS_PKT_TEST_FLAG_MASK)) | ANIM_GS_PKT_TEST_FLAG_VAL;
}

static void anim_tracks_write_clear_pkt(u64 *p)
{
    p[0] = ANIM_GS_DMA_CNT_06;
    p[1] = ANIM_GS_VIF_DIRECT_06;
    p[2] = ANIM_GS_GIF_AD_NLOOP_05;
    p[3] = ANIM_GS_REG_GIF_A_D;
    p[4] = 0ULL;
    p[5] = ANIM_GS_REG_FBA_1;
    p[6] = ANIM_GS_GIF_ALPHA_CLEAR;
    p[7] = ANIM_GS_REG_ALPHA_1;
    p[8] = 0ULL;
    p[9] = ANIM_GS_REG_TEXFLUSH;
    p[10] = ANIM_GS_GIF_TEX1_LINEAR;
    p[11] = ANIM_GS_REG_TEX1_1;
    p[12] = ANIM_GS_GIF_TEST_ALWAYS;
    p[13] = ANIM_GS_REG_TEST_1;
}

static void anim_tracks_write_packed_xyz2(u64 *dst_qwords, u16 x, u16 y)
{
    void *raw = dst_qwords;
    MichAnimGsXyz2Slot *slot = raw;

    slot->x = x;
    slot->y = y;
    slot->z = ANIM_GS_GIF_XYZ_Z_MAX;
    slot->adc_flags &= (u16)(~ANIM_GS_GIF_XYZ_ADC_BIT);
}

static void anim_tracks_write_sprite_pair(
    u64 *p,
    u64 gif_tag,
    u64 uv_max,
    u16 x0,
    u16 y0,
    u16 x1,
    u16 y1)
{
    p[0] = gif_tag;
    p[1] = 0x43ULL;
    p[2] = ANIM_GS_GIF_UV_ORIGIN;
    p[3] = 0ULL;
    anim_tracks_write_packed_xyz2(&p[4], x0, y0);
    p[6] = uv_max;
    p[7] = 0ULL;
    anim_tracks_write_packed_xyz2(&p[8], x1, y1);
}

static void anim_tracks_write_tex_clamp_ad(u64 *p, u64 tex0_val)
{
    p[0] = ANIM_GS_GIF_AD_NLOOP_03;
    p[1] = ANIM_GS_REG_GIF_A_D;
    p[2] = tex0_val;
    p[3] = ANIM_GS_REG_TEX0_1;
    p[4] = ANIM_GS_GIF_TEST_ALPHA_GT0;
    p[5] = ANIM_GS_REG_TEST_1;
    p[6] = 0ULL;
    p[7] = ANIM_GS_REG_TEXFLUSH;
}

static void anim_tracks_write_pass_block(
    u64 *p,
    u64 bitbltbuf,
    u64 tex0,
    u64 frame_lo,
    u64 fb_page,
    u64 tex0_clamp_a,
    u64 tex0_clamp_b,
    u16 y_odd_lo,
    u16 y_odd_hi,
    u16 y_ev_lo,
    u16 y_ev_hi)
{
    p[0] = ANIM_GS_DMA_CNT_35;
    p[1] = ANIM_GS_VIF_DIRECT_35;
    p[2] = ANIM_GS_GIF_AD_NLOOP_04_OPEN;
    p[3] = ANIM_GS_REG_GIF_A_D;
    p[4] = bitbltbuf;
    p[5] = ANIM_GS_REG_BITBLTBUF;
    p[6] = 0ULL;
    p[7] = ANIM_GS_REG_TRXPOS;
    p[8] = ANIM_GS_GIF_TRXREG_640X224;
    p[9] = ANIM_GS_REG_TRXREG;
    p[10] = 2ULL;
    p[11] = ANIM_GS_REG_TRXDIR;

    p[12] = ANIM_GS_GIF_AD_NLOOP_09_OPEN;
    p[13] = ANIM_GS_REG_GIF_A_D;
    p[14] = 1ULL;
    p[15] = ANIM_GS_REG_FBA_1;
    p[16] = tex0;
    p[17] = ANIM_GS_REG_TEX0_1;
    p[18] = ANIM_GS_GIF_TEST_ALPHA_Z;
    p[19] = ANIM_GS_REG_TEST_1;
    p[20] = frame_lo;
    p[21] = ANIM_GS_REG_FRAME_1;
    p[22] = ANIM_GS_GIF_ALPHA_ADD;
    p[23] = ANIM_GS_REG_ALPHA_1;
    p[24] = ANIM_GS_GIF_RGBAQ_20;
    p[25] = ANIM_GS_REG_RGBAQ;
    p[26] = 0ULL;
    p[27] = ANIM_GS_REG_CLAMP_1;
    p[28] = 0ULL;
    p[29] = ANIM_GS_REG_TEX1_1;
    p[30] = 0ULL;
    p[31] = ANIM_GS_REG_TEXFLUSH;

    anim_tracks_write_sprite_pair(
        &p[32], ANIM_GS_GIF_UV_PAIR_A, ANIM_GS_GIF_UV_HALF_RES,
        ANIM_GS_X_BASE_LO, y_odd_lo, ANIM_GS_X_BASE_HI, y_odd_hi);
    anim_tracks_write_tex_clamp_ad(&p[42], tex0_clamp_a);
    anim_tracks_write_sprite_pair(
        &p[50], ANIM_GS_GIF_UV_PAIR_B, ANIM_GS_GIF_UV_FULL_RES,
        ANIM_GS_X_QUAD_LO, y_ev_lo, ANIM_GS_X_QUAD_HI, y_ev_hi);

    p[60] = ANIM_GS_GIF_AD_NLOOP_05_OPEN;
    p[61] = ANIM_GS_REG_GIF_A_D;
    p[62] = 0ULL;
    p[63] = ANIM_GS_REG_FBA_1;
    p[64] = tex0;
    p[65] = ANIM_GS_REG_TEX0_1;
    p[66] = ANIM_GS_GIF_TEST_ALPHA_Z;
    p[67] = ANIM_GS_REG_TEST_1;
    p[68] = ANIM_GS_GIF_RGBAQ_40;
    p[69] = ANIM_GS_REG_RGBAQ;
    p[70] = 0ULL;
    p[71] = ANIM_GS_REG_TEXFLUSH;

    anim_tracks_write_sprite_pair(
        &p[72], ANIM_GS_GIF_UV_PAIR_A, ANIM_GS_GIF_UV_HALF_RES,
        ANIM_GS_X_BASE_LO, y_odd_lo, ANIM_GS_X_BASE_HI, y_odd_hi);
    anim_tracks_write_tex_clamp_ad(&p[82], tex0_clamp_b);
    anim_tracks_write_sprite_pair(
        &p[88], ANIM_GS_GIF_UV_PAIR_B, ANIM_GS_GIF_UV_FULL_RES,
        ANIM_GS_X_QUAD_LO, y_ev_lo, ANIM_GS_X_QUAD_HI, y_ev_hi);

    p[100] = ANIM_GS_GIF_AD_NLOOP_03;
    p[101] = ANIM_GS_REG_GIF_A_D;
    p[102] = fb_page;
    p[103] = ANIM_GS_REG_FRAME_1;
    p[104] = ANIM_GS_GIF_TEST_PASS;
    p[105] = ANIM_GS_REG_TEST_1;
    p[106] = ANIM_GS_GIF_TEX1_LINEAR;
    p[107] = ANIM_GS_REG_TEX1_1;
}

static void anim_tracks_write_reset_pkt(u64 *p, u64 fb_page)
{
    p[0] = ANIM_GS_DMA_CNT_05;
    p[1] = ANIM_GS_VIF_DIRECT_05;
    p[2] = ANIM_GS_GIF_AD_NLOOP_04_CONT;
    p[3] = ANIM_GS_REG_GIF_A_D;
    p[4] = 0ULL;
    p[5] = ANIM_GS_REG_FBA_1;
    p[6] = ANIM_GS_GIF_TEST_PASS;
    p[7] = ANIM_GS_REG_TEST_1;
    p[8] = ANIM_GS_GIF_ALPHA_ADD;
    p[9] = ANIM_GS_REG_ALPHA_1;
    p[10] = fb_page;
    p[11] = ANIM_GS_REG_FRAME_1;
}

static void anim_tracks_write_filter_quad(u64 *p, u64 frame_lo, u16 y_ev_lo, u16 y_ev_hi)
{
    p[0] = ANIM_GS_DMA_CNT_0C;
    p[1] = ANIM_GS_VIF_DIRECT_0C;
    p[2] = ANIM_GS_GIF_AD_NLOOP_05_OPEN;
    p[3] = ANIM_GS_REG_GIF_A_D;
    p[4] = 0ULL;
    p[5] = ANIM_GS_REG_FBA_1;
    p[6] = ANIM_GS_GIF_TEST_ZONLY;
    p[7] = ANIM_GS_REG_TEST_1;
    p[8] = ANIM_GS_GIF_ALPHA_COPY;
    p[9] = ANIM_GS_REG_ALPHA_1;
    p[10] = ANIM_GS_GIF_RGBAQ_40;
    p[11] = ANIM_GS_REG_RGBAQ;
    p[12] = frame_lo;
    p[13] = ANIM_GS_REG_FRAME_1;
    p[14] = ANIM_GS_GIF_SPRITE_HEADER;
    p[15] = ANIM_GS_REG_XYZ2;
    p[16] = ((u64)y_ev_lo << 32) | (u64)ANIM_GS_X_QUAD_LO;
    p[17] = 0ULL;
    p[18] = ((u64)y_ev_hi << 32) | (u64)ANIM_GS_X_QUAD_HI;
    p[19] = 0ULL;
    p[20] = ANIM_GS_GIF_AD_NLOOP_02;
    p[21] = ANIM_GS_REG_GIF_A_D;
    p[22] = ANIM_GS_GIF_TEST_ALWAYS;
    p[23] = ANIM_GS_REG_TEST_1;
    p[24] = frame_lo;
    p[25] = ANIM_GS_REG_FRAME_1;
}

static void anim_tracks_write_blur_quad(u64 *p, u64 frame_lo, u64 fb_page, u16 y_ev_lo, u16 y_ev_hi)
{
    p[0] = ANIM_GS_DMA_CNT_0D;
    p[1] = ANIM_GS_VIF_DIRECT_0D;
    p[2] = ANIM_GS_GIF_AD_NLOOP_05_OPEN;
    p[3] = ANIM_GS_REG_GIF_A_D;
    p[4] = 0ULL;
    p[5] = ANIM_GS_REG_FBA_1;
    p[6] = ANIM_GS_GIF_TEST_ZONLY;
    p[7] = ANIM_GS_REG_TEST_1;
    p[8] = ANIM_GS_GIF_ALPHA_COPY;
    p[9] = ANIM_GS_REG_ALPHA_1;
    p[10] = ANIM_GS_GIF_RGBAQ_80;
    p[11] = ANIM_GS_REG_RGBAQ;
    p[12] = frame_lo;
    p[13] = ANIM_GS_REG_FRAME_1;
    p[14] = ANIM_GS_GIF_SPRITE_HEADER;
    p[15] = ANIM_GS_REG_XYZ2;
    p[16] = ((u64)y_ev_lo << 32) | (u64)ANIM_GS_X_QUAD_LO;
    p[17] = 0ULL;
    p[18] = ((u64)y_ev_hi << 32) | (u64)ANIM_GS_X_QUAD_HI;
    p[19] = 0ULL;
    p[20] = ANIM_GS_GIF_AD_NLOOP_03;
    p[21] = ANIM_GS_REG_GIF_A_D;
    p[22] = ANIM_GS_GIF_TEST_ALWAYS;
    p[23] = ANIM_GS_REG_TEST_1;
    p[24] = ANIM_GS_GIF_ALPHA_CLEAR;
    p[25] = ANIM_GS_REG_ALPHA_1;
    p[26] = fb_page;
    p[27] = ANIM_GS_REG_FRAME_1;
}

static void anim_tracks_write_tail_pkt(u64 *p, u64 alpha_val, u64 frame_val)
{
    p[0] = ANIM_GS_DMA_CNT_03;
    p[1] = ANIM_GS_VIF_DIRECT_03;
    p[2] = ANIM_GS_GIF_AD_NLOOP_02;
    p[3] = ANIM_GS_REG_GIF_A_D;
    p[4] = alpha_val;
    p[5] = ANIM_GS_REG_ALPHA_1;
    p[6] = frame_val;
    p[7] = ANIM_GS_REG_FRAME_1;
}

s32 Anim_UpdateStateMachine_001(
    void *obj_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e, s32 val_f)
{
    MichAnimTracksBuffer *buf = obj_a;
    u64 *q = buf->qwords;
    u32 vu_addr = (u32)(q[4] >> 32) & 0x3FFFU;
    u32 audio_fb = (u32)g_AudioSystemState[0];
    u64 fb_6bit = (u64)(audio_fb & 0x3FU);
    u64 fb_4bit = (u64)(audio_fb & 0x0FU);
    u64 fb_page = (u64)(((s32)g_MathBuffer_001 * 5) >> 3) & 0x1FFULL;
    u64 frame_lo = ANIM_GS_GIF_FRAME_MASK_1 | fb_page;
    u64 bitbltbuf = ((fb_6bit << 24) | ANIM_GS_GIF_BITBLT_SBW_MASK) |
                    (((fb_6bit << 24) | ANIM_GS_GIF_BITBLT_SBW_MASK | (u64)vu_addr) << 32);
    u64 tex0 = ANIM_GS_GIF_TEX0_BASE | (fb_6bit << 20) | (u64)vu_addr;
    u64 tex0_clamp_a = ANIM_GS_GIF_UV_RECT_BASE_A | (fb_4bit << 51);
    u64 tex0_clamp_b = ANIM_GS_GIF_UV_RECT_BASE_B | (fb_4bit << 51);
    u16 half_h = (u16)g_MathBuffer_001;
    u16 y_odd_lo = (u16)((ANIM_GS_Y_CENTER_ODD - half_h) << 3);
    u16 y_odd_hi = (u16)((ANIM_GS_Y_CENTER_ODD + half_h) << 3);
    u16 y_ev_lo = (u16)((ANIM_GS_Y_CENTER_EVEN - half_h) << 3);
    u16 y_ev_hi = (u16)((ANIM_GS_Y_CENTER_EVEN + half_h) << 3);
    s32 i = 0;

    (void)val_b;
    (void)val_c;
    (void)val_d;
    (void)val_e;
    (void)val_f;

    q[5] = ANIM_GS_VAL_VIF_CHAIN_HDR;
    q[6] = (q[6] & ANIM_GS_HIGH_U32_MASK) | (u64)ANIM_GS_VAL_VU_CHAIN_SIZE;

    anim_tracks_write_scissor_pair(&q[0x12], &q[0x18]);
    anim_tracks_write_scissor_pair(&q[0x1E], &q[0x24]);

    anim_tracks_write_clear_pkt(&q[0x2A]);
    anim_tracks_write_clear_pkt(&q[0x38]);

    anim_tracks_write_pass_block(
        &q[0x46], bitbltbuf, tex0, frame_lo, fb_page,
        tex0_clamp_a, tex0_clamp_b, y_odd_lo, y_odd_hi, y_ev_lo, y_ev_hi);
    anim_tracks_write_pass_block(
        &q[0xB2], bitbltbuf, tex0, frame_lo, fb_page,
        tex0_clamp_a, tex0_clamp_b, y_odd_lo, y_odd_hi, y_ev_lo, y_ev_hi);

    anim_tracks_write_reset_pkt(&q[0x11E], fb_page);
    anim_tracks_write_reset_pkt(&q[0x12A], fb_page);

    for (i = 0; i < 4; i++) {
        anim_tracks_write_filter_quad(&q[0x136 + (i * 26)], frame_lo, y_ev_lo, y_ev_hi);
    }

    for (i = 0; i < 4; i++) {
        anim_tracks_write_blur_quad(&q[0x19E + (i * 28)], frame_lo, fb_page, y_ev_lo, y_ev_hi);
    }

    anim_tracks_write_tail_pkt(&q[0x20E], ANIM_GS_GIF_ALPHA_ADD, fb_page);
    anim_tracks_write_tail_pkt(&q[0x216], ANIM_GS_GIF_ALPHA_SUB, frame_lo);
    anim_tracks_write_tail_pkt(&q[0x21E], ANIM_GS_GIF_ALPHA_ADD, fb_page);
    anim_tracks_write_tail_pkt(&q[0x226], ANIM_GS_GIF_ALPHA_SUB, frame_lo);

    return 1;
}
