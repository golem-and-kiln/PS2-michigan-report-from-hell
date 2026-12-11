#ifndef MENU_OPTION_SLIDERS_H
#define MENU_OPTION_SLIDERS_H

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

#define OS_DMA_CNT_2            0x20000002ULL
#define OS_DMA_CNT_3            0x20000003ULL
#define OS_DMA_CNT_5            0x20000005ULL

#define OS_GIF_TAG_FLUSH        0x1000000000008001ULL
#define OS_GIF_TAG_FADE         0x4400000000008001ULL
#define OS_GIF_TAG_SPRITE       0x7400000000008001ULL

#define OS_GIF_REGS_FLUSH       0xFFFFFFFFFFFFFFFEULL
#define OS_GIF_REGS_FADE        0x00000000FFFF5510ULL
#define OS_GIF_REGS_SPRITE      0x00000000F5251270ULL

#define OS_PRIM_FADE            0x246ULL
#define OS_PRIM_SPRITE          0x256ULL
#define OS_TEXFLUSH_VAL         0x3FULL

#define OS_RGBA_WHITE           0x00808080U
#define OS_RGBA_ALPHA_SHIFT     24
#define OS_XYZ_Z_HIGH           0xFFFF000000000000ULL

#define OS_TEX0_TBW_SHIFT       14
#define OS_TEX0_TBW_VAL         0x14ULL
#define OS_TEX0_PSM_SHIFT       20
#define OS_TEX0_TW_SHIFT        26
#define OS_TEX0_TH_SHIFT        30
#define OS_TEX0_TCC_BIT         (1ULL << 34)
#define OS_TEX0_CBP_SHIFT       37
#define OS_TEX0_CPSM_SHIFT      51
#define OS_TEX0_CLD_BIT         (1ULL << 61)

#define OS_PAD_FACE_MASK        0xF0U
#define OS_FADE_ALPHA_MAX       0x80U
#define OS_FADE_ALPHA_STEP      2U
#define OS_UNLOCK_COUNT         15

#define OS_FLAG_CLEAR_ACTIVE    (1U << 0)
#define OS_FLAG_ANN_SWIM        (1U << 1)
#define OS_FLAG_CARLY_SWIM      (1U << 2)
#define OS_FLAG_CARLY_COSTUME   (1U << 3)
#define OS_FLAG_STAGE1_SWIM     (1U << 4)
#define OS_FLAG_JUSTIN_COSTUME  (1U << 5)
#define OS_FLAG_JUSTIN_SWIM     (1U << 6)
#define OS_FLAG_PAULA_COSTUME   (1U << 7)
#define OS_FLAG_PAULA_SWIM      (1U << 8)
#define OS_FLAG_MARK_SWIM       (1U << 9)
#define OS_FLAG_HOPPERMAN       (1U << 12)
#define OS_FLAG_SECRET_ANY      (1U << 15)
#define OS_FLAG_ANN_SECRET      (1U << 19)
#define OS_FLAG_CARLY_SECRET    (1U << 20)
#define OS_FLAG_JUSTIN_SECRET   (1U << 21)
#define OS_FLAG_PAULA_SECRET    (1U << 22)

typedef struct OsTexHeader {
    u8 prefix_00[0x08];
    u32 dims_08;
    u32 psm_0c;
} OsTexHeader;

typedef struct OsClutHeader {
    u8 prefix_00[0x10];
    u64 cbp_10;
} OsClutHeader;

typedef struct OsSpritePacket {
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
} OsSpritePacket;

typedef struct OsFlushPacket {
    u64 dma_tag;
    u64 dma_pad;
    u64 gif_tag;
    u64 gif_regs;
    u64 reserved_20;
    u64 texflush;
} OsFlushPacket;

typedef struct OsRankBanner {
    OsSpritePacket views[2];
    OsFlushPacket flushes[2];
} OsRankBanner;

typedef struct OsFadePacket {
    u64 dma_tag;
    u64 dma_pad;
    u64 gif_tag;
    u64 gif_regs;
    u64 prim;
    u32 rgba;
    f32 q;
    u64 xyz0;
    u64 xyz1;
} OsFadePacket;

typedef struct OsDisplayContext {
    u8 prefix_00[0xF80];
    u32 main_head;
    u8 mid_f84[0x5C];
    u32 overlay_head;
    u8 tail_fe4[0x1C];
} OsDisplayContext;

typedef struct OsMenuBufferState {
    u8 loader_000[0x190];
    MichFrameRange results_range;
    u8 gap_1a0[0x190];
    u8 tex_upload_a[0x20];
    u8 tex_upload_b[0x20];
    u8 tex_upload_c[0x20];
} OsMenuBufferState;

typedef struct OsPadOverlay {
    u8 prefix_00[0x132];
    u16 btn_hold_a;
    u8 tail_134[0x3C];
} OsPadOverlay;

STATIC_ASSERT(sizeof(OsSpritePacket) == 0x60, "OsSpritePacket size mismatch");
STATIC_ASSERT(sizeof(OsFlushPacket) == 0x30, "OsFlushPacket size mismatch");
STATIC_ASSERT(sizeof(OsRankBanner) == 0x120, "OsRankBanner size mismatch");
STATIC_ASSERT(sizeof(OsFadePacket) == 0x40, "OsFadePacket size mismatch");
STATIC_ASSERT(sizeof(OsDisplayContext) == 0x1000, "OsDisplayContext size mismatch");
STATIC_ASSERT(offsetof(OsMenuBufferState, results_range) == 0x190, "OsMenuBufferState results_range offset");
STATIC_ASSERT(offsetof(OsMenuBufferState, tex_upload_a) == 0x330, "OsMenuBufferState tex_upload_a offset");
STATIC_ASSERT(offsetof(OsMenuBufferState, tex_upload_b) == 0x350, "OsMenuBufferState tex_upload_b offset");
STATIC_ASSERT(offsetof(OsMenuBufferState, tex_upload_c) == 0x370, "OsMenuBufferState tex_upload_c offset");
STATIC_ASSERT(offsetof(OsPadOverlay, btn_hold_a) == 0x132, "OsPadOverlay btn_hold_a offset");

static inline s32 os_pack_ptr(const void *ptr) {
    u64 raw = 0ULL;
    memcpy(&raw, &ptr, sizeof(ptr));
    return (s32)(u32)raw;
}

static inline void *os_unpack_ptr(s32 addr) {
    void *ptr = NULL;
    u64 raw = (u64)(u32)addr;
    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static inline void os_flush_cache(s32 mode) {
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
