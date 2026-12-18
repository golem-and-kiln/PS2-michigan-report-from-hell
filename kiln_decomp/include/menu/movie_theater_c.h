#ifndef MENU_MOVIE_THEATER_C_H
#define MENU_MOVIE_THEATER_C_H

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

#define MTC_DMA_CNT_2             0x20000002ULL
#define MTC_DMA_CNT_5             0x20000005ULL
#define MTC_DMA_CNT_8             0x20000008ULL
#define MTC_GIF_TAG_FLUSH         0x1000000000008001ULL
#define MTC_GIF_TAG_SPRITE        0x7400000000008001ULL
#define MTC_GIF_TAG_BACKDROP      0xE400000000008001ULL
#define MTC_GIF_REGS_FLUSH        0xFFFFFFFFFFFFFFFEULL
#define MTC_GIF_REGS_SPRITE       0x00000000F5251270ULL
#define MTC_GIF_REGS_BACKDROP     0xFF51251251251270ULL
#define MTC_PRIM_FAN              0x255ULL
#define MTC_PRIM_SPRITE           0x256ULL
#define MTC_TEXFLUSH_VAL          0x3FULL
#define MTC_RGBA_WHITE            0x80808080U
#define MTC_XYZ_Z_HIGH            0xFFFF000000000000ULL
#define MTC_TEX0_TBW_SHIFT        14
#define MTC_TEX0_TBW_VAL          0x14ULL
#define MTC_TEX0_PSM_SHIFT        20
#define MTC_TEX0_TW_SHIFT         26
#define MTC_TEX0_TH_SHIFT         30
#define MTC_TEX0_TCC_BIT          (1ULL << 34)
#define MTC_TEX0_CBP_SHIFT        37
#define MTC_TEX0_CPSM_SHIFT       51
#define MTC_TEX0_CLD_BIT          (1ULL << 61)

typedef struct MtcTexDims {
    s16 w;
    s16 h;
} MtcTexDims;

typedef struct MtcTexHeader {
    u8 prefix_00[0x08];
    u32 dims_08;
    u32 psm_0c;
} MtcTexHeader;

typedef struct MtcClutHeader {
    u8 prefix_00[0x10];
    u64 cbp_10;
} MtcClutHeader;

typedef struct MtcSpritePacket {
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
} MtcSpritePacket;

typedef struct MtcFlushPacket {
    u64 dma_tag;
    u64 dma_pad;
    u64 gif_tag;
    u64 gif_regs;
    u64 reserved_20;
    u64 texflush;
} MtcFlushPacket;

typedef struct MtcSpriteItem {
    MtcSpritePacket views[2];
    u8 tex_upload[2][0x20];
    MtcFlushPacket flushes[2];
} MtcSpriteItem;

typedef struct MtcBackdropView {
    u64 dma_tag;
    u64 dma_pad;
    u64 gif_tag;
    u64 gif_regs;
    u64 prim;
    u64 tex0;
    f32 s0;
    f32 t0;
    u32 rgba0;
    f32 q0;
    u64 xyz0;
    f32 s1;
    f32 t1;
    u32 rgba1;
    f32 q1;
    u64 xyz1;
    f32 s2;
    f32 t2;
    u32 rgba2;
    f32 q2;
    u64 xyz2;
    f32 s3;
    f32 t3;
    u32 rgba3;
    f32 q3;
    u64 xyz3;
} MtcBackdropView;

typedef struct MtcBackdropBuffer {
    MtcBackdropView views[2];
    u8 tex_upload[2][0x20];
    MtcFlushPacket flushes[2];
} MtcBackdropBuffer;

STATIC_ASSERT(sizeof(MtcSpritePacket) == 0x60, "MtcSpritePacket size mismatch");
STATIC_ASSERT(sizeof(MtcFlushPacket) == 0x30, "MtcFlushPacket size mismatch");
STATIC_ASSERT(sizeof(MtcSpriteItem) == 0x160, "MtcSpriteItem size mismatch");
STATIC_ASSERT(sizeof(MtcBackdropView) == 0x90, "MtcBackdropView size mismatch");
STATIC_ASSERT(sizeof(MtcBackdropBuffer) == 0x1C0, "MtcBackdropBuffer size mismatch");

static inline void *mtc_unpack_addr(s32 addr_val) {
    void *ptr = NULL;
    uintptr_t raw = (uintptr_t)(u32)addr_val;
    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static inline s32 mtc_pack_addr(const void *ptr) {
    uintptr_t raw = 0;
    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)(u32)raw;
}

#endif /* MENU_MOVIE_THEATER_C_H */
