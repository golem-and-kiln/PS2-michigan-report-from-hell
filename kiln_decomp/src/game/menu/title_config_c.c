/* Font atlas GIF packet builder, glyph emitters, and field/menu state save-restore helpers. */

#include <stdlib.h>
#include <string.h>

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
#include "menu/title_config_c.h"

static void *tcfg_unpack_ptr(s32 raw) {
    u64 wide = (u64)(u32)raw;
    void *ptr = NULL;
    memcpy(&ptr, &wide, sizeof(ptr));
    return ptr;
}

static s32 tcfg_pack_ptr(const void *ptr) {
    u32 raw = 0U;
    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)raw;
}

static s32 title_cfg_emit_glyph(u8 glyph) {
    u32 idx = g_MenuGpState_011;
    u32 *buf_table = &g_MenuGpState_009;
    u8 *base = tcfg_unpack_ptr((s32)buf_table[g_RenderViewContext]);
    void *pkt_raw = base + (idx * 0x60U);
    MenuFontGlyphPacket *pkt = pkt_raw;
    u32 col = (u32)glyph & 0xFU;
    s32 row = ((s32)glyph & 0xF0) >> 4;
    f32 step = 0.03125f;
    f32 s0 = step * (f32)col;
    f32 s1 = s0 + step;
    f32 t0 = step * (f32)row;
    f32 t1 = t0 + step;
    u16 x0 = (u16)((g_DrawOriginX + 0x6C00) & 0xFFFF);
    u16 x1 = (u16)((g_DrawOriginX + 0x6D00) & 0xFFFF);
    s32 base_y = ((0x800 - ((s32)g_MathBuffer_001 >> 1)) << 4) + g_DrawOriginY;
    u16 y0 = (u16)(base_y & 0xFFFF);
    u16 y1 = (u16)((base_y + 0x80) & 0xFFFF);
    u32 rgba = (u32)g_DrawColorR | ((u32)g_DrawColorG << 8) |
               ((u32)g_DrawColorB << 16) | ((u32)g_DrawColorA << 24);
    s32 disp_addr = tcfg_pack_ptr(g_DisplayBufferState + (g_RenderViewContext * 0x400) + 0x3E0);

    pkt->s0 = s0;
    pkt->t0 = t0;
    pkt->rgba = rgba;
    pkt->q = 1.0f;
    pkt->xyz2_0 = (u64)x0 | ((u64)y0 << 16) | (MENU_FONT_XYZ_Z_MASK << 32);
    pkt->s1 = s1;
    pkt->t1 = t1;
    pkt->xyz2_1 = (u64)x1 | ((u64)y1 << 16) | (MENU_FONT_XYZ_Z_MASK << 32);

    Core_ProcessStep_076(disp_addr, tcfg_pack_ptr(pkt), 0);
    g_MenuGpState_011 = idx + 1U;
    g_DrawOriginX += 0x100;
    return 0;
}

static void title_cfg_restore_field_state(s32 work_addr) {
    if ((u32)(g_MenuState_015 + 3) < 3U) {
        Field_GetOrSetField_030(work_addr, 1);
        g_MenuState_019 = 0;
        g_MenuState_018 = 0;
        g_MenuState_017 = 0;
    } else {
        Field_GetOrSetField_030(work_addr, g_MenuState_015);
    }
}

s32 Menu_GetOrSetField_013(void *obj_a, s32 val_b) {
    MenuConfigObj *self = obj_a;
    self->cfg_opt_c_110 = val_b;
    return 0;
}

s32 Menu_GetOrSetField_014(void *obj_a, s32 val_b) {
    MenuConfigObj *self = obj_a;
    self->cfg_opt_b_10c = val_b;
    return 0;
}

void Menu_GetOrSetField_015(void *obj_a, s32 val_b) {
    MenuConfigObj *self = obj_a;
    self->cfg_opt_a_108 = val_b;
}

s32 Menu_GetOrSetField_016(s32 val_a, s32 val_b) {
    MenuStageWork *stage = tcfg_unpack_ptr(val_a);
    stage->stage_prop_26f78 = val_b;
    return 0;
}

s32 Menu_GetOrSetField_017(s32 val_a) {
    MenuStageWork *stage = tcfg_unpack_ptr(val_a);
    return stage->stage_prop_26f7c;
}

s32 Menu_ProcessStep_002(void) {
    s32 score_a = g_MenuState_017;
    s32 score_b = g_MenuState_018;
    s32 score_c = g_MenuState_019;
    s32 close_diff = (abs(score_a - score_b) < 500);
    s32 movie_id;

    if (score_b < score_a) {
        if (score_c < score_a) {
            movie_id = 0x13;
        } else {
            movie_id = (close_diff != 0) ? 0x15 : 0x14;
        }
    } else {
        if (score_c < score_b) {
            movie_id = 0x12;
        } else {
            movie_id = (close_diff != 0) ? 0x15 : 0x14;
        }
    }

    g_FieldGpState_006 = movie_id;
    return Menu_GetOrSetField_011(movie_id);
}

s32 Menu_ProcessStep_003(s32 val_a) {
    void *task_ptr = tcfg_unpack_ptr(val_a);
    void *range_raw = &g_MenuBuffer_018[8];
    MichFrameRange *font_range = range_raw;
    u32 entry_id = 0U;
    s32 fd;
    u32 entry_off;
    MenuFontTexHeader *tex_hdr;
    u32 *buf_table = &g_MenuGpState_009;
    u8 *tex_upload_base;
    u8 *flush_base;
    s32 ctx_idx;

    g_MenuGpState_011 = 0U;
    DrawOriginGlobals_SetSubpixelPos(0, 0);
    DrawColorGlobals_SetRgba(0x4AU, 0x4AU, 0x4AU, 0x80U);

    do {
        fd = Core_ProcessStep_063(g_MenuBuffer_013, 4, &entry_id, 1);
        if (fd < 0) {
            Core_ProcessStep_088(task_ptr, 0, 0, 0);
        }
    } while (fd < 0);

    while (Core_UpdateHelper_016(fd) == 0) {
        Core_ProcessStep_088(task_ptr, 0, 0, 0);
    }

    FrameRange_InitDefault(font_range, entry_id);
    while (Core_ProcessStep_052(font_range) < 0) {
        Core_ProcessStep_088(task_ptr, 0, 0, 0);
    }
    while (g_MenuState_014 != 2) {
        Core_ProcessStep_088(task_ptr, 0, 0, 0);
    }

    g_MenuGpState_009 = (u32)Boot_ProcessStep_008(0x6000);
    g_MenuGpState_010 = (u32)Boot_ProcessStep_008(0x6000);

    entry_off = Archive_GetEntryOffset(tcfg_unpack_ptr(g_MenuState_013), 0);
    tex_hdr = tcfg_unpack_ptr(Core_UpdateHelper_032(tcfg_unpack_ptr((s32)entry_off)));

    {
        void *raw_upload = g_MenuBuffer_019;
        void *raw_flush = g_MenuBuffer_020;
        tex_upload_base = raw_upload;
        flush_base = raw_flush;
    }

    for (ctx_idx = 0; ctx_idx < 2; ctx_idx++) {
        u8 *pkt_base = tcfg_unpack_ptr((s32)buf_table[ctx_idx]);
        void *flush_raw = flush_base + (ctx_idx * 0x30);
        MenuFontFlushPacket *flush_pkt = flush_raw;
        s32 glyph_idx;

        for (glyph_idx = 0; glyph_idx < 0x100; glyph_idx++) {
            void *pkt_raw = pkt_base + (glyph_idx * 0x60);
            MenuFontGlyphPacket *pkt = pkt_raw;
            u32 tbp0 = (u32)Core_GetOrSetField_028(tcfg_unpack_ptr((s32)entry_off));
            u64 tex0 = pkt->tex0_val;

            pkt->dma_tag = MENU_FONT_DMA_CNT_5;
            pkt->dma_pad = 0ULL;
            pkt->gif_tag = (MENU_FONT_GIF_TAG_HI << 32) | MENU_FONT_GIF_TAG_LO;
            pkt->gif_regs = MENU_FONT_GIF_REGS;
            pkt->tex0_reg_addr = MENU_FONT_TEX0_PRIM_DESC;

            tex0 = (tex0 & ~0x3FFFULL) | (u64)(tbp0 & 0x3FFFU);
            tex0 = (tex0 & ~(0x3FULL << 14)) | (0x14ULL << 14);
            tex0 = (tex0 & ~(0x3FULL << 20)) | (0x14ULL << 20);
            tex0 = (tex0 & ~(0xFULL << 26)) | (9ULL << 26);
            tex0 = (tex0 & ~(0xFULL << 30)) | (9ULL << 30);
            tex0 = (tex0 & ~(1ULL << 34)) | (1ULL << 34);
            tex0 = (tex0 & ~(3ULL << 35));
            tex0 = (tex0 & ~(0x3FFFULL << 37)) | ((tex_hdr->clut_addr & 0x3FFFULL) << 37);
            tex0 = (tex0 & ~(0xFULL << 51)) | ((u64)(g_AudioSystemState[0] & 0xF) << 51);
            tex0 = (tex0 & ~(1ULL << 55));
            tex0 = (tex0 & ~(0x1FULL << 56));
            tex0 = (tex0 & ~(7ULL << 61)) | (1ULL << 61);
            pkt->tex0_val = tex0;
        }

        Core_ProcessStep_080(tex_upload_base + (ctx_idx * 0x20), tcfg_unpack_ptr((s32)entry_off));

        flush_pkt->dma_tag = MENU_FONT_DMA_CNT_2;
        flush_pkt->dma_pad = 0ULL;
        flush_pkt->gif_tag = (MENU_FONT_FLUSH_TAG_HI << 32) | MENU_FONT_FLUSH_TAG_LO;
        flush_pkt->gif_regs = MENU_FONT_FLUSH_REGS;
        flush_pkt->texflush_reg = 0x3FULL;
    }

    return Boot_ProcessStep_009((s32)entry_id);
}

s32 Menu_UpdateHelper_003(void) {
    Boot_ProcessStep_009((s32)g_MenuGpState_009);
    Boot_ProcessStep_009((s32)g_MenuGpState_010);
    return Boot_ProcessStep_009(g_MenuState_013);
}

s32 Menu_UpdateHelper_004(void *obj_a) {
    const s8 *str = obj_a;

    while (*str != 0) {
        Menu_ProcessStep_005((s32)(u8)*str);
        str++;
    }
    return 0;
}

s32 Menu_UpdateHelper_005(void *obj_a) {
    const u8 *str = obj_a;

    while (*str != 0U) {
        Menu_ProcessStep_006((s32)*str);
        str++;
    }
    return 0;
}

s32 Menu_ProcessStep_004(void) {
    s32 ctx = g_RenderViewContext;
    s32 disp_addr = tcfg_pack_ptr(g_DisplayBufferState + (ctx * 0x400) + 0x3E0);

    Core_ProcessStep_076(disp_addr, tcfg_pack_ptr(g_MenuBuffer_020) + (ctx * 0x30), 0);
    Core_ProcessStep_077(disp_addr, tcfg_pack_ptr(g_MenuBuffer_019) + (ctx * 0x20), 0);
    g_MenuGpState_011 = 0U;
    return 0;
}

s32 Menu_ProcessStep_005(s32 val_a) {
    u8 ch = (u8)val_a;
    u8 glyph;

    if (g_MenuGpState_011 >= 0x100U) {
        return -1;
    }

    if (ch < 0x21U) {
        g_DrawOriginX += 0x140;
        return 0;
    }
    if (ch < 0x80U) {
        glyph = (u8)(ch - 0x20U);
    } else if (ch < 0xA1U) {
        g_DrawOriginX += 0x140;
        return 0;
    } else if (ch < 0xE0U) {
        glyph = (u8)(ch - 0x40U);
    } else {
        g_DrawOriginX += 0x140;
        return 0;
    }

    return title_cfg_emit_glyph(glyph);
}

s32 Menu_ProcessStep_006(s32 val_a) {
    u8 ch = (u8)val_a;

    if (g_MenuGpState_011 >= 0x100U) {
        return -1;
    }

    if (ch < 0x21U || ch >= 0xFFU) {
        g_DrawOriginX += 0x140;
        return 0;
    }

    return title_cfg_emit_glyph((u8)(ch - 0x20U));
}

s32 Menu_UpdateHelper_006(s32 val_a) {
    (void)val_a;
    g_MenuGpState_012 = 1U;
    AmbientGlobals_SetRgb(0U, 0U, 0U);
    /* TODO: game_protos.h declares Core_UpdateHelper_039(void); binary passes (Save_SaveDataFlow_002, 0, 1, val_a, 0). */
    return Core_UpdateHelper_039();
}

s32 Menu_GetOrSetField_018(void) {
    return (s32)g_MenuGpState_012;
}

s32 Menu_ProcessStep_007(s32 val_a) {
    s32 work_addr = tcfg_pack_ptr(g_MenuRenderWork);
    s32 status = Field_ProcessStep_028(work_addr);

    if (val_a != 0 && status != -3 && status != -2 && status != -1) {
        g_MenuState_016 = Menu_GetOrSetField_019(work_addr);
        g_MenuState_021 = Field_ProcessStep_026(work_addr);
        g_MenuState_022 = (u32)Menu_GetOrSetField_017(work_addr);
    }

    g_MenuState_015 = status;
    g_MenuState_023 = 0U;
    g_MenuGpState_007 = 0U;

    if (status == -3) {
        Menu_GetOrSetField_020();
        Input_UpdateHelper_009(tcfg_pack_ptr(g_MenuBuffer_022), &g_MenuState_015, 0x138);
    }

    return status;
}

s32 Menu_GetOrSetField_019(s32 val_a) {
    MenuStageWork *stage = tcfg_unpack_ptr(val_a);
    return stage->stage_prop_26f78;
}

s32 Menu_ProcessStep_008(s32 val_a, s32 val_b) {
    s32 work_addr = tcfg_pack_ptr(g_MenuRenderWork);

    Menu_UpdateHelper_007();
    Input_UpdateHelper_009(tcfg_pack_ptr(&g_MenuState_015), g_MenuBuffer_022, 0x138);

    if (val_a == 0) {
        s32 status = Field_ProcessStep_028(work_addr);
        if (status != -3 && status != -2 && status != -1) {
            title_cfg_restore_field_state(work_addr);
        } else if (val_b != 0) {
            title_cfg_restore_field_state(work_addr);
        }
    }

    Menu_GetOrSetField_015(g_MenuBuffer_010, 0);
    Menu_GetOrSetField_014(g_MenuBuffer_010, 0);
    Menu_GetOrSetField_013(g_MenuBuffer_010, 0);
    Menu_GetOrSetField_016(work_addr, g_MenuState_016);
    Field_GetOrSetField_013(work_addr, g_MenuState_021);
    Field_GetOrSetField_016(work_addr, (s32)g_MenuState_022);
    g_MenuState_023 = 0U;
    g_MenuGpState_007 = 0U;
    return Audio_SoundSystemDriver_003(tcfg_pack_ptr(g_MathFieldWork), (s32)(s8)g_AudioBuffer_020);
}

void Menu_GetOrSetField_020(void) {
    Input_UpdateHelper_009(tcfg_pack_ptr(g_MenuBuffer_021), &g_MenuBuffer_011, 0x4C);
}

s32 Menu_UpdateHelper_007(void) {
    Input_UpdateHelper_009(tcfg_pack_ptr(&g_MenuBuffer_011), g_MenuBuffer_021, 0x4C);
    return Audio_SoundSystemDriver_003(tcfg_pack_ptr(g_MathFieldWork), (s32)(s8)g_AudioBuffer_020);
}

s32 Menu_UpdateHelper_008(void) {
    if (g_MenuState_020 < 3) {
        g_MenuState_020++;
    }
    return 0;
}

s32 Menu_GetOrSetField_021(s32 val_a) {
    return (g_MenuState_020 >= val_a) ? 1 : 0;
}

s32 Menu_GetOrSetField_022(void) {
    g_MenuGpState_013 = 1U;
    return 1;
}
