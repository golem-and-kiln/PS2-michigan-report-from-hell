/* First-person camera, ray-target acquisition, focus modes, and view matrix update. */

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
#include "render/shadow_clip_c.h"

static s32 shad_pack_ptr(const void *ptr) {
    u32 raw = 0;

    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)raw;
}

static void *shad_unpack_ptr(s32 raw_addr) {
    u32 raw = (u32)raw_addr;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static void shad_play_se(s32 bank, s32 se_id) {
    MichRectConfig rect;

    ViewportRect_InitDefault(&rect);
    rect.origin_x = bank;
    rect.origin_y = se_id;
    Audio_ProcessStep_007(shad_pack_ptr(&rect));
}

static f32 shad_wrap_pi(f32 angle) {
    if (angle > SHAD_PI) {
        angle -= SHAD_TWO_PI;
    } else if (angle < -SHAD_PI) {
        angle += SHAD_TWO_PI;
    }
    return angle;
}

static f32 shad_clamp_pitch(f32 pitch) {
    if (pitch > SHAD_PITCH_LIMIT) {
        pitch = SHAD_PITCH_LIMIT;
    } else if (pitch < -SHAD_PITCH_LIMIT) {
        pitch = -SHAD_PITCH_LIMIT;
    }
    return pitch;
}

static s32 shad_is_action7_hit_allowed(const MichShadowProbeHit *hit) {
    u32 obj_id;

    if (hit == NULL) {
        return 0;
    }
    obj_id = (hit->flags_28 >> SHAD_HIT_OBJ_SHIFT) & SHAD_HIT_OBJ_MASK;
    return (obj_id == 0x1F2U || obj_id == 0x1C8U || obj_id == 0x1C7U ||
            obj_id == 0x1BEU || obj_id == 0x1B0U);
}

static void shad_update_hit_flag_and_mode(MichShadowActorState *actor, s32 tag, const MichVec4 *eye,
                                          f32 min_dist, s32 *mode_out) {
    MichShadowProbeHit *hit = shad_unpack_ptr(actor->probe_hit_b_2ff8);
    f32 dx = hit->hit_pos.x - eye->x;
    f32 dy = hit->hit_pos.y - eye->y;
    f32 dz = hit->hit_pos.z - eye->z;
    f32 dist = sqrtf(dx * dx + dy * dy + dz * dz);
    u32 obj_id = (hit->flags_28 >> SHAD_HIT_OBJ_SHIFT) & SHAD_HIT_OBJ_MASK;

    if (dist < min_dist) {
        *mode_out = 1;
        return;
    }
    if (Render_GetOrSetField_088(g_VtableBuffer_001) == 0) {
        Render_UpdateHelper_086(shad_pack_ptr(g_StageEntityState), 0);
        return;
    }
    if (tag == 3) {
        if (obj_id == 0x1B4U || obj_id == 0x1B5U || obj_id == 0x1B6U || obj_id == 0x1B7U) {
            Render_UpdateHelper_086(shad_pack_ptr(g_StageEntityState), 0);
        }
    } else if (tag == 4) {
        if (obj_id == 0x208U || obj_id == 0x20AU || obj_id == 0x20BU) {
            Render_UpdateHelper_086(shad_pack_ptr(g_StageEntityState), 0);
        }
    } else if (tag == 7) {
        if (obj_id == 0x051U || obj_id == 0x052U) {
            Render_UpdateHelper_086(shad_pack_ptr(g_StageEntityState), 0);
        }
    }
    (void)actor;
}

static void shad_filter_hit_subpath_a(MichShadowActorState *actor, const MichVec4 *eye) {
    MichShadowProbeHit *hit = shad_unpack_ptr(actor->probe_hit_b_2ff8);
    u32 tag = (hit->flags_28 >> SHAD_HIT_TAG_SHIFT) & SHAD_HIT_TAG_MASK;
    s32 unused_mode = 0;

    if (tag >= SHAD_HIT_TYPE_MAX_CASE) {
        return;
    }
    switch (tag) {
    case 0:
    case 2:
        if (Render_GetOrSetField_088(g_VtableBuffer_001) == 0) {
            Render_UpdateHelper_086(shad_pack_ptr(g_StageEntityState), 1);
        } else {
            Render_UpdateHelper_086(shad_pack_ptr(g_StageEntityState), 0);
        }
        break;
    case 1:
        break;
    case 3:
    case 4:
    case 7:
        shad_update_hit_flag_and_mode(actor, (s32)tag, eye, 300.0f, &unused_mode);
        break;
    case 5:
    case 6:
        if (Render_GetOrSetField_088(g_VtableBuffer_001) == 0) {
            Render_UpdateHelper_086(shad_pack_ptr(g_StageEntityState), 1);
        } else {
            Render_UpdateHelper_086(shad_pack_ptr(g_StageEntityState), 0);
        }
        break;
    case 8:
        if (actor->cam_fov_3084 < 0.34906584f) {
            if (Render_GetOrSetField_088(g_VtableBuffer_001) == 0) {
                Render_UpdateHelper_086(shad_pack_ptr(g_StageEntityState), 1);
            } else {
                Render_UpdateHelper_086(shad_pack_ptr(g_StageEntityState), 0);
            }
        }
        break;
    default:
        break;
    }
}

static void shad_filter_hit_subpath_b(MichShadowActorState *actor, const MichVec4 *eye, s32 *mode_out) {
    MichShadowLinkContext *ctx = shad_unpack_ptr(actor->link_ctx_32ec);
    MichShadowScenarioPair *pair = shad_unpack_ptr(ctx->scenario_pair_addr_2520);
    s32 skip_check = (Field_GetOrSetField_057(shad_pack_ptr(g_StageEntityState)) != 1);

    if (skip_check) {
        if (Actor_UpdateHelper_035(ctx->event_obj_2524) == 0 &&
            !ScenarioProgress_IsPhaseActive(shad_unpack_ptr(pair->progress_addr_04)) &&
            actor->input_mode_2d8c != *mode_out) {
            shad_play_se(SHAD_SE_BANK_CAMERA, 0x24);
        }
    }

    while (actor->probe_hit_b_2ff8 != 0) {
        MichShadowProbeHit *hit = shad_unpack_ptr(actor->probe_hit_b_2ff8);
        u32 tag;
        f32 threshold = 300.0f;
        f32 dx;
        f32 dy;
        f32 dz;
        f32 dist;

        if (hit->type_2c != 0x0EU) {
            actor->probe_hit_b_2ff8 = 0;
            *mode_out = 0;
            break;
        }
        tag = (hit->flags_28 >> SHAD_HIT_TAG_SHIFT) & SHAD_HIT_TAG_MASK;
        if (tag >= SHAD_HIT_TYPE_MAX_CASE) {
            break;
        }

        if (tag == 1U) {
            break;
        } else if (tag == 0U || tag == 2U) {
            *mode_out = 1;
            break;
        } else if (tag == 5U) {
            u32 obj_id = (hit->flags_28 >> SHAD_HIT_OBJ_SHIFT) & SHAD_HIT_OBJ_MASK;
            if (Render_GetOrSetField_085(shad_unpack_ptr(ctx->event_obj_2524)) == (s32)obj_id) {
                actor->reticle_clear_32e4 = 0;
                actor->reticle_obj_id_3134 = (s32)obj_id;
                Render_UpdateHelper_083(shad_unpack_ptr(ctx->event_obj_2524), 1);
            }
            *mode_out = 1;
            break;
        } else if (tag == 6U) {
            if (!ScenarioProgress_IsPhaseActive(shad_unpack_ptr(pair->progress_addr_04))) {
                Render_UpdateHelper_085(shad_unpack_ptr(ctx->counter_obj_252c), 5);
                if ((Field_GetOrSetField_031(shad_unpack_ptr(ctx->counter_obj_252c)) % 0x32) == 0 &&
                    Render_GetOrSetField_087(shad_unpack_ptr(ctx->counter_obj_252c)) != 0) {
                    Render_GetOrSetField_086(ctx->counter_obj_252c, 1);
                    shad_play_se(SHAD_SE_BANK_CAMERA, 0x78);
                }
            }
            *mode_out = 1;
            break;
        } else if (tag == 8U) {
            if (actor->cam_fov_3084 < 0.34906584f) {
                *mode_out = 1;
            }
            break;
        }

        if (tag == 7U) {
            threshold = 200.0f;
        }
        dx = hit->hit_pos.x - eye->x;
        dy = hit->hit_pos.y - eye->y;
        dz = hit->hit_pos.z - eye->z;
        dist = sqrtf(dx * dx + dy * dy + dz * dz);
        if (dist < threshold) {
            u32 obj_id = (hit->flags_28 >> SHAD_HIT_OBJ_SHIFT) & SHAD_HIT_OBJ_MASK;
            if (Audio_UpdateHelper_046(ctx->event_obj_2524, (s32)obj_id) != 0 ||
                Actor_UpdateHelper_035(ctx->event_obj_2524) != 0) {
                *mode_out = 1;
            } else {
                *mode_out = 3;
            }
        } else {
            *mode_out = 1;
        }
        break;
    }
}

static void shad_step_reticle_mode(MichShadowActorState *actor, s32 next_mode) {
    MichShadowLinkContext *ctx = shad_unpack_ptr(actor->link_ctx_32ec);
    MichShadowScenarioPair *pair = shad_unpack_ptr(ctx->scenario_pair_addr_2520);
    MichShadowProbeHit *hit = shad_unpack_ptr(actor->probe_hit_b_2ff8);

    if (hit != NULL && hit->type_2c == 0U) {
        actor->probe_hit_b_2ff8 = 0;
    }

    if (actor->input_mode_2d8c == 1) {
        if (hit != NULL && (hit->type_2c == 0xFF01U || hit->type_2c == 0xEFF1U || hit->type_2c == 0xEFF0U)) {
            if (hit->type_2c == 0xEFF0U) {
                actor->probe_hit_b_2ff8 = 0;
            }
            if (actor->zoom_idx_3090 == 2) {
                actor->reticle_clear_32e4 = 0;
            }
            if (!ScenarioProgress_IsPhaseActive(shad_unpack_ptr(pair->progress_addr_04))) {
                if ((actor->reticle_obj_id_3134 % 3) == 0) {
                    Render_UpdateHelper_084(shad_unpack_ptr(ctx->counter_obj_252c), 1);
                }
                actor->reticle_obj_id_3134++;
                actor->idle_hint_timer_3138++;
            } else {
                Render_UpdateHelper_085(shad_unpack_ptr(ctx->counter_obj_252c), 5);
                if ((Field_GetOrSetField_031(shad_unpack_ptr(ctx->counter_obj_252c)) % 0x32) == 0 &&
                    Render_GetOrSetField_087(shad_unpack_ptr(ctx->counter_obj_252c)) != 0) {
                    Render_GetOrSetField_086(ctx->counter_obj_252c, 1);
                    shad_play_se(SHAD_SE_BANK_CAMERA, 0x78);
                }
            }
        } else {
            actor->probe_hit_b_2ff8 = 0;
        }
    } else if (actor->input_mode_2d8c == 0 || actor->input_mode_2d8c == 3) {
        if (hit != NULL) {
            u32 obj_id = (hit->flags_28 >> SHAD_HIT_OBJ_SHIFT) & SHAD_HIT_OBJ_MASK;
            if (hit->type_2c == 0x0EU) {
                u32 tag = (hit->flags_28 >> SHAD_HIT_TAG_SHIFT) & SHAD_HIT_TAG_MASK;
                if (tag == 5U) {
                    if (Render_GetOrSetField_085(shad_unpack_ptr(ctx->event_obj_2524)) == (s32)obj_id) {
                        actor->reticle_clear_32e4 = 0;
                        actor->reticle_obj_id_3134 = (s32)obj_id;
                        Render_UpdateHelper_083(shad_unpack_ptr(ctx->event_obj_2524), 1);
                    }
                } else if (tag == 7U || tag == 3U || tag == 4U) {
                    if (tag == 7U && Actor_UpdateHelper_035(ctx->event_obj_2524) != 0) {
                        actor->probe_hit_b_2ff8 = 0;
                    } else if (Render_GetOrSetField_085(shad_unpack_ptr(ctx->event_obj_2524)) == (s32)obj_id) {
                        actor->reticle_clear_32e4 = 0;
                        actor->reticle_obj_id_3134 = (s32)obj_id;
                        Render_UpdateHelper_083(shad_unpack_ptr(ctx->event_obj_2524), 1);
                    }
                } else if (tag == 6U && !ScenarioProgress_IsPhaseActive(shad_unpack_ptr(pair->progress_addr_04))) {
                    Render_UpdateHelper_085(shad_unpack_ptr(ctx->counter_obj_252c), 5);
                    if ((Field_GetOrSetField_031(shad_unpack_ptr(ctx->counter_obj_252c)) % 0x32) == 0 &&
                        Render_GetOrSetField_087(shad_unpack_ptr(ctx->counter_obj_252c)) != 0) {
                        Render_GetOrSetField_086(ctx->counter_obj_252c, 1);
                        shad_play_se(SHAD_SE_BANK_CAMERA, 0x78);
                    }
                } else if (tag == 0U || tag == 2U || tag == 1U || tag == 8U) {
                    if (Render_GetOrSetField_085(shad_unpack_ptr(ctx->event_obj_2524)) == (s32)obj_id) {
                        actor->reticle_clear_32e4 = 0;
                        actor->reticle_obj_id_3134 = (s32)obj_id;
                        Render_UpdateHelper_083(shad_unpack_ptr(ctx->event_obj_2524), 1);
                    }
                } else {
                    actor->probe_hit_b_2ff8 = 0;
                }
            } else {
                actor->probe_hit_b_2ff8 = 0;
            }
        }
    } else if (actor->input_mode_2d8c == 2 || actor->input_mode_2d8c == 4) {
        if (hit != NULL) {
            u32 obj_id = (hit->flags_28 >> SHAD_HIT_OBJ_SHIFT) & SHAD_HIT_OBJ_MASK;
            if (hit->type_2c == 0x0EU) {
                u32 tag = (hit->flags_28 >> SHAD_HIT_TAG_SHIFT) & SHAD_HIT_TAG_MASK;
                if (tag == 5U || tag == 7U || tag == 3U || tag == 4U || tag == 0U || tag == 2U) {
                    if (Render_GetOrSetField_085(shad_unpack_ptr(ctx->event_obj_2524)) == (s32)obj_id) {
                        actor->reticle_clear_32e4 = 0;
                        actor->reticle_obj_id_3134 = (s32)obj_id;
                        Render_UpdateHelper_083(shad_unpack_ptr(ctx->event_obj_2524), 1);
                    }
                } else if (tag == 6U && !ScenarioProgress_IsPhaseActive(shad_unpack_ptr(pair->progress_addr_04))) {
                    Render_UpdateHelper_085(shad_unpack_ptr(ctx->counter_obj_252c), 5);
                    if ((Field_GetOrSetField_031(shad_unpack_ptr(ctx->counter_obj_252c)) % 0x32) == 0 &&
                        Render_GetOrSetField_087(shad_unpack_ptr(ctx->counter_obj_252c)) != 0) {
                        Render_GetOrSetField_086(ctx->counter_obj_252c, 1);
                        shad_play_se(SHAD_SE_BANK_CAMERA, 0x78);
                    }
                } else if (tag == 8U && actor->cam_fov_3084 < 0.34906584f) {
                    actor->probe_hit_b_2ff8 = 0;
                }
            } else {
                actor->probe_hit_b_2ff8 = 0;
            }
        }
    }

    (void)next_mode;
}

static void shad_step_probe_acquisition(MichShadowActorState *actor, const MichVec4 *eye,
                                        const MichVec4 *ray_dir) {
    MichShadowLinkContext *ctx = shad_unpack_ptr(actor->link_ctx_32ec);
    MichShadowScenarioPair *pair = shad_unpack_ptr(ctx->scenario_pair_addr_2520);
    MichVec4 probe_eye = *eye;
    MichVec4 probe_dir = *ray_dir;
    MichVec4 out_vec;

    out_vec.x = 0.0f;
    out_vec.y = 0.0f;
    out_vec.z = 0.0f;
    out_vec.w = 1.0f;

    if (actor->cam_mode_30b8 == 1) {
        s32 next_mode = 0;
        if (actor->probe_hit_b_2ff8 != 0) {
            MichShadowProbeHit *hit;
            actor->probe_hit_b_2ff8 = Render_ProcessStep_179(
                actor->scene_handle_d38, shad_pack_ptr(&probe_dir), shad_pack_ptr(&probe_eye),
                shad_pack_ptr(&out_vec), shad_pack_ptr(actor->probe_buf_2f60));
            hit = shad_unpack_ptr(actor->probe_hit_b_2ff8);
            if (actor->action_state_2d88 == SHAD_ACTION_LOCKED && !shad_is_action7_hit_allowed(hit)) {
                actor->probe_hit_b_2ff8 = 0;
                hit = NULL;
            }
            if (hit != NULL) {
                if (hit->type_2c == 0x0EU) {
                    shad_filter_hit_subpath_a(actor, eye);
                } else {
                    actor->probe_hit_b_2ff8 = 0;
                }
                if (ScenarioProgress_IsPhaseActive(shad_unpack_ptr(pair->progress_addr_04)) &&
                    actor->probe_hit_b_2ff8 != 0) {
                    hit = shad_unpack_ptr(actor->probe_hit_b_2ff8);
                    if (ctx->stage_id_2580 == 4 && ctx->phase_id_2584 == 1) {
                        u32 obj_id = (hit->flags_28 >> SHAD_HIT_OBJ_SHIFT) & SHAD_HIT_OBJ_MASK;
                        if (hit->type_2c != 0x0EU || obj_id != 0x85U) {
                            actor->probe_hit_b_2ff8 = 0;
                        }
                    } else if (hit->type_2c != 0xEFF1U && hit->type_2c != 0xEFF0U &&
                               hit->type_2c != 0xFF01U) {
                        actor->probe_hit_b_2ff8 = 0;
                    }
                }
                shad_step_reticle_mode(actor, 1);
            } else {
                s32 hit_buf[8];
                Core_GetOrSetField_037();
                Anim_Vu0Transform_001(actor->anim_3160);
                if (Anim_ProcessStep_024(shad_pack_ptr(actor->anim_3160), shad_pack_ptr(&probe_eye),
                                         shad_pack_ptr(&probe_dir), shad_pack_ptr(hit_buf)) > 0) {
                    actor->probe_hit_b_2ff8 = hit_buf[4];
                    hit = shad_unpack_ptr(actor->probe_hit_b_2ff8);
                    if (hit != NULL && hit->type_2c == 0xFFF0U) {
                        next_mode = 4;
                    } else if (hit != NULL &&
                               (hit->type_2c == 0xEFF1U || hit->type_2c == 0xEFF0U ||
                                hit->type_2c == 0xFF01U)) {
                        f32 dx = hit->hit_pos.x - eye->x;
                        f32 dy = hit->hit_pos.y - eye->y;
                        f32 dz = hit->hit_pos.z - eye->z;
                        next_mode = (sqrtf(dx * dx + dy * dy + dz * dz) < 800.0f) ? 2 : 1;
                    } else {
                        actor->probe_hit_b_2ff8 = 0;
                    }
                }
                Core_GetOrSetField_038();
                shad_step_reticle_mode(actor, next_mode);
            }
        } else {
            MichShadowProbeHit *hit;
            actor->probe_hit_b_2ff8 = Render_ProcessStep_179(
                actor->scene_handle_d38, shad_pack_ptr(&probe_dir), shad_pack_ptr(&probe_eye),
                shad_pack_ptr(&out_vec), shad_pack_ptr(actor->probe_buf_2f60));
            hit = shad_unpack_ptr(actor->probe_hit_b_2ff8);
            if (actor->action_state_2d88 == SHAD_ACTION_LOCKED && !shad_is_action7_hit_allowed(hit)) {
                actor->probe_hit_b_2ff8 = 0;
                hit = NULL;
            }
            if (hit != NULL) {
                next_mode = 1;
                shad_filter_hit_subpath_b(actor, eye, &next_mode);
            } else {
                s32 hit_buf[8];
                Core_GetOrSetField_037();
                Anim_Vu0Transform_001(actor->anim_3160);
                if (Anim_ProcessStep_024(shad_pack_ptr(actor->anim_3160), shad_pack_ptr(&probe_eye),
                                         shad_pack_ptr(&probe_dir), shad_pack_ptr(hit_buf)) > 0) {
                    actor->probe_hit_b_2ff8 = hit_buf[4];
                    hit = shad_unpack_ptr(actor->probe_hit_b_2ff8);
                    if (hit != NULL && hit->type_2c == 0xFFF0U) {
                        next_mode = 4;
                    } else if (hit != NULL &&
                               (hit->type_2c == 0xEFF1U || hit->type_2c == 0xEFF0U ||
                                hit->type_2c == 0xFF01U)) {
                        f32 dx = hit->hit_pos.x - eye->x;
                        f32 dy = hit->hit_pos.y - eye->y;
                        f32 dz = hit->hit_pos.z - eye->z;
                        next_mode = (sqrtf(dx * dx + dy * dy + dz * dz) < 800.0f) ? 2 : 1;
                    } else {
                        actor->probe_hit_b_2ff8 = 0;
                    }
                }
                Core_GetOrSetField_038();
            }
            shad_step_reticle_mode(actor, next_mode);
        }
    }

    if (actor->input_mode_2d8c == 0) {
        actor->probe_hit_b_2ff8 = 0;
    }
    Render_UpdateHelper_086(shad_pack_ptr(g_StageEntityState), 0);
    if (Actor_ProcessStep_029(shad_unpack_ptr(ctx->npc_mgr_2528)) == 0 &&
        (actor->idle_hint_timer_3138 % 100) == 0 &&
        Actor_UpdateHelper_035(ctx->event_obj_2524) == 0) {
        actor->idle_hint_timer_3138++;
        if (actor->idle_hint_timer_3138 >= 301) {
            Audio_ProcessStep_066(ctx->event_obj_2524, 0x3C2);
        } else if (actor->idle_hint_timer_3138 >= 201) {
            Audio_ProcessStep_066(ctx->event_obj_2524, 0x3C1);
        } else {
            Audio_ProcessStep_066(ctx->event_obj_2524, 0x3C0);
        }
    }
}

static void shad_aim_toward_vec3(MichShadowActorState *actor, f32 tx, f32 ty, f32 tz) {
    f32 dx = tx - g_FieldBuffer_008[0];
    f32 dy = ty - g_FieldBuffer_009[0];
    f32 dz = tz - g_FieldBuffer_010[0];

    actor->rot_y = atan2f(dx, dz);
    actor->cam_roll_3040 = -atan2f(dy, sqrtf(dx * dx + dz * dz));
}

static void shad_handle_mode1_stick(MichShadowActorState *actor) {
    if (actor->action_state_2d88 != SHAD_ACTION_LOCKED) {
        if ((actor->pad_state_31a4 & SHAD_PAD_MASK_L1) != 0U) {
            actor->cam_mode_30b8 = 6;
        }
        Audio_ProcessStep_060(shad_pack_ptr(actor));
        if ((actor->pad_state_31a4 & SHAD_PAD_MASK_SQUARE) != 0U) {
            actor->cam_mode_30b8 = 11;
            actor->flash_charge_314c = 0.0f;
            actor->flash_phase_3150 = 0;
            actor->cam_fov_offset_3098 = 0.0f;
            actor->cam_fov_vel_309c = 0.05235988f;
            actor->flash_seq_30a0 = 0;
            actor->flash_active_30a4 = 1;
            Audio_UpdateHelper_005(shad_pack_ptr(&actor->rect_d50));
        }
        if ((actor->pad_state_31a4 & SHAD_PAD_MASK_CROSS) != 0U) {
            s32 sign_y = (s32)(s8)g_MenuBuffer_011;
            actor->pad_stick_y_31b4 *= sign_y;
            actor->cam_pitch_303c -= (SHAD_FOV_STEP * (f32)actor->pad_stick_y_31b4) / SHAD_STICK_DEADZONE;
        } else {
            f32 scale = (SHAD_FOV_SCALE_BASE * actor->cam_fov_3084) / SHAD_FOV_DEFAULT;
            actor->cam_pitch_303c -= (scale * (f32)actor->pad_stick_x_31ac) / SHAD_STICK_DEADZONE;
        }
    }

    if (actor->cam_mode_30b8 == 3) {
        return;
    }

    if ((actor->pad_state_31a0 & SHAD_PAD_MASK_R1) != 0U) {
        s32 can_focus = 0;
        MichShadowLinkContext *ctx = shad_unpack_ptr(actor->link_ctx_32ec);
        if (ctx->stage_id_2580 == 4 && ctx->phase_id_2584 == 2) {
            can_focus = 1;
        } else if (actor->fade_mode_32e0 != 0) {
            MichShadowProbeHit *hit = shad_unpack_ptr(actor->probe_hit_b_2ff8);
            f32 dist = SHAD_FOCUS_MAX_DIST;
            if (hit != NULL) {
                f32 dx = hit->hit_pos.x - g_FieldBuffer_008[0];
                f32 dy = hit->hit_pos.y - g_FieldBuffer_009[0];
                f32 dz = hit->hit_pos.z - g_FieldBuffer_010[0];
                dist = sqrtf(dx * dx + dy * dy + dz * dz);
            }
            if (Actor_UpdateHelper_035(ctx->event_obj_2524) == 0 &&
                Render_GetOrSetField_056(shad_unpack_ptr(actor->scene_handle_d38)) == 1.0f &&
                dist < SHAD_FOCUS_MAX_DIST) {
                can_focus = 1;
            }
        }
        if (can_focus) {
            if (Menu_ProcessStep_012(shad_pack_ptr(g_VtableBuffer_001), actor->probe_hit_b_2ff8) != 0) {
                actor->active_hit_3004 = actor->probe_hit_b_2ff8;
                actor->focus_state_3110 = 0;
                shad_play_se(SHAD_SE_BANK_CAMERA, 0x23);
                Audio_ProcessStep_066(ctx->event_obj_2524, SHAD_EVENT_AUDIO_3B7);
            }
        } else if (actor->fade_mode_32e0 == 0 && ctx->stage_id_2580 == 2 && ctx->phase_id_2584 == 5) {
            Audio_ProcessStep_066(ctx->event_obj_2524, SHAD_EVENT_AUDIO_3B7);
        } else {
            shad_play_se(SHAD_SE_BANK_CAMERA, 0x25);
        }
    } else if ((actor->pad_state_31a0 & SHAD_PAD_MASK_R2) != 0U) {
        actor->zoom_idx_3090++;
        if (actor->zoom_idx_3090 >= 3) {
            actor->zoom_idx_3090 = 2;
        }
    }
}

static void shad_step_cam_mode_1(MichShadowActorState *actor, const MichVec4 *eye) {
    MichShadowLinkContext *ctx = shad_unpack_ptr(actor->link_ctx_32ec);
    MichShadowScenarioPair *pair = shad_unpack_ptr(ctx->scenario_pair_addr_2520);
    MichShadowProbeHit *hit = shad_unpack_ptr(actor->probe_hit_b_2ff8);

    if (hit != NULL && actor->flash_phase_3150 == 0) {
        if (hit->type_2c == 0xFFF0U) {
            if ((actor->pad_state_31a0 & g_RenderConst_001) != 0U &&
                !ScenarioProgress_IsPhaseActive(shad_unpack_ptr(pair->progress_addr_04))) {
                MichVec3 probe_pos;
                MichVec3 probe_dir;
                f32 dx;
                f32 dy;
                f32 dz;
                Audio_GetOrSetField_044(shad_unpack_ptr(pair->progress_addr_04), &probe_pos);
                Audio_GetOrSetField_046(shad_unpack_ptr(pair->progress_addr_04), &probe_dir);
                probe_pos.y += 120.0f;
                dx = hit->hit_pos.x - probe_pos.x;
                dy = (hit->hit_pos.y - probe_pos.y) + 5.0f;
                dz = hit->hit_pos.z - probe_pos.z;
                Render_ProcessStep_172(actor->scene_handle_d38, shad_pack_ptr(&probe_pos),
                                       shad_pack_ptr(&actor->probe_buf_2f60));
                (void)sqrtf(dx * dx + dy * dy + dz * dz);
            }
        } else if (hit->type_2c == 0xFF01U || hit->type_2c == 0xEFF1U || hit->type_2c == 0xEFF0U) {
            f32 dx = hit->hit_pos.x - eye->x;
            f32 dy = hit->hit_pos.y - eye->y;
            f32 dz = hit->hit_pos.z - eye->z;
            if (sqrtf(dx * dx + dy * dy + dz * dz) < 800.0f) {
                if ((actor->pad_state_31a4 & g_RenderConst_001) != 0U &&
                    !ScenarioProgress_IsPhaseActive(shad_unpack_ptr(pair->progress_addr_04))) {
                    actor->focused_hit_type_3124 = hit->type_2c;
                    actor->active_hit_3004 = actor->probe_hit_b_2ff8;
                    actor->cam_mode_30b8 = 9;
                    shad_play_se(SHAD_SE_BANK_CAMERA, 0x19);
                    Audio_ProcessStep_066(ctx->event_obj_2524, SHAD_EVENT_AUDIO_3BC);
                    actor->focus_hold_frames_30a8 = 0;
                    return;
                }
            } else if ((actor->pad_state_31a0 & g_RenderConst_001) != 0U) {
                shad_play_se(SHAD_SE_BANK_CAMERA, 0x1A);
            }
        } else if (hit->type_2c == 0x0EU) {
            u32 tag = (hit->flags_28 >> SHAD_HIT_TAG_SHIFT) & SHAD_HIT_TAG_MASK;
            u32 obj_id = (hit->flags_28 >> SHAD_HIT_OBJ_SHIFT) & SHAD_HIT_OBJ_MASK;
            if (tag == 1U) {
                if (Render_GetOrSetField_088(g_VtableBuffer_001) == 0) {
                    Audio_ProcessStep_066(ctx->event_obj_2524, (s32)obj_id);
                }
            } else if (tag == 8U) {
                if (actor->cam_fov_3084 < 0.34906584f &&
                    Render_GetOrSetField_088(g_VtableBuffer_001) == 0) {
                    Audio_ProcessStep_066(ctx->event_obj_2524, (s32)obj_id);
                    Audio_UpdateHelper_005(shad_pack_ptr(&actor->rect_d3c));
                }
            } else if (tag == 0U || tag == 2U || tag == 3U || tag == 4U || tag == 6U) {
                s32 in_range = 1;
                if (tag == 3U || tag == 4U) {
                    f32 dx = hit->hit_pos.x - eye->x;
                    f32 dy = hit->hit_pos.y - eye->y;
                    f32 dz = hit->hit_pos.z - eye->z;
                    in_range = (sqrtf(dx * dx + dy * dy + dz * dz) < 300.0f);
                }
                if (in_range && Render_GetOrSetField_088(g_VtableBuffer_001) == 0 &&
                    Field_GetOrSetField_057(shad_pack_ptr(g_StageEntityState)) != 1 &&
                    Actor_UpdateHelper_035(ctx->event_obj_2524) == 0 &&
                    (actor->pad_state_31a0 & g_RenderConst_001) != 0U) {
                    shad_play_se(SHAD_SE_BANK_CAMERA, 0x26);
                    if (tag == 6U) {
                        /* TODO: game_protos.h omits vec3 arg in $a1 and range in $a2 */
                        Audio_ProcessStep_050(shad_pack_ptr(actor), shad_pack_ptr(&hit->hit_pos), 0x64);
                    } else {
                        /* TODO: game_protos.h omits vec3 arg in $a1 */
                        Audio_ProcessStep_049(shad_pack_ptr(actor));
                    }
                }
            } else if (tag == 5U) {
                if (actor->hold_target_hit_3008 == actor->probe_hit_b_2ff8) {
                    actor->hold_target_frames_300c++;
                } else {
                    actor->hold_target_hit_3008 = actor->probe_hit_b_2ff8;
                    actor->hold_target_frames_300c = 0;
                }
                if (actor->hold_target_frames_300c >= 0x5B) {
                    Audio_ProcessStep_066(ctx->event_obj_2524, (s32)obj_id);
                }
            } else if (tag == 7U) {
                if ((actor->pad_state_31a0 & (g_RenderConst_001 | SHAD_PAD_MASK_SQUARE)) != 0U) {
                    f32 dx = hit->hit_pos.x - eye->x;
                    f32 dy = hit->hit_pos.y - eye->y;
                    f32 dz = hit->hit_pos.z - eye->z;
                    if (sqrtf(dx * dx + dy * dy + dz * dz) < 200.0f) {
                        actor->flash_phase_3150 = 1;
                        if (Audio_UpdateHelper_046(ctx->event_obj_2524, (s32)obj_id) == 0 &&
                            Actor_UpdateHelper_035(ctx->event_obj_2524) == 0) {
                            Audio_UpdateHelper_045(shad_unpack_ptr(ctx->event_obj_2524), (s32)obj_id);
                            Render_GetOrSetField_084(shad_unpack_ptr(ctx->event_obj_2524), 1);
                            shad_play_se(SHAD_SE_BANK_CAMERA, 0x26);
                            /* TODO: game_protos.h omits vec3 arg in $a1 */
                            Audio_ProcessStep_049(shad_pack_ptr(actor));
                        } else {
                            actor->flash_phase_3150 = 0;
                            shad_play_se(SHAD_SE_BANK_CAMERA, 0x50);
                        }
                    } else {
                        shad_play_se(SHAD_SE_BANK_CAMERA, 0x50);
                    }
                } else if ((actor->pad_state_31a4 & SHAD_PAD_MASK_SQUARE) != 0U) {
                    if (actor->flash_phase_3150 == 1) {
                        actor->flash_phase_3150 = 2;
                    }
                } else if (actor->flash_phase_3150 == 2) {
                    f32 dx = hit->hit_pos.x - eye->x;
                    f32 dy = hit->hit_pos.y - eye->y;
                    f32 dz = hit->hit_pos.z - eye->z;
                    actor->flash_phase_3150 = 0;
                    if (sqrtf(dx * dx + dy * dy + dz * dz) < 200.0f &&
                        Audio_UpdateHelper_046(ctx->event_obj_2524, (s32)obj_id) == 0 &&
                        Actor_UpdateHelper_035(ctx->event_obj_2524) == 0) {
                        Audio_UpdateHelper_045(shad_unpack_ptr(ctx->event_obj_2524), (s32)obj_id);
                        shad_play_se(SHAD_SE_BANK_CAMERA, 0x5B);
                        Render_GetOrSetField_084(shad_unpack_ptr(ctx->event_obj_2524), 1);
                    }
                } else {
                    actor->flash_phase_3150 = 0;
                }
            }
        }
    }

    shad_handle_mode1_stick(actor);
}

static void shad_step_cam_mode_11(MichShadowActorState *actor) {
    MichShadowLinkContext *ctx = shad_unpack_ptr(actor->link_ctx_32ec);
    MichShadowScenarioPair *pair = shad_unpack_ptr(ctx->scenario_pair_addr_2520);
    MichShadowProbeHit *hit = shad_unpack_ptr(actor->probe_hit_b_2ff8);
    MichVec4 candidates[9];
    s32 cand_indices[6];
    s32 count = 3;
    s32 best_idx = -1;
    f32 best_dist = 100000.0f;
    s32 i;

    Audio_ProcessStep_060(shad_pack_ptr(actor));
    if (actor->flash_phase_3150 == 0 &&
        ((actor->pad_state_31a4 & SHAD_PAD_MASK_SQUARE) != 0U || actor->flash_charge_314c == 0.0f)) {
        actor->flash_charge_314c += 0.02f;
        Audio_UpdateHelper_005(shad_pack_ptr(&actor->rect_d3c));
        if (actor->flash_charge_314c <= 1.0f) {
            Audio_UpdateHelper_074((s32)(200.0f * actor->flash_charge_314c), 3);
        } else {
            actor->flash_charge_314c = 1.0f;
            Audio_GetOrSetField_107();
        }
        actor->move_y_2d98 = 2.0f * actor->flash_charge_314c;
        actor->move_x_2d90 = 2.0f * actor->flash_charge_314c;
        actor->flash_phase_3150 = 0;
        actor->flash_seq_30a0 = 0;
        actor->flash_active_30a4 = 1;
        actor->cam_fov_vel_309c = 0.05235988f + 0.06981317f * actor->flash_charge_314c;
        if ((s32)(100.0f * actor->flash_charge_314c) == 0xB) {
            shad_play_se(SHAD_SE_BANK_CAMERA, 0x50);
        }
        return;
    }

    if (actor->flash_phase_3150 < 6) {
        actor->flash_phase_3150++;
        if (actor->flash_phase_3150 == 1) {
            ViewportRect_InitDefault(&actor->rect_d3c);
            Audio_UpdateHelper_004(SHAD_SE_BANK_CAMERA, 0x52, 0x1068);
        }
        if (actor->flash_phase_3150 > 0) {
            actor->cam_fov_offset_3098 += actor->cam_fov_vel_309c;
            actor->cam_fov_vel_309c -= 0.015707964f;
        }
        return;
    }

    if (Audio_GetOrSetField_041(actor) == 0) {
        actor->cam_fov_offset_3098 += actor->cam_fov_vel_309c;
        actor->cam_fov_vel_309c -= 0.015707964f;
        return;
    }

    Audio_GetOrSetField_107();
    Audio_UpdateHelper_005(shad_pack_ptr(&actor->rect_d50));
    Audio_GetOrSetField_044(shad_unpack_ptr(pair->progress_addr_04), &candidates[0]);
    candidates[0].y += 140.0f;
    Audio_GetOrSetField_044(shad_unpack_ptr(pair->slot_08), &candidates[1]);
    candidates[1].y += 140.0f;
    if (hit != NULL && hit->type_2c == 0x0EU &&
        ((hit->flags_28 >> SHAD_HIT_TAG_SHIFT) & SHAD_HIT_TAG_MASK) == 7U) {
        candidates[2].x = hit->hit_pos.x;
        candidates[2].y = hit->hit_pos.y;
        candidates[2].z = hit->hit_pos.z;
    } else {
        candidates[2].x = 1.0e7f;
        candidates[2].y = 1.0e7f;
        candidates[2].z = 1.0e7f;
    }

    for (i = 0; i < 6; i++) {
        Actor_ProcessStep_034(ctx->npc_mgr_2528, i, shad_pack_ptr(&candidates[count]));
        candidates[count].y += 140.0f;
        if (candidates[count].x != 1.0e7f) {
            cand_indices[count - 3] = i;
            count++;
        }
    }

    for (i = 0; i < count; i++) {
        f32 dx = candidates[i].x - actor->pos.x;
        f32 dy = candidates[i].y - (actor->pos.y + 140.0f);
        f32 dz = candidates[i].z - actor->pos.z;
        f32 dist;
        if (i != 2 && Audio_TrigCalc_002(shad_pack_ptr(actor), &candidates[i]) == 0) {
            continue;
        }
        dist = sqrtf(dx * dx + dy * dy + dz * dz);
        if (dist <= 200.0f && dist <= best_dist) {
            best_dist = dist;
            best_idx = i;
        }
    }

    if (best_idx == 0) {
        s32 handled_se = 0;
        if (ctx->stage_id_2580 == 4 && ctx->phase_id_2584 == 1 &&
            Actor_GetOrSetField_057(g_VtableBuffer_001) == 0x13) {
            handled_se = 1;
        } else {
            s32 state_val = (s16)Actor_GetOrSetField_051(shad_unpack_ptr(pair->progress_addr_04));
            if (state_val == 0x33 || state_val == 0x34 || state_val == 0x35 || state_val == 0x36) {
                handled_se = 1;
            } else if (ctx->stage_id_2580 == 1 && ctx->phase_id_2584 == 1 &&
                       FlagBitset_TestBit(shad_unpack_ptr(ctx->event_obj_2524), SHAD_FLAG_TEST_BIT_114) != 0) {
                handled_se = 1;
            }
        }
        if (handled_se || ctx->stage_id_2580 == 6 ||
            (ctx->stage_id_2580 == 1 && ctx->phase_id_2584 == 5)) {
            if (ctx->stage_id_2580 == 1 && ctx->phase_id_2584 == 0) {
                Audio_ProcessStep_066(ctx->event_obj_2524, SHAD_EVENT_AUDIO_3BF);
            }
        } else {
            if (actor->flash_charge_314c > 0.5f) {
                shad_play_se(SHAD_SE_BANK_CAMERA, 0x54);
            } else {
                shad_play_se(SHAD_SE_BANK_CAMERA, 0x53);
            }
            if (ctx->stage_id_2580 == 1 && ctx->phase_id_2584 == 0) {
                Audio_ProcessStep_066(ctx->event_obj_2524, SHAD_EVENT_AUDIO_3BF);
            }
        }
        Audio_UpdateHelper_032(shad_unpack_ptr(pair->progress_addr_04), (s32)(-1000.0f * actor->flash_charge_314c));
        Menu_ProcessStep_027(g_VtableBuffer_001, actor->flash_charge_314c);
        /* TODO: game_protos.h omits (Audio_ProcessStep_061, 0, 4, actor, 100) args */
        Core_UpdateHelper_039();
        Render_GetOrSetField_083(shad_unpack_ptr(pair->progress_addr_04), 2);
    } else if (best_idx == 1) {
        if (Actor_UpdateHelper_035(ctx->event_obj_2524) == 0 &&
            Field_GetOrSetField_070(shad_unpack_ptr(ctx->npc_mgr_2528)) != 0 &&
            ctx->stage_id_2580 == 1 && ctx->phase_id_2584 == 1) {
            Audio_ProcessStep_066(ctx->event_obj_2524, SHAD_EVENT_AUDIO_3BF);
        }
        /* TODO: game_protos.h omits (Audio_ProcessStep_061, 0, 4, actor, 100) args */
        Core_UpdateHelper_039();
        Audio_ProcessStep_059(pair->slot_08, 2);
    } else if (best_idx == 2 && hit != NULL) {
        u32 obj_id = (hit->flags_28 >> SHAD_HIT_OBJ_SHIFT) & SHAD_HIT_OBJ_MASK;
        if (Audio_UpdateHelper_046(ctx->event_obj_2524, (s32)obj_id) == 0 &&
            Actor_UpdateHelper_035(ctx->event_obj_2524) == 0) {
            Audio_UpdateHelper_045(shad_unpack_ptr(ctx->event_obj_2524), (s32)obj_id);
            shad_play_se(SHAD_SE_BANK_CAMERA, 0x5B);
            Audio_UpdateHelper_005(shad_pack_ptr(&actor->rect_d50));
            Render_GetOrSetField_084(shad_unpack_ptr(ctx->event_obj_2524), 1);
        }
    } else if (best_idx > 0 && Actor_UpdateHelper_035(ctx->event_obj_2524) == 0) {
        /* TODO: game_protos.h omits f32 args (rot_y, flash_charge_314c) */
        Actor_UpdateHelper_010(ctx->npc_mgr_2528, cand_indices[best_idx - 3]);
    }

    if (actor->flash_charge_314c >= 0.8f) {
        actor->flash_level_3154 = 2;
    } else if (actor->flash_charge_314c >= 0.4f) {
        actor->flash_level_3154 = 1;
    } else {
        actor->flash_level_3154 = 0;
        if (actor->flash_charge_314c > 0.5f) {
            shad_play_se(SHAD_SE_BANK_CAMERA, 0x55);
        } else {
            shad_play_se(SHAD_SE_BANK_CAMERA, 0x54);
        }
    }
    actor->cam_mode_30b8 = 1;
    if (actor->flash_phase_3150 > 0) {
        actor->cam_fov_offset_3098 += actor->cam_fov_vel_309c;
        actor->cam_fov_vel_309c -= 0.015707964f;
    }
}

static void shad_dispatch_cam_mode(MichShadowActorState *actor, const MichVec4 *eye) {
    static const f32 kZoomOffsetY[4] = { 155.0f, 100.0f, 40.0f, 0.0f };
    MichShadowLinkContext *ctx = shad_unpack_ptr(actor->link_ctx_32ec);
    MichShadowScenarioPair *pair = shad_unpack_ptr(ctx->scenario_pair_addr_2520);
    MichShadowProbeHit *hit;

    actor->probe_size_2f90.x = 5.0f;
    actor->probe_size_2f90.y = 5.0f;
    actor->probe_size_2f90.z = 5.0f;

    switch (actor->cam_mode_30b8) {
    case 0:
        actor->step_accum_2da0 = 0;
        actor->saved_pos_304c = actor->pos;
        actor->rot_y = g_FieldGpState_008;
        actor->cam_saved_rot_y_3020 = g_FieldGpState_008;
        actor->cam_saved_pitch_3024 = actor->rot_x;
        actor->cam_yaw_3030 = 0.0f;
        actor->cam_yaw_target_3034 = 0;
        actor->cam_pitch_303c = 0.0f;
        actor->cam_mode_30b8 = 1;
        actor->step_pos_30f0.y = kZoomOffsetY[actor->zoom_idx_3090];
        break;
    case 7:
        actor->step_accum_2da0 = 0;
        actor->pos.x = g_RenderGpState_015;
        actor->pos.z = g_RenderGpState_017;
        actor->saved_pos_304c.x = actor->pos.x;
        actor->saved_pos_304c.z = actor->pos.z;
        actor->cam_saved_rot_y_3020 = g_FieldGpState_008;
        actor->rot_y = g_FieldGpState_008;
        actor->cam_yaw_delta_3038 = 0.0f;
        actor->cam_saved_pitch_3024 = actor->rot_x;
        actor->cam_yaw_3030 = 0.0f;
        actor->cam_yaw_target_3034 = 0;
        actor->cam_pitch_303c = 0.0f;
        actor->cam_roll_3040 = SHAD_PI;
        actor->cam_mode_30b8 = 1;
        actor->step_pos_30f0.y = g_RenderGpState_016 - actor->pos.y;
        break;
    case 1:
        shad_step_cam_mode_1(actor, eye);
        break;
    case 2:
        actor->cam_pitch_303c += 0.08726646f;
        if (actor->cam_pitch_303c > SHAD_PITCH_LIMIT) {
            actor->cam_pitch_303c = SHAD_PITCH_LIMIT;
            actor->cam_mode_30b8 = 3;
        }
        break;
    case 3:
        Audio_ProcessStep_060(shad_pack_ptr(actor));
        if ((actor->pad_state_31a0 & SHAD_PAD_MASK_R1) != 0U) {
            actor->zoom_idx_3090++;
            if (actor->zoom_idx_3090 >= 3) {
                actor->zoom_idx_3090 = 2;
            }
        } else if ((actor->pad_state_31a0 & SHAD_PAD_MASK_L2) != 0U) {
            actor->zoom_idx_3090--;
            if (actor->zoom_idx_3090 < 0) {
                actor->zoom_idx_3090 = 0;
            }
            Audio_UpdateHelper_005(shad_pack_ptr(&actor->rect_d3c));
        }
        if (actor->cam_yaw_delta_3038 == 0.0f && actor->cam_pitch_303c == 0.0f) {
            actor->cam_mode_30b8 = 1;
        } else if (fabs((f64)actor->cam_yaw_delta_3038) < SHAD_EPSILON_HALF_DEG &&
                   fabs((f64)actor->cam_pitch_303c) < SHAD_EPSILON_HALF_DEG) {
            actor->cam_yaw_3030 = 0.0f;
            actor->cam_yaw_delta_3038 = 0.0f;
            actor->cam_yaw_target_3034 = 0;
            actor->cam_pitch_303c = 0.0f;
            actor->cam_roll_3040 = 0.0f;
            actor->cam_mode_30b8 = 1;
        }
        break;
    case 4:
        if (actor->input_mode_2d8c != 0) {
            if ((actor->pad_state_31a0 & g_RenderConst_002) != 0U) {
                Audio_UpdateHelper_005(shad_pack_ptr(&actor->rect_d50));
                actor->cam_mode_30b8 = 1;
            } else if ((actor->pad_state_31a0 & SHAD_PAD_MASK_L2) != 0U) {
                actor->cam_yaw_target_3034 = 0;
                actor->cam_pitch_303c = 0.0f;
                actor->cam_roll_3040 = 0.0f;
                actor->cam_mode_30b8 = 2;
            }
        }
        break;
    case 12:
        hit = shad_unpack_ptr(actor->active_hit_3004);
        if (hit != NULL) {
            shad_aim_toward_vec3(actor, hit->hit_pos.x, hit->hit_pos.y, hit->hit_pos.z);
        }
        break;
    case 5:
        actor->cam_fov_3084 += 0.08726646f;
        if (actor->cam_fov_3084 > SHAD_FOV_DEFAULT) {
            actor->cam_fov_3084 = SHAD_FOV_DEFAULT;
            actor->cam_mode_30b8 = 1;
        }
        break;
    case 6:
        if ((actor->pad_state_31a4 & SHAD_PAD_MASK_L1) == 0U || actor->action_state_2d88 == SHAD_ACTION_LOCKED) {
            actor->cam_mode_30b8 = 5;
        } else {
            actor->cam_fov_3084 -= 0.08726646f;
            if (actor->cam_fov_3084 < SHAD_FOV_MIN) {
                actor->cam_fov_3084 = SHAD_FOV_MIN;
            }
        }
        break;
    case 8:
        shad_aim_toward_vec3(actor, actor->target_pos_3100.x, actor->target_pos_3100.y,
                             actor->target_pos_3100.z);
        actor->cam_mode_30b8 = 1;
        break;
    case 9:
        Audio_ProcessStep_060(shad_pack_ptr(actor));
        if ((actor->pad_state_31a0 & SHAD_PAD_MASK_R1) == 0U &&
            (actor->pad_state_31a0 & SHAD_PAD_MASK_R2) != 0U) {
            actor->zoom_idx_3090++;
            if (actor->zoom_idx_3090 >= 3) {
                actor->zoom_idx_3090 = 2;
            }
        }
        {
            MichVec3 target_vec;
            f32 dx;
            f32 dy;
            f32 dz;
            f32 desired_yaw;
            f32 desired_pitch;
            Audio_GetOrSetField_044(shad_unpack_ptr(pair->progress_addr_04), &target_vec);
            dx = target_vec.x - g_FieldBuffer_008[0];
            dy = (target_vec.y + 120.0f) - g_FieldBuffer_009[0];
            dz = target_vec.z - g_FieldBuffer_010[0];
            desired_yaw = atan2f(dx, dz);
            desired_pitch = atan2f(dy, sqrtf(dx * dx + dz * dz));
            actor->cam_roll_3040 = desired_pitch - SHAD_PI;
            actor->focus_hold_frames_30a8++;
            actor->rot_y = desired_yaw;
            if ((actor->pad_state_31a4 & g_RenderConst_001) == 0U) {
                Audio_ProcessStep_066(ctx->event_obj_2524, SHAD_EVENT_AUDIO_3BD);
                actor->cam_roll_3040 = SHAD_PI;
                actor->cam_mode_30b8 = 1;
                shad_play_se(SHAD_SE_BANK_CAMERA, 0x1A);
            }
        }
        break;
    case 10:
        hit = shad_unpack_ptr(actor->active_hit_3004);
        Audio_ProcessStep_060(shad_pack_ptr(actor));
        if (hit != NULL) {
            shad_aim_toward_vec3(actor, hit->hit_pos.x, hit->hit_pos.y, hit->hit_pos.z);
        }
        actor->cam_mode_30b8 = 1;
        break;
    case 13:
        hit = shad_unpack_ptr(actor->active_hit_3004);
        Audio_ProcessStep_060(shad_pack_ptr(actor));
        if (hit != NULL) {
            f32 dx = g_FieldBuffer_008[0] - hit->hit_pos.x;
            f32 dy = g_FieldBuffer_009[0] - hit->hit_pos.y;
            f32 dz = g_FieldBuffer_010[0] - hit->hit_pos.z;
            actor->rot_y = atan2f(dx, dz);
            actor->cam_roll_3040 = -atan2f(dy, sqrtf(dx * dx + dz * dz));
        }
        actor->cam_mode_30b8 = 1;
        break;
    case 11:
        shad_step_cam_mode_11(actor);
        break;
    default:
        break;
    }
}

static void shad_update_camera_matrix(MichShadowActorState *actor) {
    static const f32 kZoomOffsetY[4] = { 155.0f, 100.0f, 40.0f, 0.0f };
    MichShadowLinkContext *ctx = shad_unpack_ptr(actor->link_ctx_32ec);
    MichShadowScenarioPair *pair = shad_unpack_ptr(ctx->scenario_pair_addr_2520);
    MichShadowSubState *sub = shad_unpack_ptr(actor->sub_d28);
    MichVec4 eye_world;
    MichVec4 fwd_world;
    MichVec4 origin_local = { 0.0f, 0.0f, 0.0f, 1.0f };
    MichVec4 fwd_local = { 0.0f, 0.0f, 1.0f, 1.0f };
    MichMat44 xform_mat;
    MichMat44 *depth_mat = shad_unpack_ptr(g_RenderMatrixDepth);
    f32 dx;
    f32 dy;
    f32 dz;
    f32 target_y_off;

    Audio_UpdateHelper_039(shad_unpack_ptr(actor->sub_d28));
    if (Render_GetOrSetField_082(actor->fx_slot_30ac, actor->fx_handle_30b0) != 0) {
        Audio_UpdateHelper_039(shad_unpack_ptr(actor->sub_d28));
        Render_GetOrSetField_081(actor->fx_handle_30b0, actor->fx_param_30b4);
    }

    actor->step_pos_30f0.x = 0.0f;
    actor->step_pos_30f0.z = 0.0f;
    if (actor->cam_mode_30b8 == 0) {
        actor->focus_pos_3058.y = 0.0f;
        actor->focus_pos_3058.z = 0.0f;
        actor->focus_pos_3058.x = 0.0f;
        actor->prev_focus_30e0.y = 0.0f;
        actor->cam_view_roll_3068 = 0.0f;
        actor->aim_pos_3074.y = 0.0f;
        actor->aim_pos_3074.z = 0.0f;
        actor->aim_pos_3074.x = 0.0f;
        actor->prev_focus_30e0.x = 0.0f;
    } else if (actor->cam_mode_30b8 == 10 || actor->cam_mode_30b8 == 12) {
        f32 aim_yaw = sinf(0.0f);
        actor->prev_focus_30e0.y = aim_yaw;
        actor->prev_focus_30e0.x = aim_yaw;
    }

    actor->cam_saved_rot_y_3020 = shad_wrap_pi(actor->cam_saved_rot_y_3020);
    if (actor->cam_saved_rot_y_3020 != actor->rot_y) {
        f32 diff = shad_wrap_pi(actor->rot_y - actor->cam_saved_rot_y_3020);
        if (fabs((f64)diff) > SHAD_TURN_SPEED_STEP) {
            actor->cam_saved_rot_y_3020 += (diff > 0.0f) ? (f32)SHAD_TURN_SPEED_STEP : -(f32)SHAD_TURN_SPEED_STEP;
        } else {
            actor->cam_saved_rot_y_3020 = actor->rot_y;
        }
    }

    actor->cam_saved_pitch_3024 = shad_wrap_pi(actor->cam_saved_pitch_3024);
    if (actor->cam_saved_pitch_3024 != actor->rot_x) {
        f32 diff = shad_wrap_pi(actor->rot_x - actor->cam_saved_pitch_3024);
        if (fabs((f64)diff) > SHAD_TURN_SPEED_STEP) {
            actor->cam_saved_pitch_3024 += (diff > 0.0f) ? (f32)SHAD_TURN_SPEED_STEP : -(f32)SHAD_TURN_SPEED_STEP;
        } else {
            actor->cam_saved_pitch_3024 = actor->rot_x;
        }
    }

    target_y_off = kZoomOffsetY[actor->zoom_idx_3090];
    if (actor->cam_mode_30b8 == 1) {
        actor->step_pos_30f0.y += 0.25f * (target_y_off - actor->step_pos_30f0.y);
    } else {
        actor->step_pos_30f0.y = target_y_off;
    }

    actor->saved_pos_304c.x = actor->pos.x;
    actor->saved_pos_304c.y += (1.0f / 3.0f) * (actor->pos.y - actor->saved_pos_304c.y);
    actor->saved_pos_304c.z = actor->pos.z;

    Core_GetOrSetField_037();
    MichMat44_SetIdentity(depth_mat);
    Core_Vu0Transform_012(actor->saved_pos_304c.x, actor->saved_pos_304c.y, actor->saved_pos_304c.z);
    Core_UpdateHelper_049(actor->cam_saved_pitch_3024, actor->cam_saved_rot_y_3020, actor->rot_z);
    Core_Vu0Transform_012(actor->step_pos_30f0.x, actor->step_pos_30f0.y, actor->step_pos_30f0.z);
    Core_UpdateHelper_049(actor->prev_focus_30e0.x, actor->prev_focus_30e0.y, actor->prev_focus_30e0.z);
    Core_UpdateHelper_049(actor->cam_yaw_delta_3038, actor->cam_yaw_3030, 0.0f);
    Core_UpdateHelper_049((f32)actor->cam_head_pitch_302c, 0.0f, 0.0f);
    /* TODO: game_protos.h declares Core_GetOrSetField_029(void); binary passes &xform_mat */
    Core_GetOrSetField_029();
    sceVu0ApplyMatrix(&eye_world, &xform_mat, &origin_local);
    sceVu0ApplyMatrix(&fwd_world, &xform_mat, &fwd_local);
    Core_GetOrSetField_038();

    g_FieldBuffer_008[0] = eye_world.x;
    g_FieldBuffer_009[0] = eye_world.y;
    g_FieldBuffer_010[0] = eye_world.z;
    dx = fwd_world.x - eye_world.x;
    dy = fwd_world.y - eye_world.y;
    dz = fwd_world.z - eye_world.z;
    g_RenderState_001 = atan2f(dx, dz);

    actor->cam_yaw_3030 = shad_wrap_pi(actor->cam_yaw_3030 + 0.2f * ((f32)actor->cam_yaw_target_3034 - actor->cam_yaw_3030));
    actor->cam_yaw_target_3034 = (s32)shad_wrap_pi((f32)actor->cam_yaw_target_3034);

    if (fabs((f64)(actor->cam_roll_3040 - actor->cam_yaw_delta_3038)) > SHAD_EPSILON_AIM_DOT) {
        actor->cam_yaw_delta_3038 += 0.2f * (actor->cam_roll_3040 - actor->cam_yaw_delta_3038);
    } else {
        actor->cam_yaw_delta_3038 = actor->cam_roll_3040;
    }
    if (fabs((f64)(actor->cam_roll_3040 - actor->cam_pitch_303c)) < SHAD_EPSILON_SMALL &&
        actor->cam_roll_3040 == actor->cam_yaw_delta_3038) {
        actor->cam_pitch_303c = 0.0f;
        actor->cam_roll_3040 = 0.0f;
    }

    actor->cam_roll_3040 = shad_clamp_pitch(actor->cam_roll_3040);
    actor->cam_yaw_delta_3038 = shad_clamp_pitch(actor->cam_yaw_delta_3038);
    actor->cam_pitch_303c = shad_clamp_pitch(actor->cam_pitch_303c);
    g_RenderBuffer_009[0] = atan2f(dy, sqrtf(dx * dx + dz * dz));

    actor->cam_view_roll_3068 = shad_wrap_pi(actor->cam_view_roll_3068);
    actor->cam_view_roll_3068 += 0.5f * (0.0f - actor->cam_view_roll_3068);
    actor->cam_view_roll_3068 = shad_wrap_pi(actor->cam_view_roll_3068);

    if (Field_GetOrSetField_052(shad_unpack_ptr(actor->scene_handle_d38)) != 0) {
        actor->cam_yaw_delta_3038 = 0.0f;
    } else if (actor->cam_mode_30b8 != 11) {
        sub->effective_fov_1180 = actor->cam_fov_3084 + actor->cam_fov_offset_3098;
        Anim_UpdateHelper_010(&sub->sub_1170, g_FieldBuffer_008[0], g_FieldBuffer_009[0], g_FieldBuffer_010[0]);
        Anim_UpdateHelper_012(&sub->sub_1170, g_RenderBuffer_009[0], g_RenderState_001, actor->cam_view_roll_3068);
    }

    {
        MichShadowProbeHit *slot_a = shad_unpack_ptr((s32)ResourceHandle_GetSlotValue(
            shad_unpack_ptr(Actor_GetOrSetField_037(pair->progress_addr_04)), 0));
        MichShadowProbeHit *slot_b = shad_unpack_ptr((s32)ResourceHandle_GetSlotValue(
            shad_unpack_ptr(Actor_GetOrSetField_037(pair->slot_08)), 0));
        if (ScenarioProgress_IsPhaseActive(shad_unpack_ptr(pair->progress_addr_04))) {
            if (Render_GetOrSetField_080(shad_unpack_ptr(pair->progress_addr_04)) != 0) {
                Audio_GetOrSetField_051(shad_unpack_ptr(pair->progress_addr_04), 1);
            }
            if (slot_b != NULL) {
                f32 adx = slot_b->hit_pos.x - actor->pos.x;
                f32 ady = slot_b->hit_pos.y - (actor->pos.x + 80.0f);
                f32 adz = slot_b->hit_pos.z - actor->pos.z;
                if (sqrtf(adx * adx + ady * ady + adz * adz) >= 40.0f &&
                    Render_GetOrSetField_080(shad_unpack_ptr(pair->slot_08)) != 0) {
                    Audio_GetOrSetField_051(shad_unpack_ptr(pair->slot_08), 1);
                }
            }
        }
        if (slot_a != NULL) {
            f32 sdx = g_FieldBuffer_009[0] - slot_a->hit_pos.y;
            f32 sdy = g_FieldBuffer_008[0] - slot_a->hit_pos.x;
            f32 sdz = g_FieldBuffer_010[0] - slot_a->hit_pos.z;
            if (sqrtf(sdx * sdx + sdy * sdy + sdz * sdz) >= SHAD_CLIP_CLEAR_DIST) {
                Render_GetOrSetField_037(shad_unpack_ptr(actor->sub_d28), 1);
            } else {
                Render_GetOrSetField_037(shad_unpack_ptr(actor->sub_d28), 0);
            }
        }
    }
}

s32 Render_Vu0Transform_007(s32 val_a) {
    MichShadowActorState *actor = shad_unpack_ptr(val_a);
    MichVec4 eye;
    MichVec4 ray_dir;
    MichVec4 hit_out;
    f32 ray_len;
    f32 horiz_len;
    f32 scale_factor;

    Render_UpdateHelper_034(actor->reticle_obj_id_3134);
    actor->clip_active_312c = (actor->action_state_2d88 == SHAD_ACTION_LOCKED) ? 0 : 1;

    eye.x = g_FieldBuffer_008[0];
    eye.y = g_FieldBuffer_009[0];
    eye.z = g_FieldBuffer_010[0];
    eye.w = 1.0f;

    ray_len = (actor->action_state_2d88 == SHAD_ACTION_LOCKED) ? 5000.0f : 1000.0f;
    ray_dir.y = ray_len * sinf(g_RenderBuffer_009[0]);
    horiz_len = ray_len * cosf(g_RenderBuffer_009[0]);
    ray_dir.x = horiz_len * sinf(g_RenderState_001);
    ray_dir.z = horiz_len * cosf(g_RenderState_001);
    ray_dir.w = 1.0f;

    hit_out.x = 0.0f;
    hit_out.y = 0.0f;
    hit_out.z = 0.0f;
    hit_out.w = 1.0f;

    actor->probe_size_2f90.x = 1.0f;
    actor->probe_size_2f90.y = 1.0f;
    actor->probe_size_2f90.z = 1.0f;
    actor->probe_ext_2fd0.x = 0.0f;
    actor->probe_ext_2fd0.y = 0.0f;
    actor->probe_ext_2fd0.z = 0.0f;

    Render_ProcessStep_171(actor->scene_handle_d38, shad_pack_ptr(&ray_dir), shad_pack_ptr(&eye),
                           shad_pack_ptr(&hit_out), shad_pack_ptr(actor->probe_buf_2f60));
    scale_factor = Render_GetOrSetField_056(shad_unpack_ptr(actor->scene_handle_d38));
    Core_GetOrSetField_037();
    sceVu0ScaleVectorXYZ(&ray_dir, &ray_dir, scale_factor);
    Core_GetOrSetField_038();

    actor->probe_size_2f90.x = 10.0f;
    actor->probe_size_2f90.y = 10.0f;
    actor->probe_size_2f90.z = 10.0f;
    actor->probe_ext_2fd0.x = 0.0f;
    actor->probe_ext_2fd0.y = 0.0f;
    actor->probe_ext_2fd0.z = 0.0f;

    shad_step_probe_acquisition(actor, &eye, &ray_dir);
    shad_dispatch_cam_mode(actor, &eye);
    shad_update_camera_matrix(actor);
    return 0;
}
