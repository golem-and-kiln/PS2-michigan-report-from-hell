/* Actor movement, camera-mode switching, target tracking, and vertical collision probing. */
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
#include "render/tex_palette_c.h"

static void *tex_c_unpack_ptr(s32 addr) {
    uintptr_t raw = (uintptr_t)(u32)addr;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static s32 tex_c_pack_ptr(const void *ptr) {
    uintptr_t raw = 0;

    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)(u32)raw;
}

static s32 tex_c_div5_signed(s32 val) {
    s32 q = (s32)(((s64)0x66666667LL * (s64)val) >> 33);

    return q + (s32)((u32)val >> 31);
}

static f32 tex_c_wrap_pi(f32 angle) {
    if (angle > TEX_C_PI) {
        angle -= TEX_C_TWO_PI;
    }
    if (angle < -TEX_C_PI) {
        angle += TEX_C_TWO_PI;
    }
    return angle;
}

static void tex_c_step_yaw_toward(f32 *cur_yaw, f32 target_yaw, f32 rate) {
    f32 diff = target_yaw - *cur_yaw;

    if (diff > TEX_C_PI) {
        *cur_yaw += TEX_C_TWO_PI;
    }
    diff = target_yaw - *cur_yaw;
    if (diff < -TEX_C_PI) {
        *cur_yaw -= TEX_C_TWO_PI;
    }
    *cur_yaw = tex_c_wrap_pi(*cur_yaw + ((target_yaw - *cur_yaw) * rate));
}

static void tex_c_clear_input(MichTexActorState *actor) {
    actor->vel_2d90 = 0.0f;
    actor->vel_2d94 = 0.0f;
    actor->vel_2d98 = 0.0f;
    actor->pad_trig_31a0 = 0;
    actor->pad_held_31a4 = 0;
    actor->pad_axis_a_31a8 = 0;
    actor->pad_axis_b_31ac = 0;
    actor->pad_stick_x_31b0 = 0;
    actor->pad_stick_y_31b4 = 0;
    actor->move_speed = 0.0f;
}

static void tex_c_read_input_mode(MichTexActorState *actor) {
    void *pad_raw = g_ActivePadState;
    MichTexPadView *pad = pad_raw;
    s16 mode = actor->input_mode_2d8c;

    if ((mode == 1) || (mode == 3) || (mode == 5)) {
        actor->pad_trig_31a0 = (u32)pad->trig_buttons;
        actor->pad_held_31a4 = (u32)pad->held_buttons;
        actor->pad_axis_a_31a8 = (s32)pad->btn_axis_a;
        actor->pad_axis_b_31ac = tex_c_div5_signed((s32)pad->btn_axis_b);
        actor->pad_stick_x_31b0 = (s32)pad->stick_axis_x;
        actor->pad_stick_y_31b4 = (s32)pad->stick_axis_y;
    } else if ((mode == 2) || (mode == 4)) {
        actor->pad_trig_31a0 = (u32)(pad->trig_buttons & TEX_C_PAD_MASK_A);
        actor->pad_held_31a4 = (u32)(pad->held_buttons & TEX_C_PAD_MASK_B);
        actor->pad_axis_a_31a8 = (s32)pad->btn_axis_a;
        actor->pad_stick_y_31b4 = 0;
        actor->pad_stick_x_31b0 = 0;
        actor->pad_axis_b_31ac = tex_c_div5_signed((s32)pad->btn_axis_b);
    } else {
        actor->probe_hit_a_2ff0 = 0;
        tex_c_clear_input(actor);
    }
}

static void tex_c_trigger_linked_event(MichTexLinkContext *ctx, s32 event_flag, s32 run_render_step) {
    void *event_obj = tex_c_unpack_ptr(ctx->event_obj_2524);

    if (Audio_UpdateHelper_046(ctx->event_obj_2524, event_flag) != 0) {
        return;
    }
    if (Actor_UpdateHelper_035(ctx->event_obj_2524) == 0) {
        Actor_ProcessStep_108(event_obj);
        Actor_ProcessStep_109(event_obj, event_flag);
        Actor_GetOrSetField_033(event_obj);
        if (run_render_step != 0) {
            Render_ProcessStep_175(tex_c_unpack_ptr(ctx->helper_251c), 0, 0x7E, 0, 1);
        }
    } else {
        Audio_ProcessStep_064(ctx->event_obj_2524, event_flag);
    }
}

static void tex_c_apply_camera_slot(MichTexActorState *actor) {
    void *r13 = g_RenderBuffer_013;
    void *r14 = g_RenderBuffer_014;
    void *r15 = g_RenderBuffer_015;
    void *r16 = g_RenderBuffer_016;
    void *r17 = g_RenderBuffer_017;
    void *r18 = g_RenderBuffer_018;
    f32 *buf13 = r13;
    f32 *buf14 = r14;
    f32 *buf15 = r15;
    f32 *buf16 = r16;
    f32 *buf17 = r17;
    f32 *buf18 = r18;
    s32 idx = g_ActorBuffer_004 * 4;
    f32 half_arc = buf18[idx] * TEX_C_DEG_TO_RAD;
    f32 base_yaw = buf17[idx] * TEX_C_DEG_TO_RAD;
    f32 max_yaw = base_yaw + half_arc;
    f32 min_yaw = base_yaw - half_arc;

    actor->pos.x = buf13[idx];
    actor->pos.y = buf14[idx];
    actor->pos.z = buf15[idx];
    actor->saved_pos.x = actor->pos.x;
    actor->saved_pos.y = actor->pos.y;
    actor->saved_pos.z = actor->pos.z;

    if ((max_yaw - actor->rot_y) > TEX_C_PI) {
        actor->rot_y += TEX_C_TWO_PI;
    }
    if ((min_yaw - actor->rot_y) < -TEX_C_PI) {
        actor->rot_y -= TEX_C_TWO_PI;
    }
    if (actor->rot_y > max_yaw) {
        actor->rot_y = max_yaw;
    } else if (actor->rot_y < min_yaw) {
        actor->rot_y = min_yaw;
    }

    actor->rot_y = tex_c_wrap_pi(actor->rot_y);
    actor->rot_x = buf16[idx];
}

static s32 tex_c_update_look_target(MichTexActorState *actor, MichTexLinkContext *ctx) {
    MichTexTargetTable *tbl = tex_c_unpack_ptr(ctx->target_table_addr);
    s32 id = actor->look_target_id_3158;

    if ((id >= 0) && (id <= 2)) {
        s32 tgt_addr = (id == 0) ? tbl->target_0 : ((id == 1) ? tbl->target_1 : tbl->target_2);

        Audio_GetOrSetField_044(tex_c_unpack_ptr(tgt_addr), &actor->target_pos);
        return 1;
    }
    if ((id == 3) || (id == 4)) {
        s32 res_id = Actor_GetOrSetField_037((id == 3) ? tbl->target_3 : tbl->target_4);
        MichResourceHandle *handle = tex_c_unpack_ptr(res_id);
        f32 *slot_vec = tex_c_unpack_ptr((s32)ResourceHandle_GetSlotValue(handle, 0));

        actor->target_pos.x = slot_vec[0x70 / 4];
        actor->target_pos.y = slot_vec[0x74 / 4];
        actor->target_pos.z = slot_vec[0x78 / 4];
        actor->target_pos.w = 1.0f;
        return 1;
    }
    if ((id >= 10) && (id <= 14)) {
        Actor_ProcessStep_034(ctx->sub_obj_2528, id - 10, tex_c_pack_ptr(&actor->target_pos));
        return 1;
    }
    if (id < 0) {
        return 0;
    }
    return 1;
}

static void tex_c_update_nav_action(MichTexActorState *actor, s32 actor_addr) {
    f32 dx = actor->target_pos.x - actor->pos.x;
    f32 dy = actor->target_pos.y - actor->pos.y;
    f32 dz = actor->target_pos.z - actor->pos.z;
    f32 yaw_tgt = atan2f(dx, dz);
    f32 horiz = sqrtf((dx * dx) + (dz * dz));
    f32 pitch_tgt = atan2f(dy, horiz);
    f32 delta_abs = (f32)abs((s32)(horiz - actor->prev_dist_30ac));

    if (delta_abs < (2.0f * actor->move_speed)) {
        actor->stall_frames_30b0++;
    } else {
        actor->prev_dist_30ac = horiz;
        actor->stall_frames_30b0 = 0;
    }

    if (actor->nav_phase_dc0 == 0) {
        tex_c_step_yaw_toward(&actor->rot_y, yaw_tgt, 0.2f);
        if (fabsf(actor->rot_y - yaw_tgt) >= (f32)TEX_C_ANGLE_EPSILON) {
            actor->nav_phase_dc0 = 1;
        } else if (actor->stall_frames_30b0 >= 0x97) {
            actor->nav_phase_dc0 = 1;
        } else {
            f32 step_y = actor->move_speed * sinf(pitch_tgt);
            f32 horiz_spd = actor->move_speed * cosf(pitch_tgt);
            f32 step_x = horiz_spd * sinf(yaw_tgt);
            f32 step_z = horiz_spd * cosf(yaw_tgt);

            actor->pos.x += step_x;
            actor->pos.y += step_y;
            actor->pos.z += step_z;
            actor->vel_2d98 = 1.0f;

            if (horiz < 50.0f) {
                actor->action_state_2d88 = (actor->cam_mode_d68 == -1) ? 2 : 0;
                actor->timer_30cc = 0;
            } else if (actor->stall_frames_30b0 >= 0x97) {
                if (actor->cam_mode_d68 == -1) {
                    actor->action_state_2d88 = 2;
                    actor->timer_30cc = 0;
                } else {
                    actor->action_state_2d88 = 0;
                    if (actor->target_lock_30c8 == -1) {
                        actor->timer_30cc = 0;
                    }
                }
            }
        }
        if (actor->cam_mode_d68 == -1) {
            Render_Vu0Transform_007(actor_addr);
        }
    } else if (actor->nav_phase_dc0 == 1) {
        tex_c_step_yaw_toward(&actor->rot_y, actor->target_yaw_3144, 0.2f);
        if (fabsf(actor->rot_y - actor->target_yaw_3144) < (f32)TEX_C_ANGLE_EPSILON) {
            actor->action_state_2d88 = (actor->cam_mode_d68 == -1) ? 2 : 0;
        }
        if (actor->cam_mode_d68 == -1) {
            Render_Vu0Transform_007(actor_addr);
        }
    }
}

static void tex_c_update_camera_switch(MichTexActorState *actor, s32 actor_addr) {
    MichTexLinkContext *ctx = tex_c_unpack_ptr(actor->link_ctx_addr_32ec);
    void *pad_raw = g_ActivePadState;
    MichTexPadView *pad = pad_raw;
    void *stage_raw = g_StageEntityState;

    if (g_RenderGpState_022 == 0) {
        actor->pad_trig_31a0 &= (u32)(~(u32)g_RenderConst_001);
        actor->pad_held_31a4 &= (u32)(~(u32)g_RenderConst_001);

        if ((f32)actor->pad_stick_y_31b4 < -0.8f) {
            if ((f32)actor->prev_stick_y_31b8 < (f32)actor->pad_stick_y_31b4) {
                actor->pad_stick_y_31b4 = 0;
            } else if ((f32)actor->pad_stick_y_31b4 <= 0.8f) {
                actor->prev_stick_y_31b8 = actor->pad_stick_y_31b4;
                actor->pad_stick_y_31b4 = 0;
            }
        } else if ((f32)actor->pad_stick_y_31b4 <= 0.8f) {
            actor->prev_stick_y_31b8 = actor->pad_stick_y_31b4;
            actor->pad_stick_y_31b4 = 0;
        } else if ((f32)actor->prev_stick_y_31b8 <= 0.8f) {
            actor->prev_stick_y_31b8 = actor->pad_stick_y_31b4;
            actor->pad_stick_y_31b4 = 0;
        }

        if ((pad->held_buttons & TEX_C_STICK_BTN_MASK) != 0U) {
            actor->pad_stick_y_31b4 = 0;
        }

        if ((f32)actor->pad_stick_y_31b4 < -0.8f) {
            g_ActorBuffer_004--;
            if (g_ActorBuffer_004 < 0) {
                g_ActorBuffer_004 = 0;
            } else {
                g_RenderGpState_022 = 1;
            }
        } else if ((f32)actor->pad_stick_y_31b4 > 0.8f) {
            g_ActorBuffer_004++;
            if ((s32)g_ActorGpState_007 < g_ActorBuffer_004) {
                g_ActorBuffer_004 = (s32)g_ActorGpState_007;
                g_RenderGpState_024 = 1;
            } else {
                g_RenderGpState_022 = 1;
            }
        } else if ((actor->pad_trig_31a0 & (u32)g_RenderConst_002) != 0U) {
            tex_c_trigger_linked_event(ctx, TEX_C_EVENT_FLAG_A, 1);
        }

        tex_c_apply_camera_slot(actor);
        actor->reset_flag_3038 = 0;
        Render_Vu0Transform_007(actor_addr);
        Render_GetOrSetField_076(tex_c_pack_ptr(g_StageEntityState), g_ActorBuffer_004);
    } else if (g_RenderGpState_022 == 1) {
        AudioRouter_SetActiveChannel(stage_raw, 1);
        g_RenderGpState_022 = 2;
        g_RenderGpState_023 = 10;
    } else if (g_RenderGpState_022 == 2) {
        u32 prev_timer = g_RenderGpState_023;

        tex_c_apply_camera_slot(actor);
        g_RenderGpState_023 = prev_timer - 1U;
        if (prev_timer == 0U) {
            actor->fov_3084 = 0.87266463f;
            AudioRouter_SetActiveChannel(stage_raw, 0);
            g_RenderGpState_022 = 0;
            if (g_ActorBuffer_004 == 2) {
                tex_c_trigger_linked_event(ctx, TEX_C_EVENT_FLAG_B, 0);
            }
        }
    }
}

static void tex_c_step_talk_motion(MichTexActorState *actor) {
    f32 step = (actor->talk_style_3154 == 1) ? 12.26157f : ((actor->talk_style_3154 == 2) ? 27.9f : 0.0f);

    if ((actor->talk_style_3154 == 1) || (actor->talk_style_3154 == 2)) {
        actor->pos.x += step * sinf(actor->rot_y);
        actor->pos.z += step * cosf(actor->rot_y);
        Audio_UpdateHelper_035(actor, &actor->pos);
        if (actor->target_lock_30c8 != -1) {
            Audio_GetOrSetField_055(actor, actor->cam_slot_2d84, 1, 1);
        } else {
            Audio_GetOrSetField_055(actor, 0, 0, 1);
        }
    }
}

static void tex_c_step_talk_retreat(MichTexActorState *actor) {
    f32 step = (actor->talk_style_3154 == 1) ? 10.0f : ((actor->talk_style_3154 == 2) ? 20.0f : 0.0f);

    if ((actor->talk_style_3154 == 1) || (actor->talk_style_3154 == 2)) {
        actor->pos.x -= step * sinf(actor->rot_y);
        actor->pos.z -= step * cosf(actor->rot_y);
    }
}

static void tex_c_sync_sub_monitor(MichTexActorState *actor) {
    Render_GetOrSetField_075(&actor->sub_dd0, Actor_GetOrSetField_037(tex_c_pack_ptr(actor)));
    Render_GetOrSetField_074(&actor->sub_dd0, actor->pos.y);
    Audio_Vu0Transform_002(&actor->sub_dd0);
}

static void tex_c_update_active_lock(MichTexActorState *actor) {
    MichTexLinkContext *ctx = tex_c_unpack_ptr(actor->link_ctx_addr_32ec);
    MichTexTargetTable *tbl = tex_c_unpack_ptr(ctx->target_table_addr);
    MichVec4 probe_dir = { 0.0f, 0.1f, 0.0f, 1.0f };
    MichVec4 probe_pos;
    MichVec4 probe_out = { 0.0f, 0.0f, 0.0f, 1.0f };
    MichTexProbeHit *hit;
    s32 actor_addr = tex_c_pack_ptr(actor);

    probe_pos.x = actor->prev_pos.x;
    probe_pos.y = actor->prev_pos.y + actor->head_offset_2e74 + 1.0f;
    probe_pos.z = actor->prev_pos.z;
    probe_pos.w = 1.0f;

    actor->probe_hit_a_2ff0 = Render_ProcessStep_177(
        actor->scene_handle_d38,
        tex_c_pack_ptr(&probe_dir),
        tex_c_pack_ptr(&probe_pos),
        tex_c_pack_ptr(&probe_out),
        tex_c_pack_ptr(actor->anim_probe_b)
    );

    if (actor->talk_active_313c != 0) {
        Render_GetOrSetField_037(actor, 1);
        probe_dir.x = 0.0f;
        probe_dir.y = -30.0f;
        probe_dir.z = 0.0f;
        probe_dir.w = 1.0f;
        probe_pos.x = actor->pos.x;
        probe_pos.y = actor->pos.y;
        probe_pos.z = actor->pos.z;
        probe_pos.w = 1.0f;
        probe_out.x = 0.0f;
        probe_out.y = 0.0f;
        probe_out.z = 0.0f;
        probe_out.w = 1.0f;

        actor->probe_hit_b_2ff4 = Render_ProcessStep_178(
            actor->scene_handle_d38,
            tex_c_pack_ptr(&probe_dir),
            tex_c_pack_ptr(&probe_pos),
            tex_c_pack_ptr(&probe_out),
            tex_c_pack_ptr(actor->anim_probe_a)
        );

        probe_dir.y = 0.1f;
        probe_pos.y = actor->pos.y + actor->head_offset_2e74 + 1.0f;
        actor->probe_hit_a_2ff0 = Render_ProcessStep_177(
            actor->scene_handle_d38,
            tex_c_pack_ptr(&probe_dir),
            tex_c_pack_ptr(&probe_pos),
            tex_c_pack_ptr(&probe_out),
            tex_c_pack_ptr(actor->anim_probe_b)
        );

        hit = tex_c_unpack_ptr(actor->probe_hit_a_2ff0);
        if ((hit != NULL) && (hit->type_2c == TEX_C_PROBE_HIT_TYPE)) {
            u32 tag = (hit->flags_28 >> 19) & 0xFFU;

            if (tag != 3U) {
                actor->probe_hit_a_2ff0 = 0;
            }
        }

        if (actor->cam_mode_d68 != -1) {
            probe_pos.y += 34.0f;
            hit = tex_c_unpack_ptr(actor->probe_hit_a_2ff0);
            if (hit != NULL) {
                u32 tag = (hit->flags_28 >> 19) & 0xFFU;

                if ((tag != 4U) && (tag != 5U)) {
                    actor->probe_hit_a_2ff0 = Render_ProcessStep_177(
                        actor->scene_handle_d38,
                        tex_c_pack_ptr(&probe_dir),
                        tex_c_pack_ptr(&probe_pos),
                        tex_c_pack_ptr(&probe_out),
                        tex_c_pack_ptr(actor->anim_probe_b)
                    );
                }
            } else {
                actor->probe_hit_a_2ff0 = Render_ProcessStep_177(
                    actor->scene_handle_d38,
                    tex_c_pack_ptr(&probe_dir),
                    tex_c_pack_ptr(&probe_pos),
                    tex_c_pack_ptr(&probe_out),
                    tex_c_pack_ptr(actor->anim_probe_b)
                );
                hit = tex_c_unpack_ptr(actor->probe_hit_a_2ff0);
                if (hit != NULL) {
                    u32 tag = (hit->flags_28 >> 19) & 0xFFU;

                    if ((tag != 4U) && (tag != 5U)) {
                        actor->probe_hit_a_2ff0 = 0;
                    }
                }
            }
        }

        Core_GetOrSetField_037();
        probe_pos.y = actor->prev_pos.y + 140.0f;
        Anim_ProcessStep_029(
            tex_c_pack_ptr(actor->anim_probe_c),
            tex_c_pack_ptr(&probe_pos),
            tex_c_pack_ptr(&probe_out),
            1
        );
        Core_GetOrSetField_038();

        if (tbl->target_2 == actor_addr) {
            if ((actor->talk_active_313c != 0) && (actor->mirror_active_32e1 != 0U)) {
                tex_c_sync_sub_monitor(actor);
            }
        } else if (actor->mirror_active_32e1 != 0U) {
            Render_GetOrSetField_074(&actor->sub_dd0, actor->pos.y);
            tex_c_sync_sub_monitor(actor);
        }
    } else {
        Render_GetOrSetField_037(actor, 0);
    }
}

s32 Render_TrigCalc_004(s32 val_a) {
    MichTexActorState *actor = tex_c_unpack_ptr(val_a);
    MichTexLinkContext *ctx = tex_c_unpack_ptr(actor->link_ctx_addr_32ec);

    if (g_ActorBuffer_001 == 0) {
        if (actor->lock_flag_2d8a != 0) {
            tex_c_update_active_lock(actor);
        } else {
            tex_c_read_input_mode(actor);
            if (actor->input_mode_2d8c != 0) {
                actor->pad_axis_b_31ac *= (s32)(s8)g_MenuBuffer_011;
                if (Field_GetOrSetField_057(tex_c_pack_ptr(g_StageEntityState)) == 1) {
                    actor->probe_hit_a_2ff0 = 0;
                    tex_c_clear_input(actor);
                }
            }
            Audio_TrigCalc_001(actor);

            switch (actor->action_state_2d88) {
                case 0:
                    break;
                case 1:
                    /* TODO: game_protos.h declares Render_GetOrSetField_077(void); binary passes val_a. */
                    Render_GetOrSetField_077();
                    break;
                case 2:
                    Render_Vu0Transform_007(val_a);
                    break;
                case 3:
                    /* TODO: game_protos.h declares Audio_GetOrSetField_038(void); binary passes val_a. */
                    Audio_GetOrSetField_038();
                    break;
                case 4:
                    tex_c_update_nav_action(actor, val_a);
                    break;
                case 5:
                    tex_c_step_yaw_toward(&actor->rot_y, actor->target_yaw_3144, 0.2f);
                    if (fabsf(actor->rot_y - actor->target_yaw_3144) < (f32)TEX_C_ANGLE_EPSILON) {
                        actor->action_state_2d88 = (actor->cam_mode_d68 == -1) ? 2 : 0;
                    }
                    if (actor->cam_mode_d68 == -1) {
                        Render_Vu0Transform_007(val_a);
                    }
                    break;
                case 6:
                    actor->rot_y = tex_c_wrap_pi(actor->rot_y + actor->target_yaw_3144);
                    actor->turn_timer_3148 -= 1.0f;
                    if (actor->turn_timer_3148 < 0.0f) {
                        actor->action_state_2d88 = (actor->cam_mode_d68 == -1) ? 2 : 0;
                    }
                    if (actor->cam_mode_d68 == -1) {
                        Render_Vu0Transform_007(val_a);
                    }
                    break;
                case 7: {
                    MichTexTargetTable *tbl = tex_c_unpack_ptr(ctx->target_table_addr);

                    if ((tbl->target_1 == val_a) &&
                        ((ScenarioProgress_IsPhaseActive(tex_c_unpack_ptr(val_a)) != 0) || (actor->stamina_d6c == 0))) {
                        actor->look_target_id_3158 = -1;
                    }
                    if (tex_c_update_look_target(actor, ctx) == 0) {
                        actor->action_state_2d88 = (actor->cam_mode_d68 == -1) ? 2 : 0;
                        return 0;
                    } else {
                        f32 tgt_yaw = atan2f(actor->target_pos.x - actor->pos.x, actor->target_pos.z - actor->pos.z);

                        tex_c_step_yaw_toward(&actor->rot_y, tgt_yaw, 0.1f);
                        if (actor->cam_mode_d68 == -1) {
                            Render_Vu0Transform_007(val_a);
                        }
                    }
                    break;
                }
                case 8:
                    if (tex_c_update_look_target(actor, ctx) == 0) {
                        Actor_GetOrSetField_046(actor, 0);
                        return 0;
                    } else {
                        f32 tgt_yaw = atan2f(actor->target_pos.x - actor->pos.x, actor->target_pos.z - actor->pos.z);

                        tex_c_step_yaw_toward(&actor->rot_y, tgt_yaw, 0.1f);
                    }
                    break;
                default:
                    break;
            }
        }
    }

    if (actor->cam_mode_d68 != -1) {
        if (actor->talk_active_313c != 0) {
            tex_c_update_camera_switch(actor, val_a);
        } else {
            Render_GetOrSetField_037(actor, 0);
            switch (actor->sub_mode_3140) {
                case 0: {
                    MichVec4 v_pos = { actor->pos.x, actor->pos.y, actor->pos.z, 1.0f };
                    MichVec4 v_rot = { actor->rot_x, actor->rot_y, actor->rot_z, 1.0f };

                    Core_GetOrSetField_037();
                    Anim_ProcessStep_029(
                        tex_c_pack_ptr(actor->anim_probe_a),
                        tex_c_pack_ptr(&v_pos),
                        tex_c_pack_ptr(&v_rot),
                        1
                    );
                    Core_GetOrSetField_038();
                    if (ScenarioProgress_IsPhaseActive(tex_c_unpack_ptr(val_a)) != 0) {
                        actor->anim_tag_2ddc = 0xE;
                        actor->anim_flags_2dd8 = (actor->anim_flags_2dd8 & TEX_C_RAY_FLAGS_MASK) | TEX_C_RAY_FLAGS_SET;
                    }
                    break;
                }
                case 1:
                    if (actor->action_state_2d88 != 0) {
                        actor->sub_mode_3140 = 0;
                    }
                    tex_c_step_yaw_toward(&actor->rot_y, actor->target_yaw_3144, 1.0f / actor->turn_timer_3148);
                    if (fabsf(actor->rot_y - actor->target_yaw_3144) < (f32)TEX_C_ANGLE_EPSILON) {
                        Actor_GetOrSetField_046(actor, 0);
                    }
                    break;
                case 3:
                    actor->turn_timer_3148 -= 1.0f;
                    actor->rot_y = tex_c_wrap_pi(actor->rot_y + actor->target_yaw_3144);
                    if (actor->turn_timer_3148 <= 0.0f) {
                        Actor_GetOrSetField_046(actor, 0);
                    }
                    break;
                case 4:
                    Actor_GetOrSetField_022(&actor->prev_pos, &actor->pos);
                    if (Audio_UpdateHelper_038(actor) != 0) {
                        Actor_GetOrSetField_046(actor, 0);
                        tex_c_step_talk_motion(actor);
                    } else if (Render_GetOrSetField_033(actor) < 0x10) {
                        tex_c_step_talk_retreat(actor);
                    }
                    if (Render_GetOrSetField_033(actor) == 0xE) {
                        if (actor->cam_slot_2d80 == 0) {
                            Actor_GetOrSetField_046(actor, 0);
                            break;
                        }
                        if ((actor->talk_style_3154 == 1) || (actor->talk_style_3154 == 2)) {
                            MichRectConfig rect;

                            ViewportRect_InitDefault(&rect);
                            rect.origin_x = 0x4E;
                            rect.origin_y = (actor->talk_style_3154 == 1) ? 0x5F : 0x60;
                            Audio_ProcessStep_007(tex_c_pack_ptr(&rect));
                        }
                    }
                    {
                        MichVec4 v1 = { actor->pos.x - actor->prev_pos.x, actor->pos.y - actor->prev_pos.y, actor->pos.z - actor->prev_pos.z, 1.0f };
                        MichVec4 v2 = { actor->prev_pos.x, actor->prev_pos.y + actor->eye_offset_2de4 + 0.1f, actor->prev_pos.z, 1.0f };
                        MichVec4 v3 = { 0.0f, 0.0f, 0.0f, 1.0f };

                        Audio_Vu0Transform_001(actor, tex_c_pack_ptr(&v1), tex_c_pack_ptr(&v2), tex_c_pack_ptr(&v3), 0);
                        if (actor->suppress_drop_3118 == 0) {
                            v1.x = 0.0f;
                            v1.y = -30.0f;
                            v1.z = 0.0f;
                            v1.w = 1.0f;
                            v2.x = actor->pos.x;
                            v2.y = actor->pos.y + actor->eye_offset_2de4;
                            v2.z = actor->pos.z;
                            v2.w = 1.0f;
                            v3.x = 0.0f;
                            v3.y = 0.0f;
                            v3.z = 0.0f;
                            v3.w = 1.0f;
                            /* TODO: game_protos.h declares Audio_ProcessStep_051(obj_a, val_b); binary also passes v2, v3. */
                            Audio_ProcessStep_051(actor, tex_c_pack_ptr(&v1));
                        }
                    }
                    break;
                case 5:
                    if (tex_c_update_look_target(actor, ctx) == 0) {
                        Actor_GetOrSetField_046(actor, 0);
                        return 0;
                    } else {
                        f32 tgt_yaw = atan2f(actor->target_pos.x - actor->pos.x, actor->target_pos.z - actor->pos.z);

                        tex_c_step_yaw_toward(&actor->rot_y, tgt_yaw, 0.1f);
                    }
                    break;
                default:
                    break;
            }
        }
    }

    if (g_ActorBuffer_001 != 0) {
        Render_UpdateHelper_026(val_a, &actor->pos);
        Render_UpdateHelper_027(val_a, &actor->rot_x);
    } else {
        Render_UpdateHelper_035(actor);
        Render_UpdateHelper_026(val_a, &actor->pos);
        Render_UpdateHelper_027(val_a, &actor->rot_x);
        if (g_ActorBuffer_001 == 0) {
            Render_ProcessStep_213(actor);
        }
    }
    return 0;
}

s32 Render_GetOrSetField_074(void *obj_a, f32 scalar_a) {
    MichTexSubMonitor *mon = obj_a;

    mon->pos_y_1f98 = scalar_a;
    return 0;
}

void Render_GetOrSetField_075(void *obj_a, s32 val_b) {
    MichTexSubMonitor *mon = obj_a;

    mon->handle_1ec0 = val_b;
}

s32 Render_GetOrSetField_076(s32 val_a, s32 val_b) {
    MichTexHudSlotView *hud = tex_c_unpack_ptr(val_a);

    hud->slot_a8cc = val_b;
    return 0;
}
