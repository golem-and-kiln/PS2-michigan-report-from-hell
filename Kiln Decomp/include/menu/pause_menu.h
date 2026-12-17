#ifndef MENU_PAUSE_MENU_H
#define MENU_PAUSE_MENU_H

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

#define PM_DMA_CNT_2            0x20000002ULL
#define PM_DMA_CNT_3            0x20000003ULL
#define PM_DMA_CNT_5            0x20000005ULL

#define PM_GIF_TAG_FLUSH        0x1000000000008001ULL
#define PM_GIF_TAG_FADE         0x4400000000008001ULL
#define PM_GIF_TAG_SPRITE       0x7400000000008001ULL

#define PM_GIF_REGS_FLUSH       0xFFFFFFFFFFFFFFFEULL
#define PM_GIF_REGS_FADE        0x00000000FFFF5510ULL
#define PM_GIF_REGS_SPRITE      0x00000000F5251270ULL

#define PM_PRIM_FADE            0x246ULL
#define PM_PRIM_SPRITE          0x256ULL
#define PM_TEXFLUSH_VAL         0x3FULL

#define PM_RGBA_WHITE           0x80808080U
#define PM_XYZ_Z_HIGH           0xFFFF000000000000ULL

#define PM_TEX0_TBW_SHIFT       14
#define PM_TEX0_TBW_VAL         0x14ULL
#define PM_TEX0_PSM_SHIFT       20
#define PM_TEX0_TW_SHIFT        26
#define PM_TEX0_TH_SHIFT        30
#define PM_TEX0_TCC_BIT         (1ULL << 34)
#define PM_TEX0_CBP_SHIFT       37
#define PM_TEX0_CPSM_SHIFT      51
#define PM_TEX0_CLD_BIT         (1ULL << 61)

#define PM_PAD_DPAD_UP          0x1000U
#define PM_PAD_DPAD_RIGHT       0x2000U
#define PM_PAD_DPAD_DOWN        0x4000U
#define PM_PAD_DPAD_LEFT        0x8000U

#define PM_FADE_ALPHA_MAX       0x80U
#define PM_FADE_ALPHA_STEP      4U

#define PM_FLAG_SPECIAL_UNLOCKED    (1U << 0)
#define PM_FLAG_ANN_COSTUME         (1U << 1)
#define PM_FLAG_ANN_SWIM            (1U << 2)
#define PM_FLAG_CARLY_COSTUME       (1U << 3)
#define PM_FLAG_CARLY_SWIM          (1U << 4)
#define PM_FLAG_JUSTIN_COSTUME      (1U << 5)
#define PM_FLAG_JUSTIN_SWIM         (1U << 6)
#define PM_FLAG_PAULA_COSTUME       (1U << 7)
#define PM_FLAG_PAULA_SWIM          (1U << 8)
#define PM_FLAG_MARK_SWIM           (1U << 9)
#define PM_FLAG_BRISCO_HOPPER       (1U << 12)
#define PM_FLAG_SECRET_UNLOCKED     (1U << 15)
#define PM_FLAG_MOVIE_THEATER       (1U << 17)
#define PM_FLAG_ANN_SECRET          (1U << 19)
#define PM_FLAG_CARLY_SECRET        (1U << 20)
#define PM_FLAG_JUSTIN_SECRET       (1U << 21)
#define PM_FLAG_PAULA_SECRET        (1U << 22)

typedef struct PmMainMenuEntry {
    const char *label;
    s16 x;
    s16 y;
} PmMainMenuEntry;

typedef struct PmSpecialSlotEntry {
    const char *opt[3];
    const char *label;
} PmSpecialSlotEntry;

typedef struct PmTexHeader {
    u8 prefix_00[0x08];
    u32 dims_08;
    u32 psm_0c;
} PmTexHeader;

typedef struct PmClutHeader {
    u8 prefix_00[0x10];
    u64 cbp_10;
} PmClutHeader;

typedef struct PmSpritePacket {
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
} PmSpritePacket;

typedef struct PmFlushPacket {
    u64 dma_tag;
    u64 dma_pad;
    u64 gif_tag;
    u64 gif_regs;
    u64 reserved_20;
    u64 texflush;
} PmFlushPacket;

typedef struct PmPanelSprite {
    PmSpritePacket views[2];
    u8 tex_upload[2][0x20];
    PmFlushPacket flushes[2];
} PmPanelSprite;

typedef struct PmFadePacket {
    u64 dma_tag;
    u64 dma_pad;
    u64 gif_tag;
    u64 gif_regs;
    u64 prim;
    u32 rgba;
    f32 q;
    u64 xyz0;
    u64 xyz1;
} PmFadePacket;

typedef struct PmDisplayContext {
    u8 prefix_00[0xFC0];
    u32 panel_head;
    u8 mid_fc4[0x1C];
    u32 overlay_head;
    u8 tail_fe4[0x1C];
} PmDisplayContext;

typedef struct PmMenuBufferState {
    u8 loader_000[0x190];
    MichFrameRange panel_range;
    u8 tail_1a0[0x10];
} PmMenuBufferState;

typedef struct PmPadOverlay {
    u8 prefix_00[0x132];
    u16 btn_hold_a;
    u16 btn_trig_a;
    u8 gap_136[0x0C];
    u16 btn_hold_b;
    u16 btn_trig_b;
    u8 tail_146[0x2A];
} PmPadOverlay;

STATIC_ASSERT(sizeof(PmSpritePacket) == 0x60, "PmSpritePacket size mismatch");
STATIC_ASSERT(sizeof(PmFlushPacket) == 0x30, "PmFlushPacket size mismatch");
STATIC_ASSERT(sizeof(PmPanelSprite) == 0x160, "PmPanelSprite size mismatch");
STATIC_ASSERT(sizeof(PmFadePacket) == 0x40, "PmFadePacket size mismatch");
STATIC_ASSERT(sizeof(PmDisplayContext) == 0x1000, "PmDisplayContext size mismatch");
STATIC_ASSERT(offsetof(PmMenuBufferState, panel_range) == 0x190, "PmMenuBufferState panel_range offset");
STATIC_ASSERT(offsetof(PmPadOverlay, btn_hold_a) == 0x132, "PmPadOverlay btn_hold_a offset");
STATIC_ASSERT(offsetof(PmPadOverlay, btn_trig_a) == 0x134, "PmPadOverlay btn_trig_a offset");
STATIC_ASSERT(offsetof(PmPadOverlay, btn_hold_b) == 0x142, "PmPadOverlay btn_hold_b offset");
STATIC_ASSERT(offsetof(PmPadOverlay, btn_trig_b) == 0x144, "PmPadOverlay btn_trig_b offset");

static inline s32 pm_pack_ptr(const void *ptr) {
    u64 raw = 0ULL;
    memcpy(&raw, &ptr, sizeof(ptr));
    return (s32)(u32)raw;
}

static inline void *pm_unpack_ptr(s32 addr) {
    void *ptr = NULL;
    u64 raw = (u64)(u32)addr;
    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static inline void pm_flush_cache(s32 mode) {
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
    FlushCache(mode);
#ifdef __clang__
#pragma clang diagnostic pop
#endif
}

#endif
