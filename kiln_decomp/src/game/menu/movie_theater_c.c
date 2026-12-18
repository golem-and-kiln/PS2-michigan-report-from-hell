/* Movie theater / gallery UI archive loader and GS sprite packet initialization. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "sdk/ee_sdk.h"
#include "game_protos.h"
#include "menu/movie_theater_c.h"

static const MtcTexDims k_MtcPanelDims[4][2] = {
    { { 236, 48 }, { 136, 32 } },
    { { 384, 36 }, { 184, 40 } },
    { { 384, 40 }, { 136, 40 } },
    { { 384, 36 }, { 172, 48 } },
};

static const MtcTexDims k_MtcPromptDims[4][2] = {
    { { 64, 32 }, { 52, 32 } },
    { { 64, 32 }, { 64, 32 } },
    { { 40, 32 }, { 52, 32 } },
    { { 40, 32 }, { 52, 32 } },
};

static const MtcTexDims k_MtcItemDims[4][24] = {
    {
        { 384, 60 }, { 384, 60 }, { 384, 80 }, { 384, 80 }, { 384, 56 }, { 336, 56 },
        { 384, 84 }, { 384, 80 }, { 384, 84 }, { 384, 84 }, { 384, 60 }, { 384, 80 },
        { 384, 84 }, { 384, 60 }, { 384, 84 }, { 384, 84 }, { 384, 60 }, { 384, 60 },
        { 384, 84 }, { 384, 80 }, { 384, 104 }, { 384, 84 }, { 384, 60 }, { 384, 80 }
    },
    {
        { 384, 80 }, { 384, 64 }, { 384, 84 }, { 172, 64 }, { 184, 64 }, { 176, 60 },
        { 384, 84 }, { 384, 80 }, { 384, 128 }, { 384, 36 }, { 236, 48 }, { 240, 60 },
        { 136, 32 }, { 176, 32 }, { 120, 64 }, { 116, 64 }, { 180, 64 }, { 384, 84 },
        { 384, 60 }, { 384, 60 }, { 136, 40 }, { 116, 48 }, { 116, 48 }, { 384, 128 }
    },
    {
        { 384, 84 }, { 384, 84 }, { 384, 108 }, { 200, 64 }, { 224, 60 }, { 204, 64 },
        { 384, 84 }, { 384, 84 }, { 384, 128 }, { 384, 40 }, { 384, 36 }, { 384, 60 },
        { 184, 40 }, { 220, 48 }, { 196, 64 }, { 196, 64 }, { 220, 64 }, { 384, 108 },
        { 384, 84 }, { 384, 84 }, { 184, 40 }, { 200, 40 }, { 196, 48 }, { 384, 128 }
    },
    {
        { 384, 84 }, { 384, 60 }, { 384, 84 }, { 200, 64 }, { 192, 60 }, { 196, 64 },
        { 384, 84 }, { 384, 108 }, { 384, 108 }, { 384, 36 }, { 384, 40 }, { 292, 64 },
        { 136, 40 }, { 176, 36 }, { 196, 64 }, { 208, 56 }, { 180, 64 }, { 384, 88 },
        { 384, 60 }, { 384, 60 }, { 228, 32 }, { 212, 48 }, { 200, 40 }, { 384, 104 }
    },
};

static u64 mtc_build_tex0(MtcTexHeader *tex, MtcClutHeader *clut) {
    u32 tbp = (u32)Core_GetOrSetField_028(tex) & 0x3FFFU;
    u32 psm = tex->psm_0c & 0x3FU;
    u32 tw = (tex->dims_08 >> 16) & 0xFU;
    u32 th = (tex->dims_08 >> 24) & 0xFU;
    u32 cbp = (u32)clut->cbp_10 & 0x3FFFU;
    u32 cpsm = (u32)g_AudioSystemState[0] & 0xFU;

    return (u64)tbp
        | (MTC_TEX0_TBW_VAL << MTC_TEX0_TBW_SHIFT)
        | ((u64)psm << MTC_TEX0_PSM_SHIFT)
        | ((u64)tw << MTC_TEX0_TW_SHIFT)
        | ((u64)th << MTC_TEX0_TH_SHIFT)
        | MTC_TEX0_TCC_BIT
        | ((u64)cbp << MTC_TEX0_CBP_SHIFT)
        | ((u64)cpsm << MTC_TEX0_CPSM_SHIFT)
        | MTC_TEX0_CLD_BIT;
}

static u64 mtc_pack_xyz2(u16 x_fixed, u16 y_fixed) {
    return (u64)x_fixed | ((u64)y_fixed << 16) | MTC_XYZ_Z_HIGH;
}

static void mtc_init_flush_packet(MtcFlushPacket *flush_pkt) {
    flush_pkt->dma_tag = MTC_DMA_CNT_2;
    flush_pkt->dma_pad = 0ULL;
    flush_pkt->gif_tag = MTC_GIF_TAG_FLUSH;
    flush_pkt->gif_regs = MTC_GIF_REGS_FLUSH;
    flush_pkt->texflush = MTC_TEXFLUSH_VAL;
}

static void mtc_init_backdrop(MtcBackdropBuffer *buf) {
    MtcTexHeader *tex = mtc_unpack_addr((s32)Archive_GetEntryOffset(mtc_unpack_addr(g_MenuState_024), 1));
    MtcClutHeader *clut = mtc_unpack_addr(Core_UpdateHelper_032(tex));
    u32 tw = (tex->dims_08 >> 16) & 0xFU;
    u32 th = (tex->dims_08 >> 24) & 0xFU;
    f32 s_max = 1.0f / ((f32)(1U << tw) / 640.0f);
    f32 t_max = 1.0f / ((f32)(1U << th) / 448.0f);
    u16 y0 = (u16)(((0x800 - ((s32)g_MathBuffer_001 >> 1)) << 4) & 0xFFFF);
    u16 y1 = (u16)(((0x800 + ((s32)g_MathBuffer_001 >> 1)) << 4) & 0xFFFF);
    s32 view;

    for (view = 0; view < 2; view++) {
        MtcBackdropView *pkt = &buf->views[view];

        pkt->dma_tag = MTC_DMA_CNT_8;
        pkt->dma_pad = 0ULL;
        pkt->gif_tag = MTC_GIF_TAG_BACKDROP;
        pkt->gif_regs = MTC_GIF_REGS_BACKDROP;
        pkt->prim = MTC_PRIM_FAN;

        mtc_init_flush_packet(&buf->flushes[view]);

        pkt->s0 = 0.0f;
        pkt->t0 = 0.0f;
        pkt->s1 = s_max;
        pkt->t1 = 0.0f;
        pkt->s2 = 0.0f;
        pkt->t2 = t_max;
        pkt->s3 = s_max;
        pkt->t3 = t_max;

        pkt->xyz0 = mtc_pack_xyz2(0x6C00U, y0);
        pkt->xyz1 = mtc_pack_xyz2(0x9400U, y0);
        pkt->xyz2 = mtc_pack_xyz2(0x6C00U, y1);
        pkt->xyz3 = mtc_pack_xyz2(0x9400U, y1);

        pkt->rgba0 = MTC_RGBA_WHITE;
        pkt->q0 = 1.0f;
        pkt->rgba1 = MTC_RGBA_WHITE;
        pkt->q1 = 1.0f;
        pkt->rgba2 = MTC_RGBA_WHITE;
        pkt->q2 = 1.0f;
        pkt->rgba3 = MTC_RGBA_WHITE;
        pkt->q3 = 1.0f;

        Core_ProcessStep_080(buf->tex_upload[view], tex);
        pkt->tex0 = mtc_build_tex0(tex, clut);
    }
}

static void mtc_init_sprite_slot(MtcSpriteItem *item, s32 view, s32 entry_idx,
                                 s32 geom_mode, f32 target_w, f32 target_h,
                                 u16 x0, u16 y0, u16 x1, u16 y1) {
    MtcTexHeader *tex = mtc_unpack_addr((s32)Archive_GetEntryOffset(mtc_unpack_addr(g_MenuState_024), entry_idx));
    MtcClutHeader *clut = mtc_unpack_addr(Core_UpdateHelper_032(tex));
    MtcSpritePacket *pkt = &item->views[view];

    pkt->dma_tag = MTC_DMA_CNT_5;
    pkt->dma_pad = 0ULL;
    pkt->gif_tag = MTC_GIF_TAG_SPRITE;
    pkt->gif_regs = MTC_GIF_REGS_SPRITE;
    pkt->prim = MTC_PRIM_SPRITE;

    mtc_init_flush_packet(&item->flushes[view]);
    pkt->s0 = 0.0f;
    pkt->t0 = 0.0f;

    if (geom_mode != 0) {
        u32 tw = (tex->dims_08 >> 16) & 0xFU;
        u32 th = (tex->dims_08 >> 24) & 0xFU;

        pkt->s1 = 1.0f / ((f32)(1U << tw) / target_w);
        pkt->t1 = 1.0f / ((f32)(1U << th) / target_h);
        if (geom_mode == 1) {
            pkt->xyz0 = mtc_pack_xyz2(x0, y0);
            pkt->xyz1 = mtc_pack_xyz2(x1, y1);
        }
        pkt->rgba = MTC_RGBA_WHITE;
        pkt->q = 1.0f;
    }

    Core_ProcessStep_080(item->tex_upload[view], tex);
    pkt->tex0 = mtc_build_tex0(tex, clut);
}

s32 Menu_UpdateStateMachine_001(s32 val_a) {
    void *wait_obj = mtc_unpack_addr(val_a);
    void *range_raw = g_MenuBuffer_022;
    MichFrameRange *range = range_raw;
    u32 entry_id = 0U;
    s32 fd;
    s32 view;
    s32 item;
    u32 lang;

    g_MenuGpState_014 = 0U;
    g_MenuGpState_013 = 0U;

    while (1) {
        fd = Core_ProcessStep_063(g_MenuBuffer_013, 2, &entry_id, 1);
        if (fd >= 0 && Core_UpdateHelper_016(fd) != 0) {
            break;
        }
        Core_ProcessStep_088(wait_obj, 0, 0, 0);
    }

    FrameRange_InitDefault(range, entry_id);
    while (Core_ProcessStep_052(range) < 0 || g_MenuState_025 != 2) {
        Core_ProcessStep_088(wait_obj, 0, 0, 0);
    }

    Boot_ProcessStep_009((s32)entry_id);

    g_MenuBuffer_003 = Boot_ProcessStep_008(0x1C0);
    g_MenuBuffer_004 = Boot_ProcessStep_008(0x2C0);
    g_MenuBuffer_005 = Boot_ProcessStep_008(0x2C0);
    g_MenuBuffer_006 = Boot_ProcessStep_008(0x840);
    g_MenuBuffer_007 = Boot_ProcessStep_008(0x2100);
    g_MenuBuffer_008 = Boot_ProcessStep_008(0x420);

    mtc_init_backdrop(mtc_unpack_addr(g_MenuBuffer_003));
    lang = (u32)g_MenuGpState_002;

    {
        MtcSpriteItem *items_006 = mtc_unpack_addr(g_MenuBuffer_006);
        for (item = 0; item < 6; item++) {
            for (view = 0; view < 2; view++) {
                mtc_init_sprite_slot(&items_006[item], view, item + 7, 0,
                                     0.0f, 0.0f, 0U, 0U, 0U, 0U);
            }
        }
    }

    {
        MtcSpriteItem *items_007 = mtc_unpack_addr(g_MenuBuffer_007);
        for (view = 0; view < 2; view++) {
            for (item = 0; item < 24; item++) {
                const MtcTexDims *dims = &k_MtcItemDims[lang][item];
                u16 x0 = (u16)(((0x800 - (dims->w >> 1)) << 4) & 0xFFFF);
                u16 y0 = (u16)(((0x800 - (dims->h >> 2)) << 4) & 0xFFFF);
                u16 x1 = (u16)(((0x800 + (dims->w >> 1)) << 4) & 0xFFFF);
                u16 y1 = (u16)(((0x800 + (dims->h >> 2)) << 4) & 0xFFFF);

                mtc_init_sprite_slot(&items_007[item], view, item + 0x0F, 1,
                                     (f32)dims->w, (f32)dims->h, x0, y0, x1, y1);
            }
        }
    }

    {
        MtcSpriteItem *items_004 = mtc_unpack_addr(g_MenuBuffer_004);
        MtcSpriteItem *items_005 = mtc_unpack_addr(g_MenuBuffer_005);
        const MtcTexDims *panel = &k_MtcPanelDims[lang][0];

        for (view = 0; view < 2; view++) {
            for (item = 0; item < 2; item++) {
                mtc_init_sprite_slot(&items_004[item], view, item + 0x0D, 2,
                                     (f32)panel->w, (f32)panel->h, 0U, 0U, 0U, 0U);
            }
            for (item = 0; item < 2; item++) {
                u16 y0 = (u16)(((0x818 + (item * 0x10)) << 4) & 0xFFFF);
                u16 y1 = (u16)(((0x828 + (item * 0x10)) << 4) & 0xFFFF);

                mtc_init_sprite_slot(&items_005[item], view, item + 2, 1,
                                     256.0f, 32.0f, 0x7A00U, y0, 0x8A00U, y1);
            }
        }
    }

    {
        MtcSpriteItem *items_008 = mtc_unpack_addr(g_MenuBuffer_008);
        for (item = 0; item < 3; item++) {
            f32 w = (item == 0) ? 32.0f : (f32)k_MtcPromptDims[lang][item - 1].w;
            f32 h = (item == 0) ? 32.0f : (f32)k_MtcPromptDims[lang][item - 1].h;

            for (view = 0; view < 2; view++) {
                mtc_init_sprite_slot(&items_008[item], view, item + 4, 2,
                                     w, h, 0U, 0U, 0U, 0U);
            }
        }
    }

    Boot_ProcessStep_001(g_MenuState_024, 0, 0x9988);
    return 0;
}

s32 Menu_UpdateHelper_009(void) {
    Boot_ProcessStep_009(g_MenuBuffer_008);
    Boot_ProcessStep_009(g_MenuBuffer_007);
    Boot_ProcessStep_009(g_MenuBuffer_006);
    Boot_ProcessStep_009(g_MenuBuffer_005);
    Boot_ProcessStep_009(g_MenuBuffer_004);
    Boot_ProcessStep_009(g_MenuBuffer_003);
    Boot_ProcessStep_009(g_MenuState_024);
    return 0;
}

s32 Menu_GetOrSetField_023(s32 val_a) {
    g_MenuGpState_014 = (u8)val_a;
    return 0;
}
