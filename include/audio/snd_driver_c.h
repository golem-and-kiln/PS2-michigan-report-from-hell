#ifndef AUDIO_SND_DRIVER_C_H
#define AUDIO_SND_DRIVER_C_H

#include "common.h"

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#include "sdk/ee_sdk.h"
#pragma clang diagnostic pop

#define SND_GIF_PRIM_MASK        (0x7FFULL << 47)
#define SND_GIF_NLOOP_MASK       0x7FFFULL
#define SND_GIF_NREG_SHIFT       60
#define SND_GIF_PRE_BIT          (1ULL << 46)
#define SND_GIF_EOP_BIT          (1ULL << 15)

#define SND_DMA_CNT_QUAD_ID      0x20000000ULL
#define SND_GS_ADC_DISABLE_BIT   0x8000U

#define SND_SCREEN_OFFSET_X      0x6C00
#define SND_SCREEN_OFFSET_Y      0x1000
#define SND_SCREEN_DEFAULT_W     0x280
#define SND_SCREEN_DEFAULT_H     0xE0

typedef struct MichSndBlendRegCtx {
    u8 header_data[0x20];
    u64 alpha_reg;
    u8 middle_data[0x28];
    u64 tex_flag_reg;
    u8 tail_data[0x08];
} MichSndBlendRegCtx;

typedef struct MichSndBlendPair {
    MichSndBlendRegCtx ctx[2];
} MichSndBlendPair;

typedef struct MichSndStateRegCtx {
    u8 prefix_data[0x20];
    u64 state_reg;
    u8 suffix_data[0x08];
} MichSndStateRegCtx;

typedef struct MichSndStatePair {
    MichSndStateRegCtx ctx[2];
} MichSndStatePair;

typedef struct MichSndTriStripPool {
    s32 raw_buf[2];
    s32 aligned_buf[2];
    s32 reserved_10;
    s32 prim_count;
} MichSndTriStripPool;

typedef struct MichSndQuadPool {
    s32 raw_buf[2];
    s32 aligned_buf[2];
    s32 prim_count;
} MichSndQuadPool;

typedef struct MichSndDmaPacketHeader {
    u64 dma_tag;
    u64 dma_reserved;
    u64 gif_lo;
    u64 gif_hi;
} MichSndDmaPacketHeader;

typedef struct MichSndVertSt {
    f32 s;
    f32 t;
    f32 q;
    u32 reserved_0c;
} MichSndVertSt;

typedef struct MichSndVertRgba {
    u32 r;
    u32 g;
    u32 b;
    u32 a;
} MichSndVertRgba;

typedef struct MichSndVertXyzf {
    s16 x;
    u16 reserved_02;
    s16 y;
    u16 reserved_06;
    u32 z;
    u32 f;
} MichSndVertXyzf;

typedef struct MichSndTriVertex {
    MichSndVertSt st;
    MichSndVertRgba rgba;
    MichSndVertXyzf xyzf;
} MichSndTriVertex;

typedef struct MichSndTriStripPrim {
    MichSndTriVertex verts[3];
} MichSndTriStripPrim;

typedef struct MichSndQuadPrim {
    MichSndVertSt st0;
    MichSndVertRgba rgba0;
    MichSndVertXyzf xyzf0;
    MichSndVertSt st1;
    MichSndVertXyzf xyzf1;
} MichSndQuadPrim;

typedef struct MichSndTintQuadCtx {
    u64 dma_tag;
    u64 dma_reserved;
    u64 gif_lo;
    u64 gif_hi;
    u8 reg_block_20[0x10];
    MichSndVertSt st0;
    MichSndVertRgba rgba;
    MichSndVertXyzf xyzf0;
    MichSndVertSt st1;
    MichSndVertXyzf xyzf1;
} MichSndTintQuadCtx;

typedef struct MichSndTintFadeState {
    MichSndTintQuadCtx quad_ctx[2];
    MichSndStatePair env_state_a;
    MichSndStatePair env_state_b;
    MichSndBlendPair blend_state;
    u32 reserved_280;
    f32 alpha_step;
    f32 cur_alpha_f;
    u8 target_alpha;
    s8 fade_dir;
    u8 color_red;
    u8 color_green;
    u8 color_blue;
    u8 reserved_291[3];
} MichSndTintFadeState;

STATIC_ASSERT(offsetof(MichSndBlendRegCtx, alpha_reg) == 0x20, "MichSndBlendRegCtx alpha_reg mismatch");
STATIC_ASSERT(offsetof(MichSndBlendRegCtx, tex_flag_reg) == 0x50, "MichSndBlendRegCtx tex_flag_reg mismatch");
STATIC_ASSERT(sizeof(MichSndBlendRegCtx) == 0x60, "MichSndBlendRegCtx size mismatch");
STATIC_ASSERT(sizeof(MichSndBlendPair) == 0xC0, "MichSndBlendPair size mismatch");
STATIC_ASSERT(offsetof(MichSndStateRegCtx, state_reg) == 0x20, "MichSndStateRegCtx state_reg mismatch");
STATIC_ASSERT(sizeof(MichSndStateRegCtx) == 0x30, "MichSndStateRegCtx size mismatch");
STATIC_ASSERT(sizeof(MichSndStatePair) == 0x60, "MichSndStatePair size mismatch");
STATIC_ASSERT(offsetof(MichSndTriStripPool, prim_count) == 0x14, "MichSndTriStripPool prim_count mismatch");
STATIC_ASSERT(offsetof(MichSndQuadPool, prim_count) == 0x10, "MichSndQuadPool prim_count mismatch");
STATIC_ASSERT(sizeof(MichSndTriStripPrim) == 0x90, "MichSndTriStripPrim size mismatch");
STATIC_ASSERT(sizeof(MichSndQuadPrim) == 0x50, "MichSndQuadPrim size mismatch");
STATIC_ASSERT(sizeof(MichSndTintQuadCtx) == 0x80, "MichSndTintQuadCtx size mismatch");
STATIC_ASSERT(offsetof(MichSndTintFadeState, alpha_step) == 0x284, "MichSndTintFadeState alpha_step mismatch");
STATIC_ASSERT(offsetof(MichSndTintFadeState, cur_alpha_f) == 0x288, "MichSndTintFadeState cur_alpha_f mismatch");
STATIC_ASSERT(offsetof(MichSndTintFadeState, target_alpha) == 0x28C, "MichSndTintFadeState target_alpha mismatch");
STATIC_ASSERT(offsetof(MichSndTintFadeState, fade_dir) == 0x28D, "MichSndTintFadeState fade_dir mismatch");
STATIC_ASSERT(offsetof(MichSndTintFadeState, color_red) == 0x28E, "MichSndTintFadeState color_red mismatch");
STATIC_ASSERT(offsetof(MichSndTintFadeState, color_green) == 0x28F, "MichSndTintFadeState color_green mismatch");
STATIC_ASSERT(offsetof(MichSndTintFadeState, color_blue) == 0x290, "MichSndTintFadeState color_blue mismatch");

#endif /* AUDIO_SND_DRIVER_C_H */
