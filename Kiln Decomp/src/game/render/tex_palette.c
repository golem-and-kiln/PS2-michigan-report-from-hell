/* HUD palette, panel quad/tri/nine-slice widgets, and voice slot initialization. */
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
#include "render/tex_palette.h"

static void *tex_unpack_ptr(s32 addr) {
    uintptr_t raw = (uintptr_t)(u32)addr;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static s32 tex_pack_ptr(const void *ptr) {
    uintptr_t raw = 0;

    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)(u32)raw;
}

static void tex_set_adc_flag(MichHudVertex *vtx, s32 enable_adc) {
    u32 flags = vtx->fog_adc & TEX_PAL_ADC_CLEAR_MASK;

    if (enable_adc != 0) {
        flags |= TEX_PAL_ADC_ENABLE_BIT;
    }
    vtx->fog_adc = flags;
}

static void tex_set_bank_stq(MichHudVertex *verts, f32 u0, f32 v0, f32 u1, f32 v1) {
    verts[0].s = u0;
    verts[0].t = v0;
    verts[0].q = 1.0f;
    verts[1].s = u1;
    verts[1].t = v0;
    verts[1].q = 1.0f;
    verts[2].s = u0;
    verts[2].t = v1;
    verts[2].q = 1.0f;
    verts[3].s = u1;
    verts[3].t = v1;
    verts[3].q = 1.0f;
}

static void tex_clear_transform(MichHudTransformBlock *xf, f32 rgb, f32 alpha) {
    xf->x = 0.0f;
    xf->y = 0.0f;
    xf->z = 0.0f;
    xf->w = 0.0f;
    xf->width = 0.0f;
    xf->height = 0.0f;
    xf->depth = 0.0f;
    xf->pad_1c = 0.0f;
    xf->color_r = rgb;
    xf->color_g = rgb;
    xf->color_b = rgb;
    xf->color_a = alpha;
    xf->aux_0 = 0.0f;
    xf->aux_1 = 0.0f;
    xf->aux_2 = 0.0f;
    xf->aux_3 = 0.0f;
}

static void tex_init_quad_widget(
    MichUiQuadPairWidget *widget,
    f32 x,
    f32 y,
    f32 width,
    f32 height,
    f32 r,
    f32 g,
    f32 b,
    f32 a,
    s32 mode
) {
    Render_ProcessStep_101(tex_pack_ptr(widget));
    widget->xf.x = x;
    widget->xf.y = y;
    widget->xf.z = 0.0f;
    widget->xf.w = 0.0f;
    widget->xf.width = width;
    widget->xf.height = height;
    widget->xf.depth = 0.0f;
    widget->xf.pad_1c = 0.0f;
    widget->xf.color_r = r;
    widget->xf.color_g = g;
    widget->xf.color_b = b;
    widget->xf.color_a = a;

    if (mode == 1) {
        Core_ProcessStep_031(&widget->banks[0], 4, 1, 0, 0, 0, 0);
        Core_ProcessStep_031(&widget->banks[1], 4, 1, 0, 0, 0, 0);
    } else if (mode == 2) {
        Core_ProcessStep_034(&widget->banks[0], 4, 1, 0, 0, 0, 0);
        Core_ProcessStep_034(&widget->banks[1], 4, 1, 0, 0, 0, 0);
    } else {
        Core_ProcessStep_030(&widget->banks[0], 4, 1, 0, 0, 0, 0);
        Core_ProcessStep_030(&widget->banks[1], 4, 1, 0, 0, 0, 0);
    }
}

static s32 tex_mod4_signed(s32 val) {
    s32 rem = val & 3;

    if ((val < 0) && (rem != 0)) {
        rem -= 4;
    }
    return rem;
}

s32 Render_ProcessStep_099(s32 val_a, s32 val_b, s32 val_c) {
    static const MichHudVoicePreset k_voice_presets[TEX_PAL_VOICE_SLOT_CNT] = {
        { 0, 0x26 },  { 1, 0x27 },  { 2, 0x28 },  { 3, 0x29 },  { 4, 0x2A },
        { 5, 0x2B },  { 6, 0x2C },  { 8, 0x2D },  { 7, 0x2E },  { 9, 0x31 },
        { 10, 0x32 }, { 11, 0x33 }, { 12, 0x34 }, { 13, 0x35 }, { 14, 0x36 },
        { 15, 0x37 }, { 16, 0x38 }, { 17, 0x39 }, { 18, 0x3A }, { 19, 0x3B },
    };
    MichTexHudState *hud = tex_unpack_ptr(val_a);
    s32 ready_count;
    s32 i;

    Audio_ProcessStep_040(val_c);
    hud->owner_handle = val_b;
    hud->state_a834 = 0;
    hud->state_a838 = 0;
    hud->state_a83c = 0;
    hud->counter_a85c = 0;
    hud->counter_a860 = 0;
    hud->state_a840 = 0;
    hud->mode_flag_a850 = 1;
    hud->timer_a854 = 0;
    hud->scale_a844 = 448.0f;
    hud->scale_a848 = 96.0f;
    hud->scale_a84c = 64.0f;
    hud->active_flag_a858 = 0;
    hud->phase_a868 = 6;
    hud->step_a86c = 0;
    hud->sub_step_a870 = 0;
    hud->toggle_a874 = 1;
    hud->toggle_a878 = 1;
    hud->budget_a888 = TEX_PAL_DEFAULT_BUDGET;
    hud->budget_state_a88c = 0;
    hud->quota_a890 = TEX_PAL_DEFAULT_BUDGET;
    hud->quota_state_a894 = 0;
    hud->limit_a898 = TEX_PAL_DEFAULT_LIMIT;

    for (i = 0; i < 13; i++) {
        hud->zero_fields_a89c[i] = 0;
    }

    hud->count_a8d0 = TEX_PAL_GRID_DIM;
    hud->sub_flag_a87c = 0;
    hud->sub_flag_a880 = 0;
    hud->sub_flag_a884 = 0;

    ViewportRect_InitDefault(&hud->viewport_rect);
    hud->screen_h_a91c = 0;
    hud->viewport_rect.origin_x = 0x4E;
    hud->viewport_rect.origin_y = 0x16;

    Audio_ProcessStep_038(val_a, tex_pack_ptr(hud->extra_slot_a), 1);
    Audio_ProcessStep_038(val_a, tex_pack_ptr(hud->extra_slot_b), 1);
    Audio_ProcessStep_038(val_a, tex_pack_ptr(hud->extra_slot_c), 0);
    Audio_ProcessStep_038(val_a, tex_pack_ptr(hud->extra_slot_d), 0);

    for (i = 0; i < TEX_PAL_VOICE_SLOT_CNT; i++) {
        s32 slot_addr = tex_pack_ptr(&hud->voice_slots[k_voice_presets[i].slot_index]);

        Render_UpdateHelper_020(slot_addr);
        Render_UpdateHelper_019(slot_addr, hud->owner_handle, k_voice_presets[i].sound_id);
    }

    do {
        Audio_ProcessStep_042();
        /* TODO: game_protos.h declares Core_ProcessStep_088(void *obj_a, val_b, val_c, val_d); binary passes val_c only. */
        Core_ProcessStep_088(tex_unpack_ptr(val_c), 0, 0, 0);
        ready_count = 0;

        for (i = 0; i < TEX_PAL_VOICE_SLOT_CNT; i++) {
            s32 slot_idx = k_voice_presets[i].slot_index;

            if (Render_GetOrSetField_011(&hud->voice_slots[slot_idx]) == TEX_PAL_VOICE_READY) {
                ready_count++;
            }
        }
    } while (ready_count != TEX_PAL_VOICE_SLOT_CNT);

    Audio_ProcessStep_037(val_a);
    return Render_UpdateStateMachine_001(val_a);
}

s32 Render_GetOrSetField_011(void *obj_a) {
    MichHudVoiceSlot *slot = obj_a;

    return VoiceSlot_IsActive(slot->voice_handle);
}

s32 Render_UpdateHelper_019(s32 val_a, s32 val_b, s32 val_c) {
    MichHudVoiceSlot *slot = tex_unpack_ptr(val_a);
    s32 voice_id = Audio_ProcessStep_041();

    slot->voice_handle = voice_id;
    if (voice_id >= 0) {
        return VoiceSlot_Activate(voice_id, val_b, val_c);
    }
    return voice_id;
}

void Render_UpdateHelper_020(s32 val_a) {
    MichHudVoiceSlot *slot = tex_unpack_ptr(val_a);

    Audio_ProcessStep_044(slot->sub_a, 3);
    Audio_ProcessStep_044(slot->sub_b, 3);
}

static void tex_init_hud_widgets(MichTexHudState *hud, s32 hud_addr) {
    f32 screen_h = (f32)hud->screen_h_a91c;
    f32 bar_y = (f32)(-96 - hud->screen_h_a91c);
    f32 group_x_base;
    s32 i;

    Render_ProcessStep_103(tex_pack_ptr(&hud->bg_frame));
    hud->bg_frame.xf.width = 4640.0f;
    hud->bg_frame.xf.height = screen_h;
    hud->bg_frame.xf.depth = 0.0f;
    hud->bg_frame.xf.pad_1c = 0.0f;
    hud->bg_frame.xf.color_r = 80.0f;
    hud->bg_frame.xf.color_g = 80.0f;
    hud->bg_frame.xf.color_b = 80.0f;
    hud->bg_frame.xf.color_a = 80.0f;
    hud->bg_frame.corner_size = 32.0f;

    Render_ProcessStep_103(tex_pack_ptr(&hud->main_panel));
    hud->main_panel.xf.x = 0.0f;
    hud->main_panel.xf.y = (f32)(hud->screen_h_a91c - 160);
    hud->main_panel.xf.z = 0.0f;
    hud->main_panel.xf.w = 0.0f;
    hud->main_panel.xf.width = 1440.0f;
    hud->main_panel.xf.height = 48.0f;
    hud->main_panel.xf.depth = 0.0f;
    hud->main_panel.xf.pad_1c = 0.0f;
    hud->main_panel.xf.color_r = 128.0f;
    hud->main_panel.xf.color_g = 128.0f;
    hud->main_panel.xf.color_b = 128.0f;
    hud->main_panel.xf.color_a = 128.0f;
    hud->main_panel.corner_size = 32.0f;

    Render_ProcessStep_102(tex_pack_ptr(&hud->tri_left));
    hud->tri_left.xf.x = -1440.0f;
    hud->tri_left.xf.y = (f32)(hud->screen_h_a91c - 272);
    hud->tri_left.xf.z = 0.0f;
    hud->tri_left.xf.w = 0.0f;
    hud->tri_left.xf.width = 96.0f;
    hud->tri_left.xf.height = 48.0f;
    hud->tri_left.xf.depth = 0.0f;
    hud->tri_left.xf.pad_1c = 0.0f;
    hud->tri_left.xf.color_r = 128.0f;
    hud->tri_left.xf.color_g = 128.0f;
    hud->tri_left.xf.color_b = 128.0f;
    hud->tri_left.xf.color_a = 128.0f;

    Render_ProcessStep_102(tex_pack_ptr(&hud->tri_right));
    hud->tri_right.xf.x = -4640.0f;
    hud->tri_right.xf.y = 0.0f;
    hud->tri_right.xf.z = 0.0f;
    hud->tri_right.xf.w = 0.0f;
    hud->tri_right.xf.width = 128.0f;
    hud->tri_right.xf.height = 64.0f;
    hud->tri_right.xf.depth = 0.0f;
    hud->tri_right.xf.pad_1c = 0.0f;
    hud->tri_right.xf.color_r = 128.0f;
    hud->tri_right.xf.color_g = 128.0f;
    hud->tri_right.xf.color_b = 128.0f;
    hud->tri_right.xf.color_a = 128.0f;

    tex_init_quad_widget(&hud->quad_a, -1440.0f, (f32)(hud->screen_h_a91c - 160), 57.0f, 48.0f, 128.0f, 128.0f, 128.0f, 128.0f, 0);
    tex_init_quad_widget(&hud->quad_n, -4384.0f, bar_y, 4384.0f, 64.0f, 128.0f, 128.0f, 115.0f, 128.0f, 0);
    tex_init_quad_widget(&hud->quad_o, 0.0f, bar_y, 4384.0f, 64.0f, 128.0f, 128.0f, 115.0f, 128.0f, 0);
    tex_init_quad_widget(&hud->quad_j, -4512.0f, bar_y, 128.0f, 64.0f, 128.0f, 128.0f, 128.0f, 128.0f, 0);
    Render_ProcessStep_100(&hud->quad_j, 0.0f, 0.0f, 0.5f, 1.0f);
    tex_init_quad_widget(&hud->quad_k, 4512.0f, bar_y, 128.0f, 64.0f, 128.0f, 128.0f, 128.0f, 128.0f, 0);
    Render_ProcessStep_100(&hud->quad_k, 0.5f, 0.0f, 1.0f, 1.0f);
    tex_init_quad_widget(&hud->quad_l, 0.0f, bar_y, 4384.0f, 64.0f, 128.0f, 128.0f, 128.0f, 128.0f, 0);
    Render_ProcessStep_100(&hud->quad_l, 0.0f, 0.0f, 5.0f, 1.0f);
    tex_init_quad_widget(&hud->quad_p, 0.0f, bar_y, 128.0f, 128.0f, 128.0f, 128.0f, 128.0f, 128.0f, 0);

    tex_init_quad_widget(&hud->quad_b, -3456.0f, (f32)(hud->screen_h_a91c - 240), 1024.0f, 128.0f, 128.0f, 128.0f, 128.0f, 64.0f, 0);
    for (i = 0; i < 5; i++) {
        f32 slot_x = (hud->quad_b.xf.x + (f32)(i * 0xE0)) - 784.0f;
        f32 slot_y = 8.0f + (32.0f + hud->quad_b.xf.y);

        tex_init_quad_widget(&hud->group_5a[i], slot_x, slot_y, 128.0f, 128.0f, 128.0f, 128.0f, 128.0f, 64.0f, 0);
    }

    tex_init_quad_widget(&hud->quad_c, 928.0f, (f32)(240 - hud->screen_h_a91c), 512.0f, 128.0f, 128.0f, 128.0f, 128.0f, 64.0f, 0);
    tex_init_quad_widget(&hud->quad_d, 848.0f, (f32)(176 - hud->screen_h_a91c), 96.0f, 8.0f, 128.0f, 128.0f, 128.0f, 128.0f, 1);

    group_x_base = 256.0f + (hud->quad_c.xf.x + hud->quad_c.xf.width);
    for (i = 0; i < 8; i++) {
        tex_init_quad_widget(&hud->group_8a[i], group_x_base + (f32)(i * 320), hud->quad_c.xf.y, 256.0f, 128.0f, 128.0f, 128.0f, 128.0f, 64.0f, 0);
    }

    tex_init_quad_widget(&hud->quad_e, 0.0f, 0.0f, 128.0f, 64.0f, 128.0f, 0.0f, 0.0f, 128.0f, 0);
    for (i = 0; i < 8; i++) {
        tex_init_quad_widget(&hud->group_8b[i], 0.0f, 0.0f, 0.0f, 0.0f, 128.0f, 128.0f, 128.0f, 128.0f, 2);
    }

    tex_init_quad_widget(&hud->quad_f, -4000.0f, 48.0f + hud->quad_c.xf.y, 256.0f, 128.0f, 128.0f, 128.0f, 128.0f, 64.0f, 0);
    tex_init_quad_widget(&hud->quad_q, 0.0f, 0.0f, 1024.0f, 256.0f, 128.0f, 128.0f, 128.0f, 64.0f, 0);
    tex_init_quad_widget(&hud->quad_g, 1184.0f, -128.0f, 512.0f, 128.0f, 128.0f, 0.0f, 0.0f, 255.0f, 0);
    tex_init_quad_widget(&hud->quad_h, 0.0f, 0.0f, 5120.0f, (f32)(hud->cell_step_a90c / 2), 0.0f, 0.0f, 0.0f, 128.0f, 2);
    tex_init_quad_widget(&hud->quad_i, 4128.0f, (f32)(hud->screen_h_a91c + 128), 1024.0f, 64.0f, 64.0f, 64.0f, 64.0f, 128.0f, 0);

    for (i = 0; i < 4; i++) {
        tex_init_quad_widget(&hud->group_4[i], (f32)(-4000 + (i * 512)), 48.0f + hud->quad_c.xf.y, 256.0f, 128.0f, 128.0f, 128.0f, 128.0f, 64.0f, 0);
    }

    for (i = 0; i < 2; i++) {
        f32 gx = (f32)(((2 * i) - 1) * 384);

        tex_init_quad_widget(&hud->group_2[i], gx, (f32)(hud->screen_h_a91c + 96), 192.0f, 96.0f, 128.0f, 128.0f, 128.0f, 64.0f, 0);
    }
    Render_ProcessStep_100(&hud->group_2[0], 0.0f, 0.0f, 0.5f, 1.0f);
    Render_ProcessStep_100(&hud->group_2[1], 0.5f, 0.0f, 1.0f, 1.0f);

    tex_init_quad_widget(&hud->quad_m, -384.0f, (f32)(hud->screen_h_a91c + 96), 192.0f, 96.0f, 128.0f, 128.0f, 128.0f, 64.0f, 0);

    group_x_base = 256.0f + (hud->quad_f.xf.x + hud->quad_f.xf.width);
    for (i = 0; i < 6; i++) {
        tex_init_quad_widget(&hud->group_6[i], group_x_base + (f32)(i * 320), hud->quad_c.xf.y, 256.0f, 128.0f, 128.0f, 128.0f, 128.0f, 64.0f, 0);
    }

    Audio_ProcessStep_039(hud_addr, 0);
}

static void tex_init_hud_grid(MichTexHudState *hud) {
    s32 row_h = hud->cell_step_a90c / TEX_PAL_GRID_DIM;
    s32 bank;
    s32 row;
    s32 col;
    s32 pat_val;
    s32 pat_idx;

    Core_ProcessStep_030(&hud->grid_banks[0], 4, TEX_PAL_GRID_CELLS, 0, 0, 0, 0);
    Core_ProcessStep_030(&hud->grid_banks[1], 4, TEX_PAL_GRID_CELLS, 0, 0, 0, 0);

    for (bank = 0; bank < 2; bank++) {
        s32 y_cur = 0;

        for (row = 0; row < TEX_PAL_GRID_DIM; row++) {
            s32 y_next = y_cur + row_h;
            s32 x_cur = 0x6C00;

            for (col = 0; col < TEX_PAL_GRID_DIM; col++) {
                s32 cell_idx = (row * TEX_PAL_GRID_DIM) + col;
                MichHudVertex *v = hud->grid_banks[bank].cells[cell_idx];
                s32 x_next = x_cur + 0x800;
                u16 y_top = (u16)(hud->grid_base_y_a918 + y_cur);
                u16 y_bot = (u16)(hud->grid_base_y_a918 + y_next);

                v[0].x = (u16)x_cur;
                v[0].y = y_top;
                v[0].z_packed = 0xFFFFFFFFU;
                v[1].x = (u16)x_next;
                v[1].y = y_top;
                v[1].z_packed = 0xFFFFFFFFU;
                v[2].x = (u16)x_cur;
                v[2].y = y_bot;
                v[2].z_packed = 0xFFFFFFFFU;
                v[3].x = (u16)x_next;
                v[3].y = y_bot;
                v[3].z_packed = 0xFFFFFFFFU;

                tex_set_adc_flag(&v[0], 1);
                tex_set_adc_flag(&v[1], 1);
                tex_set_adc_flag(&v[3], 0);
                tex_set_adc_flag(&v[2], 0);

                tex_set_bank_stq(v, 0.0f, 0.0f, 1.0f, 1.0f);
                x_cur = x_next;
            }
            y_cur = y_next;
        }
    }

    pat_val = 0;
    for (pat_idx = 0; pat_idx < TEX_PAL_GRID_CELLS; pat_idx += TEX_PAL_GRID_DIM) {
        s32 step;

        for (step = 0; step < TEX_PAL_GRID_DIM; step++) {
            hud->grid_pattern[pat_idx + step] = (s16)pat_val;
            pat_val = tex_mod4_signed(pat_val + 1);
        }
    }
}

s32 Render_UpdateStateMachine_001(s32 val_a) {
    MichTexHudState *hud = tex_unpack_ptr(val_a);

    tex_init_hud_widgets(hud, val_a);
    tex_init_hud_grid(hud);

    /* TODO: game_protos.h declares Audio_ProcessStep_036(val_a, val_b); binary also sets third reg to 0. */
    Audio_ProcessStep_036(val_a, 0);
    Audio_ProcessStep_036(val_a, 1);
    return Audio_ProcessStep_036(val_a, 2);
}

s32 Render_ProcessStep_100(void *obj_a, f32 scalar_a, f32 scalar_b, f32 scalar_c, f32 scalar_d) {
    MichUiQuadPairWidget *widget = obj_a;

    tex_set_bank_stq(widget->banks[0].verts, scalar_a, scalar_b, scalar_c, scalar_d);
    tex_set_bank_stq(widget->banks[1].verts, scalar_a, scalar_b, scalar_c, scalar_d);
    return 0;
}

s32 Render_ProcessStep_101(s32 val_a) {
    MichUiQuadPairWidget *widget = tex_unpack_ptr(val_a);
    s32 bank;
    s32 vert;

    Core_ProcessStep_031(&widget->banks[0], 4, 1, 0, 0, 0, 0);
    Core_ProcessStep_031(&widget->banks[1], 4, 1, 0, 0, 0, 0);
    tex_clear_transform(&widget->xf, 128.0f, 128.0f);

    for (bank = 0; bank < 2; bank++) {
        tex_set_bank_stq(widget->banks[bank].verts, 0.0f, 0.0f, 1.0f, 1.0f);
        for (vert = 0; vert < 4; vert++) {
            tex_set_adc_flag(&widget->banks[bank].verts[vert], 0);
        }
    }
    return 0;
}

s32 Render_ProcessStep_102(s32 val_a) {
    MichUiTriPairWidget *widget = tex_unpack_ptr(val_a);
    s32 bank;
    s32 vert;

    Audio_ProcessStep_048(&widget->banks[0], 3, 1, 0, 0, 0, 0);
    Audio_ProcessStep_048(&widget->banks[1], 3, 1, 0, 0, 0, 0);
    tex_clear_transform(&widget->xf, 128.0f, 128.0f);

    for (bank = 0; bank < 2; bank++) {
        for (vert = 0; vert < 3; vert++) {
            tex_set_adc_flag(&widget->banks[bank].verts[vert], 0);
        }
    }
    return 0;
}

s32 Render_ProcessStep_103(s32 val_a) {
    MichUiNineSliceWidget *widget = tex_unpack_ptr(val_a);
    s32 bank;
    s32 quad;

    Core_ProcessStep_031(&widget->banks[0], 4, 4, 0, 0, 0, 0);
    Core_ProcessStep_031(&widget->banks[1], 4, 4, 0, 0, 0, 0);
    tex_clear_transform(&widget->xf, 128.0f, 128.0f);
    widget->corner_size = 0.0f;

    for (bank = 0; bank < 2; bank++) {
        MichHudVertex *verts = widget->banks[bank].verts;

        for (quad = 0; quad < 4; quad++) {
            s32 base = quad * 4;

            tex_set_adc_flag(&verts[base + 0], 1);
            tex_set_adc_flag(&verts[base + 1], 1);
            tex_set_adc_flag(&verts[base + 3], 0);
            tex_set_adc_flag(&verts[base + 2], 0);
        }
    }
    return 0;
}
