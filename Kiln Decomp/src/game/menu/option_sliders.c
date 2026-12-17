/* Game completion results summary, rank banners, and unlockable bonus tracker. */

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
#include "menu/option_sliders.h"

static const char *const k_OsYoshiBinPaths[4] = {
    "YOSHI\\YOSHI_E.BIN",
    "YOSHI\\YOSHI_F.BIN",
    "YOSHI\\YOSHI_I.BIN",
    "YOSHI\\YOSHI_S.BIN",
};

static const char *const k_OsUnlockNames[4][OS_UNLOCK_COUNT] = {
    {
        "Ann Secret", "Carly Secret", "Justin Secret", "Paula Secret",
        "Movie Theater", "Ann Costume", "Ann Swimsuit", "Carly Costume",
        "Carly Swimsuit", "Justin Costume", "Justin Swimsuit", "Mark Swimsuit",
        "Paula Costume", "Paula Swimsuit", "HOPPERMAN",
    },
    {
        "Ann Secreto", "Carly Secreto", "Jastin Secreto", "Pola Secreto",
        "Th\xE8\xE1""tre De Film", "Ann Costume", "Ann Maillot de bain", "Carly Costume",
        "Carly Maillot de bain", "Jastin Costume", "Jastin Maillot de bain", "Mark Maillot de bain",
        "Pola Costume", "Pola Maillot de bain", "HOPPERMAN",
    },
    {
        "Ann Segreto", "Carly Segreto", "Jastin Segreto", "Pola Segreto",
        "Teatro di film", "Ann Costume", "Ann Swimsuit", "Carly Costume",
        "Carly Swimsuit", "Jastin Costume", "Jastin Swimsuit", "Mark Swimsuit",
        "Pola Costume", "Pola Swimsuit", "HOPPERMAN",
    },
    {
        "Ann Secreto", "Carly Secreto", "Jastin Secreto", "Pola Secreto",
        "Teatro De la Pel\xED""cula", "Ann Traje", "Ann Swimsuit", "Carly Traje",
        "Carly Swimsuit", "Jastin Traje", "Jastin Swimsuit", "Mark Swimsuit",
        "Pola Traje", "Pola Swimsuit", "HOPPERMAN",
    },
};

static const char *const k_OsPressAnyButton[4][4] = {
    {
        "PRESS ANY BUTTON TO NEXT",
        "PRESS ANY BUTTON TO NEXT.",
        "PRESS ANY BUTTON TO NEXT..",
        "PRESS ANY BUTTON TO NEXT...",
    },
    {
        "PREMI DOPO TUTTO IL TASTO",
        "PREMI DOPO TUTTO IL TASTO.",
        "PREMI DOPO TUTTO IL TASTO..",
        "PREMI DOPO TUTTO IL TASTO...",
    },
    {
        "APPUYEZ SUR N'IMPORTE QUEL BOUTON APR\xC8""S",
        "APPUYEZ SUR N'IMPORTE QUEL BOUTON APR\xC8""S.",
        "APPUYEZ SUR N'IMPORTE QUEL BOUTON APR\xC8""S..",
        "APPUYEZ SUR N'IMPORTE QUEL BOUTON APR\xC8""S...",
    },
    {
        "PRESIONE CUALQUIER BOT\xD3""N DESPU\xC9""S",
        "PRESIONE CUALQUIER BOT\xD3""N DESPU\xC9""S.",
        "PRESIONE CUALQUIER BOT\xD3""N DESPU\xC9""S..",
        "PRESIONE CUALQUIER BOT\xD3""N DESPU\xC9""S...",
    },
};

static const char *const k_OsTotalPointLabels[4] = {
    "Total Point",
    "Point Total",
    "Punto totale",
    "Punto total",
};

static const char *const k_OsImmoralLabels[4] = {
    "Immoral  :",
    "Immorali :",
    "Immoralit\xE9 :",
    "Inmoralidad :",
};

static const char *const k_OsEroticLabels[4] = {
    "Erotic   :",
    "Erotisme :",
    "Erotici  :",
    "Erotismo :",
};

static u64 os_pack_xyz(s32 x, s32 y) {
    u64 lo = (u64)(u16)x | ((u64)(u16)y << 16);
    return lo | OS_XYZ_Z_HIGH;
}

static u8 os_compute_rank_slot(s32 score, u8 base_slot) {
    s32 tier = score / 5000;

    if (tier < 0) {
        tier = 0;
    } else if (tier > 15) {
        tier = 15;
    }
    return (u8)(base_slot + (15 - tier));
}

static void os_update_unlocks(u8 unlocked[OS_UNLOCK_COUNT]) {
    s32 stage;

    if ((g_RenderModeFlags & OS_FLAG_CLEAR_ACTIVE) == 0U) {
        RenderModeFlags_SetGroup(1);
        unlocked[4] = 1U;
    }

    if (g_MenuState_017 >= 0x124F8 && (g_RenderModeFlags & OS_FLAG_HOPPERMAN) == 0U) {
        g_RenderModeFlags |= OS_FLAG_HOPPERMAN;
        unlocked[14] = 1U;
    }

    stage = Menu_GetOrSetField_017(os_pack_ptr(g_MenuRenderWork));
    switch (stage) {
    case 0:
        if ((g_RenderModeFlags & OS_FLAG_ANN_SWIM) != 0U) {
            if ((g_RenderModeFlags & OS_FLAG_CARLY_SWIM) == 0U) {
                g_RenderModeFlags |= OS_FLAG_CARLY_SWIM;
                unlocked[8] = 1U;
            }
        } else {
            g_RenderModeFlags |= OS_FLAG_ANN_SWIM;
            unlocked[6] = 1U;
        }
        if ((g_RenderModeFlags & OS_FLAG_ANN_SECRET) == 0U) {
            g_RenderModeFlags |= (OS_FLAG_ANN_SECRET | OS_FLAG_SECRET_ANY);
            unlocked[0] = 1U;
        }
        break;

    case 1:
        if ((g_RenderModeFlags & OS_FLAG_CARLY_COSTUME) != 0U) {
            if ((g_RenderModeFlags & OS_FLAG_STAGE1_SWIM) == 0U) {
                g_RenderModeFlags |= OS_FLAG_STAGE1_SWIM;
                unlocked[8] = 1U;
            }
        } else {
            g_RenderModeFlags |= OS_FLAG_CARLY_COSTUME;
            unlocked[7] = 1U;
        }
        if ((g_RenderModeFlags & OS_FLAG_CARLY_SECRET) == 0U) {
            g_RenderModeFlags |= (OS_FLAG_CARLY_SECRET | OS_FLAG_SECRET_ANY);
            unlocked[1] = 1U;
        }
        break;

    case 3:
        if ((g_RenderModeFlags & OS_FLAG_JUSTIN_COSTUME) != 0U) {
            if ((g_RenderModeFlags & OS_FLAG_JUSTIN_SWIM) == 0U) {
                g_RenderModeFlags |= OS_FLAG_JUSTIN_SWIM;
                unlocked[10] = 1U;
            }
        } else {
            g_RenderModeFlags |= OS_FLAG_JUSTIN_COSTUME;
            unlocked[9] = 1U;
        }
        if ((g_RenderModeFlags & OS_FLAG_JUSTIN_SECRET) == 0U) {
            g_RenderModeFlags |= (OS_FLAG_JUSTIN_SECRET | OS_FLAG_SECRET_ANY);
            unlocked[2] = 1U;
        }
        break;

    case 4:
        if ((g_RenderModeFlags & OS_FLAG_MARK_SWIM) == 0U) {
            g_RenderModeFlags |= OS_FLAG_MARK_SWIM;
            unlocked[11] = 1U;
        }
        break;

    case 5:
        if ((g_RenderModeFlags & OS_FLAG_PAULA_COSTUME) != 0U) {
            if ((g_RenderModeFlags & OS_FLAG_PAULA_SWIM) == 0U) {
                g_RenderModeFlags |= OS_FLAG_PAULA_SWIM;
                unlocked[13] = 1U;
            }
        } else {
            g_RenderModeFlags |= OS_FLAG_PAULA_COSTUME;
            unlocked[12] = 1U;
        }
        if ((g_RenderModeFlags & OS_FLAG_PAULA_SECRET) == 0U) {
            g_RenderModeFlags |= (OS_FLAG_PAULA_SECRET | OS_FLAG_SECRET_ANY);
            unlocked[3] = 1U;
        }
        break;

    default:
        break;
    }
}

static void os_init_rank_banner(OsDisplayContext *disp_arr, OsRankBanner *banner,
                                u8 *tex_upload_slot, s32 entry_idx, s32 y0, s32 y1) {
    void *raw_arch = os_unpack_ptr(g_MenuState_009);
    u32 entry_off = Archive_GetEntryOffset(raw_arch, entry_idx);
    void *raw_tex = os_unpack_ptr((s32)entry_off);
    OsTexHeader *tex_hdr = raw_tex;
    s32 clut_addr = Core_UpdateHelper_032(raw_tex);
    void *raw_clut = os_unpack_ptr(clut_addr);
    OsClutHeader *clut_hdr = raw_clut;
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

    Core_ProcessStep_080(tex_upload_slot, raw_tex);
    Core_ProcessStep_077(os_pack_ptr(&disp_arr[g_RenderViewContext].main_head),
                         os_pack_ptr(tex_upload_slot), 0);

    tex0 |= tbp;
    tex0 |= (OS_TEX0_TBW_VAL << OS_TEX0_TBW_SHIFT);
    tex0 |= (psm << OS_TEX0_PSM_SHIFT);
    tex0 |= (tw << OS_TEX0_TW_SHIFT);
    tex0 |= (th << OS_TEX0_TH_SHIFT);
    tex0 |= OS_TEX0_TCC_BIT;
    tex0 |= (cbp << OS_TEX0_CBP_SHIFT);
    tex0 |= (cpsm << OS_TEX0_CPSM_SHIFT);
    tex0 |= OS_TEX0_CLD_BIT;

    for (ctx = 0; ctx < 2; ctx++) {
        OsSpritePacket *pkt = &banner->views[ctx];
        OsFlushPacket *flush = &banner->flushes[ctx];

        pkt->dma_tag = OS_DMA_CNT_5;
        pkt->dma_pad = 0ULL;
        pkt->gif_tag = OS_GIF_TAG_SPRITE;
        pkt->gif_regs = OS_GIF_REGS_SPRITE;
        pkt->prim = OS_PRIM_SPRITE;
        pkt->tex0 = tex0;
        pkt->s0 = 0.0f;
        pkt->t0 = 0.0f;
        pkt->s1 = 1.0f / (tex_w / 512.0f);
        pkt->t1 = 1.0f / (tex_h / 32.0f);
        pkt->rgba = OS_RGBA_WHITE;
        pkt->q = 1.0f;
        pkt->xyz0 = os_pack_xyz(0x7000, y0);
        pkt->xyz1 = os_pack_xyz(0x9000, y1);

        flush->dma_tag = OS_DMA_CNT_2;
        flush->dma_pad = 0ULL;
        flush->gif_tag = OS_GIF_TAG_FLUSH;
        flush->gif_regs = OS_GIF_REGS_FLUSH;
        flush->texflush = OS_TEXFLUSH_VAL;
    }
}

static void os_submit_rank_banner(OsDisplayContext *disp_arr, s32 ctx,
                                  OsRankBanner *banner, u8 alpha) {
    s32 head_addr = os_pack_ptr(&disp_arr[ctx].main_head);
    OsSpritePacket *pkt = &banner->views[ctx];

    pkt->rgba = OS_RGBA_WHITE | ((u32)alpha << OS_RGBA_ALPHA_SHIFT);
    pkt->q = 1.0f;
    Core_ProcessStep_076(head_addr, os_pack_ptr(pkt), 0);
    Core_ProcessStep_076(head_addr, os_pack_ptr(&banner->flushes[ctx]), 0);
}

static void os_init_fade_packets(OsFadePacket *fade_pkts) {
    s32 ctx;

    for (ctx = 0; ctx < 2; ctx++) {
        OsFadePacket *pkt = &fade_pkts[ctx];

        pkt->dma_tag = OS_DMA_CNT_3;
        pkt->dma_pad = 0ULL;
        pkt->gif_tag = OS_GIF_TAG_FADE;
        pkt->gif_regs = OS_GIF_REGS_FADE;
        pkt->prim = OS_PRIM_FADE;
        pkt->xyz0 = os_pack_xyz(0x6C00, 0x7900);
        pkt->xyz1 = os_pack_xyz(0x9400, 0x8700);
        pkt->rgba = 0U;
        pkt->q = 1.0f;
    }
}

static void os_draw_text4(const char *str) {
    char buf[64];

    strcpy(buf, str);
    Menu_UpdateHelper_004(buf);
}

static void os_draw_text5(const char *str) {
    char buf[64];

    strcpy(buf, str);
    Menu_UpdateHelper_005(buf);
}

static void os_draw_header_and_scores(u8 lang, char *str_total,
                                      char *str_immoral, char *str_erotic) {
    DrawColorGlobals_SetRgba(0x80U, 0x50U, 0x50U, 0x7FU);
    if (lang == 0U) {
        DrawOriginGlobals_SetSubpixelPos(0x104, 0x18);
        os_draw_text4("RESULT");
    } else {
        const char *hdr = (lang == 1U) ? "RISULTATO"
                                       : ((lang == 2U) ? "R\xC9""SULTAT" : "RESULTADO");
        s32 hdr_x = 0x140 - (s32)((strlen(hdr) << 4) >> 1);

        DrawOriginGlobals_SetSubpixelPos(hdr_x, 0x18);
        os_draw_text5(hdr);
    }

    DrawColorGlobals_SetRgba(0x80U, 0x60U, 0x60U, 0x7FU);
    DrawOriginGlobals_SetSubpixelPos(0xDC, 0x2C);
    os_draw_text4(k_OsTotalPointLabels[lang]);

    DrawColorGlobals_SetRgba(0x60U, 0x60U, 0x60U, 0x7FU);
    DrawOriginGlobals_SetSubpixelPos(0x8C, 0x3E);
    if (lang == 2U) {
        os_draw_text5(k_OsImmoralLabels[2]);
    } else {
        os_draw_text4(k_OsImmoralLabels[lang]);
    }

    DrawOriginGlobals_SetSubpixelPos(0x8C, 0x48);
    os_draw_text4("Suspense :");

    DrawOriginGlobals_SetSubpixelPos(0x8C, 0x52);
    os_draw_text4(k_OsEroticLabels[lang]);

    DrawColorGlobals_SetRgba(0x50U, 0x60U, 0x50U, 0x7FU);
    DrawOriginGlobals_SetSubpixelPos(0x168, 0x3E);
    Menu_UpdateHelper_004(str_erotic);
    DrawOriginGlobals_SetSubpixelPos(0x168, 0x48);
    Menu_UpdateHelper_004(str_total);
    DrawOriginGlobals_SetSubpixelPos(0x168, 0x52);
    Menu_UpdateHelper_004(str_immoral);
}

s32 Menu_ResultsScreen_002(s32 val_a, s32 val_b, s32 val_c, s32 val_d,
                           s32 val_e, s32 val_f, s32 val_g, s32 val_h) {
    void *wait_obj = os_unpack_ptr(val_a);
    void *raw_menu = g_MenuBuffer_013;
    OsMenuBufferState *menu = raw_menu;
    void *raw_disp = g_DisplayBufferState;
    OsDisplayContext *disp_arr = raw_disp;
    u8 unlocked[OS_UNLOCK_COUNT];
    char str_total[8];
    char str_immoral[8];
    char str_erotic[8];
    u8 rank_total;
    u8 rank_immoral;
    u8 rank_erotic;
    OsRankBanner *banner_total;
    OsRankBanner *banner_immoral;
    OsRankBanner *banner_erotic;
    OsFadePacket *fade_pkts;
    s32 load_buf = 0;
    s32 handle;
    u8 state = 0U;
    u8 fade_alpha = OS_FADE_ALPHA_MAX;
    u8 alpha_erotic = 0U;
    u8 alpha_total = 0U;
    u8 alpha_immoral = 0U;
    u8 unlock_idx = 0U;
    u8 dot_frame = 0U;
    u8 running = 1U;
    s32 ctx;

    (void)val_b;
    (void)val_c;
    (void)val_d;
    (void)val_e;
    (void)val_f;
    (void)val_g;
    (void)val_h;

    memset(unlocked, 0, sizeof(unlocked));
    memset(str_total, 0, sizeof(str_total));
    memset(str_immoral, 0, sizeof(str_immoral));
    memset(str_erotic, 0, sizeof(str_erotic));

    if (Core_GetOrSetField_023(g_MenuBuffer_013) == 0) {
        (void)k_OsYoshiBinPaths[g_MenuGpState_002];
        /* TODO: game_protos.h declares Core_GetOrSetField_022(void); binary passes (g_MenuBuffer_013, k_OsYoshiBinPaths[g_MenuGpState_002]). */
        while (Core_GetOrSetField_022() < 0) {
            Core_ProcessStep_088(wait_obj, 0, 0, 0);
        }
    }

    g_MenuState_017 += Field_GetOrSetField_033(g_MenuBuffer_010);
    g_MenuState_018 += Field_GetOrSetField_032(g_MenuBuffer_010);
    g_MenuState_019 += Field_GetOrSetField_031(g_MenuBuffer_010);

    sprintf(str_total, "%6d", g_MenuState_017);
    sprintf(str_immoral, "%6d", g_MenuState_018);
    sprintf(str_erotic, "%6d", g_MenuState_019);

    rank_total = os_compute_rank_slot(g_MenuState_017, 0x01U);
    rank_immoral = os_compute_rank_slot(g_MenuState_018, 0x11U);
    rank_erotic = os_compute_rank_slot(g_MenuState_019, 0x21U);

    os_update_unlocks(unlocked);

    Menu_ProcessStep_002();
    Menu_GetOrSetField_016(os_pack_ptr(g_MenuRenderWork), 0);
    Field_GetOrSetField_013(os_pack_ptr(g_MenuRenderWork), -1);
    Field_GetOrSetField_016(os_pack_ptr(g_MenuRenderWork), -1);

    banner_total = os_unpack_ptr(Boot_ProcessStep_008(0x120));
    banner_immoral = os_unpack_ptr(Boot_ProcessStep_008(0x120));
    banner_erotic = os_unpack_ptr(Boot_ProcessStep_008(0x120));
    g_MenuBuffer_001 = Boot_ProcessStep_008(0x80);
    fade_pkts = os_unpack_ptr(g_MenuBuffer_001);

    while (1) {
        handle = Core_ProcessStep_063(g_MenuBuffer_013, 1, &load_buf, 1);
        if (handle >= 0 && Core_UpdateHelper_016(handle) != 0) {
            break;
        }
        Core_ProcessStep_088(wait_obj, 0, 0, 0);
    }

    FrameRange_InitDefault(&menu->results_range, (u32)load_buf);
    while (Core_ProcessStep_052(&menu->results_range) < 0 || g_MenuState_010 != 2) {
        Core_ProcessStep_088(wait_obj, 0, 0, 0);
    }
    Boot_ProcessStep_009(load_buf);

    os_init_rank_banner(disp_arr, banner_total, menu->tex_upload_a, (s32)rank_total, 0x8080, 0x8180);
    os_flush_cache(0);
    Core_ProcessStep_088(wait_obj, 0, 0, 0);

    os_init_rank_banner(disp_arr, banner_immoral, menu->tex_upload_b, (s32)rank_immoral, 0x8180, 0x8280);
    os_flush_cache(0);
    Core_ProcessStep_088(wait_obj, 0, 0, 0);

    os_init_rank_banner(disp_arr, banner_erotic, menu->tex_upload_c, (s32)rank_erotic, 0x7F80, 0x8080);
    os_flush_cache(0);
    Core_ProcessStep_088(wait_obj, 0, 0, 0);

    os_init_fade_packets(fade_pkts);
    Menu_ProcessStep_003(val_a);
    os_flush_cache(0);
    Core_ProcessStep_088(wait_obj, 0, 0, 0);

    while (running != 0U) {
        u8 lang = g_MenuGpState_002;
        void *raw_pad = g_ActivePadState;
        OsPadOverlay *pad = raw_pad;
        u16 pad_face = pad->btn_hold_a & OS_PAD_FACE_MASK;

        switch (state) {
        case 0U:
            if (fade_alpha > 0U) {
                fade_alpha = (u8)(fade_alpha - OS_FADE_ALPHA_STEP);
            } else {
                fade_alpha = 0U;
                state = 1U;
            }
            break;

        case 1U:
            if (alpha_erotic < OS_FADE_ALPHA_MAX) {
                alpha_erotic++;
            } else if (alpha_total < OS_FADE_ALPHA_MAX) {
                alpha_total++;
            } else if (alpha_immoral < OS_FADE_ALPHA_MAX) {
                alpha_immoral++;
            } else {
                state = 2U;
            }
            break;

        case 2U:
            if (unlocked[unlock_idx] != 0U) {
                if (pad_face != 0U) {
                    if (unlock_idx < 14U) {
                        unlock_idx++;
                    } else {
                        state = 3U;
                    }
                }
            } else if (unlock_idx < 14U) {
                unlock_idx++;
            } else {
                state = 3U;
            }
            break;

        case 3U:
            if (pad_face != 0U) {
                state = 4U;
                fade_alpha = 0U;
            }
            break;

        case 4U:
            if (fade_alpha < OS_FADE_ALPHA_MAX) {
                fade_alpha = (u8)(fade_alpha + OS_FADE_ALPHA_STEP);
            } else {
                fade_alpha = OS_FADE_ALPHA_MAX;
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
        fade_pkts[ctx].rgba = (u32)fade_alpha << OS_RGBA_ALPHA_SHIFT;
        fade_pkts[ctx].q = 1.0f;
        Core_ProcessStep_076(os_pack_ptr(&disp_arr[ctx].overlay_head),
                             os_pack_ptr(&fade_pkts[ctx]), 0);

        os_draw_header_and_scores(lang, str_total, str_immoral, str_erotic);

        os_submit_rank_banner(disp_arr, ctx, banner_total, alpha_total);
        os_submit_rank_banner(disp_arr, ctx, banner_immoral, alpha_immoral);
        os_submit_rank_banner(disp_arr, ctx, banner_erotic, alpha_erotic);

        if (state == 2U) {
            if (unlocked[unlock_idx] != 0U) {
                const char *item_name = k_OsUnlockNames[lang][unlock_idx];
                s32 item_x = 0x140 - ((s32)strlen(item_name) << 3);

                DrawColorGlobals_SetRgba(0x90U, 0x90U, 0x40U, 0x7FU);
                DrawOriginGlobals_SetSubpixelPos(item_x, 0xA8);
                os_draw_text4(item_name);
            }
            DrawColorGlobals_SetRgba(0x90U, 0x90U, 0x40U, 0x7FU);
            DrawOriginGlobals_SetSubpixelPos(0x140 - ((s32)strlen(k_OsPressAnyButton[lang][0]) << 3), 0xC0);
            os_draw_text5(k_OsPressAnyButton[lang][0]);
        } else if (state == 3U) {
            s32 prompt_x = 0x140 - ((s32)strlen(k_OsPressAnyButton[lang][0]) << 3);

            DrawColorGlobals_SetRgba(0x90U, 0x40U, 0x40U, 0x7FU);
            DrawOriginGlobals_SetSubpixelPos(prompt_x, 0xC0);
            dot_frame = (dot_frame < 3U) ? (u8)(dot_frame + 1U) : 0U;
            os_draw_text5(k_OsPressAnyButton[lang][dot_frame]);
        }

        Menu_ProcessStep_004();
        os_flush_cache(0);
        Core_ProcessStep_088(wait_obj, 0, 0, 0);
    }

    os_flush_cache(0);
    Core_ProcessStep_088(wait_obj, 0, 0, 0);

    Boot_ProcessStep_009(g_MenuBuffer_001);
    Boot_ProcessStep_009(os_pack_ptr(banner_total));
    Boot_ProcessStep_009(os_pack_ptr(banner_immoral));
    Boot_ProcessStep_009(os_pack_ptr(banner_erotic));
    Boot_ProcessStep_009(g_MenuState_009);

    Menu_UpdateHelper_003();
    Menu_GetOrSetField_015(g_MenuBuffer_010, 0);
    Menu_GetOrSetField_014(g_MenuBuffer_010, 0);
    Menu_GetOrSetField_013(g_MenuBuffer_010, 0);

    g_MenuState_017 = 0;
    g_MenuState_018 = 0;
    g_MenuState_019 = 0;

    if (Core_GetOrSetField_023(g_MenuBuffer_013) != 0) {
        Core_GsDisplaySetup_001(os_pack_ptr(g_MenuBuffer_013), 0);
    }

    g_MenuGpState_008 = 0U;
    return Core_ProcessStep_087(wait_obj);
}
