#ifndef MENU_TITLE_CONFIG_C_H
#define MENU_TITLE_CONFIG_C_H

#include "common.h"

#define MENU_FONT_GIF_TAG_LO     0x8001ULL
#define MENU_FONT_GIF_TAG_HI     0x74000000ULL
#define MENU_FONT_GIF_REGS       0xF5251270ULL
#define MENU_FONT_DMA_CNT_5      0x20000005ULL
#define MENU_FONT_DMA_CNT_2      0x20000002ULL
#define MENU_FONT_FLUSH_TAG_LO   0x8001ULL
#define MENU_FONT_FLUSH_TAG_HI   0x10000000ULL
#define MENU_FONT_FLUSH_REGS     0xFFFFFFFFFFFFFFFEULL
#define MENU_FONT_TEX0_PRIM_DESC 0x256ULL
#define MENU_FONT_XYZ_Z_MASK     0xFFFFFFF8ULL
#define MENU_FONT_Q_ONE_BITS     0x3F800000U

typedef struct MenuConfigObj {
    u8 reserved_00[0x108];
    s32 cfg_opt_a_108;
    s32 cfg_opt_b_10c;
    s32 cfg_opt_c_110;
} MenuConfigObj;

typedef struct MenuStageWork {
    u8 reserved_00[0x26F78];
    s32 stage_prop_26f78;
    s32 stage_prop_26f7c;
} MenuStageWork;

typedef struct MenuFontTexHeader {
    u8 reserved_00[0x10];
    u64 clut_addr;
} MenuFontTexHeader;

typedef struct MenuFontGlyphPacket {
    u64 dma_tag;
    u64 dma_pad;
    u64 gif_tag;
    u64 gif_regs;
    u64 tex0_reg_addr;
    u64 tex0_val;
    f32 s0;
    f32 t0;
    u32 rgba;
    f32 q;
    u64 xyz2_0;
    f32 s1;
    f32 t1;
    u64 xyz2_1;
    u64 pad_58;
} MenuFontGlyphPacket;

typedef struct MenuFontFlushPacket {
    u64 dma_tag;
    u64 dma_pad;
    u64 gif_tag;
    u64 gif_regs;
    u64 reserved_20;
    u64 texflush_reg;
} MenuFontFlushPacket;

#endif /* MENU_TITLE_CONFIG_C_H */
