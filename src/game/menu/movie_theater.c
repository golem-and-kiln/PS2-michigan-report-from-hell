/* PS2 PAL 50Hz/60Hz video mode and initial language selection boot screen. */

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
#include "menu/movie_theater.h"

static const char *const k_MtYoshiBinPaths[4] = {
    "YOSHI\\YOSHI_E.BIN",
    "YOSHI\\YOSHI_F.BIN",
    "YOSHI\\YOSHI_I.BIN",
    "YOSHI\\YOSHI_S.BIN",
};

static const MtTexDims k_MtVideoSpriteDims[8] = {
    { 640, 84 },
    { 532, 64 },
    { 532, 64 },
    { 532, 64 },
    { 532, 64 },
    { 640, 76 },
    { 640, 76 },
    { 640, 164 },
};

static const s16 k_MtVideoSpriteCenters[8][2] = {
    { 0x800, 0x800 },
    { 0x800, 0x79C },
    { 0x800, 0x7BC },
    { 0x800, 0x7D0 },
    { 0x800, 0x7E4 },
    { 0x820, 0x830 },
    { 0x820, 0x830 },
    { 0x820, 0x830 },
};

static const s16 k_MtPromptRects[4][4] = {
    { 0x79A0, 0x7B00, 0x8660, 0x7D80 },
    { 0x79A0, 0x7D80, 0x8660, 0x8000 },
    { 0x79A0, 0x8000, 0x8660, 0x8280 },
    { 0x79A0, 0x8280, 0x8660, 0x8500 },
};

static u64 mt_pack_xyz(s32 x, s32 y) {
    u64 lo = (u64)(u16)x | ((u64)(u16)y << 16);
    return lo | MT_XYZ_Z_HIGH;
}

static void mt_init_sprite_item(MtSpriteItem *item, s32 ctx, s32 archive_addr, s32 slot_idx,
                                f32 disp_w, f32 disp_h, u64 xyz0, u64 xyz1) {
    void *raw_arch = mt_unpack_ptr(archive_addr);
    u32 entry_off = Archive_GetEntryOffset(raw_arch, slot_idx);
    void *raw_tex = mt_unpack_ptr((s32)entry_off);
    MtTexHeader *tex_hdr = raw_tex;
    s32 clut_addr = Core_UpdateHelper_032(raw_tex);
    void *raw_clut = mt_unpack_ptr(clut_addr);
    MtClutHeader *clut_hdr = raw_clut;
    MtFlushPacket *flush = &item->flushes[ctx];
    MtSpritePacket *pkt = &item->views[ctx];
    u64 tw = (u64)((tex_hdr->dims_08 >> 16) & 0x0FU);
    u64 th = (u64)((tex_hdr->dims_08 >> 24) & 0x0FU);
    f32 tex_w = (f32)(1U << tw);
    f32 tex_h = (f32)(1U << th);
    u64 tbp = (u64)(u32)Core_GetOrSetField_028(raw_tex) & 0x3FFFULL;
    u64 cbp = (u64)(u32)(clut_hdr->cbp_10) & 0x3FFFULL;
    u64 psm = (u64)(tex_hdr->psm_0c & 0x3FU);
    u64 cpsm = (u64)((u32)g_MathBuffer_001 & 0x0FU);
    u64 tex0 = 0ULL;

    flush->dma_tag = MT_DMA_CNT_2;
    flush->dma_pad = 0ULL;
    flush->gif_tag = MT_GIF_TAG_FLUSH;
    flush->gif_regs = MT_GIF_REGS_FLUSH;
    flush->texflush = MT_TEXFLUSH_VAL;

    Core_ProcessStep_080(item->tex_upload[ctx], raw_tex);

    pkt->dma_tag = MT_DMA_CNT_5;
    pkt->dma_pad = 0ULL;
    pkt->gif_tag = MT_GIF_TAG_SPRITE;
    pkt->gif_regs = MT_GIF_REGS_SPRITE;
    pkt->prim = MT_PRIM_SPRITE;

    pkt->s0 = 0.0f;
    pkt->t0 = 0.0f;
    pkt->s1 = 1.0f / (tex_w / disp_w);
    pkt->t1 = 1.0f / (tex_h / disp_h);
    pkt->rgba = MT_RGBA_BRIGHT;
    pkt->q = 1.0f;

    tex0 |= tbp;
    tex0 |= (MT_TEX0_TBW_VAL << MT_TEX0_TBW_SHIFT);
    tex0 |= (psm << MT_TEX0_PSM_SHIFT);
    tex0 |= (tw << MT_TEX0_TW_SHIFT);
    tex0 |= (th << MT_TEX0_TH_SHIFT);
    tex0 |= MT_TEX0_TCC_BIT;
    tex0 |= (cbp << MT_TEX0_CBP_SHIFT);
    tex0 |= (cpsm << MT_TEX0_CPSM_SHIFT);
    tex0 |= MT_TEX0_CLD_BIT;
    pkt->tex0 = tex0;

    pkt->xyz0 = xyz0;
    pkt->xyz1 = xyz1;
}

static void mt_init_fade_packets(MtFadePacket *fade_pkts) {
    s32 ctx;

    for (ctx = 0; ctx < 2; ctx++) {
        MtFadePacket *pkt = &fade_pkts[ctx];

        pkt->dma_tag = MT_DMA_CNT_3;
        pkt->dma_pad = 0ULL;
        pkt->gif_tag = MT_GIF_TAG_FADE;
        pkt->gif_regs = MT_GIF_REGS_FADE;
        pkt->prim = MT_PRIM_FADE;
        pkt->xyz0 = mt_pack_xyz(0x6C00, 0x7900);
        pkt->xyz1 = mt_pack_xyz(0x9400, 0x8700);
        pkt->rgba = (u32)MT_FADE_ALPHA_MAX << MT_RGBA_ALPHA_SHIFT;
        pkt->q = 1.0f;
    }
}

static void mt_submit_sprite_item(MtDisplayContext *disp_arr, s32 ctx, MtSpriteItem *item) {
    s32 head_addr = mt_pack_ptr(&disp_arr[ctx].main_head);

    Core_ProcessStep_076(head_addr, mt_pack_ptr(&item->views[ctx]), 0);
    Core_ProcessStep_076(head_addr, mt_pack_ptr(&item->flushes[ctx]), 0);
    Core_ProcessStep_077(head_addr, mt_pack_ptr(item->tex_upload[ctx]), 0);
}

static void mt_reset_video_mode(s32 omode, s16 height) {
    s32 env_tag;

    g_MathBuffer_001 = height;
    mt_gs_reset_graph(0, 1, omode, 1);
    GS_PRIV_BGCOLOR = 0ULL;
    mt_gs_set_def_dbuff_dc(g_BootBuffer_009, (s16)g_AudioSystemState[0], MT_SCREEN_WIDTH, height, 2, 0x30, 1);
    mt_gs_set_def_alpha_env(g_BootBuffer_016, 0);
    SCE__sceGsSetDefAlphaEnv2(g_BootBuffer_017, 0);
    mt_flush_cache(0);
    env_tag = Core_ProcessStep_075(mt_pack_ptr(&g_BootState_047));
    Core_ProcessStep_060(env_tag);
    env_tag = Core_ProcessStep_075(mt_pack_ptr(&g_BootState_052));
    Core_ProcessStep_060(env_tag);
    mt_gs_sync_v(0);
    g_BootState_062 = 0U;
}

static s32 mt_load_yoshi_entry(void *wait_obj, s32 entry_idx, MichFrameRange *range, s16 *ready_flag) {
    s32 load_buf = 0;
    s32 handle;

    if (Core_GetOrSetField_023(g_MenuBuffer_013) == 0) {
        (void)k_MtYoshiBinPaths[g_MenuGpState_002];
        /* TODO: game_protos.h declares Core_GetOrSetField_022(void); binary passes (g_MenuBuffer_013, k_MtYoshiBinPaths[g_MenuGpState_002]). */
        while (Core_GetOrSetField_022() < 0) {
            Core_ProcessStep_088(wait_obj, 0, 0, 0);
        }
    }

    while (1) {
        handle = Core_ProcessStep_063(g_MenuBuffer_013, entry_idx, &load_buf, 1);
        if (handle >= 0 && Core_UpdateHelper_016(handle) != 0) {
            break;
        }
        Core_ProcessStep_088(wait_obj, 0, 0, 0);
    }

    FrameRange_InitDefault(range, (u32)load_buf);
    while (Core_ProcessStep_052(range) < 0 || *ready_flag != 2) {
        Core_ProcessStep_088(wait_obj, 0, 0, 0);
    }

    return load_buf;
}

static void mt_build_video_mode_sprites(MtSpriteItem *ntsc_pkts, MtSpriteItem *extra_pkts) {
    s32 ctx;
    s32 i;

    for (ctx = 0; ctx < 2; ctx++) {
        mt_init_sprite_item(&ntsc_pkts[0], ctx, g_MenuState_011, 0, 320.0f, 448.0f,
                            mt_pack_xyz(0x6C00, 0x7900), mt_pack_xyz(0x8000, 0x8700));
        mt_init_sprite_item(&ntsc_pkts[1], ctx, g_MenuState_011, 1, 320.0f, 448.0f,
                            mt_pack_xyz(0x8000, 0x7900), mt_pack_xyz(0x9400, 0x8700));

        for (i = 0; i < 8; i++) {
            s32 hw = k_MtVideoSpriteDims[i].w >> 1;
            s32 qh = k_MtVideoSpriteDims[i].h >> 2;
            s32 cx = k_MtVideoSpriteCenters[i][0];
            s32 cy = k_MtVideoSpriteCenters[i][1];
            u64 xyz0 = mt_pack_xyz((cx - hw) << 4, (cy - qh) << 4);
            u64 xyz1 = mt_pack_xyz((cx + hw) << 4, (cy + qh) << 4);

            mt_init_sprite_item(&extra_pkts[i], ctx, g_MenuState_011, 2 + i,
                                (f32)k_MtVideoSpriteDims[i].w, (f32)k_MtVideoSpriteDims[i].h,
                                xyz0, xyz1);
        }
    }
}

static void mt_render_fade_frame(MtDisplayContext *disp_arr, MtFadePacket *fade_pkts,
                                 u8 fade_alpha, void *wait_obj) {
    s32 ctx = g_RenderViewContext;
    MtFadePacket *pkt = &fade_pkts[ctx];

    pkt->rgba = (u32)fade_alpha << MT_RGBA_ALPHA_SHIFT;
    pkt->q = 1.0f;
    Core_ProcessStep_076(mt_pack_ptr(&disp_arr[ctx].overlay_head), mt_pack_ptr(pkt), 0);
    Menu_ProcessStep_004();
    mt_flush_cache(0);
    Core_ProcessStep_088(wait_obj, 0, 0, 0);
}

s32 Menu_VideoModeBootScreen_001(s32 val_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e, s32 val_f) {
    void *wait_obj = mt_unpack_ptr(val_a);
    void *raw_menu = g_MenuBuffer_013;
    MtMenuBufferState *menu = raw_menu;
    void *raw_disp = g_DisplayBufferState;
    MtDisplayContext *disp_arr = raw_disp;
    s32 prompt_buf;
    s32 extra_buf = 0;
    MtSpriteItem *prompt_pkts;
    MtSpriteItem *ntsc_pkts;
    MtSpriteItem *extra_pkts;
    MtFadePacket *fade_pkts;
    u8 state = 1U;
    u8 mode_sel = 0U;
    u8 fade_alpha = MT_FADE_ALPHA_MAX;
    u8 test_timer = 0U;
    u8 running = 1U;
    s32 ctx;
    s32 i;
    void *raw_field;

    (void)val_b;
    (void)val_c;
    (void)val_d;
    (void)val_e;
    (void)val_f;

    prompt_pkts = mt_unpack_ptr(Boot_ProcessStep_008(0x580));
    ntsc_pkts = mt_unpack_ptr(Boot_ProcessStep_008(0x2C0));
    extra_pkts = mt_unpack_ptr(Boot_ProcessStep_008(0xB00));

    prompt_buf = mt_load_yoshi_entry(wait_obj, 6, &menu->prompt_range, &g_MenuState_010);

    for (ctx = 0; ctx < 2; ctx++) {
        for (i = 0; i < 4; i++) {
            u64 xyz0 = mt_pack_xyz(k_MtPromptRects[i][0], k_MtPromptRects[i][1]);
            u64 xyz1 = mt_pack_xyz(k_MtPromptRects[i][2], k_MtPromptRects[i][3]);

            mt_init_sprite_item(&prompt_pkts[i], ctx, g_MenuState_009, i,
                                204.0f, 80.0f, xyz0, xyz1);
        }
    }

    g_MenuBuffer_001 = Boot_ProcessStep_008(0x80);
    fade_pkts = mt_unpack_ptr(g_MenuBuffer_001);
    mt_init_fade_packets(fade_pkts);

    Menu_ProcessStep_003(val_a);
    if (Core_GetOrSetField_023(g_MenuBuffer_013) != 0) {
        Core_GsDisplaySetup_001(mt_pack_ptr(g_MenuBuffer_013), 0);
    }

    while (running != 0U) {
        u16 confirm_mask = g_RenderConst_001;
        u16 cancel_mask = g_RenderConst_002;
        void *raw_pad = g_ActivePadState;
        MtPadOverlay *pad = raw_pad;
        u16 pad_hold = pad->btn_hold_a | pad->btn_hold_b;
        u16 pad_trig = pad->btn_trig_a | pad->btn_trig_b;

        (void)pad_hold;
        ctx = g_RenderViewContext;

        switch (state) {
        case 0U:
            extra_buf = mt_load_yoshi_entry(wait_obj, 5, &menu->extra_range, &g_MenuState_012);
            mt_build_video_mode_sprites(ntsc_pkts, extra_pkts);
            state = 3U;
            break;

        case 1U:
            if (fade_alpha > 0U) {
                fade_alpha = (u8)(fade_alpha - MT_FADE_ALPHA_STEP);
            } else {
                fade_alpha = 0U;
                state = 2U;
            }
            mt_render_fade_frame(disp_arr, fade_pkts, fade_alpha, wait_obj);
            break;

        case 2U:
            if ((pad_trig & MT_PAD_DPAD_UP) != 0U) {
                g_MenuGpState_002 = (g_MenuGpState_002 == 0U) ? 3U : (u8)(g_MenuGpState_002 - 1U);
            } else if ((pad_trig & MT_PAD_DPAD_DOWN) != 0U) {
                g_MenuGpState_002 = (u8)((g_MenuGpState_002 + 1U) & 3U);
            }
            if ((pad_hold & confirm_mask) != 0U) {
                state = 0U;
            }
            for (i = 0; i < 4; i++) {
                prompt_pkts[i].views[ctx].rgba =
                    (i == (s32)g_MenuGpState_002) ? MT_RGBA_BRIGHT : MT_RGBA_DIM;
                prompt_pkts[i].views[ctx].q = 1.0f;
                mt_submit_sprite_item(disp_arr, ctx, &prompt_pkts[i]);
            }
            mt_render_fade_frame(disp_arr, fade_pkts, fade_alpha, wait_obj);
            break;

        case 3U:
            if ((pad_trig & MT_PAD_DPAD_UP) != 0U) {
                mode_sel = (mode_sel == 0U) ? 2U : (u8)(mode_sel - 1U);
            } else if ((pad_trig & MT_PAD_DPAD_DOWN) != 0U) {
                mode_sel = (mode_sel == 2U) ? 0U : (u8)(mode_sel + 1U);
            }
            if ((pad_hold & confirm_mask) != 0U) {
                if (mode_sel == 2U) {
                    test_timer = MT_NTSC_TEST_FRAMES;
                    state = 4U;
                    mt_reset_video_mode(MT_GS_VIDEO_NTSC, MT_SCREEN_H_NTSC);
                } else {
                    state = 5U;
                    mt_render_fade_frame(disp_arr, fade_pkts, fade_alpha, wait_obj);
                    break;
                }
            } else if ((pad_hold & cancel_mask) != 0U) {
                state = 0U;
            }

            mt_submit_sprite_item(disp_arr, ctx, &extra_pkts[1]);
            for (i = 0; i < 3; i++) {
                extra_pkts[2 + i].views[ctx].rgba =
                    (i == (s32)mode_sel) ? MT_RGBA_BRIGHT : MT_RGBA_DIM;
                extra_pkts[2 + i].views[ctx].q = 1.0f;
                mt_submit_sprite_item(disp_arr, ctx, &extra_pkts[2 + i]);
            }
            mt_submit_sprite_item(disp_arr, ctx, &extra_pkts[5 + (s32)mode_sel]);
            mt_render_fade_frame(disp_arr, fade_pkts, fade_alpha, wait_obj);
            break;

        case 4U:
            if (test_timer == 0U) {
                state = 3U;
                mt_reset_video_mode(MT_GS_VIDEO_PAL, MT_SCREEN_H_PAL);
            } else {
                test_timer--;
            }
            DrawColorGlobals_SetRgba(0x80U, 0x80U, 0x80U, 0x7FU);
            DrawOriginGlobals_SetSubpixelPos(0xDC, 0x14);
            sprintf(menu->ntsc_text_buf, "TESTING NTSC %d", (s32)test_timer);
            Menu_UpdateHelper_004(menu->ntsc_text_buf);
            mt_submit_sprite_item(disp_arr, ctx, &extra_pkts[0]);
            mt_submit_sprite_item(disp_arr, ctx, &ntsc_pkts[0]);
            mt_submit_sprite_item(disp_arr, ctx, &ntsc_pkts[1]);
            mt_render_fade_frame(disp_arr, fade_pkts, fade_alpha, wait_obj);
            break;

        case 5U:
            if (fade_alpha < MT_FADE_ALPHA_MAX) {
                fade_alpha = (u8)(fade_alpha + MT_FADE_ALPHA_STEP);
                mt_render_fade_frame(disp_arr, fade_pkts, fade_alpha, wait_obj);
            } else {
                fade_alpha = MT_FADE_ALPHA_MAX;
                running = 0U;
            }
            break;

        default:
            Menu_ProcessStep_004();
            mt_flush_cache(0);
            Core_ProcessStep_088(wait_obj, 0, 0, 0);
            break;
        }
    }

    mt_flush_cache(0);
    Core_ProcessStep_088(wait_obj, 0, 0, 0);

    Boot_ProcessStep_009(g_MenuBuffer_001);
    Boot_ProcessStep_009(mt_pack_ptr(prompt_pkts));
    Boot_ProcessStep_009(mt_pack_ptr(extra_pkts));
    Boot_ProcessStep_009(mt_pack_ptr(ntsc_pkts));
    Boot_ProcessStep_009(prompt_buf);
    Boot_ProcessStep_009(extra_buf);
    Boot_ProcessStep_009(g_MenuState_011);
    Boot_ProcessStep_009(g_MenuState_009);

    mt_flush_cache(0);
    Core_ProcessStep_088(wait_obj, 0, 0, 0);

    if (mode_sel == 0U) {
        Render_ProcessStep_098(mt_pack_ptr(g_StageEntityState), 0);
        g_MovieGpState_038 = 0U;
        g_MathBuffer_001 = MT_SCREEN_H_PAL;
    } else {
        Render_ProcessStep_098(mt_pack_ptr(g_StageEntityState), 1);
        g_MovieGpState_038 = 1U;
        mt_reset_video_mode(MT_GS_VIDEO_NTSC, MT_SCREEN_H_NTSC);
    }

    {
        f32 scr_h = (f32)g_MathBuffer_001;
        f32 scissor_y = (4096.0f - scr_h) / 2.0f;
        f32 half_h = scr_h / 2.0f;

        Core_GetOrSetField_033(1728.0f, scissor_y, 640.0f, scr_h);
        Core_GetOrSetField_034(1728.0f, scissor_y, 640.0f, scr_h);
        Core_GetOrSetField_031(-160.0f, -half_h, 320.0f, scr_h);
        Core_GetOrSetField_032(-160.0f, -half_h, 320.0f, scr_h);
    }

    raw_field = mt_unpack_ptr(Field_GetOrSetField_015(mt_pack_ptr(g_MenuRenderWork)) + 0x10);
    Anim_UpdateStateMachine_001(raw_field, 0, 0, 0, 0, 0);
    Field_ProcessStep_030(mt_pack_ptr(g_MenuRenderWork));
    Menu_UpdateHelper_003();
    g_MenuGpState_003 = 0U;

    if (Core_GetOrSetField_023(g_MenuBuffer_013) != 0) {
        Core_GsDisplaySetup_001(mt_pack_ptr(g_MenuBuffer_013), 0);
    }

    return Core_ProcessStep_087(wait_obj);
}
