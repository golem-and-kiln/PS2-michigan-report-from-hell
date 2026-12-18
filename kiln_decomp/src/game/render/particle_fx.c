/* HUD gauge/bar animation, flicker state machine, and overlay widget submission. */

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
#include "render/particle_fx.h"

static void *pfx_unpack_obj(s32 handle) {
    uintptr_t raw = (uintptr_t)(u32)handle;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static s32 pfx_pack_obj(void *obj) {
    uintptr_t raw = 0;

    memcpy(&raw, &obj, sizeof(raw));
    return (s32)(u32)raw;
}

static void pfx_set_rgba(MichPfxWidget *w, f32 r, f32 g, f32 b, f32 a) {
    w->color_r = r;
    w->color_g = g;
    w->color_b = b;
    w->color_a = a;
}

static void pfx_update_bar_pct(MichPfxHudObj *fx) {
    if (fx->bar_pct_a834 != 0.0f) {
        f32 scaled = (PFX_BAR_SCALE_NUM_F * fx->bar_pct_a834) / PFX_BAR_SCALE_DEN_F -
                     PFX_BAR_HALF_OFFSET_F;
        fx->bar_val_e90 = scaled;
        fx->widgets[0].val_1c0 = scaled;
    } else {
        fx->bar_val_e90 = -PFX_BAR_HALF_OFFSET_F;
        fx->widgets[0].val_1c0 = -PFX_BAR_HALF_OFFSET_F;
    }
}

static s32 pfx_clamp_bar_px(s32 numerator, s32 denom) {
    s32 val;

    if (numerator < 0) {
        numerator = 0;
    }
    val = (s32)((PFX_BAR_MAX_WIDTH_F / (f32)denom) * (f32)numerator);
    if (val >= PFX_BAR_MAX_WIDTH) {
        val = PFX_BAR_MAX_WIDTH;
    }
    if (val <= 0) {
        val = 0;
    }
    return val;
}

static void pfx_update_pulse_pair(s32 *active, s32 *counter, MichPfxWidget *w) {
    if (*active != 1) {
        return;
    }
    if (*counter >= PFX_PULSE_HALF && *counter < PFX_PULSE_FULL) {
        w->val_1d0 -= 2.0f;
        w->val_1d4 -= 1.0f;
    } else if (*counter < PFX_PULSE_HALF) {
        w->val_1d0 += 2.0f;
        w->val_1d4 += 1.0f;
    }
    if (*counter < PFX_PULSE_FULL) {
        (*counter)++;
    } else {
        *counter = 0;
        *active = 0;
    }
}

static void pfx_render_inactive_hud(s32 val_a, MichPfxHudObj *fx) {
    s32 i;

    /* TODO: game_protos.h omits s32 val_c ($a2) parameter on Audio_ProcessStep_036. */
    Audio_ProcessStep_036(val_a, fx->audio_param_a8cc);
    for (i = 0; i < 4; i++) {
        Render_ProcessStep_106(val_a, &fx->widgets[38 + i]);
    }
    Render_GetOrSetField_012(pfx_pack_obj(fx->desc_a370));
    Audio_ProcessStep_032(val_a, fx->blk_6a0);
    Render_TrigCalc_001(val_a, fx->blk_d30);
    Render_ProcessStep_106(val_a, &fx->widgets[0]);
    pfx_update_bar_pct(fx);
    Render_ProcessStep_106(val_a, &fx->widgets[49]);
    Render_GetOrSetField_012(pfx_pack_obj(fx->desc_a6f0));
    Render_ProcessStep_106(val_a, &fx->widgets[36]);
    Render_GetOrSetField_012(pfx_pack_obj(fx->desc_a1f0));
    if (fx->mode_a86c == 0 || fx->mode_a86c == 2 || fx->mode_a86c == 3) {
        if (fx->sub_icon_visible_a8d8 != 0U) {
            Render_ProcessStep_106(val_a, &fx->widgets[37]);
            Render_GetOrSetField_012(pfx_pack_obj(fx->desc_a270));
        }
    }
}

s32 Render_ProcessStep_104(s32 val_a) {
    MichPfxHudObj *fx = pfx_unpack_obj(val_a);
    s32 diff0;
    s32 diff1;
    s32 i;

    if (fx->active_flag == 0) {
        return 0;
    }

    Render_ProcessStep_105(val_a);
    Render_UpdateStateMachine_003(val_a);

    if (fx->overlay_active_a8c8 != 0) {
        Render_ProcessStep_106(val_a, &fx->widgets[48]);
        Render_GetOrSetField_012(pfx_pack_obj(fx->desc_a670));
    }

    if (fx->hud_visible_a874 == 0) {
        return 0;
    }

    if (fx->overlay_active_a8c8 == 0) {
        Render_UpdateStateMachine_002(val_a);
        if (fx->mode_a83c != 0) {
            if (fx->mode_a83c == 1) {
                pfx_set_rgba(&fx->widgets[4], 128.0f, 0.0f, 0.0f, 128.0f);
            } else {
                pfx_set_rgba(&fx->widgets[4], 128.0f, 128.0f, 128.0f, 128.0f);
            }
            Render_ProcessStep_106(val_a, &fx->widgets[4]);
            switch (fx->mode_a83c) {
                case 1:
                    Render_GetOrSetField_012(pfx_pack_obj(fx->desc_9f70));
                    break;
                case 2:
                    Render_GetOrSetField_012(pfx_pack_obj(fx->desc_9ff0));
                    break;
                case 3:
                    Render_GetOrSetField_012(pfx_pack_obj(fx->desc_a570));
                    break;
                default:
                    Render_GetOrSetField_012(pfx_pack_obj(fx->desc_a5f0));
                    break;
            }
        }
    }

    if (fx->hud_active_a878 == 0) {
        pfx_render_inactive_hud(val_a, fx);
        return 0;
    }

    if (fx->mode_a86c == 2) {
        Render_ProcessStep_106(val_a, &fx->widgets[35]);
        Render_ProcessStep_106(val_a, &fx->widgets[36]);
        Render_GetOrSetField_012(pfx_pack_obj(fx->desc_a1f0));
    } else if (fx->mode_a86c == 3 || fx->mode_a86c == 5) {
        Render_ProcessStep_106(val_a, &fx->widgets[36]);
        Render_GetOrSetField_012(pfx_pack_obj(fx->desc_a1f0));
    }

    if (fx->mode_a86c == 0 || fx->mode_a86c == 2 || fx->mode_a86c == 3) {
        if (fx->sub_icon_visible_a8d8 != 0U) {
            Render_ProcessStep_106(val_a, &fx->widgets[37]);
            Render_GetOrSetField_012(pfx_pack_obj(fx->desc_a270));
        }
    }

    Audio_ProcessStep_032(val_a, fx->blk_10);
    Audio_ProcessStep_032(val_a, fx->blk_6a0);
    Render_TrigCalc_001(val_a, fx->blk_d30);

    if (fx->side_a8a0 == 1) {
        fx->trig_offset_1040 = PFX_TRIG_OFFSET_F;
        Render_TrigCalc_002(val_a, fx->blk_ee0, 0x5A);
    } else if (fx->side_a8a0 == 2) {
        fx->trig_offset_1040 = -PFX_TRIG_OFFSET_F;
        Render_TrigCalc_002(val_a, fx->blk_ee0, 0x10E);
    }

    Render_ProcessStep_106(val_a, &fx->widgets[0]);
    Render_ProcessStep_106(val_a, &fx->widgets[1]);
    Render_GetOrSetField_012(pfx_pack_obj(fx->desc_9e70));
    Render_ProcessStep_106(val_a, &fx->widgets[2]);
    Render_GetOrSetField_012(pfx_pack_obj(fx->desc_9ef0));
    Render_ProcessStep_106(val_a, &fx->widgets[47]);
    Render_GetOrSetField_012(pfx_pack_obj(fx->desc_a3f0));

    diff0 = fx->bar_max_a898 - fx->bar_cur_a89c;
    if (diff0 <= 0) {
        diff0 = 0;
    }
    {
        f32 fill = (PFX_BAR_MAX_WIDTH_F / (f32)fx->bar_max_a898) * (f32)diff0;
        fx->widgets[45].val_1d0 = fill;
        fx->widgets[46].val_1d0 = fill;
        fx->widgets[46].val_1c0 = PFX_BAR_MAX_WIDTH_F - fill;
    }

    diff1 = fx->gauge_a_val_a88c - fx->gauge_b_val_a894;
    if (diff1 == 0) {
        fx->widgets[47].val_1c0 = 0.0f;
    } else if (diff1 > 0) {
        s32 px = pfx_clamp_bar_px(fx->gauge_a_max_a888 - diff1, fx->gauge_a_max_a888);
        fx->widgets[47].val_1c0 = (f32)(PFX_BAR_MAX_WIDTH - px);
    } else {
        s32 px = pfx_clamp_bar_px(fx->gauge_b_max_a890 + diff1, fx->gauge_b_max_a890);
        fx->widgets[47].val_1c0 = (f32)(-(PFX_BAR_MAX_WIDTH - px));
    }

    if (fx->prev_gauge_b_a8b4 != fx->gauge_b_val_a894) {
        fx->prev_gauge_b_a8b4 = fx->gauge_b_val_a894;
        fx->pulse_active_0 = 1;
    }
    if (fx->prev_gauge_a_a8b0 != fx->gauge_a_val_a88c) {
        fx->prev_gauge_a_a8b0 = fx->gauge_a_val_a88c;
        fx->pulse_active_1 = 1;
    }
    if (fx->pulse_active_0 == 1 || fx->pulse_active_1 == 1) {
        fx->pulse_active_2 = 1;
    }

    pfx_update_pulse_pair(&fx->pulse_active_0, &fx->counter_0, &fx->widgets[42]);
    pfx_update_pulse_pair(&fx->pulse_active_1, &fx->counter_1, &fx->widgets[43]);

    if (fx->pulse_active_2 == 1) {
        if (fx->counter_2 >= PFX_PULSE_HALF && fx->counter_2 < PFX_PULSE_FULL) {
            fx->widgets[47].val_1d0 -= 2.0f;
        } else if (fx->counter_2 < PFX_PULSE_HALF) {
            fx->widgets[47].val_1d0 += 2.0f;
        }
        if (fx->counter_2 < PFX_PULSE_FULL) {
            fx->counter_2++;
        } else {
            fx->counter_2 = 0;
            fx->pulse_active_2 = 0;
        }
    }

    Render_ProcessStep_106(val_a, &fx->widgets[42]);
    Render_ProcessStep_106(val_a, &fx->widgets[43]);
    Render_GetOrSetField_012(pfx_pack_obj(fx->desc_a470));

    if (fx->widgets[45].val_1d0 >= 0.0f) {
        Audio_ProcessStep_031(val_a, &fx->widgets[45]);
    }
    if (fx->widgets[46].val_1c0 > PFX_BAR_MAX_WIDTH_F) {
        Audio_ProcessStep_031(val_a, &fx->widgets[46]);
    }

    if (fx->flash_flag_a8d4 != 0) {
        pfx_set_rgba(&fx->widgets[44], 255.0f, 255.0f, 255.0f, 128.0f);
        fx->flash_flag_a8d4 = 0;
    } else {
        pfx_set_rgba(&fx->widgets[44], 128.0f, 128.0f, 128.0f, 128.0f);
    }

    Render_ProcessStep_106(val_a, &fx->widgets[44]);
    Render_GetOrSetField_012(pfx_pack_obj(fx->desc_a4f0));
    Render_ProcessStep_106(val_a, &fx->widgets[3]);
    Render_ProcessStep_106(val_a, &fx->widgets[18]);
    Render_GetOrSetField_012(pfx_pack_obj(fx->desc_a170));

    for (i = 0; i < fx->count_a8d0; i++) {
        Render_ProcessStep_106(val_a, &fx->widgets[5 + i]);
    }
    Render_GetOrSetField_012(pfx_pack_obj(fx->desc_a070));

    for (i = 0; i < 8; i++) {
        Render_ProcessStep_106(val_a, &fx->widgets[10 + i]);
    }
    for (i = 0; i < 6; i++) {
        Render_ProcessStep_106(val_a, &fx->widgets[19 + i]);
    }
    Render_GetOrSetField_012(pfx_pack_obj(fx->desc_a0f0));

    g_RenderGpState_001--;
    if (g_RenderGpState_001 == PFX_BLINK_HALF) {
        fx->widgets[18].color_a = 0.0f;
    } else if (g_RenderGpState_001 == 0U) {
        fx->widgets[18].color_a = 64.0f;
        g_RenderGpState_001 = PFX_BLINK_PERIOD;
    }
    if (g_ActorBuffer_001 != 0) {
        fx->widgets[18].color_a = 64.0f;
    }

    g_RenderGpState_002--;
    for (i = 0; i < 5; i++) {
        if (i == fx->count_a8d0 - 1) {
            if (g_ActorBuffer_001 != 0) {
                fx->widgets[5 + i].color_a = 64.0f;
                g_RenderGpState_002 = PFX_BLINK_HALF;
            } else if (g_RenderGpState_002 == 0xFU) {
                fx->widgets[5 + i].color_a = 0.0f;
            } else if (g_RenderGpState_002 == 0U) {
                fx->widgets[5 + i].color_a = 64.0f;
                g_RenderGpState_002 = PFX_BLINK_HALF;
            }
        } else {
            fx->widgets[5 + i].color_a = 64.0f;
        }
    }

    pfx_update_bar_pct(fx);
    return 0;
}

s32 Render_GetOrSetField_012(s32 val_a) {
    u8 *base = pfx_unpack_obj(val_a);

    return Audio_UpdateHelper_031(pfx_pack_obj(base + 0x10), PFX_DESC_CMD_TYPE);
}

s32 Render_ProcessStep_105(s32 val_a) {
    MichPfxHudObj *fx = pfx_unpack_obj(val_a);

    if (fx->anim_mode == 2) {
        fx->widgets[34].color_a = 128.0f;
        Render_ProcessStep_106(val_a, &fx->widgets[34]);
        return 0;
    }
    if (fx->anim_mode != 1) {
        return 0;
    }

    switch (fx->flicker_phase) {
        case 0:
            fx->flicker_timer = rand() % 15;
            fx->flicker_phase++;
            break;
        case 1:
            fx->flicker_timer--;
            if (fx->flicker_timer < 0) {
                if ((rand() % 2) == 0) {
                    Audio_UpdateHelper_003(PFX_SFX_BANK, PFX_SFX_CLICK_A);
                } else {
                    Audio_UpdateHelper_003(PFX_SFX_BANK, PFX_SFX_CLICK_B);
                }
                fx->flicker_phase++;
                fx->flicker_timer = rand() % 15;
            }
            fx->widgets[34].color_a = 0.0f;
            break;
        case 2:
            fx->flicker_timer--;
            if (fx->flicker_timer < 0) {
                fx->flicker_timer = rand() % 15;
                if ((rand() % 10) < 5) {
                    fx->flicker_phase = 1;
                } else {
                    fx->flicker_phase = 3;
                }
            }
            fx->widgets[34].color_a = (f32)(rand() % 128);
            break;
        case 3:
            fx->flicker_timer--;
            if (fx->flicker_timer < 0) {
                fx->flicker_phase = 2;
                fx->flicker_timer = rand() % 15;
            }
            fx->widgets[34].color_a = 128.0f;
            break;
        default:
            break;
    }

    Render_ProcessStep_106(val_a, &fx->widgets[34]);
    return 0;
}
