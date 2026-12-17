/* Footstep audio triggers, trail waypoint ring buffer, and follower steering logic. */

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
#include "render/particle_fx_c.h"

static const MichPfxFootstepEntry s_FootstepTable[12][6] = {
    { { 0,  0 }, { 1, 30 }, { 4,  8 }, { 4,  8 }, { 0,  0 }, { 0,  0 } },
    { { 0,  0 }, { 0,  0 }, { 0,  0 }, { 0,  0 }, { 0,  0 }, { 3, 40 } },
    { { 3, 30 }, { 3, 30 }, { 4, 30 }, { 4, 50 }, { 4,  8 }, { 4,  8 } },
    { { 3, 50 }, { 0,  0 }, { 0,  0 }, { 3, 50 }, { 4,  8 }, { 4,  8 } },
    { { 3, 70 }, { 3, 40 }, { 4,  8 }, { 4,  8 }, { 0,  0 }, { 0,  0 } },
    { { 4,  8 }, { 4,  8 }, { 0,  0 }, { 4,  8 }, { 0,  0 }, { 3, 30 } },
    { { 4, 30 }, { 4, 30 }, { 0,  0 }, { 0,  0 }, { 0,  0 }, { 4, 40 } },
    { { 4, 50 }, { 1, 25 }, { 4, 30 }, { 1, 25 }, { 0,  0 }, { 0,  0 } },
    { { 0,  0 }, { 0,  0 }, { 4,  8 }, { 1, 10 }, { 4,  8 }, { 4,  8 } },
    { { 0,  0 }, { 0,  0 }, { 0,  0 }, { 0,  0 }, { 0,  0 }, { 0,  0 } },
    { { 0,  0 }, { 1, 25 }, { 5, 50 }, { 4,  8 }, { 0,  0 }, { 0,  0 } },
    { { 0,  0 }, { 0,  0 }, { 0,  0 }, { 0,  0 }, { 0,  0 }, { 0,  0 } },
};

static const u32 s_PresetFootstepMask[16] = {
    0U, 0U, 0U, 0U, 0U, 0U, 1U, 1U,
    1U, 1U, 0U, 1U, 0U, 0U, 0U, 0U,
};

static void *pfx_c_unpack_obj(s32 handle) {
    uintptr_t raw = (uintptr_t)(u32)handle;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static s32 pfx_c_pack_obj(void *obj) {
    uintptr_t raw = 0;

    memcpy(&raw, &obj, sizeof(raw));
    return (s32)(u32)raw;
}

static void pfx_c_emit_footstep_sfx(s32 sfx_id, s32 sub_id, s16 out_x, s16 out_z) {
    MichRectConfig sfx_cfg;
    void *raw = &sfx_cfg;
    s32 *words = raw;

    ViewportRect_InitDefault(&sfx_cfg);
    words[0] = sfx_id;
    words[1] = sub_id;
    Audio_ProcessStep_009(pfx_c_pack_obj(&sfx_cfg), (s32)out_x, (s32)out_z);
}

static void pfx_c_sync_floor_audio(MichPfxRigUnit *unit) {
    MichPfxFloorObj *prev_floor = unit->prev_floor_3000;
    MichPfxFloorObj *cur_floor = unit->cur_floor_2ffc;
    void *math_work_raw = g_MathFieldWork;
    s32 math_work_addr = pfx_c_pack_obj(math_work_raw);

    if (cur_floor == prev_floor) {
        return;
    }

    if (cur_floor == NULL) {
        const MichPfxFootstepEntry *ent = &s_FootstepTable[g_ActorBuffer_002][g_ActorBuffer_003];
        s32 val_div10 = (s32)ent->value / 10;

        Audio_SoundSystemDriver_004(math_work_addr, 0, (s32)ent->mode, val_div10);
        Audio_SoundSystemDriver_004(math_work_addr, 1, (s32)ent->mode, val_div10);
        unit->prev_floor_3000 = unit->cur_floor_2ffc;
        return;
    }

    if (prev_floor == pfx_c_unpack_obj(1)) {
        unit->prev_floor_3000 = NULL;
        prev_floor = NULL;
    }

    if (prev_floor == NULL ||
        ((prev_floor->flags_28 >> 3) & 0xFFFFU) != ((cur_floor->flags_28 >> 3) & 0xFFFFU) ||
        ((prev_floor->flags_28 >> 19) & 0xFFU) != ((cur_floor->flags_28 >> 19) & 0xFFU)) {
        u32 flags = cur_floor->flags_28;
        s32 mode = (s32)((flags >> 3) & 0xFFU);
        s32 val_div10 = (s32)(((flags >> 19) & 0xFFU) / 10U);

        Audio_SoundSystemDriver_004(math_work_addr, 0, mode, val_div10);
        Audio_SoundSystemDriver_004(math_work_addr, 1, mode, val_div10);
    }

    unit->prev_floor_3000 = unit->cur_floor_2ffc;
}

static f32 pfx_c_wrap_angle(f32 angle) {
    if (angle > PFX_C_PI_F) {
        angle -= PFX_C_TWO_PI_F;
    } else if (angle < -PFX_C_PI_F) {
        angle += PFX_C_TWO_PI_F;
    }
    return angle;
}

static void pfx_c_step_yaw(MichPfxRigUnit *unit, f32 target_yaw) {
    f32 diff = target_yaw - unit->rot_d8c;

    if (diff > PFX_C_PI_F) {
        unit->rot_d8c += PFX_C_TWO_PI_F;
    } else if (diff < -PFX_C_PI_F) {
        unit->rot_d8c -= PFX_C_TWO_PI_F;
    }
    diff = target_yaw - unit->rot_d8c;
    unit->rot_d8c = pfx_c_wrap_angle(unit->rot_d8c + diff);
}

static void pfx_c_advance_trail(MichPfxRigUnit *unit, f32 speed, f32 yaw, f32 pitch,
                                f32 dist_3d, f32 dist_target, f32 horiz_dist) {
    f32 vy = speed * sinf(pitch);
    f32 horiz_step = speed * cosf(pitch);
    f32 vx = horiz_step * sinf(unit->rot_d8c);
    f32 vz = horiz_step * cosf(unit->rot_d8c);
    f32 arrival_dist = (speed == PFX_C_STEP_SPEED_SLOW) ? 5.0f : 30.0f;

    (void)yaw;
    unit->pos_d7c[0] += vx;
    unit->pos_d7c[1] += vy;
    unit->pos_d7c[2] += vz;

    if (dist_3d < arrival_dist) {
        g_RenderBuffer_005++;
        if (g_RenderGpState_020 == g_RenderBuffer_005) {
            g_RenderGpState_021 = 0U;
        } else if (horiz_dist < 1000.0f && (g_RenderGpState_020 - g_RenderBuffer_005) < 6) {
            g_RenderGpState_021 = 1U;
            if (unit->state_2d80 != 2) {
                Audio_GetOrSetField_054(unit, 2);
            }
        } else {
            g_RenderGpState_021 = 2U;
            if (unit->state_2d80 != 1) {
                Audio_GetOrSetField_054(unit, 1);
            }
        }
    } else if (dist_target < 200.0f) {
        g_RenderGpState_021 = 0U;
        g_RenderBuffer_005++;
    }
}

s32 Render_ProcessStep_213(void *obj_a) {
    MichPfxRigUnit *unit = obj_a;
    f32 pos_copy[3];
    s16 out_x = 0;
    s16 out_z = 0;
    s32 rand_bit;

    pos_copy[0] = unit->pos_d7c[0];
    pos_copy[1] = unit->pos_d7c[1];
    pos_copy[2] = unit->pos_d7c[2];

    if (unit->active_preset_id == -1) {
        void *stage_raw = g_StageEntityState;
        f32 total;

        pfx_c_sync_floor_audio(unit);
        if (unit->mode_2d88 == 7) {
            return 0;
        }
        Field_GetOrSetField_057(pfx_c_pack_obj(stage_raw));
        total = (f32)(fabs((f64)unit->move_y_2d98) + fabs((f64)unit->move_x_2d90));
        if (total > 1.0f) {
            total = 1.0f;
        } else if (total < -1.0f) {
            total = -1.0f;
        }

        if (fabs((f64)total) > 0.0) {
            s32 jitter = (rand() & 2) - 1;
            unit->step_accum_2da0 += total + (0.1f * (f32)jitter);
        }

        if (fabs((f64)unit->step_accum_2da0) >= 10.0) {
            s32 step_var = rand() & 1;
            s32 heavy = (fabs((f64)total) > (f64)0.6f) ? 1 : 0;
            s32 base_id;

            Core_GetOrSetField_037();
            Actor_TrigCalc_001(heavy != 0 ? 0x1000 : 0x800,
                               pfx_c_pack_obj(pos_copy),
                               pfx_c_pack_obj(&out_x),
                               pfx_c_pack_obj(&out_z),
                               7, 100.0f, 1000.0f);
            if (unit->floor_hit_2ff4 != NULL) {
                base_id = (s32)((unit->floor_hit_2ff4->flags_28 >> 3) & 0xFFFFU);
            } else {
                base_id = (s32)g_RenderTable_002[g_ActorBuffer_002 * 10 + g_ActorBuffer_003];
            }
            pfx_c_emit_footstep_sfx(PFX_C_SFX_STEP_ID,
                                    base_id + (heavy != 0 ? PFX_C_SFX_RUN_OFFSET : 0) + step_var,
                                    out_x, out_z);
            Core_GetOrSetField_038();
            unit->step_accum_2da0 = 0.0f;
        }
        return 0;
    }

    rand_bit = rand() & 1;
    if (unit->interact_flag_313c == 0) {
        return 0;
    }
    {
        void *stage_raw = g_StageEntityState;
        if (Field_GetOrSetField_057(pfx_c_pack_obj(stage_raw)) == 1 || unit->mode_2d88 == 7) {
            return 0;
        }
    }

    Core_GetOrSetField_037();
    {
        s16 anim_state = unit->state_2d80;
        s32 slot_res = Actor_GetOrSetField_037(pfx_c_pack_obj(unit));
        u32 slot_val = ResourceHandle_GetSlotValue(pfx_c_unpack_obj(slot_res), 0);
        s32 sub_state = Actor_GetOrSetField_036(pfx_c_unpack_obj((s32)slot_val));
        s32 sfx_id;
        s32 base_id;

        Actor_TrigCalc_001(0x1000,
                           pfx_c_pack_obj(pos_copy),
                           pfx_c_pack_obj(&out_x),
                           pfx_c_pack_obj(&out_z),
                           7, 100.0f, 1000.0f);
        Core_GetOrSetField_038();
        if (out_x == 0 && out_z == 0) {
            return 0;
        }

        if (s_PresetFootstepMask[unit->active_preset_id] != 0U) {
            sfx_id = (Field_GetOrSetField_039(unit) != 0) ? 0x6B : 0x6D;
            if (anim_state == 10) {
                if (sub_state == 18 || sub_state == 7) {
                    base_id = (unit->floor_hit_2ff4 != NULL)
                                  ? (s32)((unit->floor_hit_2ff4->flags_28 >> 3) & 0xFFFFU)
                                  : (s32)g_RenderTable_002[g_ActorBuffer_002 * 10 + g_ActorBuffer_003];
                    pfx_c_emit_footstep_sfx(sfx_id, base_id + rand_bit, out_x, out_z);
                }
            } else if (anim_state == 9 || anim_state == 12) {
                if (sub_state == 15 || sub_state == 5) {
                    base_id = (unit->floor_hit_2ff4 != NULL)
                                  ? (s32)((unit->floor_hit_2ff4->flags_28 >> 3) & 0xFFFFU)
                                  : (s32)g_RenderTable_002[g_ActorBuffer_002 * 10 + g_ActorBuffer_003];
                    pfx_c_emit_footstep_sfx(sfx_id, base_id + PFX_C_SFX_RUN_OFFSET + rand_bit,
                                            out_x, out_z);
                }
            }
        } else {
            sfx_id = (Field_GetOrSetField_039(unit) != 0) ? 0x6B : PFX_C_SFX_STEP_ID;
            if (anim_state == 2) {
                if (sub_state == 8 || sub_state == 27) {
                    base_id = (unit->floor_hit_2ff4 != NULL)
                                  ? (s32)((unit->floor_hit_2ff4->flags_28 >> 3) & 0xFFFFU)
                                  : (s32)g_RenderTable_002[g_ActorBuffer_002 * 10 + g_ActorBuffer_003];
                    pfx_c_emit_footstep_sfx(sfx_id, base_id + rand_bit, out_x, out_z);
                }
            } else if (anim_state == 1) {
                if (sub_state == 4 || sub_state == 15) {
                    base_id = (unit->floor_hit_2ff4 != NULL)
                                  ? (s32)((unit->floor_hit_2ff4->flags_28 >> 3) & 0xFFFFU)
                                  : (s32)g_RenderTable_002[g_ActorBuffer_002 * 10 + g_ActorBuffer_003];
                    pfx_c_emit_footstep_sfx(sfx_id, base_id + PFX_C_SFX_RUN_OFFSET + rand_bit,
                                            out_x, out_z);
                }
            }
        }
    }
    return 0;
}

void Render_GetOrSetField_077(void) {
}

s32 Render_TrigCalc_005(s32 val_a, void *obj_b) {
    MichPfxRigUnit *unit = pfx_c_unpack_obj(val_a);
    MichPfxVec3 *target = obj_b;
    void *raw_x = g_RenderBuffer_010;
    void *raw_y = g_RenderBuffer_011;
    void *raw_z = g_RenderBuffer_012;
    f32 *ring_x = raw_x;
    f32 *ring_y = raw_y;
    f32 *ring_z = raw_z;
    s32 prev_idx = (g_RenderGpState_020 - 1) % PFX_C_TRAIL_CAP;
    f32 ring_dx = target->x - ring_x[prev_idx * 4];
    f32 ring_dz = target->z - ring_z[prev_idx * 4];
    f32 ring_dist = sqrtf(ring_dz * ring_dz + ring_dx * ring_dx);
    f32 dx_t;
    f32 dz_t;
    f32 dist_target;
    s32 follow_idx;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 yaw_to_node;
    f32 horiz_dist;
    f32 dist_3d;
    f32 pitch_to_node;

    if (ring_dist >= 25.0f && (g_RenderGpState_020 - g_RenderBuffer_005) < PFX_C_TRAIL_CAP) {
        s32 cur_idx = g_RenderGpState_020 % PFX_C_TRAIL_CAP;
        ring_x[cur_idx * 4] = target->x;
        ring_y[cur_idx * 4] = target->y;
        ring_z[cur_idx * 4] = target->z;
        g_RenderGpState_020++;
    }

    if (Render_GetOrSetField_079(unit) == 4) {
        return 0;
    }

    dx_t = target->x - unit->pos_d7c[0];
    dz_t = target->z - unit->pos_d7c[2];
    dist_target = sqrtf(dz_t * dz_t + dx_t * dx_t);

    follow_idx = g_RenderBuffer_005 % PFX_C_TRAIL_CAP;
    dx = ring_x[follow_idx * 4] - unit->pos_d7c[0];
    dz = ring_z[follow_idx * 4] - unit->pos_d7c[2];
    dy = ring_y[follow_idx * 4] - unit->pos_d7c[1];

    yaw_to_node = atan2f(dx, dz);
    horiz_dist = sqrtf(dz * dz + dx * dx);
    dist_3d = sqrtf(dz * dz + dx * dx + dy * dy);
    pitch_to_node = atan2f(dy, horiz_dist);

    switch (g_RenderGpState_021) {
        case 0U: {
            f32 close_dist = (Actor_UpdateHelper_035(unit->owner_b->event_host_2524) != 0) ? 200.0f : 400.0f;

            if (g_RenderGpState_020 != g_RenderBuffer_005 && dist_target >= close_dist) {
                f32 far_dist = (Actor_UpdateHelper_035(unit->owner_b->event_host_2524) != 0) ? 300.0f : 1000.0f;

                if (horiz_dist < far_dist && (g_RenderGpState_020 - g_RenderBuffer_005) < 6) {
                    g_RenderGpState_021 = 1U;
                    if (unit->state_2d80 != 2) {
                        Audio_GetOrSetField_054(unit, 2);
                    }
                } else {
                    g_RenderGpState_021 = 2U;
                    if (unit->state_2d80 != 1) {
                        Audio_GetOrSetField_054(unit, 1);
                    }
                }
            }
            break;
        }
        case 1U:
            if (Render_GetOrSetField_078(unit->owner_b->arr_2520[0]) != 0 ||
                Render_GetOrSetField_078(unit->owner_b->arr_2520[1]) != 0) {
                g_RenderGpState_021 = 0U;
                Audio_ProcessStep_059(val_a, 0);
                break;
            }
            if (horiz_dist > 1.0f) {
                pfx_c_step_yaw(unit, yaw_to_node);
            }
            pfx_c_advance_trail(unit, PFX_C_STEP_SPEED_SLOW, yaw_to_node, pitch_to_node,
                                dist_3d, dist_target, horiz_dist);
            break;
        case 2U:
            if (horiz_dist > 1.0f) {
                pfx_c_step_yaw(unit, yaw_to_node);
            }
            pfx_c_advance_trail(unit, PFX_C_STEP_SPEED_FAST, yaw_to_node, pitch_to_node,
                                dist_3d, dist_target, horiz_dist);
            break;
        case 3U:
            while (1) {
                if (Render_GetOrSetField_078(unit->owner_b->arr_2520[0]) != 0) {
                    if (unit->state_2d80 == 7) {
                        break;
                    }
                    Audio_GetOrSetField_055(unit, 7, 1, 0);
                    if (Render_GetOrSetField_078(unit->owner_b->arr_2520[0]) != 0) {
                        dx = target->x - unit->pos_d7c[0];
                        dz = target->z - unit->pos_d7c[2];
                        unit->rot_d8c = atan2f(dx, dz);
                        break;
                    }
                    if (Render_GetOrSetField_078(unit->owner_b->arr_2520[1]) != 0) {
                        continue;
                    }
                }

                if (unit->state_2d80 == 0) {
                    break;
                }
                if (unit->state_2d80 == 7) {
                    if (Audio_UpdateHelper_038(unit) != 0) {
                        Audio_GetOrSetField_054(unit, 0);
                    }
                    break;
                }
                if (Audio_UpdateHelper_038(unit) != 0) {
                    Audio_GetOrSetField_054(unit, 0);
                } else if (Render_GetOrSetField_078(unit->owner_b->arr_2520[1]) != 0) {
                    f32 pt[4];

                    Audio_GetOrSetField_043(unit->owner_b->arr_2520[1], pt);
                    dx = pt[0] - unit->pos_d7c[0];
                    dz = pt[2] - unit->pos_d7c[2];
                    unit->rot_d8c = atan2f(dx, dz);
                } else {
                    unit->rot_d8c = atan2f(dx, dz);
                }
                break;
            }
            break;
        default:
            break;
    }

    return 0;
}

s32 Render_GetOrSetField_078(void *obj_a) {
    MichPfxRigUnit *unit = obj_a;

    return (s32)unit->slow_move_32e8;
}

s32 Render_GetOrSetField_079(void *obj_a) {
    MichPfxRigUnit *unit = obj_a;

    return unit->turn_mode_3140;
}

s32 Render_ProcessStep_214(s32 val_a, void *obj_b) {
    MichPfxVec3 *src = obj_b;
    void *raw_x = g_RenderBuffer_010;
    void *raw_y = g_RenderBuffer_011;
    void *raw_z = g_RenderBuffer_012;
    f32 *ring_x = raw_x;
    f32 *ring_y = raw_y;
    f32 *ring_z = raw_z;
    s32 i;

    (void)val_a;
    g_RenderGpState_021 = 0U;
    g_RenderBuffer_005 = 0;
    g_RenderGpState_020 = 0;

    for (i = 0; i < PFX_C_TRAIL_CAP; i++) {
        ring_x[i * 4] = src->x;
        ring_y[i * 4] = src->y;
        ring_z[i * 4] = src->z;
    }
    return 0;
}
