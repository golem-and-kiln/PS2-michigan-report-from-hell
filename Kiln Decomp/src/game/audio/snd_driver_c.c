/* GS sprite strip/quad DMA packet builders, blend/state tag helpers, and screen tint fade logic. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "audio/snd_driver_c.h"
#include "sdk/ee_sdk.h"
#include "game_protos.h"

#include <string.h>

static inline void *snd_decode_handle(s32 addr) {
    uintptr_t raw = (uintptr_t)(u32)addr;
    void *ptr = NULL;
    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static inline s32 snd_encode_handle(const void *ptr) {
    uintptr_t raw = 0;
    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)(u32)raw;
}

static inline u64 snd_set_bits64(u64 val, u64 mask, u64 bits) {
    return (val & ~mask) | (bits & mask);
}

static void snd_set_quad_prim_mode(MichSndTintFadeState *tint, u64 prim_val) {
    u64 shifted = (prim_val << 47) & SND_GIF_PRIM_MASK;
    tint->quad_ctx[0].gif_lo = snd_set_bits64(tint->quad_ctx[0].gif_lo, SND_GIF_PRIM_MASK, shifted);
    tint->quad_ctx[1].gif_lo = snd_set_bits64(tint->quad_ctx[1].gif_lo, SND_GIF_PRIM_MASK, shifted);
}

static void snd_set_fullscreen_quad_rect(void *obj_a, s32 x0, s32 y0, s32 x1, s32 y1) {
    MichSndTintFadeState *tint = obj_a;
    s16 half_h = g_MathBuffer_001;
    s32 y_base = (SND_SCREEN_OFFSET_Y - (s32)half_h) << 3;
    s16 sx0 = (s16)((x0 << 4) + SND_SCREEN_OFFSET_X);
    s16 sx1 = (s16)((x1 << 4) + SND_SCREEN_OFFSET_X);
    s16 sy0 = (s16)((y0 << 4) + y_base);
    s16 sy1 = (s16)((y1 << 4) + y_base);
    s32 ctx;

    for (ctx = 0; ctx < 2; ctx++) {
        tint->quad_ctx[ctx].xyzf0.x = sx0;
        tint->quad_ctx[ctx].xyzf0.y = sy0;
        tint->quad_ctx[ctx].xyzf0.z = 0xFFFFFFFFU;
        tint->quad_ctx[ctx].xyzf1.x = sx1;
        tint->quad_ctx[ctx].xyzf1.y = sy1;
        tint->quad_ctx[ctx].xyzf1.z = 0xFFFFFFFFU;
    }
}

s32 Audio_UpdateHelper_011(s32 val_a) {
    MichSndBlendPair *pair = snd_decode_handle(val_a);
    Core_GsDisplaySetup_004(&pair->ctx[0]);
    Core_GsDisplaySetup_004(&pair->ctx[1]);
    pair->ctx[0].tex_flag_reg = snd_set_bits64(pair->ctx[0].tex_flag_reg, 1ULL, 0ULL);
    pair->ctx[1].tex_flag_reg = snd_set_bits64(pair->ctx[1].tex_flag_reg, 1ULL, 0ULL);
    Audio_ProcessStep_013(pair, 0);
    return 0;
}

void Audio_ProcessStep_013(void *obj_a, s32 val_b) {
    MichSndBlendPair *pair = obj_a;
    u64 alpha_b;
    u64 low_bits;
    u64 fix_bits = 0x80ULL << 32;
    s32 ctx;

    if (val_b == 0) {
        alpha_b = 1ULL;
    } else if (val_b == 1) {
        alpha_b = 2ULL;
    } else {
        return;
    }

    low_bits = (alpha_b << 2) | (1ULL << 6);
    for (ctx = 0; ctx < 2; ctx++) {
        u64 reg = pair->ctx[ctx].alpha_reg;
        reg = snd_set_bits64(reg, 0xFFULL, low_bits);
        reg = snd_set_bits64(reg, 0xFFULL << 32, fix_bits);
        pair->ctx[ctx].alpha_reg = reg;
    }
}

s32 Audio_GetOrSetField_014(s32 val_a, s32 val_b) {
    return Core_ProcessStep_076(val_b, val_a + g_RenderViewContext * 0x60, 0);
}

void Audio_GetOrSetField_015(void) {
}

void Audio_UpdateHelper_012(s32 val_a) {
    MichSndStatePair *pair = snd_decode_handle(val_a);
    Core_ProcessStep_081(&pair->ctx[0], 0, 0, 0, 0, 0);
    Core_ProcessStep_081(&pair->ctx[1], 0, 0, 0, 0, 0);
}

void Audio_ProcessStep_014(void *obj_a, s32 val_b) {
    MichSndStatePair *pair = obj_a;
    u64 bit32 = (val_b == 0) ? (1ULL << 32) : 0ULL;
    pair->ctx[0].state_reg = snd_set_bits64(pair->ctx[0].state_reg, 1ULL << 32, bit32);
    pair->ctx[1].state_reg = snd_set_bits64(pair->ctx[1].state_reg, 1ULL << 32, bit32);
}

s32 Audio_GetOrSetField_016(s32 val_a, s32 val_b) {
    return Core_ProcessStep_076(val_b, val_a + g_RenderViewContext * 0x30, 0);
}

s32 Audio_GetOrSetField_017(void) {
    return 0;
}

s32 Audio_UpdateHelper_013(s32 val_a) {
    MichSndStatePair *pair = snd_decode_handle(val_a);
    Core_ProcessStep_083(&pair->ctx[0], 0, 0, 0);
    Core_ProcessStep_083(&pair->ctx[1], 0, 0, 0);
    return 0;
}

s32 Audio_ProcessStep_015(void *obj_a, s32 val_b) {
    MichSndStatePair *pair = obj_a;
    u64 z_enable = 1ULL << 16;
    u64 z_mode = (val_b != 0) ? (2ULL << 17) : (1ULL << 17);
    s32 ctx;

    for (ctx = 0; ctx < 2; ctx++) {
        u64 reg = pair->ctx[ctx].state_reg;
        reg = snd_set_bits64(reg, 1ULL << 16, z_enable);
        reg = snd_set_bits64(reg, 3ULL << 17, z_mode);
        pair->ctx[ctx].state_reg = reg;
    }
    return 0;
}

s32 Audio_GetOrSetField_018(s32 val_a, s32 val_b) {
    return Core_ProcessStep_076(val_b, val_a + g_RenderViewContext * 0x30, 0);
}

void Audio_GetOrSetField_019(void *obj_a) {
    MichSndTriStripPool *pool = obj_a;
    pool->raw_buf[0] = 0;
    pool->raw_buf[1] = 0;
    pool->aligned_buf[0] = 0;
    pool->aligned_buf[1] = 0;
    pool->reserved_10 = 0;
    pool->prim_count = 0;
}

void Audio_UpdateHelper_014(void *obj_a) {
    MichSndTriStripPool *pool = obj_a;
    if (pool->raw_buf[0] != 0) {
        Boot_ProcessStep_009(pool->raw_buf[0]);
        pool->raw_buf[0] = 0;
        pool->aligned_buf[0] = 0;
    }
    if (pool->raw_buf[1] != 0) {
        Boot_ProcessStep_009(pool->raw_buf[1]);
        pool->raw_buf[1] = 0;
        pool->aligned_buf[1] = 0;
    }
    pool->reserved_10 = 0;
    pool->prim_count = 0;
}

s32 Audio_ProcessStep_016(s32 val_a, s32 val_b, s32 val_c) {
    MichSndTriStripPool *pool = snd_decode_handle(val_a);
    s32 alloc_size;

    Audio_UpdateHelper_014(pool);
    alloc_size = val_b * (s32)sizeof(MichSndTriStripPrim) + 0x20;
    pool->raw_buf[0] = (val_c != 0) ? Boot_ProcessStep_008(alloc_size) : Boot_ProcessStep_007(alloc_size);
    if (pool->raw_buf[0] == 0) {
        Audio_UpdateHelper_014(pool);
        return -2;
    }
    pool->raw_buf[1] = (val_c != 0) ? Boot_ProcessStep_008(alloc_size) : Boot_ProcessStep_007(alloc_size);
    if (pool->raw_buf[1] == 0) {
        Audio_UpdateHelper_014(pool);
        return -2;
    }
    pool->aligned_buf[0] = pool->raw_buf[0] + 0x20;
    pool->aligned_buf[1] = pool->raw_buf[1] + 0x20;
    return 0;
}

void Audio_ProcessStep_017(void *obj_a, s32 val_b) {
    MichSndTriStripPool *pool = obj_a;
    u32 qwc = (u32)(val_b * (s32)sizeof(MichSndTriStripPrim) + 0x10) >> 4;
    u64 nloop = (u64)val_b & SND_GIF_NLOOP_MASK;
    s16 top_y = (s16)((SND_SCREEN_OFFSET_Y - (s32)g_MathBuffer_001) << 3);
    s16 bot_y = (s16)(((s32)g_MathBuffer_001 + SND_SCREEN_OFFSET_Y) << 3);
    s32 ctx;

    for (ctx = 0; ctx < 2; ctx++) {
        MichSndDmaPacketHeader *hdr = snd_decode_handle(pool->raw_buf[ctx]);
        MichSndTriStripPrim *prims = snd_decode_handle(pool->aligned_buf[ctx]);
        u32 idx;

        hdr->dma_tag = (u64)(u16)qwc | SND_DMA_CNT_QUAD_ID;
        hdr->dma_reserved = 0ULL;
        hdr->gif_lo = (9ULL << SND_GIF_NREG_SHIFT) | (0x25BULL << 47) | SND_GIF_PRE_BIT | SND_GIF_EOP_BIT | nloop;
        hdr->gif_hi = 0xFFFFFFF512512512ULL;

        for (idx = 0; idx < (u32)val_b; idx++) {
            MichSndTriStripPrim *tri = &prims[idx];

            tri->verts[0].rgba.r = 0x80U;
            tri->verts[0].rgba.g = 0x80U;
            tri->verts[0].rgba.b = 0x80U;
            tri->verts[0].rgba.a = 0x80U;
            tri->verts[1].rgba.r = 0x80U;
            tri->verts[1].rgba.g = 0x80U;
            tri->verts[1].rgba.b = 0x80U;
            tri->verts[1].rgba.a = 0x80U;

            tri->verts[0].st.s = 0.0f;
            tri->verts[0].st.t = 0.0f;
            tri->verts[0].st.q = 1.0f;
            tri->verts[1].st.s = 1.0f;
            tri->verts[1].st.t = 0.0f;
            tri->verts[1].st.q = 1.0f;
            tri->verts[2].st.s = 0.0f;
            tri->verts[2].st.t = 1.0f;
            tri->verts[2].st.q = 1.0f;

            tri->verts[0].xyzf.x = (s16)0x6C00;
            tri->verts[0].xyzf.y = top_y;
            tri->verts[0].xyzf.z = 0xFFFFFFFFU;
            tri->verts[0].xyzf.f &= ~SND_GS_ADC_DISABLE_BIT;

            tri->verts[1].xyzf.x = (s16)(u16)0x9400;
            tri->verts[1].xyzf.y = top_y;
            tri->verts[1].xyzf.z = 0xFFFFFFFFU;
            tri->verts[1].xyzf.f &= ~SND_GS_ADC_DISABLE_BIT;

            tri->verts[2].xyzf.x = (s16)0x6C00;
            tri->verts[2].xyzf.y = bot_y;
            tri->verts[2].xyzf.z = 0xFFFFFFFFU;
            tri->verts[2].xyzf.f &= ~SND_GS_ADC_DISABLE_BIT;
        }
    }

    pool->prim_count = val_b;
}

void Audio_UpdateHelper_015(void *obj_a, s32 val_b) {
    MichSndTriStripPool *pool = obj_a;
    MichSndDmaPacketHeader *hdr = snd_decode_handle(pool->raw_buf[g_RenderViewContext]);
    u16 qwc = (u16)((u32)(val_b * (s32)sizeof(MichSndTriStripPrim) + 0x10) >> 4);
    u64 nloop = (u64)val_b & SND_GIF_NLOOP_MASK;

    hdr->dma_tag = (hdr->dma_tag & ~0xFFFFULL) | (u64)qwc;
    hdr->gif_lo = snd_set_bits64(hdr->gif_lo, SND_GIF_NLOOP_MASK, nloop);
    pool->prim_count = val_b;
}

s32 Audio_GetOrSetField_020(s32 val_a, s32 val_b) {
    MichSndTriStripPool *pool = snd_decode_handle(val_a);
    return Core_ProcessStep_076(val_b, pool->raw_buf[g_RenderViewContext], 0);
}

void Audio_GetOrSetField_021(void) {
}

s32 Audio_ProcessStep_018(void *obj_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e, s32 val_f) {
    MichSndTintFadeState *tint = obj_a;
    s16 top_y = (s16)((SND_SCREEN_OFFSET_Y - (s32)g_MathBuffer_001) << 3);
    s16 bot_y = (s16)(((s32)g_MathBuffer_001 + SND_SCREEN_OFFSET_Y) << 3);
    s32 ctx;

    (void)val_b;
    (void)val_c;
    (void)val_d;
    (void)val_e;
    (void)val_f;

    for (ctx = 0; ctx < 2; ctx++) {
        MichSndTintQuadCtx *q = &tint->quad_ctx[ctx];
        q->dma_tag = 0x20000007ULL;
        q->dma_reserved = 0ULL;
        q->gif_lo = 0x612B400000008001ULL;
        q->gif_hi = 0xFFFFFFFFFF525127ULL;

        q->rgba.r = 0x80U;
        q->rgba.g = 0x80U;
        q->rgba.b = 0x80U;
        q->rgba.a = 0x80U;

        q->st0.s = 0.0f;
        q->st0.t = 0.0f;
        q->st0.q = 1.0f;
        q->st1.s = 1.0f;
        q->st1.t = 1.0f;
        q->st1.q = 1.0f;

        q->xyzf0.x = (s16)0x6C00;
        q->xyzf0.y = top_y;
        q->xyzf0.z = 0xFFFFFFFFU;
        q->xyzf0.f &= ~SND_GS_ADC_DISABLE_BIT;

        q->xyzf1.x = (s16)(u16)0x9400;
        q->xyzf1.y = bot_y;
        q->xyzf1.z = 0xFFFFFFFFU;
        q->xyzf1.f &= ~SND_GS_ADC_DISABLE_BIT;
    }

    Audio_GetOrSetField_022(tint, 1);
    return 0;
}

void Audio_UpdateHelper_016(s32 val_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e) {
    MichSndTintFadeState *tint = snd_decode_handle(val_a);
    MichSndTintQuadCtx *q = &tint->quad_ctx[g_RenderViewContext];
    q->rgba.r = (u32)(val_b & 0xFF);
    q->rgba.g = (u32)(val_c & 0xFF);
    q->rgba.b = (u32)(val_d & 0xFF);
    q->rgba.a = (u32)(val_e & 0xFF);
}

void Audio_GetOrSetField_022(void *obj_a, s32 val_b) {
    MichSndTintFadeState *tint = obj_a;
    snd_set_quad_prim_mode(tint, (val_b != 0) ? 0x25EULL : 0x21EULL);
}

void Audio_ProcessStep_019(void *obj_a, s32 val_b, s32 val_c, s32 val_d) {
    MichSndTintFadeState *tint = obj_a;
    (void)val_b;
    (void)val_c;
    (void)val_d;
    snd_set_quad_prim_mode(tint, 0x25EULL);
}

s32 Audio_GetOrSetField_023(s32 val_a, s32 val_b) {
    return Core_ProcessStep_076(val_b, val_a + g_RenderViewContext * 0x80, 0);
}

void Audio_GetOrSetField_024(void *obj_a) {
    MichSndQuadPool *pool = obj_a;
    pool->raw_buf[0] = 0;
    pool->raw_buf[1] = 0;
    pool->aligned_buf[0] = 0;
    pool->aligned_buf[1] = 0;
    pool->prim_count = 0;
}

void Audio_UpdateHelper_017(void *obj_a) {
    MichSndQuadPool *pool = obj_a;
    if (pool->raw_buf[0] != 0) {
        Boot_ProcessStep_009(pool->raw_buf[0]);
        pool->raw_buf[0] = 0;
        pool->aligned_buf[0] = 0;
    }
    if (pool->raw_buf[1] != 0) {
        Boot_ProcessStep_009(pool->raw_buf[1]);
        pool->raw_buf[1] = 0;
        pool->aligned_buf[1] = 0;
    }
    pool->prim_count = 0;
}

s32 Audio_ProcessStep_020(s32 val_a, s32 val_b, s32 val_c) {
    MichSndQuadPool *pool = snd_decode_handle(val_a);
    s32 alloc_size;

    Audio_UpdateHelper_017(pool);
    alloc_size = val_b * (s32)sizeof(MichSndQuadPrim) + 0x20;
    pool->raw_buf[0] = (val_c != 0) ? Boot_ProcessStep_008(alloc_size) : Boot_ProcessStep_007(alloc_size);
    if (pool->raw_buf[0] == 0) {
        Audio_UpdateHelper_017(pool);
        return -2;
    }
    pool->raw_buf[1] = (val_c != 0) ? Boot_ProcessStep_008(alloc_size) : Boot_ProcessStep_007(alloc_size);
    if (pool->raw_buf[1] == 0) {
        Audio_UpdateHelper_017(pool);
        return -2;
    }
    pool->aligned_buf[0] = pool->raw_buf[0] + 0x20;
    pool->aligned_buf[1] = pool->raw_buf[1] + 0x20;
    return 0;
}

void Audio_ProcessStep_021(void *obj_a, s32 val_b) {
    MichSndQuadPool *pool = obj_a;
    u32 qwc = (u32)(val_b * (s32)sizeof(MichSndQuadPrim) + 0x10) >> 4;
    u64 nloop = (u64)val_b & SND_GIF_NLOOP_MASK;
    s16 top_y = (s16)((SND_SCREEN_OFFSET_Y - (s32)g_MathBuffer_001) << 3);
    s16 bot_y = (s16)(((s32)g_MathBuffer_001 + SND_SCREEN_OFFSET_Y) << 3);
    s32 ctx;

    for (ctx = 0; ctx < 2; ctx++) {
        MichSndDmaPacketHeader *hdr = snd_decode_handle(pool->raw_buf[ctx]);
        MichSndQuadPrim *prims = snd_decode_handle(pool->aligned_buf[ctx]);
        u32 idx;

        hdr->dma_tag = (u64)(u16)qwc | SND_DMA_CNT_QUAD_ID;
        hdr->dma_reserved = 0ULL;
        hdr->gif_lo = (5ULL << SND_GIF_NREG_SHIFT) | (0x25EULL << 47) | SND_GIF_PRE_BIT | SND_GIF_EOP_BIT | nloop;
        hdr->gif_hi = 0xFFFFFFFFFFF52512ULL;

        for (idx = 0; idx < (u32)val_b; idx++) {
            MichSndQuadPrim *quad = &prims[idx];

            quad->rgba0.r = 0x80U;
            quad->rgba0.g = 0x80U;
            quad->rgba0.b = 0x80U;
            quad->rgba0.a = 0x80U;

            quad->st0.s = 0.0f;
            quad->st0.t = 0.0f;
            quad->st0.q = 1.0f;
            quad->st1.s = 1.0f;
            quad->st1.t = 1.0f;
            quad->st1.q = 1.0f;

            quad->xyzf0.x = (s16)0x6C00;
            quad->xyzf0.y = top_y;
            quad->xyzf0.z = 0xFFFFFFFFU;
            quad->xyzf0.f &= ~SND_GS_ADC_DISABLE_BIT;

            quad->xyzf1.x = (s16)(u16)0x9400;
            quad->xyzf1.y = bot_y;
            quad->xyzf1.z = 0xFFFFFFFFU;
            quad->xyzf1.f &= ~SND_GS_ADC_DISABLE_BIT;
        }
    }

    pool->prim_count = val_b;
}

void Audio_UpdateHelper_018(void *obj_a, s32 val_b) {
    MichSndQuadPool *pool = obj_a;
    MichSndDmaPacketHeader *hdr = snd_decode_handle(pool->raw_buf[g_RenderViewContext]);
    u16 qwc = (u16)((u32)(val_b * (s32)sizeof(MichSndQuadPrim) + 0x10) >> 4);
    u64 nloop = (u64)val_b & SND_GIF_NLOOP_MASK;

    hdr->dma_tag = (hdr->dma_tag & ~0xFFFFULL) | (u64)qwc;
    hdr->gif_lo = snd_set_bits64(hdr->gif_lo, SND_GIF_NLOOP_MASK, nloop);
    pool->prim_count = val_b;
}

s32 Audio_GetOrSetField_025(s32 val_a, s32 val_b) {
    MichSndQuadPool *pool = snd_decode_handle(val_a);
    return Core_ProcessStep_076(val_b, pool->raw_buf[g_RenderViewContext], 0);
}

void Audio_ProcessStep_022(s32 val_a) {
    MichSndTintFadeState *tint = snd_decode_handle(val_a);

    Audio_GetOrSetField_021();
    Audio_GetOrSetField_015();
    Audio_GetOrSetField_017();
    Audio_GetOrSetField_013();

    tint->reserved_280 = 0U;
    tint->alpha_step = 0.0f;
    tint->cur_alpha_f = 0.0f;
    tint->target_alpha = 0U;
    tint->fade_dir = 0;
    tint->color_red = 0U;
    tint->color_green = 0U;
    tint->color_blue = 0U;

    Audio_ProcessStep_023(val_a);
}

s32 Audio_ProcessStep_023(s32 val_a) {
    MichSndTintFadeState *tint = snd_decode_handle(val_a);
    void *raw_tint = tint;

    Audio_ProcessStep_018(tint, 0, 0, 0, 0, 0);
    snd_set_quad_prim_mode(tint, 0x246ULL);
    snd_set_fullscreen_quad_rect(tint, 0, 0, SND_SCREEN_DEFAULT_W, SND_SCREEN_DEFAULT_H);
    TintChannel_SetRgb(raw_tint, 0U, 0U, 0U);

    Audio_UpdateHelper_012(val_a + 0x100);
    Audio_ProcessStep_014(&tint->env_state_a, 0);
    Audio_UpdateHelper_013(val_a + 0x160);
    Audio_ProcessStep_015(&tint->env_state_b, 0);
    Audio_UpdateHelper_011(val_a + 0x1C0);
    Audio_ProcessStep_013(&tint->blend_state, 0);
    return 0;
}

void Audio_GetOrSetField_026(void) {
    /* Register-passed rect helper is invoked via snd_set_fullscreen_quad_rect from Audio_ProcessStep_023. */
}

f32 Audio_ProcessStep_024(void *obj_a, s32 val_b, s32 val_c) {
    MichSndTintFadeState *tint = obj_a;
    u8 cur_alpha = (u8)(u32)tint->cur_alpha_f;
    u8 target = (u8)(val_b & 0xFF);
    u32 steps = (u32)(val_c & 0xFF);

    if (steps != 0U && target != cur_alpha) {
        if (target < cur_alpha) {
            tint->alpha_step = (f32)(u32)(cur_alpha - target) / (f32)(u32)val_c;
            tint->target_alpha = (u8)val_b;
            tint->fade_dir = 1;
        } else {
            tint->alpha_step = (f32)(u32)(target - cur_alpha) / (f32)(u32)val_c;
            tint->target_alpha = (u8)val_b;
            tint->fade_dir = 2;
        }
        return tint->alpha_step;
    }

    tint->cur_alpha_f = (f32)(u32)val_b;
    tint->target_alpha = (u8)val_b;
    tint->fade_dir = 0;
    return tint->cur_alpha_f;
}

s32 Audio_UpdateHelper_019(void *obj_a, s32 val_b, s32 val_c, s32 val_d) {
    MichSndTintFadeState *tint = obj_a;
    tint->cur_alpha_f = (f32)(u32)val_b;
    Audio_ProcessStep_024(tint, val_c, val_d);
    return 0;
}

s32 Audio_ProcessStep_025(void *obj_a) {
    MichSndTintFadeState *tint = obj_a;
    u8 cur_alpha = (u8)(u32)tint->cur_alpha_f;
    u8 target = tint->target_alpha;
    u8 next_alpha;

    if (cur_alpha != target) {
        if (target < cur_alpha) {
            tint->cur_alpha_f -= tint->alpha_step;
            next_alpha = (u8)(u32)tint->cur_alpha_f;
            if (next_alpha <= target) {
                tint->cur_alpha_f = (f32)(u32)target;
                tint->fade_dir = 0;
            }
        } else {
            tint->cur_alpha_f += tint->alpha_step;
            next_alpha = (u8)(u32)tint->cur_alpha_f;
            if (next_alpha >= target) {
                tint->cur_alpha_f = (f32)(u32)target;
                tint->fade_dir = 0;
            }
        }
    }

    next_alpha = (u8)(u32)tint->cur_alpha_f;
    Audio_UpdateHelper_016(snd_encode_handle(tint), tint->color_red, tint->color_green, tint->color_blue, next_alpha);
    return (s32)tint->fade_dir;
}
