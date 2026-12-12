/* SKSS IOP spatial audio task loop, 3D panning/attenuation, zone emitters, and impact SFX triggers. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "audio/skss_iop_c.h"
#include "sdk/ee_sdk.h"
#include "game_protos.h"

#include <math.h>

static s32 skss_clamp_vol(s32 vol) {
    if (vol < 0) {
        return 0;
    }
    if (vol >= 0x4000) {
        return SKSS_MAX_PAN_VOL;
    }
    return vol;
}

static void skss_apply_stereo_pan(f32 listener_yaw, f32 target_angle, s16 *out_vol_l, s16 *out_vol_r) {
    f32 left_gain = 1.0f;
    f32 right_gain = 1.0f;
    s32 deg = (s32)((listener_yaw - target_angle) * SKSS_RAD_TO_DEG);

    while (deg < 0) {
        deg += 360;
    }

    if (deg < 90) {
        left_gain = 1.0f - ((f32)deg * SKSS_DEG_TO_GAIN_STEP);
    } else if (deg < 180) {
        left_gain = 1.0f - ((f32)(180 - deg) * SKSS_DEG_TO_GAIN_STEP);
    } else if (deg < 270) {
        right_gain = 1.0f - ((f32)(deg - 180) * SKSS_DEG_TO_GAIN_STEP);
    } else {
        right_gain = 1.0f - ((f32)(360 - deg) * SKSS_DEG_TO_GAIN_STEP);
    }

    *out_vol_l = (s16)skss_clamp_vol((s32)((f32)(*out_vol_l) * left_gain));
    *out_vol_r = (s16)skss_clamp_vol((s32)((f32)(*out_vol_r) * right_gain));
}

static void skss_play_rect_sfx(s32 bank_id, s32 sound_id) {
    MichRectConfig req;

    ViewportRect_InitDefault(&req);
    req.origin_x = bank_id;
    req.origin_y = sound_id;
    Audio_ProcessStep_007(skss_pack_ptr(&req));
}

static void skss_set_mode_bits(SkssAudioTaskState *state, u32 mode) {
    state->flags_110 = (state->flags_110 & ~SKSS_FLAG_MODE_MASK) | ((mode << SKSS_FLAG_MODE_SHIFT) & SKSS_FLAG_MODE_MASK);
}

static void skss_stop_emitter(SkssZoneEmitter *emitter) {
    if (emitter->is_playing != 0U) {
        Audio_GetOrSetField_103();
        emitter->is_playing = 0U;
        emitter->cur_vol_l = 0;
        emitter->cur_vol_r = 0;
    }
}

void Audio_UpdateHelper_077(s32 val_a, s32 val_b) {
    void *task_obj = skss_unpack_ptr(val_b);

    (void)val_a;
    Core_ProcessStep_088(task_obj, 0, 0, 0);
    Core_ProcessStep_088(task_obj, 0, 0, 0);
    Audio_GetOrSetField_101(g_MathFieldWork);
}

void Audio_UpdateHelper_078(void *obj_a) {
    SkssTaskWrapper *wrap = obj_a;

    Audio_ProcessStep_106(wrap->task_state_ptr, skss_pack_ptr(obj_a));
    Core_ProcessStep_087(obj_a);
}

s32 Audio_ProcessStep_106(s32 val_a, s32 val_b) {
    SkssAudioTaskState *state = skss_unpack_ptr(val_a);
    void *task_obj = skss_unpack_ptr(val_b);
    s32 work_addr = skss_pack_ptr(g_MathFieldWork);
    s32 step_ret = 0;

    Audio_ProcessStep_105(val_a, val_b, 0, 0, 0, 0);

    for (;;) {
        SkssGameCtx *game_ctx = skss_unpack_ptr(state->game_ctx_ptr);

        if (Actor_UpdateHelper_035(game_ctx->event_handle) == 0) {
            step_ret = Core_ProcessStep_088(task_obj, 0, 0, 0);
            if ((state->flags_110 & SKSS_FLAG_LOOP_RUN) == 0U) {
                break;
            }
            continue;
        }

        switch ((state->flags_110 >> SKSS_FLAG_MODE_SHIFT) & 0xFU) {
            case 1:
                if ((u8)Audio_GetOrSetField_105(g_MathFieldWork) == 0U) {
                    skss_set_mode_bits(state, 6U);
                    state->track_id_b = 0x3A00;
                }
                break;
            case 2:
                if ((u8)Audio_UpdateHelper_069(g_MathFieldWork) != 0U) {
                    skss_set_mode_bits(state, 6U);
                    state->track_id_b = 0x3A00;
                }
                break;
            case 3:
                if ((u8)Audio_UpdateHelper_069(g_MathFieldWork) != 0U) {
                    Audio_UpdateHelper_068(g_MathFieldWork);
                } else {
                    skss_set_mode_bits(state, 2U);
                    Audio_ProcessStep_094(work_addr, state->bank_id_b, state->track_id_b, state->track_id_b, 0);
                }
                break;
            case 4:
                if ((u8)Audio_UpdateHelper_069(g_MathFieldWork) != 0U) {
                    Audio_UpdateHelper_068(g_MathFieldWork);
                } else {
                    skss_set_mode_bits(state, 1U);
                    Audio_ProcessStep_095(work_addr, state->bank_id_b, state->track_id_b, state->track_id_b);
                }
                break;
            case 6:
                if ((u8)Audio_UpdateHelper_069(g_MathFieldWork) != 0U) {
                    Audio_UpdateHelper_068(g_MathFieldWork);
                } else {
                    Audio_ProcessStep_094(work_addr, state->bank_id_a, state->track_id_a, state->track_id_a, 1);
                    skss_set_mode_bits(state, 0U);
                }
                break;
            default:
                break;
        }

        if ((state->flags_110 & SKSS_FLAG_ACTIVE) != 0U) {
            if ((u8)Audio_GetOrSetField_104(g_MathFieldWork) == 0U) {
                state->flags_110 &= ~(SKSS_FLAG_ACTIVE | SKSS_FLAG_IN_RANGE);
            } else if ((state->frame_counter & 7U) == 0U) {
                s16 vol_l = 0;
                s16 vol_r = 0;

                Audio_ProcessStep_108(state, skss_pack_ptr(&vol_l), skss_pack_ptr(&vol_r));
                Audio_ProcessStep_090(work_addr, 4, 0x800, vol_l, vol_r);
            }
        }

        Audio_ProcessStep_111(state);

        if (state->cmd_timer != 0U) {
            state->cmd_timer--;
            if (state->cmd_timer == 0U) {
                if (state->cmd_alt_flag != 0U) {
                    Audio_ProcessStep_097(work_addr, 0xF7, 0x3A00, 0x3A00);
                } else {
                    switch (state->cmd_id) {
                        case 1:
                            Audio_ProcessStep_097(work_addr, 0xEE, 0x3A00, 0x3A00);
                            break;
                        case 2:
                            Audio_ProcessStep_097(work_addr, 0xF6, 0x3A00, 0x3A00);
                            break;
                        case 3:
                            Audio_ProcessStep_097(work_addr, 0xF3, 0x3A00, 0x3A00);
                            break;
                        default:
                            break;
                    }
                }
            }
        }

        state->frame_counter++;
        FlushCache(0);
        step_ret = Core_ProcessStep_088(task_obj, 0, 0, 0);
        if ((state->flags_110 & SKSS_FLAG_LOOP_RUN) == 0U) {
            break;
        }
    }

    Core_ProcessStep_088(task_obj, 0, 0, 0);
    Audio_UpdateHelper_077(val_a, val_b);
    FlushCache(0);
    step_ret = Core_ProcessStep_088(task_obj, 0, 0, 0);
    return step_ret;
}

s32 Audio_ProcessStep_107(void *obj_a, s32 val_b, s32 val_c) {
    SkssAudioTaskState *state = obj_a;
    s16 vol_l = 0;
    s16 vol_r = 0;

    state->target_type = (u8)val_c;
    state->voice_id = (s16)val_b;
    state->flags_110 |= SKSS_FLAG_ACTIVE;
    Audio_ProcessStep_108(obj_a, skss_pack_ptr(&vol_l), skss_pack_ptr(&vol_r));
    Audio_ProcessStep_098(skss_pack_ptr(g_MathFieldWork), (u16)state->voice_id, vol_l, vol_r);
    return 0;
}

s32 Audio_UpdateHelper_079(void *obj_a) {
    SkssAudioTaskState *state = obj_a;

    state->flags_110 &= ~(SKSS_FLAG_ACTIVE | SKSS_FLAG_IN_RANGE);
    /* Tail jump to 0x001CED40 sets val_b=4, val_c=4 for Audio_ProcessStep_089. */
    return Audio_ProcessStep_089(skss_pack_ptr(g_MathFieldWork), 4, 4);
}

s32 Audio_GetOrSetField_110(void *obj_a) {
    SkssAudioTaskState *state = obj_a;

    return (s32)(state->flags_110 & SKSS_FLAG_ACTIVE);
}

s32 Audio_UpdateHelper_080(void) {
    return (s32)(u8)Audio_ProcessStep_100(skss_pack_ptr(g_MathFieldWork), 2);
}

f32 Audio_UpdateHelper_081(void *obj_a) {
    SkssAudioTaskState *state = obj_a;

    if ((state->flags_110 & SKSS_FLAG_ACTIVE) != 0U) {
        return state->dist_attenuation;
    }
    return 0.0f;
}

void Audio_GetOrSetField_111(void *obj_a, f32 scalar_a, f32 scalar_b, f32 scalar_c) {
    SkssAudioTaskState *state = obj_a;

    state->pos_x = scalar_a;
    state->pos_y = scalar_b;
    state->pos_z = scalar_c;
}

s32 Audio_ProcessStep_108(void *obj_a, s32 val_b, s32 val_c) {
    SkssAudioTaskState *state = obj_a;
    s16 *out_vol_l = skss_unpack_ptr(val_b);
    s16 *out_vol_r = skss_unpack_ptr(val_c);
    void *listener_obj = skss_unpack_ptr(state->listener_obj_ptr);
    void *raw_menu = g_MenuRenderWork;
    const MichViewportBuffer *menu_vp = raw_menu;
    f32 listener_pos[4];
    f32 listener_rot[4];
    f32 target_pos[4];
    f32 dx;
    f32 dy;
    f32 dz;
    f32 dist_sq;
    f32 dist;
    f32 target_angle;
    s32 base_vol;

    Audio_GetOrSetField_044(listener_obj, listener_pos);
    Audio_GetOrSetField_046(listener_obj, listener_rot);

    switch (state->target_type) {
        case 0:
            Audio_GetOrSetField_044(skss_unpack_ptr((s32)ViewportBuffer_GetSecondaryValue(menu_vp)), target_pos);
            break;
        case 1:
            Audio_GetOrSetField_044(skss_unpack_ptr(Field_GetOrSetField_040(skss_pack_ptr(g_MenuRenderWork))), target_pos);
            break;
        case 2:
            Audio_GetOrSetField_044(skss_unpack_ptr(Field_GetOrSetField_035(skss_pack_ptr(g_MenuRenderWork))), target_pos);
            break;
        case 3:
            Audio_GetOrSetField_044(skss_unpack_ptr(Field_GetOrSetField_034(skss_pack_ptr(g_MenuRenderWork))), target_pos);
            break;
        case 4: {
            SkssGameCtx *game_ctx = skss_unpack_ptr(state->game_ctx_ptr);
            Actor_ProcessStep_034(game_ctx->actor_table_handle, (s32)state->target_type - 4, skss_pack_ptr(target_pos));
            break;
        }
        default:
            state->target_type = 0xFFU;
            target_pos[0] = state->pos_x;
            target_pos[1] = state->pos_y;
            target_pos[2] = state->pos_z;
            target_pos[3] = state->pos_w;
            break;
    }

    dx = target_pos[0] - listener_pos[0];
    dy = target_pos[1] - listener_pos[1];
    dz = target_pos[2] - listener_pos[2];

    target_angle = atan2f(dx, dz);
    dist_sq = (dy * dy) + (dx * dx) + (dz * dz);
    dist = (dist_sq == 0.0f) ? dist_sq : sqrtf(dist_sq);

    if (dist > SKSS_FAR_DIST) {
        *out_vol_r = 0;
        *out_vol_l = 0;
        state->dist_attenuation = 0.0f;
        state->flags_110 &= ~SKSS_FLAG_IN_RANGE;
        return 0;
    }

    state->flags_110 |= SKSS_FLAG_IN_RANGE;
    if (state->target_type == 0xFFU) {
        state->dist_attenuation = SKSS_MAX_ATTENUATION;
    } else {
        f32 atten = (SKSS_MAX_ATTENUATION * (SKSS_FAR_DIST - dist)) / SKSS_FAR_DIST;
        state->dist_attenuation = (atten >= 0.0f) ? atten : 0.0f;
    }

    if (dist <= SKSS_NEAR_DIST) {
        base_vol = SKSS_MAX_PAN_VOL;
    } else {
        f32 over_near = dist - SKSS_NEAR_DIST;
        if (over_near >= SKSS_MID_DIST_SPAN) {
            f32 far_over = over_near - SKSS_MID_DIST_SPAN;
            if (far_over >= 0.0f) {
                base_vol = (s32)((8191.0f * (SKSS_FAR_DIST_THRESHOLD - far_over)) / SKSS_FAR_DIST_THRESHOLD);
            } else {
                base_vol = 0;
            }
        } else {
            base_vol = (s32)(8191.0f + ((8192.0f * (SKSS_MID_DIST_SPAN - over_near)) / SKSS_MID_DIST_SPAN));
        }
    }

    *out_vol_l = (s16)base_vol;
    *out_vol_r = (s16)base_vol;

    if (g_AudioBuffer_020 == 0U) {
        skss_apply_stereo_pan(listener_rot[1], target_angle, out_vol_l, out_vol_r);
    }
    return 0;
}

s32 Audio_ProcessStep_109(s32 val_a, s32 val_b, s32 val_c) {
    SkssAudioTaskState *state = skss_unpack_ptr(val_a);
    s32 ret;

    Audio_SoundSystemDriver_005(skss_pack_ptr(g_MathFieldWork), val_c);
    state->bank_id_b = (u16)val_b;
    skss_set_mode_bits(state, 3U);
    ret = Audio_UpdateHelper_069(g_MathFieldWork);
    if ((u8)ret == 1U) {
        ret = Audio_UpdateHelper_068(g_MathFieldWork);
    }
    return ret;
}

s32 Audio_ProcessStep_110(void *obj_a, s32 val_b) {
    SkssAudioTaskState *state = obj_a;
    s32 ret;

    state->bank_id_b = (u16)val_b;
    skss_set_mode_bits(state, 4U);
    ret = Audio_UpdateHelper_069(g_MathFieldWork);
    if ((u8)ret == 1U) {
        ret = Audio_UpdateHelper_068(g_MathFieldWork);
    }
    return ret;
}

s32 Audio_UpdateHelper_082(s32 val_a) {
    SkssAudioTaskState *state = skss_unpack_ptr(val_a);

    Audio_SoundSystemDriver_005(skss_pack_ptr(g_MathFieldWork), 1);
    skss_set_mode_bits(state, 2U);
    return Audio_UpdateHelper_068(g_MathFieldWork);
}

s32 Audio_UpdateHelper_083(void *obj_a) {
    SkssAudioTaskState *state = obj_a;
    void *raw_drv = g_MathFieldWork;
    SkssDriverWork *drv = raw_drv;

    skss_set_mode_bits(state, 1U);
    if (drv->stop_pending_flag == 0U) {
        return Audio_ProcessStep_089(skss_pack_ptr(g_MathFieldWork), 4, 1);
    }
    return (s32)state->flags_110;
}

s32 Audio_GetOrSetField_112(void *obj_a) {
    SkssAudioTaskState *state = obj_a;

    return (s32)((state->flags_110 >> SKSS_FLAG_MODE_SHIFT) & 0xFU);
}

void Audio_GetOrSetField_113(void *obj_a, s32 val_b) {
    SkssAudioTaskState *state = obj_a;

    state->track_id_b = (s16)val_b;
}

s32 Audio_ProcessStep_111(void *obj_a) {
    SkssAudioTaskState *state = obj_a;
    s32 *zone_ptrs;
    f32 listener_pos[4];
    f32 listener_rot[4];
    s32 i;

    if (state->zone_list_ptr == 0) {
        return 0;
    }

    Audio_GetOrSetField_044(skss_unpack_ptr(state->listener_obj_ptr), listener_pos);
    Audio_GetOrSetField_046(skss_unpack_ptr(state->listener_obj_ptr), listener_rot);
    zone_ptrs = skss_unpack_ptr(state->zone_list_ptr);

    for (i = 0; i < state->zone_count; i++) {
        SkssAudioZone *zone = skss_unpack_ptr(zone_ptrs[i]);
        SkssZoneEmitter *emitters = skss_unpack_ptr(zone->emitter_ptr);
        f32 half_x = zone->size_x / 2.0f;
        f32 half_z = zone->size_z / 2.0f;
        s32 inside_box = 1;
        s32 j;

        if (listener_pos[0] < (zone->center_x - half_x) || listener_pos[0] > (zone->center_x + half_x) ||
            listener_pos[2] < (zone->center_z - half_z) || listener_pos[2] > (zone->center_z + half_z)) {
            inside_box = 0;
        }

        if (inside_box == 0) {
            for (j = 0; j < zone->emitter_count; j++) {
                skss_stop_emitter(&emitters[j]);
            }
            continue;
        }

        for (j = 0; j < zone->emitter_count; j++) {
            SkssZoneEmitter *em = &emitters[j];
            f32 dx = em->pos_x - listener_pos[0];
            f32 dy = em->pos_y - listener_pos[1];
            f32 dz = em->pos_z - listener_pos[2];
            f32 target_angle = atan2f(dx, dz);
            f32 dist_sq = (dy * dy) + (dx * dx) + (dz * dz);
            f32 dist = (dist_sq == 0.0f) ? dist_sq : sqrtf(dist_sq);

            if (em->radius < dist) {
                skss_stop_emitter(em);
                continue;
            }

            if (em->is_playing == 0U) {
                Audio_ProcessStep_099(skss_pack_ptr(g_MathFieldWork), em->sound_id, em->cur_vol_l, em->cur_vol_r, 1);
                em->is_playing = 1U;
            } else if ((state->frame_counter & 7U) == 4U) {
                s32 next_l = (s32)em->cur_vol_l + 0x180;
                s32 next_r = (s32)em->cur_vol_r + 0x180;

                em->cur_vol_l = (s16)next_l;
                em->cur_vol_r = (s16)next_r;
                if (em->cur_vol_l >= em->target_vol_l) {
                    em->cur_vol_l = em->target_vol_l;
                }
                if (em->cur_vol_r >= em->target_vol_r) {
                    em->cur_vol_r = em->target_vol_r;
                }

                if (g_AudioBuffer_020 != 0U) {
                    state->pan_vol_l = em->cur_vol_l;
                    state->pan_vol_r = em->cur_vol_r;
                } else {
                    state->pan_vol_l = em->cur_vol_l;
                    state->pan_vol_r = em->cur_vol_r;
                    skss_apply_stereo_pan(listener_rot[1], target_angle, &state->pan_vol_l, &state->pan_vol_r);
                }

                state->pan_vol_l = (s16)skss_clamp_vol(state->pan_vol_l);
                state->pan_vol_r = (s16)skss_clamp_vol(state->pan_vol_r);
                Audio_ProcessStep_090(skss_pack_ptr(g_MathFieldWork), 8, 0x1000, state->pan_vol_l, state->pan_vol_r);
            }
        }
    }

    return 0;
}

s32 Audio_ProcessStep_112(void *obj_a, s32 val_b, s32 val_c) {
    SkssAudioTaskState *state = obj_a;

    state->cmd_id = (u8)val_b;
    if ((state->cmd_id & 0x80U) != 0U) {
        state->cmd_alt_flag = 1U;
        state->cmd_id &= 0x7FU;
    } else {
        state->cmd_alt_flag = 0U;
    }

    if (val_c > 0) {
        if (val_c < 30) {
            state->cmd_tier = 0U;
        } else if (val_c < 50) {
            state->cmd_tier = 1U;
        } else if (val_c < 100) {
            state->cmd_tier = 2U;
        } else if (val_c < 500) {
            state->cmd_tier = 3U;
        } else {
            state->cmd_tier = 4U;
        }
    }

    if (state->cmd_alt_flag == 0U) {
        switch (state->cmd_id) {
            case 1:
                Core_ThreadSemaManage_005(skss_pack_ptr(Audio_ProcessStep_113), 0, 4, 0x1F + (s32)state->cmd_tier, 0, 0, 0, 0);
                state->cmd_timer = 12U;
                break;
            case 2:
                skss_play_rect_sfx(0x4E, 0x6E);
                state->cmd_timer = 10U;
                break;
            case 3:
                skss_play_rect_sfx(0x4E, 0x70);
                state->cmd_timer = 10U;
                break;
            default:
                break;
        }
    } else {
        if (state->cmd_tier < 2U) {
            skss_play_rect_sfx(0x4E, 0x73);
        } else if (state->cmd_tier == 2U) {
            skss_play_rect_sfx(0x4E, 0x72);
        } else if (state->cmd_tier == 3U) {
            skss_play_rect_sfx(0x4E, 0x75);
        } else {
            skss_play_rect_sfx(0x4E, 0x74);
        }
        state->cmd_timer = 8U;
    }

    return 0;
}

s32 Audio_ProcessStep_113(void *obj_a) {
    SkssTaskWrapper *wrap = obj_a;
    MichRectConfig req;
    s32 snd_id;

    ViewportRect_InitDefault(&req);
    req.origin_x = 0x4E;
    req.origin_y = wrap->task_state_ptr;

    for (snd_id = 0x3C; snd_id <= 0x41; snd_id++) {
        req.width = snd_id;
        req.height = Audio_ProcessStep_007(skss_pack_ptr(&req));
        Core_UpdateHelper_041(skss_pack_ptr(obj_a), 10);
    }

    return Core_ProcessStep_087(obj_a);
}

s32 Audio_UpdateHelper_084(s32 val_a, s32 val_b) {
    if (val_a != 0 && (s16)val_b > 0) {
        SCE__RunGlobalCtors();
    }
    return val_a;
}
