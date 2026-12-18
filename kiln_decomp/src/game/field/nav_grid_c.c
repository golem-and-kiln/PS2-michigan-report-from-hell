/* Field navigation/scene controller state machine, ambient/fog blending, and actor flag dispatch. */
#include <math.h>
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
#include "input/pad_driver.h"
#include "field/nav_grid_c.h"

static const MichNavStageLightSpec k_NavStageLightSpecs[6] = {
    { 75.0f,  { 0 }, 75.0f,  0.0f,    5500.0f,  16.0f, 17.0f, 12.0f, { 0 } },
    { 120.0f, { 0 }, 120.0f, 0.0f,    1200.0f,  31.0f, 30.0f, 22.0f, { 0 } },
    { 120.0f, { 0 }, 100.0f, 0.0f,    1500.0f,  41.0f, 32.0f, 22.0f, { 0 } },
    { 120.0f, { 0 }, 200.0f, 0.0f,    1100.0f,  10.0f,  8.0f,  4.0f, { 0 } },
    { 4.0f,   { 0 }, 4.0f,   1000.0f, 10000.0f, 18.0f, 21.0f, 15.0f, { 0 } },
    { 4.0f,   { 0 }, 4.0f,   0.0f,    10000.0f,  0.0f,  0.0f,  0.0f, { 0 } }
};

static void *field_nc_unpack_obj(s32 handle) {
    uintptr_t raw = (uintptr_t)(u32)handle;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static s32 field_nc_pack_obj(void *obj) {
    uintptr_t raw = 0;

    memcpy(&raw, &obj, sizeof(raw));
    return (s32)(u32)raw;
}

static MichNavWorkBlock *field_nc_get_work(MichNavCtrlActorHeader *ctrl) {
    return field_nc_unpack_obj(ctrl->work_ptr);
}

static MichNavCtrlActorHeader *field_nc_get_slots(MichNavWorkBlock *work) {
    return field_nc_unpack_obj(work->actor_slots_ptr);
}

static void field_nc_trigger_rect_sound(s32 x, s32 y) {
    MichRectConfig rect;

    ViewportRect_InitDefault(&rect);
    rect.origin_x = x;
    rect.origin_y = y;
    Audio_ProcessStep_007(field_nc_pack_obj(&rect));
}

static void field_nc_reset_flags(MichNavFlagBlock *flags, s32 flags_ptr) {
    (void)flags_ptr;
    flags->state_flag_68 = 0U;
    flags->active_slot_6c = -1;
    flags->timer_70 = 0;
    /* game_protos.h declares Field_GetOrSetField_059(void); binary passes (flags, 0..4, 0). */
    Field_GetOrSetField_059();
    Field_GetOrSetField_059();
    Field_GetOrSetField_059();
    Field_GetOrSetField_059();
    Field_GetOrSetField_059();
}

static s32 field_nc_stage_ptr(void) {
    void *stage_raw = g_StageEntityState;

    return field_nc_pack_obj(stage_raw);
}

static void field_nc_update_cam_input(MichNavWorkBlock *work) {
    MichNavCtrlActorHeader *slots = field_nc_get_slots(work);
    void *player = field_nc_unpack_obj(slots->head.actor_ptrs[0]);
    void *partner = field_nc_unpack_obj(slots->head.actor_ptrs[1]);
    void *pad_raw = g_ActivePadState;
    MichPadDriverState *pad = pad_raw;
    s32 can_toggle = 1;

    if (Audio_GetOrSetField_041(player) == 0) {
        can_toggle = 0;
    } else if (ScenarioProgress_IsPhaseActive(partner) != 0 ||
               Field_GetOrSetField_057(field_nc_stage_ptr()) != 1 ||
               Field_GetOrSetField_056(player) != 0xB ||
               g_ActorBuffer_001 != 0 ||
               (pad->buttons_held & 0xCU) == 0U) {
        can_toggle = 0;
    }

    if (can_toggle == 0) {
        g_ActorBuffer_001 = 0;
        return;
    }

    if (Audio_GetOrSetField_031() != 0) {
        return;
    }

    if (Field_GetOrSetField_055(player) == 7) {
        if (pad->buttons_trigger == 0x800U) {
            s8 stick_y = (s8)pad->axes[3].scaled_value;
            f64 mag = fabs((f64)stick_y);

            if (mag > 0.1) {
                g_ActorBuffer_001 ^= 1;
                if (g_ActorBuffer_001 != 0) {
                    Audio_UpdateHelper_003(0x4E, 8);
                }
            }
        }
        return;
    }

    if (pad->buttons_trigger == 0x800U) {
        g_ActorBuffer_001 ^= 1;
        Field_UpdateHelper_014(slots->head.actor_ptrs[0]);
        if (g_ActorBuffer_001 != 0) {
            Audio_UpdateHelper_003(0x4E, 8);
        }
    }
}

static void field_nc_update_partner_yaw(MichNavWorkBlock *work) {
    MichNavCtrlActorHeader *slots = field_nc_get_slots(work);
    void *player = field_nc_unpack_obj(slots->head.actor_ptrs[0]);
    void *partner = field_nc_unpack_obj(slots->head.actor_ptrs[1]);
    f32 partner_pos[4];
    f32 player_pos[4];
    f32 player_rot[4];
    f32 dx;
    f32 dz;
    f32 yaw_diff;
    const f32 pi_val = 3.1415927f;
    const f32 two_pi = 6.2831855f;

    Audio_GetOrSetField_044(partner, partner_pos);
    partner_pos[1] += 80.0f;
    if (Audio_TrigCalc_002(slots->head.actor_ptrs[0], partner_pos) != 0) {
        Field_GetOrSetField_053(field_nc_stage_ptr(), 0);
        return;
    }

    Audio_GetOrSetField_044(player, player_pos);
    Audio_GetOrSetField_046(player, player_rot);
    dx = partner_pos[0] - player_pos[0];
    dz = partner_pos[2] - player_pos[2];
    yaw_diff = atan2f(dx, dz) - player_rot[1];
    if (yaw_diff > pi_val) {
        yaw_diff -= two_pi;
    } else if (yaw_diff < -pi_val) {
        yaw_diff += two_pi;
    }

    Field_GetOrSetField_053(field_nc_stage_ptr(), (yaw_diff <= 0.0f) ? 1 : 2);
}

static void field_nc_handle_camera_four_mode(MichNavWorkBlock *work) {
    MichNavCtrlActorHeader *slots = field_nc_get_slots(work);
    void *player = field_nc_unpack_obj(slots->head.actor_ptrs[0]);
    void *partner = field_nc_unpack_obj(slots->head.actor_ptrs[1]);
    MichNavActorInfo *target = field_nc_unpack_obj(Audio_GetOrSetField_050(player));
    void *pad_raw = g_ActivePadState;
    MichPadDriverState *pad = pad_raw;
    s32 trigger_action = 0;

    if (Actor_UpdateHelper_035(work->flags_2524_ptr) != 0 || target == NULL) {
        return;
    }

    if (target->type_2c == 0xFF01U || target->type_2c == 0xEFF1U ||
        target->type_2c == 0xEFF0U || target->type_2c != 0x000EU) {
        return;
    }

    switch ((target->flags_28 >> 19) & 0xFFU) {
    case NAV_ACTOR_KIND_DIRECT:
    case NAV_ACTOR_KIND_BUTTON:
        if ((pad->buttons_trigger & g_RenderConst_001) != 0U) {
            field_nc_trigger_rect_sound(0x4E, 3);
            trigger_action = 1;
        }
        break;
    case NAV_ACTOR_KIND_AUTO:
        trigger_action = 1;
        break;
    case NAV_ACTOR_KIND_NONE:
        trigger_action = 0;
        break;
    case NAV_ACTOR_KIND_NEAR_A:
    case NAV_ACTOR_KIND_NEAR_B: {
        f32 dx = target->pos[0] - g_FieldBuffer_008[0];
        f32 dy = target->pos[1] - g_FieldBuffer_009[0];
        f32 dz = target->pos[2] - g_FieldBuffer_010[0];
        f32 dist_sq = (dy * dy) + (dx * dx) + (dz * dz);

        if (dist_sq < 300.0f && (pad->buttons_trigger & g_RenderConst_001) != 0U) {
            field_nc_trigger_rect_sound(0x4E, 3);
            trigger_action = 1;
        }
        break;
    }
    case NAV_ACTOR_KIND_PLAYER_STATE:
        trigger_action = (Field_GetOrSetField_051(player) >= 0x3D) ? 1 : 0;
        break;
    default:
        break;
    }

    if (ScenarioProgress_IsPhaseActive(partner) != 0) {
        u32 slot_id = (target->flags_28 >> 3) & 0xFFFFU;

        if (work->stage_id != 4 || work->room_id != 1 ||
            target->type_2c != 0x000EU || slot_id != 0x85U) {
            target = NULL;
        }
    }

    if (trigger_action == 1 && target != NULL) {
        Audio_ProcessStep_066(work->flags_2524_ptr, (s32)((target->flags_28 >> 3) & 0xFFFFU));
    }
}

static void field_nc_handle_active_actor(MichNavCtrlActorHeader *ctrl, MichNavWorkBlock *work) {
    MichNavCtrlActorHeader *slots = field_nc_get_slots(work);
    void *player = field_nc_unpack_obj(slots->head.actor_ptrs[0]);
    void *partner = field_nc_unpack_obj(slots->head.actor_ptrs[1]);
    void *third = field_nc_unpack_obj(slots->head.actor_ptrs[2]);
    void *pad_raw = g_ActivePadState;
    MichPadDriverState *pad = pad_raw;

    if ((pad->buttons_trigger & g_RenderConst_001) == 0U) {
        if (ctrl->target_actor_5430 == 0) {
            ctrl->target_actor_5430 = 0;
        } else {
            MichNavActorInfo *tgt = field_nc_unpack_obj(ctrl->target_actor_5430);
            u32 kind = (tgt->flags_28 >> 19) & 0xFFU;

            if ((kind == 5U || kind == 4U || kind == 3U || kind == 1U) && tgt->type_2c != 0x000DU) {
                ctrl->target_actor_5430 = 0;
            }
        }
    }

    if (Audio_GetOrSetField_031() == 0 && ctrl->mode_53dc != NAV_CTRL_MODE_EVENT_5 &&
        ctrl->target_actor_5430 != 0) {
        MichNavActorInfo *tgt = field_nc_unpack_obj(ctrl->target_actor_5430);
        u16 type = tgt->type_2c;

        if (type == 0x000DU) {
            ctrl->mode_53dc = NAV_CTRL_MODE_EVENT_5;
        } else if (type == 0x000CU || type == 0x000BU) {
            ctrl->mode_53dc = NAV_CTRL_MODE_EVENT_6;
        } else if (type == 4U || type == 6U || type == 5U) {
            s32 slot_id = (s32)((tgt->flags_28 >> 3) & 0xFFFFU);

            if (Audio_UpdateHelper_046(work->flags_2524_ptr, slot_id) == 0) {
                u32 kind = (tgt->flags_28 >> 19) & 0xFFU;
                s32 skip_trigger = 0;

                if (kind == 4U) {
                    if ((s32)(s8)Menu_GetOrSetField_035() < 0) {
                        skip_trigger = 1;
                    }
                }
                if (skip_trigger == 0) {
                    Audio_ProcessStep_066(work->flags_2524_ptr, slot_id);
                }
            }
        }
    }

    if (Actor_UpdateHelper_035(work->flags_2524_ptr) == 0) {
        if (ctrl->flag_544c != 0) {
            ctrl->flag_544c = 0;
        }
    } else {
        MichNavFlagBlock *flags = field_nc_unpack_obj(work->flags_2524_ptr);

        Field_GetOrSetField_049(field_nc_stage_ptr(), Field_GetOrSetField_050(flags));
        Audio_ProcessStep_063(flags);
        ctrl->flag_544c = 1;
    }

    if (ctrl->mode_53dc != NAV_CTRL_MODE_PHASE_10) {
        if (Audio_GetOrSetField_041(player) == 0) {
            ctrl->mode_53dc = NAV_CTRL_MODE_DOOR_CUT;
        } else {
            if (Audio_GetOrSetField_041(third) != 0 &&
                ScenarioProgress_IsPhaseActive(partner) != 0) {
                if (ctrl->mode_53dc == NAV_CTRL_MODE_PHASE_11) {
                    void *equip_raw = g_MathFieldWork;
                    const MichEquipSlots *equip = equip_raw;

                    if (EquipSlots_HasAnyAssigned(equip) != 0) {
                        /* game_protos.h declares (void); binary passes g_MathFieldWork. */
                        Audio_GetOrSetField_102();
                    }
                    ctrl->mode_53dc = NAV_CTRL_MODE_PHASE_11;
                } else if (ctrl->mode_53dc != NAV_CTRL_MODE_DOOR_CUT) {
                    ctrl->mode_53dc = NAV_CTRL_MODE_PHASE_9;
                    return;
                }
            }

            if (Audio_GetOrSetField_039(player) != 0) {
                f32 pos_buf[4];
                f32 rot_buf[4];

                Audio_GetOrSetField_043(player, pos_buf);
                Audio_GetOrSetField_045(player, rot_buf);
                Audio_GetOrSetField_040(player);
            }
        }
    }
}

static void field_nc_update_scene_lighting(MichNavCtrlActorHeader *ctrl, MichNavWorkBlock *work, s32 fade_up) {
    const MichNavStageLightSpec *spec = &k_NavStageLightSpecs[work->scene_light_idx];
    s32 prev_progress;
    s32 inv_progress;
    f32 t;

    if (fade_up == 0) {
        f32 step = 4096.0f / (1.0f + spec->fade_down_rate);
        ctrl->progress_d0a0 = (s32)((f32)ctrl->progress_d0a0 - step);
        if (ctrl->progress_d0a0 < 0) {
            ctrl->progress_d0a0 = 0;
        }
    } else {
        f32 step = 4096.0f / (1.0f + spec->fade_up_rate);
        ctrl->progress_d0a0 = (s32)((f32)ctrl->progress_d0a0 + step);
        if (ctrl->progress_d0a0 >= 0x800) {
            ctrl->progress_d0a0 = 0x800;
        }
    }

    prev_progress = ctrl->progress_d0a0;
    inv_progress = 0x800 - prev_progress;
    t = (f32)prev_progress;

    ctrl->rgb_r_546c = (s32)((t * spec->target_r) / 4096.0f + (f32)((inv_progress * ctrl->rgb_base_r_5478) / 2048));
    ctrl->rgb_g_5470 = (s32)((t * spec->target_g) / 4096.0f + (f32)((inv_progress * ctrl->rgb_base_g_547c) / 2048));
    ctrl->rgb_b_5474 = (s32)((t * spec->target_b) / 4096.0f + (f32)((inv_progress * ctrl->rgb_base_b_5480) / 2048));

    ctrl->arg_slot_5450 = (s32)(spec->base_fog_near +
        ((f32)inv_progress * ((f32)ctrl->param_545c - spec->base_fog_near)) / 4096.0f);
    ctrl->arg_slot_5454 = (s32)((t * ((f32)ctrl->arg_slot_5450 + spec->base_fog_far)) / 4096.0f +
        (f32)((inv_progress * ctrl->arg_slot_5460) / 2048));
}

s32 Field_UpdateStateMachine_003(s32 val_a) {
    MichNavCtrlActorHeader *ctrl = field_nc_unpack_obj(val_a);
    MichNavWorkBlock *work = field_nc_get_work(ctrl);
    f32 sp_40[4];

    if (Audio_GetOrSetField_031() == 0 && g_FieldGpState_016 == 0U) {
        g_FieldGpState_016 = 1U;
    }

    work->actor_mgr_ptr = Field_GetOrSetField_021(val_a);

    if (Actor_UpdateHelper_035(work->flags_2524_ptr) == 0) {
        field_nc_update_cam_input(work);
    }

    Field_GetOrSetField_054(field_nc_stage_ptr(), g_ActorBuffer_001);
    field_nc_update_partner_yaw(work);

    if (g_ActorBuffer_001 == 0) {
        if (Field_GetOrSetField_052(field_nc_unpack_obj(work->sub_251c_ptr)) != 0) {
            ctrl->mode_53dc = NAV_CTRL_MODE_EVENT_7;
        } else {
            Render_ProcessStep_111(ctrl);
            Actor_ProcessStep_028(&ctrl->actor_mgr_5490, ctrl->mode_53dc);

            if (ctrl->mode_53dc == NAV_CTRL_MODE_IDLE) {
                MichNavCtrlActorHeader *slots = field_nc_get_slots(work);
                s32 found = Audio_GetOrSetField_048(field_nc_unpack_obj(slots->head.actor_ptrs[1]));

                ctrl->target_actor_5430 = found;
                if (found != 0) {
                    MichNavActorInfo *info = field_nc_unpack_obj(found);
                    if (((info->flags_28 >> 19) & 0xFFU) != 5U) {
                        found = 0;
                        ctrl->target_actor_5430 = 0;
                    }
                }
                if (found == 0) {
                    found = Audio_GetOrSetField_048(field_nc_unpack_obj(slots->head.actor_ptrs[0]));
                    ctrl->target_actor_5430 = found;
                    if (found != 0) {
                        MichNavActorInfo *info = field_nc_unpack_obj(found);
                        if (((info->flags_28 >> 19) & 0xFFU) != 5U) {
                            ctrl->target_actor_5430 = 0;
                        }
                    }
                }
            } else if (Actor_UpdateHelper_035(work->flags_2524_ptr) != 0) {
                MichNavFlagBlock *flags = field_nc_unpack_obj(work->flags_2524_ptr);

                if (Event_UpdateHelper_004(flags) != 0 &&
                    Audio_UpdateHelper_046(work->flags_2524_ptr, flags->active_slot_6c) == 0) {
                    Audio_ProcessStep_066(work->flags_2524_ptr, flags->active_slot_6c);
                    field_nc_reset_flags(flags, work->flags_2524_ptr);
                }
            } else if (ctrl->cam_sub_170 != 0U) {
                s32 slot_id;

                ctrl->cam_sub_170 = 0U;
                slot_id = Actor_ProcessStep_074(&ctrl->cam_sub_170);
                ctrl->head.bytes.slot_flag_04 = ctrl->byte_171;
                Audio_ProcessStep_066(work->flags_2524_ptr, slot_id);
            } else {
                MichNavCtrlActorHeader *slots = field_nc_get_slots(work);
                void *player = field_nc_unpack_obj(slots->head.actor_ptrs[0]);

                if (Field_GetOrSetField_056(player) == 4) {
                    field_nc_handle_camera_four_mode(work);
                } else {
                    field_nc_handle_active_actor(ctrl, work);
                }
            }
        }
    }

    Field_ProcessStep_055(ctrl, ctrl->arg_slot_5450, ctrl->arg_slot_5454);

    switch (ctrl->mode_53dc) {
    case NAV_CTRL_MODE_IDLE:
    case NAV_CTRL_MODE_ACTIVE:
        Field_ProcessStep_056(ctrl);
        break;
    case NAV_CTRL_MODE_CAM_SYNC:
        /* game_protos.h declares (void); original thunk forwards ctrl to sub-entry of Render_ProcessStep_110. */
        Field_GetOrSetField_069();
        break;
    case NAV_CTRL_MODE_DOOR_CUT:
        Field_ProcessStep_059(ctrl, 0);
        break;
    case NAV_CTRL_MODE_CAM_CUT:
        ctrl->flag_5438 = 1;
        Field_ProcessStep_060(val_a, ctrl->saved_val_5420, ctrl->saved_val_5424);
        if (ctrl->mode_53dc < 2) {
            Field_ProcessStep_056(ctrl);
        }
        break;
    case NAV_CTRL_MODE_EVENT_5:
        ctrl->flag_5438 = 1;
        Render_ProcessStep_107(val_a);
        break;
    case NAV_CTRL_MODE_EVENT_6:
        ctrl->flag_5438 = 1;
        Render_ProcessStep_108(val_a);
        break;
    case NAV_CTRL_MODE_EVENT_7:
        Render_ProcessStep_109(ctrl);
        break;
    case NAV_CTRL_MODE_NOP:
        break;
    case NAV_CTRL_MODE_PHASE_9:
        Field_ProcessStep_056(ctrl);
        Field_ProcessStep_057(ctrl);
        break;
    case NAV_CTRL_MODE_PHASE_10:
        Field_ProcessStep_056(ctrl);
        Render_ProcessStep_110(ctrl);
        break;
    case NAV_CTRL_MODE_PHASE_11:
        Field_ProcessStep_056(ctrl);
        Field_ProcessStep_058(ctrl);
        break;
    default:
        break;
    }

    Actor_ProcessStep_034(field_nc_pack_obj(&ctrl->actor_mgr_5490), 0, field_nc_pack_obj(sp_40));
    /* game_protos.h declares 1 arg; binary forwards g_RenderGpState_015..017 / g_FieldGpState_003..009. */
    Field_GetOrSetField_048(field_nc_pack_obj(ctrl->block_820));
    Field_GetOrSetField_047(field_nc_pack_obj(ctrl->block_820));

    if (g_ActorBuffer_001 == 0) {
        Actor_Vu0Transform_003(ctrl->block_820);
    }

    Actor_GetOrSetField_071(ctrl->block_820, (ctrl->progress_d0a0 * 255) / 2048);

    if (Actor_ProcessStep_029(&ctrl->actor_mgr_5490) == 0 && ctrl->flag_548c == 0) {
        field_nc_update_scene_lighting(ctrl, work, 0);
    } else {
        field_nc_update_scene_lighting(ctrl, work, 1);
    }

    return 0;
}

void Field_GetOrSetField_047(s32 val_a) {
    /* game_protos.h declares (s32); binary forwards ($f12, $f13, $f14) to Camera_GetOrSetField_005. */
    u8 *base = field_nc_unpack_obj(val_a);

    Camera_GetOrSetField_005(base + 0x3C0, g_FieldGpState_003, g_FieldGpState_008, g_FieldGpState_009);
}

void Field_GetOrSetField_048(s32 val_a) {
    /* game_protos.h declares (s32); binary forwards ($f12, $f13, $f14) to Camera_GetOrSetField_005. */
    u8 *base = field_nc_unpack_obj(val_a);

    Camera_GetOrSetField_005(base + 0x3B0, g_RenderGpState_015, g_RenderGpState_016, g_RenderGpState_017);
}

void Field_GetOrSetField_049(s32 val_a, s32 val_b) {
    MichNavStageOffsets *stage = field_nc_unpack_obj(val_a);

    stage->stage_flag_a8d8 = (u8)val_b;
}

s32 Field_GetOrSetField_050(void *obj_a) {
    MichNavFlagBlock *flags = obj_a;

    return (s32)flags->can_skip_5c4;
}

s32 Field_GetOrSetField_051(void *obj_a) {
    MichNavActorState *actor = obj_a;

    return actor->nav_mode_300c;
}

s32 Field_GetOrSetField_052(void *obj_a) {
    MichNavSub251C *sub = obj_a;

    return sub->active_50c;
}

s32 Field_GetOrSetField_053(s32 val_a, s32 val_b) {
    MichNavStageOffsets *stage = field_nc_unpack_obj(val_a);

    stage->turn_dir_a8a0 = val_b;
    return val_b;
}

void Field_GetOrSetField_054(s32 val_a, s32 val_b) {
    MichNavStageOffsets *stage = field_nc_unpack_obj(val_a);

    stage->actor_buf_a8c8 = val_b;
}

s32 Field_GetOrSetField_055(void *obj_a) {
    MichNavActorState *actor = obj_a;

    return (s32)actor->state_2d88;
}

s32 Field_GetOrSetField_056(void *obj_a) {
    MichNavActorState *actor = obj_a;

    return actor->cam_mode_30b8;
}

s32 Field_GetOrSetField_057(s32 val_a) {
    MichNavStageOffsets *stage = field_nc_unpack_obj(val_a);

    return stage->view_mode_a854;
}

s32 Field_UpdateHelper_015(void *obj_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e, s32 val_f) {
    MichNavCtrlActorHeader *ctrl = obj_a;

    ctrl->arg_slot_5450 = val_b;
    ctrl->param_545c = val_b;
    ctrl->arg_slot_5454 = val_c;
    ctrl->arg_slot_5460 = val_c;
    ctrl->rgb_r_546c = val_d;
    ctrl->rgb_base_r_5478 = val_d;
    ctrl->rgb_g_5470 = val_e;
    ctrl->rgb_base_g_547c = val_e;
    ctrl->rgb_b_5474 = val_f;
    ctrl->rgb_base_b_5480 = val_f;
    return val_f;
}

s32 Field_ProcessStep_055(void *obj_a, s32 val_b, s32 val_c) {
    MichNavCtrlActorHeader *ctrl = obj_a;
    MichNavWorkBlock *work = field_nc_get_work(ctrl);
    MichNavCtrlActorHeader *slots = field_nc_get_slots(work);
    void *render_buf_raw = g_RenderBuffer_007;

    Render_GetOrSetField_001(
        work->sub_0x10,
        (s32)(u8)ctrl->rgb_r_546c,
        (s32)(u8)ctrl->rgb_g_5470,
        (s32)(u8)ctrl->rgb_b_5474
    );
    AmbientGlobals_SetRgb((u8)ctrl->rgb_r_546c, (u8)ctrl->rgb_g_5470, (u8)ctrl->rgb_b_5474);
    Render_GetOrSetField_055(work->sub_251c_ptr, val_b, val_c);

    Audio_UpdateHelper_040(slots->head.actor_ptrs[0], val_b, val_c);
    Audio_UpdateHelper_040(slots->head.actor_ptrs[1], val_b, val_c);
    Audio_UpdateHelper_040(slots->head.actor_ptrs[2], val_b, val_c);

    Render_GetOrSetField_036(field_nc_pack_obj(slots->sub_0x1a60), val_b, val_c);
    Render_GetOrSetField_036(field_nc_pack_obj(slots->sub_0x20), val_b, val_c);
    Render_GetOrSetField_036(field_nc_pack_obj(slots->sub_0xd40), val_b, val_c);
    Render_GetOrSetField_036(field_nc_pack_obj(slots->sub_0x2780), val_b, val_c);

    if (Actor_GetOrSetField_035(field_nc_unpack_obj(slots->head.actor_ptrs[3])) != -1) {
        Audio_UpdateHelper_040(slots->head.actor_ptrs[3], val_b, val_c);
    }
    if (Actor_GetOrSetField_035(field_nc_unpack_obj(slots->head.actor_ptrs[4])) != -1) {
        Audio_UpdateHelper_040(slots->head.actor_ptrs[4], val_b, val_c);
    }

    Core_GetOrSetField_037();
    Core_ProcessStep_010(render_buf_raw, (f32)val_b, (f32)val_c);
    Core_UpdateHelper_003(
        field_nc_pack_obj(render_buf_raw),
        work->vec_1190[0],
        work->vec_1190[1],
        work->vec_1190[2],
        work->vec_1190[3]
    );
    /* game_protos.h declares (s32); original call passes (f32)val_c in $f12. */
    Audio_GetOrSetField_032(val_c);
    Core_GetOrSetField_038();

    Actor_ProcessStep_030(&ctrl->actor_mgr_5490, val_b, val_c, val_c);
    Render_GetOrSetField_010((f32)val_b, (f32)val_c);
    return 0;
}

s32 Field_ProcessStep_056(void *obj_a) {
    MichNavCtrlActorHeader *ctrl = obj_a;
    MichNavWorkBlock *work = field_nc_get_work(ctrl);
    MichNavCtrlActorHeader *slots = field_nc_get_slots(work);
    void *partner = field_nc_unpack_obj(slots->head.actor_ptrs[1]);
    void *vtable_raw = g_VtableBuffer_001;
    s32 i;

    Render_GetOrSetField_072(slots->head.actor_ptrs[0]);
    Audio_ProcessStep_058(partner);
    Audio_GetOrSetField_060(field_nc_unpack_obj(slots->head.actor_ptrs[2]));

    if (ScenarioProgress_IsPhaseActive(partner) == 0) {
        if (Field_GetOrSetField_065(partner) != 0) {
            Render_GetOrSetField_073(Field_GetOrSetField_064(slots->head.actor_ptrs[1]));
        }
        if (Field_GetOrSetField_065(partner) != 0) {
            Render_GetOrSetField_073(Field_GetOrSetField_063(slots->head.actor_ptrs[1]));
        }
        Render_GetOrSetField_073(Field_GetOrSetField_062(slots->head.actor_ptrs[1]));
    }

    Render_GetOrSetField_073(Field_GetOrSetField_064(slots->head.actor_ptrs[2]));

    if (Actor_GetOrSetField_035(field_nc_unpack_obj(slots->head.actor_ptrs[3])) != -1) {
        Audio_GetOrSetField_061(field_nc_unpack_obj(slots->head.actor_ptrs[3]));
        Render_GetOrSetField_073(Field_GetOrSetField_064(slots->head.actor_ptrs[3]));
    }
    if (Actor_GetOrSetField_035(field_nc_unpack_obj(slots->head.actor_ptrs[4])) != -1) {
        Audio_GetOrSetField_062(field_nc_unpack_obj(slots->head.actor_ptrs[4]));
        Render_GetOrSetField_073(Field_GetOrSetField_064(slots->head.actor_ptrs[4]));
    }

    for (i = 0; i < 6; i++) {
        s32 mgr = field_nc_pack_obj(&ctrl->actor_mgr_5490);
        s32 res = Actor_ProcessStep_035(mgr, i);

        if (res != 0) {
            s32 kind = Actor_GetOrSetField_052(mgr, i);
            if (kind != 1 && kind != 2 && kind != 8) {
                Render_GetOrSetField_073(res);
            }
        }
    }

    Render_ProcessStep_191(
        work->actor_slots_ptr,
        Field_GetOrSetField_061(field_nc_unpack_obj(work->flags_2524_ptr))
    );

    if (slots->head.actor_ptrs[0] != 0) {
        Field_GetOrSetField_060(field_nc_unpack_obj(slots->head.actor_ptrs[0]));
        /* game_protos.h declares (void); binary passes (flags_2524, 0, val). */
        Field_GetOrSetField_059();
    } else {
        /* game_protos.h declares (void); binary passes (flags_2524, 0, -1). */
        Field_GetOrSetField_059();
    }

    if (slots->head.actor_ptrs[1] != 0) {
        if (Field_GetOrSetField_027(vtable_raw) != 0) {
            if ((Field_GetOrSetField_058(field_nc_unpack_obj(work->flags_2524_ptr)) & 2) != 0) {
                /* game_protos.h declares (void); binary passes (flags_2524, 1, 1). */
                Field_GetOrSetField_059();
            } else {
                Field_GetOrSetField_059();
            }
        } else if (Actor_GetOrSetField_066(vtable_raw) != 0) {
            if ((Field_GetOrSetField_058(field_nc_unpack_obj(work->flags_2524_ptr)) & 1) != 0) {
                Field_GetOrSetField_059();
            } else {
                Field_GetOrSetField_059();
            }
        } else {
            Field_GetOrSetField_060(partner);
            Field_GetOrSetField_059();
        }
    } else {
        Field_GetOrSetField_059();
    }

    for (i = 2; i <= 4; i++) {
        if (slots->head.actor_ptrs[i] != 0) {
            Field_GetOrSetField_060(field_nc_unpack_obj(slots->head.actor_ptrs[i]));
            /* game_protos.h declares (void); binary passes (flags_2524, i, val). */
            Field_GetOrSetField_059();
        } else {
            /* game_protos.h declares (void); binary passes (flags_2524, i, -1). */
            Field_GetOrSetField_059();
        }
    }

    return 0;
}

s32 Field_GetOrSetField_058(void *obj_a) {
    MichNavFlagBlock *flags = obj_a;

    return flags->script_arg_5ec;
}

s32 Field_GetOrSetField_059(void) {
    /* game_protos.h declares (void); original thunk tail-calls Actor_GetOrSetField_038. */
    return Actor_GetOrSetField_038(0, 0, 0);
}

s32 Field_GetOrSetField_060(void *obj_a) {
    MichNavActorState *actor = obj_a;

    return actor->cam_param_b_30cc;
}

s32 Field_GetOrSetField_061(void *obj_a) {
    MichNavFlagBlock *flags = obj_a;

    return flags->fade_mode_5cc;
}

s32 Field_GetOrSetField_062(s32 val_a) {
    return val_a + 0x3250;
}

s32 Field_GetOrSetField_063(s32 val_a) {
    return val_a + 0x31C0;
}

s32 Field_GetOrSetField_064(s32 val_a) {
    return val_a + 0x2ED0;
}

s32 Field_GetOrSetField_065(void *obj_a) {
    MichNavActorState *actor = obj_a;

    return actor->interact_flag_313c;
}

void Field_GetOrSetField_066(void *obj_a, s32 val_b, s32 val_c) {
    MichNavCtrlActorHeader *ctrl = obj_a;

    ctrl->mode_53dc = NAV_CTRL_MODE_CAM_CUT;
    ctrl->saved_val_5420 = val_b;
    ctrl->saved_val_5424 = val_c;
}

void Field_GetOrSetField_067(s32 val_a) {
    /* game_protos.h declares (s32); original thunk jumps to sub-entry of Actor_ProcessStep_080. */
    (void)val_a;
}

void Field_GetOrSetField_068(s32 val_a, s32 val_b) {
    MichNavCamSub170 *cam = field_nc_unpack_obj(val_a + 0x170);

    cam->cam_active_34 = val_b;
}

s32 Field_GetOrSetField_069(void) {
    /* game_protos.h declares (void); original thunk jumps to sub-entry of Render_ProcessStep_110. */
    return 0;
}

s32 Field_ProcessStep_057(void *obj_a) {
    MichNavCtrlActorHeader *ctrl = obj_a;
    MichNavWorkBlock *work = field_nc_get_work(ctrl);
    MichNavCtrlActorHeader *slots = field_nc_get_slots(work);
    MichNavFlagBlock *flags = field_nc_unpack_obj(work->flags_2524_ptr);
    void *partner = field_nc_unpack_obj(slots->head.actor_ptrs[1]);
    void *third = field_nc_unpack_obj(slots->head.actor_ptrs[2]);

    switch (ctrl->step_state_53e8) {
    case NAV_STEP_STATE_INIT: {
        s32 handle;
        void *track_raw;

        field_nc_reset_flags(flags, work->flags_2524_ptr);
        Field_GetOrSetField_036(third);
        Actor_GetOrSetField_046(third, 0);
        Actor_ProcessStep_079(slots->head.actor_ptrs[0], 1);
        ctrl->frame_timer_53f0 = 0;
        ctrl->step_state_53e8 = NAV_STEP_STATE_PREPARE;
        Audio_ProcessStep_066(work->flags_2524_ptr, 0x3B8);
        field_nc_trigger_rect_sound(0x4E, 0x14);

        handle = Actor_GetOrSetField_037(slots->head.actor_ptrs[1]);
        track_raw = field_nc_unpack_obj(Render_ProcessStep_051(field_nc_unpack_obj(handle), 0x45434146));
        if (track_raw != NULL) {
            MichEventTrack *track = track_raw;
            MichNavTrackHeader *track_hdr = track_raw;
            s32 anim_id = Audio_GetOrSetField_029(slots->head.actor_ptrs[1], 0x2D);

            Render_ProcessStep_089(field_nc_pack_obj(track), anim_id, 1, 0x14);
            track_hdr->flags_0c = (track_hdr->flags_0c & 0xBFFFFFFFU) | 0x40000000U;
            EventTrack_SetEnabledFlag(track, 1U);
            EventTrack_SetTargetId(track, 5);
            Render_UpdateHelper_018(track);
        }
        break;
    }
    case NAV_STEP_STATE_PREPARE: {
        void *equip_raw = g_MathFieldWork;
        const MichEquipSlots *equip = equip_raw;

        Field_GetOrSetField_036(third);
        if (Audio_UpdateHelper_038(partner) != 0) {
            ctrl->step_state_53e8 = NAV_STEP_STATE_READY;
        } else if (EquipSlots_HasAnyAssigned(equip) != 0) {
            ctrl->frame_timer_53f0++;
            if (ctrl->frame_timer_53f0 >= 0x97) {
                ctrl->step_state_53e8 = NAV_STEP_STATE_DELAY;
                ctrl->frame_timer_53f0 = 0;
            }
        } else {
            ctrl->step_state_53e8 = NAV_STEP_STATE_WAIT_EQUIP;
        }
        break;
    }
    case NAV_STEP_STATE_WAIT_EQUIP: {
        void *equip_raw = g_MathFieldWork;
        const MichEquipSlots *equip = equip_raw;

        Field_GetOrSetField_036(third);
        if (EquipSlots_HasAnyAssigned(equip) != 0) {
            /* game_protos.h declares (void); binary passes g_MathFieldWork. */
            Audio_GetOrSetField_102();
        }
        ctrl->step_state_53e8 = NAV_STEP_STATE_WAIT_EQUIP;
        break;
    }
    case NAV_STEP_STATE_DELAY:
        Field_GetOrSetField_036(third);
        ctrl->frame_timer_53f0++;
        if (ctrl->frame_timer_53f0 >= 0x1C3) {
            if (work->stage_id == 4 && work->room_id == 1) {
                break;
            }
            if (Actor_UpdateHelper_035(work->flags_2524_ptr) == 0) {
                ctrl->active_flag_53fc = 2;
                Field_UpdateHelper_014(slots->head.actor_ptrs[0]);
            }
        }
        break;
    case NAV_STEP_STATE_DONE:
        break;
    case NAV_STEP_STATE_READY:
        if (Actor_UpdateHelper_035(work->flags_2524_ptr) == 0) {
            ctrl->active_flag_53fc = 2;
            Field_UpdateHelper_014(slots->head.actor_ptrs[0]);
        }
        break;
    default:
        break;
    }

    return 0;
}

s32 Field_ProcessStep_058(void *obj_a) {
    MichNavCtrlActorHeader *ctrl = obj_a;
    MichNavWorkBlock *work = field_nc_get_work(ctrl);
    MichNavCtrlActorHeader *slots = field_nc_get_slots(work);
    MichNavFlagBlock *flags = field_nc_unpack_obj(work->flags_2524_ptr);
    void *third = field_nc_unpack_obj(slots->head.actor_ptrs[2]);
    void *vtable_raw = g_VtableBuffer_001;

    switch (ctrl->sub_state_53ec) {
    case NAV_SUB_STATE_INIT:
        field_nc_reset_flags(flags, work->flags_2524_ptr);
        /* game_protos.h declares 1 arg; original call passes (third, 0x64). */
        Audio_ProcessStep_054(third);
        Actor_GetOrSetField_046(third, 0);
        Field_UpdateHelper_014(slots->head.actor_ptrs[0]);
        Actor_UpdateHelper_022(vtable_raw);
        ctrl->frame_timer_53f0 = 0;
        ctrl->sub_state_53ec = NAV_SUB_STATE_EQUIP;
        field_nc_trigger_rect_sound(0x4E, 0x14);
        break;
    case NAV_SUB_STATE_EQUIP: {
        void *equip_raw = g_MathFieldWork;
        const MichEquipSlots *equip = equip_raw;

        /* game_protos.h declares 1 arg; original call passes (third, 0x64). */
        Audio_ProcessStep_054(third);
        if (EquipSlots_HasAnyAssigned(equip) != 0) {
            /* game_protos.h declares (void); binary passes g_MathFieldWork. */
            Audio_GetOrSetField_102();
        }
        ctrl->sub_state_53ec = NAV_SUB_STATE_EQUIP;
        break;
    }
    case NAV_SUB_STATE_WAIT:
        /* game_protos.h declares 1 arg; original call passes (third, 0x64). */
        Audio_ProcessStep_054(third);
        ctrl->frame_timer_53f0++;
        if (ctrl->frame_timer_53f0 >= 0x97) {
            ctrl->sub_state_53ec = NAV_SUB_STATE_ACTIVE;
            ctrl->frame_timer_53f0 = 0;
        }
        break;
    case NAV_SUB_STATE_ACTIVE:
        /* game_protos.h declares 1 arg; original call passes (third, 0x64). */
        Audio_ProcessStep_054(third);
        ctrl->active_flag_53fc = 1;
        break;
    case NAV_SUB_STATE_DONE:
        ctrl->sub_state_53ec = NAV_SUB_STATE_DONE;
        /* game_protos.h declares 1 arg; original call passes (third, 0x64). */
        Audio_ProcessStep_054(third);
        break;
    default:
        break;
    }

    return 0;
}
