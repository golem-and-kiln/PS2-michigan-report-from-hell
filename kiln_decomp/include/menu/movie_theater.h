#ifndef MENU_MOVIE_THEATER_H
#define MENU_MOVIE_THEATER_H

#include <string.h>

#include "common.h"
#include "types/all_types.h"

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

#define MT_DMA_CNT_2            0x20000002ULL
#define MT_DMA_CNT_3            0x20000003ULL
#define MT_DMA_CNT_5            0x20000005ULL

#define MT_GIF_TAG_FLUSH        0x1000000000008001ULL
#define MT_GIF_TAG_FADE         0x4400000000008001ULL
#define MT_GIF_TAG_SPRITE       0x7400000000008001ULL

#define MT_GIF_REGS_FLUSH       0xFFFFFFFFFFFFFFFEULL
#define MT_GIF_REGS_FADE        0x00000000FFFF5510ULL
#define MT_GIF_REGS_SPRITE      0x00000000F5251270ULL

#define MT_PRIM_FADE            0x246ULL
#define MT_PRIM_SPRITE          0x256ULL
#define MT_TEXFLUSH_VAL         0x3FULL

#define MT_RGBA_BRIGHT          0x80808080U
#define MT_RGBA_DIM             0x80404040U
#define MT_RGBA_ALPHA_SHIFT     24
#define MT_XYZ_Z_HIGH           0xFFFF000000000000ULL

#define MT_TEX0_TBW_SHIFT       14
#define MT_TEX0_TBW_VAL         0x14ULL
#define MT_TEX0_PSM_SHIFT       20
#define MT_TEX0_TW_SHIFT        26
#define MT_TEX0_TH_SHIFT        30
#define MT_TEX0_TCC_BIT         (1ULL << 34)
#define MT_TEX0_CBP_SHIFT       37
#define MT_TEX0_CPSM_SHIFT      51
#define MT_TEX0_CLD_BIT         (1ULL << 61)

#define MT_PAD_DPAD_UP          0x1000U
#define MT_PAD_DPAD_DOWN        0x4000U

#define MT_SCREEN_WIDTH         0x280
#define MT_SCREEN_H_PAL         0x100
#define MT_SCREEN_H_NTSC        0xE0
#define MT_GS_VIDEO_NTSC        2
#define MT_GS_VIDEO_PAL         3
#define MT_NTSC_TEST_FRAMES     0x96U
#define MT_FADE_ALPHA_MAX       0x80U
#define MT_FADE_ALPHA_STEP      8U

typedef struct MtTexDims {
    s16 w;
    s16 h;
} MtTexDims;

typedef struct MtTexHeader {
    u8 prefix_00[0x08];
    u32 dims_08;
    u32 psm_0c;
} MtTexHeader;

typedef struct MtClutHeader {
    u8 prefix_00[0x10];
    u64 cbp_10;
} MtClutHeader;

typedef struct MtSpritePacket {
    u64 dma_tag;
    u64 dma_pad;
    u64 gif_tag;
    u64 gif_regs;
    u64 prim;
    u64 tex0;
    f32 s0;
    f32 t0;
    u32 rgba;
    f32 q;
    u64 xyz0;
    f32 s1;
    f32 t1;
    u64 xyz1;
    u64 pad_58;
} MtSpritePacket;

typedef struct MtFlushPacket {
    u64 dma_tag;
    u64 dma_pad;
    u64 gif_tag;
    u64 gif_regs;
    u64 reserved_20;
    u64 texflush;
} MtFlushPacket;

typedef struct MtSpriteItem {
    MtSpritePacket views[2];
    u8 tex_upload[2][0x20];
    MtFlushPacket flushes[2];
} MtSpriteItem;

typedef struct MtFadePacket {
    u64 dma_tag;
    u64 dma_pad;
    u64 gif_tag;
    u64 gif_regs;
    u64 prim;
    u32 rgba;
    f32 q;
    u64 xyz0;
    u64 xyz1;
} MtFadePacket;

typedef struct MtDisplayContext {
    u8 prefix_00[0xF80];
    u32 main_head;
    u8 mid_f84[0x5C];
    u32 overlay_head;
    u8 tail_fe4[0x1C];
} MtDisplayContext;

typedef struct MtMenuBufferState {
    u8 loader_000[0x190];
    MichFrameRange prompt_range;
    u8 gap_1a0[0x10];
    MichFrameRange extra_range;
    u8 gap_1c0[0x10];
    char ntsc_text_buf[64];
} MtMenuBufferState;

typedef struct MtPadOverlay {
    u8 prefix_00[0x132];
    u16 btn_hold_a;
    u16 btn_trig_a;
    u8 gap_136[0x0C];
    u16 btn_hold_b;
    u16 btn_trig_b;
    u8 tail_146[0x2A];
} MtPadOverlay;

STATIC_ASSERT(sizeof(MtSpritePacket) == 0x60, "MtSpritePacket size mismatch");
STATIC_ASSERT(sizeof(MtFlushPacket) == 0x30, "MtFlushPacket size mismatch");
STATIC_ASSERT(sizeof(MtSpriteItem) == 0x160, "MtSpriteItem size mismatch");
STATIC_ASSERT(sizeof(MtFadePacket) == 0x40, "MtFadePacket size mismatch");
STATIC_ASSERT(sizeof(MtDisplayContext) == 0x1000, "MtDisplayContext size mismatch");
STATIC_ASSERT(offsetof(MtMenuBufferState, prompt_range) == 0x190, "MtMenuBufferState prompt_range offset");
STATIC_ASSERT(offsetof(MtMenuBufferState, extra_range) == 0x1B0, "MtMenuBufferState extra_range offset");
STATIC_ASSERT(offsetof(MtMenuBufferState, ntsc_text_buf) == 0x1D0, "MtMenuBufferState ntsc_text_buf offset");
STATIC_ASSERT(offsetof(MtPadOverlay, btn_hold_a) == 0x132, "MtPadOverlay btn_hold_a offset");
STATIC_ASSERT(offsetof(MtPadOverlay, btn_trig_a) == 0x134, "MtPadOverlay btn_trig_a offset");
STATIC_ASSERT(offsetof(MtPadOverlay, btn_hold_b) == 0x142, "MtPadOverlay btn_hold_b offset");
STATIC_ASSERT(offsetof(MtPadOverlay, btn_trig_b) == 0x144, "MtPadOverlay btn_trig_b offset");

static inline s32 mt_pack_ptr(const void *ptr) {
    u64 raw = 0ULL;
    memcpy(&raw, &ptr, sizeof(ptr));
    return (s32)(u32)raw;
}

static inline void *mt_unpack_ptr(s32 addr) {
    void *ptr = NULL;
    u64 raw = (u64)(u32)addr;
    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static inline void mt_flush_cache(s32 mode) {
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
    FlushCache(mode);
#ifdef __clang__
#pragma clang diagnostic pop
#endif
}

static inline void mt_gs_reset_graph(s32 mode, s32 interlace, s32 omode, s32 ffmode) {
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
    SCE__sceGsResetGraph(mode, interlace, omode, ffmode);
#ifdef __clang__
#pragma clang diagnostic pop
#endif
}

static inline void mt_gs_set_def_dbuff_dc(void *db, s16 psm, s16 w, s16 h, s16 ztest, s16 zpsm, s16 clear) {
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
    sceGsSetDefDBuffDc(db, psm, w, h, ztest, zpsm, clear);
#ifdef __clang__
#pragma clang diagnostic pop
#endif
}

static inline void mt_gs_set_def_alpha_env(void *env, s32 pabe) {
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
    sceGsSetDefAlphaEnv(env, pabe);
#ifdef __clang__
#pragma clang diagnostic pop
#endif
}

static inline void mt_gs_set_def_alpha_env2(void *env, s32 pabe) {
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
    SCE__sceGsSetDefAlphaEnv2(env, pabe);
#ifdef __clang__
#pragma clang diagnostic pop
#endif
}

static inline void mt_gs_sync_v(s32 mode) {
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
    sceGsSyncV(mode);
#ifdef __clang__
#pragma clang diagnostic pop
#endif
}

#endif
