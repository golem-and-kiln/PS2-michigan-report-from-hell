/* Configuration menu loop with camera, vibration, sound, special unlocks, and save/load dispatch. */

#include <stdio.h>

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
#include "menu/pause_menu.h"

static const char *const k_PmYoshiBinPaths[4] = {
    "YOSHI\\YOSHI_E.BIN",
    "YOSHI\\YOSHI_F.BIN",
    "YOSHI\\YOSHI_I.BIN",
    "YOSHI\\YOSHI_S.BIN",
};

static const PmMainMenuEntry k_PmMainEntries[4][7] = {
    {
        { "Camera Controls", 0x40, 0x28 },
        { "Vibration",       0x40, 0x34 },
        { "Sound",           0x40, 0x40 },
        { "Special",         0x40, 0x54 },
        { "Save/Load",       0x40, 0x68 },
        { "Default",         0x40, 0x74 },
        { "Exit",            0x40, 0x80 },
    },
    {
        { "Commandes cam\xE9""ra", 0x40, 0x28 },
        { "Vibration",           0x40, 0x34 },
        { "Audio",               0x40, 0x40 },
        { "SP\xC9""CIAL",        0x40, 0x54 },
        { "Sauv./Char.",         0x40, 0x68 },
        { "D\xE9""faut",         0x40, 0x74 },
        { "Sortie",              0x40, 0x80 },
    },
    {
        { "Controlli telecamera", 0x30, 0x28 },
        { "Vibrazione",           0x30, 0x34 },
        { "Audio",                0x30, 0x40 },
        { "SPECIALE",             0x30, 0x54 },
        { "Salva/Carica",         0x30, 0x68 },
        { "Predefinito",          0x30, 0x74 },
        { "Uscita",               0x30, 0x80 },
    },
    {
        { "Controles de la c\xE1""mara", 0x20, 0x28 },
        { "Vibraci\xF3""n ",               0x20, 0x34 },
        { "Sonido",                      0x20, 0x40 },
        { "ESPECIAL",                    0x20, 0x54 },
        { "Guardar/Cargar.",             0x20, 0x68 },
        { "Original ",                   0x20, 0x74 },
        { "Uscita",                      0x20, 0x80 },
    },
};

static const PmSpecialSlotEntry k_PmSpecialSlots[4][8] = {
    {
        { { "Default", "Costume", "Swimsuit" }, "Ann" },
        { { "Default", "Costume", "Swimsuit" }, "Carly" },
        { { "Default", "Costume", "Swimsuit" }, "Justine" },
        { { "Default", "Costume", "Swimsuit" }, "Paula" },
        { { "Default", "Swimsuit", "" },        "Mark" },
        { { "Default", "HOPPER MAN", "" },      "Brisco" },
        { { "-", "-", "" },                     "Secret" },
        { { "Enter", "Enter", "" },             "Movie Theater" },
    },
    {
        { { "D\xE9""faut", "Costume", "Maillot de bain" }, "Ann" },
        { { "D\xE9""faut", "Costume", "Maillot de bain" }, "Carly" },
        { { "D\xE9""faut", "Costume", "Maillot de bain" }, "Justine" },
        { { "D\xE9""faut", "Costume", "Maillot de bain" }, "Paula" },
        { { "D\xE9""faut", "Maillot de bain", "" },        "Mark" },
        { { "D\xE9""faut", "HOPPER MAN", "" },             "Brisco" },
        { { "-", "-", "" },                                "Secreto" },
        { { "Enter", "Enter", "" },                        "Th\xE9\xE1""tre De Film" },
    },
    {
        { { "Predefinito", "Costume", "Swimsuit" }, "Ann" },
        { { "Predefinito", "Costume", "Swimsuit" }, "Carly" },
        { { "Predefinito", "Costume", "Swimsuit" }, "Justine" },
        { { "Predefinito", "Costume", "Swimsuit" }, "Paula" },
        { { "Predefinito", "Swimsuit", "" },        "Mark" },
        { { "Predefinito", "HOPPER MAN", "" },      "Brisco" },
        { { "-", "-", "" },                         "Segreto" },
        { { "Enter", "Enter", "" },                 "Teatro di film" },
    },
    {
        { { "Original ", "Traje", "Swimsuit" }, "Ann" },
        { { "Original ", "Traje", "Swimsuit" }, "Carly" },
        { { "Original ", "Traje", "Swimsuit" }, "Justine" },
        { { "Original ", "Traje", "Swimsuit" }, "Paula" },
        { { "Original ", "Swimsuit", "" },      "Mark" },
        { { "Original ", "HOPPER MAN", "" },    "Brisco" },
        { { "-", "-", "" },                     "Segreto" },
        { { "Enter", "Enter", "" },             "Teatro De la Pel\xED""cula" },
    },
};

static const s16 k_PmSpecialSlotY[8] = {
    0x30, 0x38, 0x40, 0x48, 0x50, 0x58, 0x70, 0x80,
};

static const s32 k_PmSlotCharacterIds[6] = { 0, 1, 3, 5, 4, 6 };

static void pm_draw_text4(const char *str) {
    char buf[64];

    strcpy(buf, str);
    Menu_UpdateHelper_004(buf);
}

static void pm_draw_text5(const char *str) {
    char buf[64];

    strcpy(buf, str);
    Menu_UpdateHelper_005(buf);
}

static void pm_play_se(s32 se_id) {
    MichRectConfig rect;

    ViewportRect_InitDefault(&rect);
    rect.origin_x = 0x4E;
    rect.origin_y = se_id;
    Audio_ProcessStep_007(pm_pack_ptr(&rect));
}

static u64 pm_pack_xyz(s32 x, s32 y) {
    u64 lo = (u64)(u16)x | ((u64)(u16)y << 16);
    return lo | PM_XYZ_Z_HIGH;
}

static void pm_init_fade_packets(PmFadePacket *fade_pkts) {
    s32 ctx;

    for (ctx = 0; ctx < 2; ctx++) {
        PmFadePacket *pkt = &fade_pkts[ctx];

        pkt->dma_tag = PM_DMA_CNT_3;
        pkt->dma_pad = 0ULL;
        pkt->gif_tag = PM_GIF_TAG_FADE;
        pkt->gif_regs = PM_GIF_REGS_FADE;
        pkt->prim = PM_PRIM_FADE;
        pkt->xyz0 = pm_pack_xyz(0x6C00, 0x7900);
        pkt->xyz1 = pm_pack_xyz(0x9400, 0x8700);
        pkt->rgba = 0U;
        pkt->q = 1.0f;
    }
}

static void pm_init_panel_sprite(PmPanelSprite *panel) {
    void *raw_arch = pm_unpack_ptr(g_MenuState_009);
    u32 entry_off = Archive_GetEntryOffset(raw_arch, 1);
    void *raw_tex = pm_unpack_ptr((s32)entry_off);
    PmTexHeader *tex_hdr = raw_tex;
    s32 clut_addr = Core_UpdateHelper_032(raw_tex);
    void *raw_clut = pm_unpack_ptr(clut_addr);
    PmClutHeader *clut_hdr = raw_clut;
    u64 tw = (u64)((tex_hdr->dims_08 >> 16) & 0x0FU);
    u64 th = (u64)((tex_hdr->dims_08 >> 24) & 0x0FU);
    f32 tex_w = (f32)(1U << tw);
    f32 tex_h = (f32)(1U << th);
    u64 tbp = (u64)(u32)Core_GetOrSetField_028(raw_tex) & 0x3FFFULL;
    u64 cbp = (u64)(u32)(clut_hdr->cbp_10) & 0x3FFFULL;
    u64 psm = (u64)(tex_hdr->psm_0c & 0x3FU);
    u64 cpsm = (u64)((u32)g_MathBuffer_001 & 0x0FU);
    u64 tex0 = 0ULL;
    s32 ctx;

    tex0 |= tbp;
    tex0 |= (PM_TEX0_TBW_VAL << PM_TEX0_TBW_SHIFT);
    tex0 |= (psm << PM_TEX0_PSM_SHIFT);
    tex0 |= (tw << PM_TEX0_TW_SHIFT);
    tex0 |= (th << PM_TEX0_TH_SHIFT);
    tex0 |= PM_TEX0_TCC_BIT;
    tex0 |= (cbp << PM_TEX0_CBP_SHIFT);
    tex0 |= (cpsm << PM_TEX0_CPSM_SHIFT);
    tex0 |= PM_TEX0_CLD_BIT;

    for (ctx = 0; ctx < 2; ctx++) {
        PmSpritePacket *pkt = &panel->views[ctx];
        PmFlushPacket *flush = &panel->flushes[ctx];

        Core_ProcessStep_080(panel->tex_upload[ctx], raw_tex);
        pkt->dma_tag = PM_DMA_CNT_5;
        pkt->dma_pad = 0ULL;
        pkt->gif_tag = PM_GIF_TAG_SPRITE;
        pkt->gif_regs = PM_GIF_REGS_SPRITE;
        pkt->prim = PM_PRIM_SPRITE;
        pkt->tex0 = tex0;
        pkt->s0 = 0.0f;
        pkt->t0 = 0.0f;
        pkt->s1 = 1.0f / (tex_w / 512.0f);
        pkt->t1 = 1.0f / (tex_h / 128.0f);
        pkt->rgba = PM_RGBA_WHITE;
        pkt->q = 1.0f;
        pkt->xyz0 = pm_pack_xyz(0x7000, 0x8200);
        pkt->xyz1 = pm_pack_xyz(0x9000, 0x8600);

        flush->dma_tag = PM_DMA_CNT_2;
        flush->dma_pad = 0ULL;
        flush->gif_tag = PM_GIF_TAG_FLUSH;
        flush->gif_regs = PM_GIF_REGS_FLUSH;
        flush->texflush = PM_TEXFLUSH_VAL;
    }
}

static void pm_build_costume_avail(s8 avail[9][3]) {
    u32 flags = g_RenderModeFlags;
    s32 i;

    for (i = 0; i < 9; i++) {
        avail[i][0] = -1;
        avail[i][1] = -1;
        avail[i][2] = 0;
    }

    avail[0][0] = (s8)((flags & PM_FLAG_ANN_COSTUME) != 0U);
    avail[0][1] = (s8)((flags & PM_FLAG_ANN_SWIM) != 0U);
    avail[0][2] = (avail[0][0] != 0 || avail[0][1] != 0) ? 1 : 0;

    avail[1][0] = (s8)((flags & PM_FLAG_CARLY_COSTUME) != 0U);
    avail[1][1] = (s8)((flags & PM_FLAG_CARLY_SWIM) != 0U);
    avail[1][2] = (avail[1][0] != 0 || avail[1][1] != 0) ? 1 : 0;

    avail[2][0] = (s8)((flags & PM_FLAG_JUSTIN_COSTUME) != 0U);
    avail[2][1] = (s8)((flags & PM_FLAG_JUSTIN_SWIM) != 0U);
    avail[2][2] = (avail[2][0] != 0 || avail[2][1] != 0) ? 1 : 0;

    avail[3][0] = (s8)((flags & PM_FLAG_PAULA_COSTUME) != 0U);
    avail[3][1] = (s8)((flags & PM_FLAG_PAULA_SWIM) != 0U);
    avail[3][2] = (avail[3][0] != 0 || avail[3][1] != 0) ? 1 : 0;

    avail[4][0] = (s8)((flags & PM_FLAG_MARK_SWIM) != 0U);
    avail[4][2] = avail[4][0];

    avail[5][0] = (s8)((flags & PM_FLAG_BRISCO_HOPPER) != 0U);
    avail[5][2] = avail[5][0];

    avail[6][0] = (s8)((flags & PM_FLAG_SECRET_UNLOCKED) != 0U);
    avail[6][2] = avail[6][0];

    avail[7][0] = (s8)((flags & PM_FLAG_MOVIE_THEATER) != 0U);
    avail[7][2] = avail[7][0];
}

static void pm_apply_costume_selections(const s8 avail[9][3]) {
    s8 *costumes = &g_MenuState_001;
    s32 i;

    for (i = 0; i < 6; i++) {
        s32 sel = (s32)costumes[i];
        s32 apply_val = 0;

        if (avail[i][2] != 0 && sel > 0 && avail[i][sel - 1] != 0) {
            apply_val = sel;
        }
        Field_GetOrSetField_017(pm_pack_ptr(g_MenuRenderWork), k_PmSlotCharacterIds[i], apply_val);
    }
}

static void pm_handle_main_input(u16 pad_trig, u16 confirm_mask, u16 cancel_mask,
                                 u8 *main_sel, u8 *fade_state, void *wait_obj) {
    if ((pad_trig & PM_PAD_DPAD_UP) != 0U) {
        pm_play_se(0);
        if ((g_RenderModeFlags & PM_FLAG_SPECIAL_UNLOCKED) != 0U) {
            *main_sel = (*main_sel == 0U) ? 6U : (u8)(*main_sel - 1U);
        } else {
            *main_sel = (*main_sel == 0U) ? 6U : (u8)(*main_sel - 1U);
            if (*main_sel == 3U) {
                *main_sel = 2U;
            }
        }
        return;
    }
    if ((pad_trig & PM_PAD_DPAD_DOWN) != 0U) {
        pm_play_se(0);
        *main_sel = (*main_sel == 6U) ? 0U : (u8)(*main_sel + 1U);
        if ((g_RenderModeFlags & PM_FLAG_SPECIAL_UNLOCKED) == 0U && *main_sel == 3U) {
            *main_sel = 4U;
        }
        return;
    }
    if ((pad_trig & (PM_PAD_DPAD_LEFT | PM_PAD_DPAD_RIGHT)) != 0U) {
        if (*main_sel == 0U) {
            pm_play_se(0x1D);
            g_MenuBuffer_011 = (g_MenuBuffer_011 == 1) ? -1 : 1;
        } else if (*main_sel == 1U) {
            pm_play_se(0x1D);
            g_AudioBuffer_019 = (s8)(g_AudioBuffer_019 ^ 1);
        } else if (*main_sel == 2U) {
            pm_play_se(0x1D);
            g_AudioBuffer_020 = (s8)(g_AudioBuffer_020 ^ 1);
            Audio_SoundSystemDriver_003(pm_pack_ptr(g_MathFieldWork), g_AudioBuffer_020);
        }
        return;
    }
    if ((pad_trig & cancel_mask) != 0U) {
        pm_play_se(4);
        *main_sel = 6U;
        return;
    }
    if ((pad_trig & confirm_mask) != 0U) {
        if (*main_sel == 3U) {
            pm_play_se(2);
            *fade_state = 2U;
        } else if (*main_sel == 4U) {
            pm_play_se(2);
            *fade_state = 2U;
            Audio_UpdateHelper_068(g_MathFieldWork);
            /* TODO: game_protos.h omits wait_obj param from Audio_GetOrSetField_101. */
            (void)wait_obj;
            Audio_GetOrSetField_101(g_MathFieldWork);
        } else if (*main_sel == 5U) {
            pm_play_se(4);
            g_AudioBuffer_020 = 0;
            g_AudioBuffer_019 = 1;
            g_MenuBuffer_011 = 1;
        } else if (*main_sel == 6U) {
            pm_play_se(2);
            *fade_state = 2U;
            Audio_UpdateHelper_068(g_MathFieldWork);
            /* TODO: game_protos.h omits wait_obj param from Audio_GetOrSetField_101. */
            Audio_GetOrSetField_101(g_MathFieldWork);
        }
    }
}

static s32 pm_find_next_unlocked_secret(s32 cur, s32 dir) {
    static const u32 k_SecretFlags[4] = {
        PM_FLAG_ANN_SECRET, PM_FLAG_CARLY_SECRET, PM_FLAG_JUSTIN_SECRET, PM_FLAG_PAULA_SECRET,
    };
    s32 step;

    for (step = 1; step <= 4; step++) {
        s32 cand = (cur + dir * step + 4) & 3;
        if ((g_RenderModeFlags & k_SecretFlags[cand]) != 0U) {
            return cand;
        }
    }
    return -1;
}

static void pm_handle_special_input(u16 pad_trig, u16 confirm_mask, u16 cancel_mask,
                                    const s8 avail[9][3], u8 *spec_sel, u8 *fade_state) {
    s8 *slots = &g_MenuState_001;

    if ((pad_trig & PM_PAD_DPAD_UP) != 0U) {
        pm_play_se(0);
        *spec_sel = (*spec_sel == 0U) ? 8U : (u8)(*spec_sel - 1U);
        return;
    }
    if ((pad_trig & PM_PAD_DPAD_DOWN) != 0U) {
        pm_play_se(0);
        *spec_sel = (*spec_sel == 8U) ? 0U : (u8)(*spec_sel + 1U);
        return;
    }
    if ((pad_trig & PM_PAD_DPAD_LEFT) != 0U) {
        s32 idx = (s32)(*spec_sel);
        if (idx < 4) {
            if (avail[idx][2] != 0) {
                pm_play_se(0x1D);
                slots[idx] = (slots[idx] == 0) ? 2 : (s8)(slots[idx] - 1);
            }
        } else if (idx == 4 || idx == 5) {
            if (avail[idx][2] != 0) {
                pm_play_se(0x1D);
                slots[idx] = (s8)(slots[idx] ^ 1);
            } else {
                slots[idx] = 0;
            }
        } else if (idx == 6 && avail[6][2] != 0) {
            s32 next_sec = pm_find_next_unlocked_secret((s32)g_MenuState_007, -1);
            if (next_sec >= 0) {
                pm_play_se(0x1D);
                g_MenuState_007 = (s8)next_sec;
            } else {
                g_MenuState_007 = -1;
            }
        }
        return;
    }
    if ((pad_trig & PM_PAD_DPAD_RIGHT) != 0U) {
        s32 idx = (s32)(*spec_sel);
        if (idx < 4) {
            if (avail[idx][2] != 0) {
                pm_play_se(0x1D);
                slots[idx] = (slots[idx] == 2) ? 0 : (s8)(slots[idx] + 1);
            }
        } else if (idx == 4 || idx == 5) {
            if (avail[idx][2] != 0) {
                pm_play_se(0x1D);
                slots[idx] = (s8)(slots[idx] ^ 1);
            } else {
                slots[idx] = 0;
            }
        } else if (idx == 6 && avail[6][2] != 0) {
            s32 next_sec = pm_find_next_unlocked_secret((s32)g_MenuState_007, 1);
            if (next_sec >= 0) {
                pm_play_se(0x1D);
                g_MenuState_007 = (s8)next_sec;
            } else {
                g_MenuState_007 = -1;
            }
        }
        return;
    }
    if ((pad_trig & cancel_mask) != 0U) {
        pm_play_se(2);
        *spec_sel = 0U;
        *fade_state = 2U;
        return;
    }
    if ((pad_trig & confirm_mask) != 0U) {
        if (*spec_sel == 0U) {
            pm_play_se(2);
            *fade_state = 2U;
        } else if (*spec_sel == 7U) {
            if ((g_RenderModeFlags & PM_FLAG_MOVIE_THEATER) != 0U) {
                pm_play_se(2);
                *fade_state = 3U;
            }
        } else if (*spec_sel == 8U) {
            if ((g_RenderModeFlags & PM_FLAG_MOVIE_THEATER) != 0U) {
                pm_play_se(2);
                g_MenuState_008 = 1U;
                *fade_state = 3U;
            }
        }
    }
}

static void pm_draw_main_menu(u8 lang, u8 main_sel, PmDisplayContext *disp_arr, PmPanelSprite *panel) {
    static const char *const k_CameraVal[4][2] = {
        { "Reverse", "Normal" },
        { "Invers\xE9""es", "Normales" },
        { "Inverso", "Normale" },
        { "Inverso", "Normal " },
    };
    static const char *const k_VibVal[4][2] = {
        { "On", "Off" },
        { "Rebobinar", "OUTRE DE" },
        { "SUR", "FUORI DI" },
        { "SU", "EN" },
    };
    static const char *const k_SoundVal[4][2] = {
        { "Stereo", "Mono" },
        { "St\xE9""r\xE9""o", "Mono" },
        { "Stereo", "Mono" },
        { "Est\xE9""reo", "Mono " },
    };
    s32 i;
    s32 ctx = g_RenderViewContext;
    s32 head_addr = pm_pack_ptr(&disp_arr[ctx].panel_head);

    DrawColorGlobals_SetRgba(0x50U, 0x80U, 0x50U, 0x7FU);
    DrawOriginGlobals_SetSubpixelPos(0xBE, 0x10);
    if (lang == 0U) {
        pm_draw_text4("CONFIGURATION");
    } else if (lang == 1U) {
        pm_draw_text5("CONFIGURATION");
    } else if (lang == 2U) {
        pm_draw_text5("CONFIGURAZIONE");
    } else {
        pm_draw_text5("CONFIGURACI\xD3""N");
    }

    for (i = 0; i < 7; i++) {
        DrawOriginGlobals_SetSubpixelPos(k_PmMainEntries[lang][i].x, k_PmMainEntries[lang][i].y);
        if (i == (s32)main_sel) {
            DrawColorGlobals_SetRgba(0x80U, 0x80U, 0x80U, 0x7FU);
        } else {
            DrawColorGlobals_SetRgba(0x40U, 0x40U, 0x40U, 0x7FU);
        }
        if (i != 3 || (g_RenderModeFlags & PM_FLAG_SPECIAL_UNLOCKED) != 0U) {
            pm_draw_text5(k_PmMainEntries[lang][i].label);
        }
    }

    DrawOriginGlobals_SetSubpixelPos(0x184, k_PmMainEntries[lang][0].y);
    if (main_sel == 0U) {
        DrawColorGlobals_SetRgba(0x80U, 0x80U, 0x60U, 0x7FU);
    } else {
        DrawColorGlobals_SetRgba(0x40U, 0x40U, 0x30U, 0x7FU);
    }
    if (lang == 0U) {
        pm_draw_text4(k_CameraVal[0][(g_MenuBuffer_011 == 1) ? 0 : 1]);
    } else {
        pm_draw_text5(k_CameraVal[lang][(g_MenuBuffer_011 == 1) ? 0 : 1]);
    }

    DrawOriginGlobals_SetSubpixelPos(0x184, k_PmMainEntries[lang][1].y);
    if (main_sel == 1U) {
        DrawColorGlobals_SetRgba(0x80U, 0x80U, 0x60U, 0x7FU);
    } else {
        DrawColorGlobals_SetRgba(0x40U, 0x40U, 0x30U, 0x7FU);
    }
    if (lang == 0U) {
        pm_draw_text4(k_VibVal[0][(g_AudioBuffer_019 == 1) ? 0 : 1]);
    } else {
        pm_draw_text5(k_VibVal[lang][(g_AudioBuffer_019 == 1) ? 0 : 1]);
    }

    DrawOriginGlobals_SetSubpixelPos(0x184, k_PmMainEntries[lang][2].y);
    if (main_sel == 2U) {
        DrawColorGlobals_SetRgba(0x80U, 0x80U, 0x60U, 0x7FU);
    } else {
        DrawColorGlobals_SetRgba(0x40U, 0x40U, 0x30U, 0x7FU);
    }
    if (lang == 0U) {
        pm_draw_text4(k_SoundVal[0][(g_AudioBuffer_020 == 0) ? 0 : 1]);
    } else {
        pm_draw_text5(k_SoundVal[lang][(g_AudioBuffer_020 == 0) ? 0 : 1]);
    }

    panel->views[ctx].rgba = PM_RGBA_WHITE;
    panel->views[ctx].q = 1.0f;
    Core_ProcessStep_076(head_addr, pm_pack_ptr(&panel->views[ctx]), 0);
    Core_ProcessStep_076(head_addr, pm_pack_ptr(&panel->flushes[ctx]), 0);
    Core_ProcessStep_077(head_addr, pm_pack_ptr(panel->tex_upload[ctx]), 0);
}

static void pm_draw_special_menu(u8 lang, u8 spec_sel, const s8 avail[9][3]) {
    s8 *slots = &g_MenuState_001;
    s32 i;

    DrawColorGlobals_SetRgba(0x50U, 0x80U, 0x50U, 0x7FU);
    DrawOriginGlobals_SetSubpixelPos(0xFA, 0x18);
    if (lang == 0U) {
        pm_draw_text4("SPECIAL");
    } else if (lang == 1U) {
        pm_draw_text4("SP\xC9""CIAL");
    } else if (lang == 2U) {
        pm_draw_text5("SPECIALE");
    } else {
        pm_draw_text5("ESPECIAL");
    }

    for (i = 0; i < 8; i++) {
        s32 label_x = (lang == 3U) ? 0x2A : 0x32;
        s32 val_x = (lang == 3U) ? 0x1A4 : 0x172;

        if ((i + 1) == (s32)spec_sel) {
            DrawColorGlobals_SetRgba(0x80U, 0x7FU, 0x60U, 0x7FU);
        } else {
            DrawColorGlobals_SetRgba(0x60U, 0x60U, 0x60U, 0x7FU);
        }
        if (avail[i][2] == 0) {
            if (i == 7) {
                DrawOriginGlobals_SetSubpixelPos(0x32, k_PmSpecialSlotY[i]);
                pm_draw_text4("????????");
            }
            continue;
        }

        DrawOriginGlobals_SetSubpixelPos(label_x, k_PmSpecialSlotY[i]);
        pm_draw_text5(k_PmSpecialSlots[lang][i].label);

        DrawOriginGlobals_SetSubpixelPos(val_x, k_PmSpecialSlotY[i]);
        if (i == 6) {
            s8 sec = g_MenuState_007;
            if (sec == 0 && (g_RenderModeFlags & PM_FLAG_ANN_SECRET) != 0U) {
                pm_draw_text4("Ann");
            } else if (sec == 1 && (g_RenderModeFlags & PM_FLAG_CARLY_SECRET) != 0U) {
                pm_draw_text4("Carly");
            } else if (sec == 2 && (g_RenderModeFlags & PM_FLAG_JUSTIN_SECRET) != 0U) {
                pm_draw_text4("Justine");
            } else if (sec == 3 && (g_RenderModeFlags & PM_FLAG_PAULA_SECRET) != 0U) {
                pm_draw_text4("Paula");
            } else {
                pm_draw_text4("??????");
            }
        } else {
            s32 cur = (s32)slots[i];
            if (cur == 0 || avail[i][cur - 1] != 0) {
                pm_draw_text5(k_PmSpecialSlots[lang][i].opt[cur]);
            } else {
                pm_draw_text4("??????");
            }
        }
    }

    if (spec_sel == 0U) {
        DrawColorGlobals_SetRgba(0x80U, 0x80U, 0x60U, 0x7FU);
    } else {
        DrawColorGlobals_SetRgba(0x60U, 0x60U, 0x60U, 0x7FU);
    }
    DrawOriginGlobals_SetSubpixelPos(0x5A, 0xC8);
    if (lang == 0U) {
        pm_draw_text4("Return to CONFIGURATION");
    } else if (lang == 1U) {
        pm_draw_text5("Revenez \xE0"" la CONFIGURATION");
    } else if (lang == 2U) {
        pm_draw_text5("Rinvii alla CONFIGURAZIONE");
    } else {
        pm_draw_text5("Vuelva a la CONFIGURACI\xD3""N");
    }
}

s32 Menu_ConfigMenuLoop_001(s32 val_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e) {
    void *wait_obj = pm_unpack_ptr(val_a);
    void *raw_menu = g_MenuBuffer_013;
    PmMenuBufferState *menu = raw_menu;
    void *raw_disp = g_DisplayBufferState;
    PmDisplayContext *disp_arr = raw_disp;
    s8 costume_avail[9][3];
    PmFadePacket *fade_pkts;
    PmPanelSprite *panel_sprite;
    s32 load_buf = 0;
    s32 handle;
    u8 running = 1U;
    u8 fade_state = 0U;
    u8 sub_menu = 0U;
    u8 sel_idx = 0U;
    u8 fade_alpha = PM_FADE_ALPHA_MAX;
    s32 ctx;

    (void)val_b;
    (void)val_c;
    (void)val_d;
    (void)val_e;

    if (Core_GetOrSetField_023(g_MenuBuffer_013) == 0) {
        (void)k_PmYoshiBinPaths[g_MenuGpState_002];
        /* TODO: game_protos.h declares Core_GetOrSetField_022(void); binary passes (g_MenuBuffer_013, k_PmYoshiBinPaths[g_MenuGpState_002]). */
        while (Core_GetOrSetField_022() < 0) {
            Core_ProcessStep_088(wait_obj, 0, 0, 0);
        }
    }

    while (1) {
        handle = Core_ProcessStep_063(g_MenuBuffer_013, 0, &load_buf, 1);
        if (handle >= 0 && Core_UpdateHelper_016(handle) != 0) {
            break;
        }
        Core_ProcessStep_088(wait_obj, 0, 0, 0);
    }

    FrameRange_InitDefault(&menu->panel_range, (u32)load_buf);
    while (Core_ProcessStep_052(&menu->panel_range) < 0 || g_MenuState_010 != 2) {
        Core_ProcessStep_088(wait_obj, 0, 0, 0);
    }
    Boot_ProcessStep_009(load_buf);

    g_MenuBuffer_001 = Boot_ProcessStep_008(0x80);
    fade_pkts = pm_unpack_ptr(g_MenuBuffer_001);
    pm_init_fade_packets(fade_pkts);

    g_MenuBuffer_002 = Boot_ProcessStep_008(0x160);
    panel_sprite = pm_unpack_ptr(g_MenuBuffer_002);
    pm_init_panel_sprite(panel_sprite);

    Menu_ProcessStep_003(val_a);
    pm_build_costume_avail(costume_avail);
    pm_flush_cache(0);
    Core_ProcessStep_088(wait_obj, 0, 0, 0);

    while (running != 0U) {
        u16 confirm_mask = g_RenderConst_001;
        u16 cancel_mask = g_RenderConst_002;
        void *raw_pad = g_ActivePadState;
        PmPadOverlay *pad = raw_pad;
        u16 pad_trig = pad->btn_trig_a | pad->btn_trig_b;
        u8 lang = g_MenuGpState_002;

        switch (fade_state) {
        case 0U:
            if (fade_alpha > 0U) {
                if (fade_alpha == PM_FADE_ALPHA_MAX && sub_menu == 0U) {
                    (void)"SOUND\\GVGDATAE.BIN";
                    /* TODO: game_protos.h declares Core_GetOrSetField_022(void); binary passes (g_MenuBuffer_015, "SOUND\\GVGDATAE.BIN"). */
                    while (Core_GetOrSetField_022() < 0) {
                        Core_ProcessStep_088(wait_obj, 0, 0, 0);
                    }
                    Audio_SoundSystemDriver_006(g_MathFieldWork, pm_pack_ptr(g_MenuBuffer_015));
                    Audio_ProcessStep_094(pm_pack_ptr(g_MathFieldWork), 0xE2, 0x3000, 0x3000, 1);
                }
                fade_alpha = (u8)(fade_alpha - PM_FADE_ALPHA_STEP);
            } else {
                fade_alpha = 0U;
                fade_state = 1U;
            }
            break;

        case 1U:
            if (sub_menu == 0U) {
                pm_handle_main_input(pad_trig, confirm_mask, cancel_mask,
                                     &sel_idx, &fade_state, wait_obj);
            } else {
                pm_handle_special_input(pad_trig, confirm_mask, cancel_mask,
                                        costume_avail, &sel_idx, &fade_state);
            }
            break;

        case 2U:
            if (fade_alpha < PM_FADE_ALPHA_MAX) {
                fade_alpha = (u8)(fade_alpha + PM_FADE_ALPHA_STEP);
            } else {
                fade_alpha = PM_FADE_ALPHA_MAX;
                if (sub_menu != 0U) {
                    sub_menu = 0U;
                    fade_state = 0U;
                } else if (sel_idx == 3U) {
                    sub_menu = 1U;
                    fade_state = 0U;
                } else {
                    running = 0U;
                }
            }
            break;

        case 3U:
            if (fade_alpha < PM_FADE_ALPHA_MAX) {
                fade_alpha = (u8)(fade_alpha + PM_FADE_ALPHA_STEP);
            } else {
                fade_alpha = PM_FADE_ALPHA_MAX;
                running = 0U;
            }
            break;

        default:
            break;
        }

        if (running == 0U) {
            break;
        }

        ctx = g_RenderViewContext;
        fade_pkts[ctx].rgba = (u32)fade_alpha << 24;
        fade_pkts[ctx].q = 1.0f;
        Core_ProcessStep_076(pm_pack_ptr(&disp_arr[ctx].overlay_head),
                             pm_pack_ptr(&fade_pkts[ctx]), 0);

        pm_apply_costume_selections(costume_avail);

        g_MenuGpState_007 = 0U;
        if (sub_menu == 0U) {
            pm_draw_main_menu(lang, sel_idx, disp_arr, panel_sprite);
        } else {
            pm_draw_special_menu(lang, sel_idx, costume_avail);
        }

        Menu_ProcessStep_004();
        pm_flush_cache(0);
        Core_ProcessStep_088(wait_obj, 0, 0, 0);
    }

    pm_flush_cache(0);
    Core_ProcessStep_088(wait_obj, 0, 0, 0);

    Boot_ProcessStep_009(g_MenuState_009);
    Boot_ProcessStep_009(g_MenuBuffer_002);
    Boot_ProcessStep_009(g_MenuBuffer_001);
    Menu_UpdateHelper_003();
    pm_apply_costume_selections(costume_avail);

    if (fade_state == 3U && g_MenuState_008 == 1U) {
        /* TODO: game_protos.h declares Core_UpdateHelper_039(void); binary passes (Menu_MovieTheaterMenu_001, 0, ...). */
        Core_UpdateHelper_039();
        Core_ProcessStep_089(wait_obj);
        g_MenuState_008 = 0U;
    } else if (sel_idx == 4U) {
        /* TODO: game_protos.h declares Core_UpdateHelper_039(void); binary passes (Save_SaveDataFlow_001, 0, ...). */
        Core_UpdateHelper_039();
        Core_ProcessStep_089(wait_obj);
    } else if (sel_idx != 4U) {
        if (g_MenuState_007 >= 0 && g_MenuState_007 <= 3) {
            static const u32 k_ExitSecFlags[4] = {
                PM_FLAG_ANN_SECRET, PM_FLAG_CARLY_SECRET, PM_FLAG_JUSTIN_SECRET, PM_FLAG_PAULA_SECRET,
            };
            static const s32 k_ExitMovies[4] = { 0x0B, 0x0C, 0x0D, 0x0E };
            s32 sec = (s32)g_MenuState_007;

            if ((g_RenderModeFlags & k_ExitSecFlags[sec]) != 0U) {
                Field_GetOrSetField_013(pm_pack_ptr(g_MenuRenderWork), k_ExitMovies[sec]);
            } else {
                Field_GetOrSetField_013(pm_pack_ptr(g_MenuRenderWork), 0x0E);
            }
        }
        g_MenuState_007 = 0;
        g_MenuGpState_005 = 1U;
        Field_GetOrSetField_029(g_MenuBuffer_009, 0x0E);
    }

    g_MenuGpState_007 = 0U;
    if (Core_GetOrSetField_023(g_MenuBuffer_013) != 0) {
        Core_GsDisplaySetup_001(pm_pack_ptr(g_MenuBuffer_013), 0);
    }
    g_MenuGpState_004 = 0U;
    return Core_ProcessStep_087(wait_obj);
}
