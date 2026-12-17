/* Enemy steering, line-of-sight detection, movement collision slide, and combat AI state helpers. */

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
#include "actor/enemy_ai_c.h"

static void *actor_decode_ptr(s32 handle) {
    uintptr_t raw = (uintptr_t)(u32)handle;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static s32 actor_encode_ptr(const void *obj) {
    uintptr_t raw = 0;

    memcpy(&raw, &obj, sizeof(raw));
    return (s32)(u32)raw;
}

static void actor_play_sfx_at(s32 bank_id, s32 voice_id, s16 hit_x, s16 hit_z) {
    MichRectConfig pkt;
    void *pkt_raw = &pkt;
    s32 *words = pkt_raw;

    ViewportRect_InitDefault(&pkt);
    words[0] = bank_id;
    words[1] = voice_id;
    Audio_ProcessStep_009(actor_encode_ptr(&pkt), hit_x, hit_z);
}

static s32 actor_get_anim_event_code(MichEnemyActor *self) {
    s32 slot_addr = Actor_GetOrSetField_037(actor_encode_ptr(self));
    const MichResourceHandle *handle = actor_decode_ptr(slot_addr);
    u32 entry_addr = ResourceHandle_GetSlotValue(handle, 0);

    return Actor_GetOrSetField_036(actor_decode_ptr((s32)entry_addr));
}

static s32 actor_rand_mod4(void) {
    s32 val = rand();
    s32 rem = val & 3;

    if (val < 0 && rem != 0) {
        rem -= 4;
    }
    return rem;
}

static f32 actor_wrap_angle(f32 angle) {
    if (angle < -ACTOR_AI_PI) {
        angle += ACTOR_AI_TWO_PI;
    } else if (angle > ACTOR_AI_PI) {
        angle -= ACTOR_AI_TWO_PI;
    }
    return angle;
}

static void actor_steer_and_step(
    MichEnemyActor *self,
    f32 target_yaw,
    f32 turn_divisor,
    s32 slide_collision
) {
    f32 diff = target_yaw - self->yaw;
    f32 next_pos[3];

    if (diff <= ACTOR_AI_PI && diff < -ACTOR_AI_PI) {
        self->yaw -= ACTOR_AI_TWO_PI;
    } else if (diff > ACTOR_AI_PI) {
        self->yaw += ACTOR_AI_TWO_PI;
    }

    self->yaw = actor_wrap_angle(self->yaw + (target_yaw - self->yaw) / turn_divisor);
    Actor_UpdateHelper_018(self, 0.0f, self->yaw, 0.0f);

    next_pos[0] = self->pos[0] + self->move_speed * sinf(self->yaw);
    next_pos[1] = self->pos[1];
    next_pos[2] = self->pos[2] + self->move_speed * cosf(self->yaw);

    if (slide_collision != 0) {
        Actor_ProcessStep_059(self);
    }
    Actor_UpdateHelper_017(actor_encode_ptr(self), actor_encode_ptr(next_pos));
}

static void actor_step_054_state7(MichEnemyActor *self, s16 hit_x, s16 hit_z) {
    void *cur_anim = actor_decode_ptr((s32)self->cur_anim_addr);

    if (Actor_GetOrSetField_035(cur_anim) < 0) {
        Audio_ProcessStep_054(cur_anim);
        Actor_GetOrSetField_034(cur_anim, 0);
        return;
    }

    if (actor_get_anim_event_code(self) == 0x0A) {
        s32 r = actor_rand_mod4();
        if (r >= 0 && r <= 3) {
            actor_play_sfx_at(0x5B, 0x1E + r, hit_x, hit_z);
        }
    }

    {
        MichEnemyModel *model = actor_decode_ptr((s32)self->model_addr);
        f32 fx_pos[3];
        f32 fx_rot[3];

        fx_pos[0] = model->pos[0];
        fx_pos[1] = model->pos[1];
        fx_pos[2] = model->pos[2];
        fx_rot[0] = 0.0f;
        fx_rot[1] = 0.0f;
        fx_rot[2] = 0.0f;
        Render_ProcessStep_121(actor_encode_ptr(g_ActorWorldTable), 0x1E, fx_pos, actor_encode_ptr(fx_rot));
    }

    Actor_TrigCalc_017(self);
    if (Actor_UpdateHelper_025(actor_encode_ptr(self)) != 0) {
        self->anim_state = 4;
        Render_ProcessStep_114(actor_encode_ptr(self), 4);
        Actor_ProcessStep_057(actor_encode_ptr(self), 300.0f);
        Actor_ProcessStep_064(self);
        self->sub_state = 0;
        self->timer = (rand() % 60) * 2 + 120;
    }
}

static void actor_step_054_render_tail(MichEnemyActor *self) {
    MichEnemyMeta *meta = actor_decode_ptr((s32)self->meta_addr);
    void *table_raw = g_ActorTable_001;
    f32 *actor_table = table_raw;
    f32 pos4[4];
    f32 zero4[4];

    (void)actor_table[meta->type_id];
    pos4[0] = self->pos[0];
    pos4[1] = self->pos[1];
    pos4[2] = self->pos[2];
    pos4[3] = 1.0f;
    zero4[0] = 0.0f;
    zero4[1] = 0.0f;
    zero4[2] = 0.0f;
    zero4[3] = 1.0f;

    Core_GetOrSetField_037();
    Anim_ProcessStep_029(actor_encode_ptr(self->anim_ctrl), actor_encode_ptr(pos4), actor_encode_ptr(zero4), 1);
    Core_GetOrSetField_038();

    /* TODO: game_protos.h declares Actor_GetOrSetField_009(void); binary passes (render_f30, pos, table[type]). */
    Actor_GetOrSetField_009();

    Core_GetOrSetField_008(
        self->shadow_dcc,
        self->pos[0],
        self->pos[1] + 100.0f,
        self->pos[2],
        self->yaw,
        self->move_speed
    );
    Render_UpdateHelper_035(self);

    if ((self->flags_d48 >> ACTOR_AI_FLAGS_D48_TOP5_SH) != 0U) {
        self->flags_d48 &= ACTOR_AI_FLAGS_D48_CLR_TOP5;
        Actor_ProcessStep_057(actor_encode_ptr(self), 2000.0f);
        Actor_ProcessStep_064(self);
    }
}

s32 Actor_ProcessStep_054(void *obj_a) {
    MichEnemyActor *self = obj_a;
    f32 probe[3];
    s16 hit_x = 0;
    s16 hit_z = 0;

    probe[0] = self->pos[0];
    probe[1] = self->pos[1];
    probe[2] = self->pos[2];
    Core_GetOrSetField_037();
    Actor_TrigCalc_001(
        0x3FFF,
        actor_encode_ptr(probe),
        actor_encode_ptr(&hit_x),
        actor_encode_ptr(&hit_z),
        7,
        100.0f,
        1000.0f
    );
    Core_GetOrSetField_038();

    switch (self->ai_state) {
        case 0:
        case 2:
            Actor_UpdateHelper_019(self, 0);
            return 0;
        case 1: {
            s32 handle;

            Actor_ProcessStep_055(self);
            handle = Render_UpdateHelper_034(actor_encode_ptr(self));
            self->model_addr = (u32)Camera_ProcessStep_005(actor_decode_ptr(handle), ACTOR_AI_WORLD_TAG_AGOG);
            self->slot_1404 = 0;
            self->timer = 0;
            return 0;
        }
        case 3: {
            s32 prev_timer = self->timer;
            self->timer = prev_timer - 1;
            if (prev_timer == 0) {
                Actor_UpdateHelper_019(self, 1);
                self->ai_state = 4;
            }
            break;
        }
        case 4:
            self->patrol_pos[0] = 19998.0f;
            self->patrol_pos[1] = 0.0f;
            self->patrol_pos[2] = 1740.0f;
            Actor_ProcessStep_058(actor_encode_ptr(self), 1);
            Actor_ProcessStep_064(self);
            self->sub_state = 0;
            self->timer = (rand() % 60) * 2 + 120;
            break;
        case 5:
            switch (self->sub_state) {
                case 0: {
                    s32 ev;
                    s32 prev_timer;

                    self->move_speed = 1.5f;
                    ev = actor_get_anim_event_code(self);
                    if (ev == 0x14) {
                        actor_play_sfx_at(0x5B, 9, hit_x, hit_z);
                    } else if (ev == 2) {
                        actor_play_sfx_at(0x5B, 10, hit_x, hit_z);
                    }
                    prev_timer = self->timer;
                    self->timer = prev_timer - 1;
                    if (prev_timer == 0) {
                        self->sub_state = 2;
                        self->anim_state = 2;
                        Render_ProcessStep_116(actor_encode_ptr(self), 2, 0, 0, 0);
                    }
                    Actor_TrigCalc_016(self, 0);
                    break;
                }
                case 1: {
                    s32 ev;

                    self->move_speed = 4.0f;
                    ev = actor_get_anim_event_code(self);
                    if (ev == 0x0A) {
                        actor_play_sfx_at(0x5B, 1, hit_x, hit_z);
                    } else if (ev == 0) {
                        actor_play_sfx_at(0x5B, 2, hit_x, hit_z);
                    }
                    if (Actor_UpdateHelper_025(actor_encode_ptr(self)) != 0) {
                        self->sub_state = 1;
                        self->timer = (rand() % 100) * 2 + 120;
                        Actor_ProcessStep_064(self);
                        Actor_TrigCalc_016(self, 0);
                    }
                    break;
                }
                case 2: {
                    s32 ev = actor_get_anim_event_code(self);
                    if (ev == 0x28 || ev == 0x0A || ev == 0) {
                        actor_play_sfx_at(0x5B, 0x21, hit_x, hit_z);
                    }
                    if (Actor_UpdateHelper_025(actor_encode_ptr(self)) != 0) {
                        self->sub_state = 1;
                        self->timer = (rand() % 100) * 2 + 120;
                        Actor_ProcessStep_064(self);
                    }
                    Actor_TrigCalc_016(self, 0);
                    break;
                }
                default:
                    Actor_TrigCalc_016(self, 0);
                    break;
            }
            break;
        case 6: {
            s32 ev = actor_get_anim_event_code(self);

            if (ev == 0x28 || ev == 0x0A || ev == 0) {
                actor_play_sfx_at(0x5B, 0x21, hit_x, hit_z);
            }
            if (Actor_UpdateHelper_025(actor_encode_ptr(self)) != 0) {
                void *cur_anim = actor_decode_ptr((s32)self->cur_anim_addr);
                s32 frame = Actor_GetOrSetField_035(cur_anim);

                if (frame < 0) {
                    Audio_ProcessStep_054(cur_anim);
                    self->ai_state = 3;
                    actor_step_054_render_tail(self);
                    return 0;
                }
                self->anim_state = 3;
                Render_ProcessStep_114(actor_encode_ptr(self), 3);
                if (Actor_GetOrSetField_035(cur_anim) < 0xC) {
                    Audio_GetOrSetField_055(cur_anim, 0xC, 0, 0);
                } else {
                    Audio_GetOrSetField_055(cur_anim, 0, 0, 0);
                }
                self->ai_state = 7;
            }
            actor_step_054_state7(self, hit_x, hit_z);
            break;
        }
        case 7:
            actor_step_054_state7(self, hit_x, hit_z);
            break;
        case 8:
            return 0;
        case 9:
            self->ai_state = 4;
            break;
        default:
            return 0;
    }

    actor_step_054_render_tail(self);
    return 0;
}

s32 Actor_TrigCalc_016(void *obj_a, s32 val_b) {
    MichEnemyActor *self = obj_a;
    void *cur_anim = actor_decode_ptr((s32)self->cur_anim_addr);
    f32 target[3];
    f32 dx;
    f32 dy;
    f32 dz;
    f32 dist;

    Audio_GetOrSetField_043(cur_anim, target);
    dx = target[0] - self->pos[0];
    dy = target[1] - self->pos[1];
    dz = target[2] - self->pos[2];
    dist = sqrtf((dz * dz) + (dx * dx) + (dy * dy));
    self->target_dist = dist;

    if (dist < 100.0f) {
        MichEnemyMeta *meta = actor_decode_ptr((s32)self->meta_addr);
        MichEnemyWorld *world = actor_decode_ptr((s32)self->world_addr);
        s32 handle_attack = 0;

        switch (meta->type_id) {
            case 0:
                self->timer = 0;
                Actor_ProcessStep_065(self);
                return 0;
            case 1:
            case 0x1A:
                Actor_ProcessStep_065(self);
                return 0;
            case 3:
                if (Actor_UpdateHelper_035((s32)world->bitset_addr) != 0) {
                    return 0;
                }
                handle_attack = 1;
                break;
            case 2:
                handle_attack = 1;
                break;
            default:
                if (world->state_2580 == 4) {
                    if (world->state_2584 == 1) {
                        if (FlagBitset_TestBit(actor_decode_ptr((s32)world->bitset_addr), 0x1F) == 0) {
                            Actor_ProcessStep_067(self);
                        }
                    } else if (world->state_2584 == 3) {
                        Actor_ProcessStep_067(self);
                    }
                } else {
                    Actor_ProcessStep_067(self);
                }
                Audio_GetOrSetField_055(cur_anim, 0, 0, 0);
                return 0;
        }

        if (handle_attack != 0) {
            if (self->sub_state == 0 || self->sub_state == 1) {
                Actor_ProcessStep_065(self);
            }
            if (Actor_GetOrSetField_035(cur_anim) >= 0) {
                MichEnemyTargetSlots *pairs = actor_decode_ptr((s32)world->anim_pair_addr);
                if (pairs->target_04 == self->cur_anim_addr) {
                    if (world->state_2580 == 2) {
                        if (world->state_2584 == 1) {
                            FlagBitset_TestBit(actor_decode_ptr((s32)world->bitset_addr), 0x1F);
                            return 0;
                        }
                        if (world->state_2584 == 3) {
                            Actor_ProcessStep_067(self);
                            Render_ProcessStep_182((s32)self->world_sub_dbc, 0x70, 0);
                            return 0;
                        }
                        Actor_ProcessStep_067(self);
                        return 0;
                    }
                    if (world->state_2580 == 4) {
                        if (world->state_2584 == 5 &&
                            FlagBitset_TestBit(actor_decode_ptr((s32)world->bitset_addr), 0x47) != 0) {
                            return 0;
                        }
                        Actor_ProcessStep_067(self);
                        return 0;
                    }
                    Actor_ProcessStep_067(self);
                }
            }
        }
        return 0;
    }

    actor_steer_and_step(self, atan2f(dx, dz), 10.0f, val_b);
    return 0;
}

s32 Actor_TrigCalc_017(void *obj_a) {
    MichEnemyActor *self = obj_a;
    void *cur_anim = actor_decode_ptr((s32)self->cur_anim_addr);
    f32 target[3];
    f32 dx;
    f32 dy;
    f32 dz;
    f32 dist;

    Audio_GetOrSetField_043(cur_anim, target);
    if (Actor_GetOrSetField_035(cur_anim) != -1) {
        s32 handle = Render_UpdateHelper_034((s32)self->cur_anim_addr);
        MichEnemyModel *model = actor_decode_ptr(Camera_ProcessStep_005(actor_decode_ptr(handle), ACTOR_AI_WORLD_TAG_SPA));
        target[0] = model->pos[0];
        target[2] = model->pos[2];
    }

    dx = target[0] - self->pos[0];
    dy = target[1] - self->pos[1];
    dz = target[2] - self->pos[2];
    dist = sqrtf((dz * dz) + (dx * dx) + (dy * dy));
    self->target_dist = dist;

    if (dist < 100.0f) {
        return 0;
    }

    actor_steer_and_step(self, atan2f(dx, dz), 3.0f, 1);
    return 0;
}

s32 Actor_GetOrSetField_058(void *obj_a, s32 val_b) {
    MichEnemyActor *self = obj_a;

    self->meta_addr = (u32)val_b;
    return 0;
}

s32 Actor_GetOrSetField_059(void *obj_a, s32 val_b) {
    MichEnemyActor *self = obj_a;

    return ((s32)self->meta_addr == val_b) ? 1 : 0;
}

s32 Actor_ProcessStep_055(void *obj_a) {
    MichEnemyActor *self = obj_a;
    MichEnemyMeta *meta = actor_decode_ptr((s32)self->meta_addr);

    if (meta == NULL) {
        return 0;
    }

    self->flags_d48 &= ACTOR_AI_FLAGS_D48_CLR_TOP5;
    self->waypoint_ptr_dc4 = meta->waypoint_ptr_3c;
    self->turn_rate_13f0 = 0.0f;
    self->slot_1420 = 0;

    Actor_ProcessStep_038(actor_encode_ptr(self), meta->spawn_pos[0], meta->spawn_pos[1], meta->spawn_pos[2]);
    Actor_ProcessStep_038(actor_encode_ptr(self), meta->spawn_pos[0], meta->spawn_pos[1], meta->spawn_pos[2]);
    Actor_UpdateHelper_018(self, 0.0f, meta->spawn_yaw, 0.0f);
    self->yaw = meta->spawn_yaw;

    switch (meta->type_id) {
        case -1:
            self->scale_d50[0] = 30.0f;
            self->scale_d50[1] = 30.0f;
            self->scale_d50[2] = 30.0f;
            break;
        case 0: {
            MichEnemyWorld *world = actor_decode_ptr((s32)self->world_addr);

            self->move_speed = 1.0f;
            self->timer = rand() % 100;
            Actor_ProcessStep_061(self);
            self->scale_d50[0] = 10.0f;
            self->scale_d50[1] = 10.0f;
            self->scale_d50[2] = 10.0f;
            self->turn_rate_13f0 = 40.0f;
            if (meta->subtype_id != 7 && world->state_2580 == 2 && world->state_2584 == 1) {
                self->turn_rate_13f0 = 40.0f;
                self->scale_d50[0] = 10.0f;
                self->scale_d50[1] = 10.0f;
                self->scale_d50[2] = 10.0f;
            }
            break;
        }
        case 1:
            self->move_speed = 2.0f;
            Actor_ProcessStep_061(self);
            self->scale_d50[0] = 20.0f;
            self->scale_d50[1] = 20.0f;
            self->scale_d50[2] = 30.0f;
            break;
        case 2:
            Actor_ProcessStep_061(self);
            self->move_speed = 1.4f;
            self->scale_d50[0] = 30.0f;
            self->scale_d50[1] = 100.0f;
            self->scale_d50[2] = 30.0f;
            break;
        case 3:
            self->scale_d50[0] = 50.0f;
            self->scale_d50[1] = 50.0f;
            self->scale_d50[2] = 100.0f;
            Actor_ProcessStep_061(self);
            break;
        case 4:
            self->scale_d50[0] = 100.0f;
            self->scale_d50[1] = 100.0f;
            self->scale_d50[2] = 100.0f;
            Actor_ProcessStep_061(self);
            break;
        case 5:
            Actor_ProcessStep_061(self);
            self->move_speed = 1.4f;
            self->scale_d50[0] = 150.0f;
            self->scale_d50[1] = 100.0f;
            self->scale_d50[2] = 200.0f;
            break;
        case 6:
            self->turn_rate_13f0 = 40.0f;
            self->scale_d50[0] = 30.0f;
            self->scale_d50[1] = 30.0f;
            self->scale_d50[2] = 30.0f;
            break;
        case 7:
            self->scale_d50[0] = 50.0f;
            self->scale_d50[1] = 50.0f;
            self->scale_d50[2] = 50.0f;
            break;
        case 8:
            Actor_ProcessStep_061(self);
            self->move_speed = 1.4f;
            break;
        case 9:
            self->scale_d50[0] = 100.0f;
            self->scale_d50[1] = 100.0f;
            self->scale_d50[2] = 100.0f;
            Actor_ProcessStep_061(self);
            self->move_speed = 0.0f;
            break;
        case 10:
            self->scale_d50[0] = 30.0f;
            self->scale_d50[1] = 60.0f;
            self->scale_d50[2] = 30.0f;
            break;
        case 11:
            self->scale_d50[0] = 500.0f;
            self->scale_d50[1] = 500.0f;
            self->scale_d50[2] = 500.0f;
            break;
        case 0x1A:
        case 0x21:
            self->scale_d50[0] = 30.0f;
            self->scale_d50[1] = 85.0f;
            self->scale_d50[2] = 30.0f;
            Actor_ProcessStep_061(self);
            break;
        default:
            break;
    }

    self->ai_state = 3;
    return 0;
}

s32 Actor_ProcessStep_056(s32 val_a) {
    MichEnemyActor *self = actor_decode_ptr(val_a);
    MichEnemyTargetSlots *slots = actor_decode_ptr((s32)self->target_slots_addr);
    f32 best_dist = ACTOR_AI_INIT_DIST_SENTINEL;
    s32 best_idx = -1;
    s32 i;

    for (i = 0; i < 2; i++) {
        u32 tgt_addr = (i == 0) ? slots->target_00 : slots->target_04;
        f32 tpos[3];
        f32 dx;
        f32 dy;
        f32 dz;
        f32 dist;

        Audio_GetOrSetField_043(actor_decode_ptr((s32)tgt_addr), tpos);
        dx = tpos[0] - self->pos[0];
        dy = tpos[1] - self->pos[1];
        dz = tpos[2] - self->pos[2];
        dist = sqrtf((dy * dy) + (dx * dx) + (dz * dz));
        if (dist < best_dist && fabs((f64)dy) < 200.0 && dist < 2000.0f) {
            best_dist = dist;
            best_idx = i;
        }
    }

    if (best_idx < 0) {
        self->alerted_flag = 0;
        return 0;
    }

    self->alerted_flag = 1;
    if (best_idx == 0) {
        self->cur_anim_addr = slots->target_00;
    } else {
        self->cur_anim_addr = slots->target_04;
        /* TODO: game_protos.h declares Audio_GetOrSetField_006(void); binary passes cur_anim_addr. */
        Audio_GetOrSetField_006();
    }

    if (Actor_ProcessStep_060(self) == 0 || self->step_arg == 4) {
        return 0;
    }

    self->alerted_flag = 0;
    return 0;
}

s32 Actor_ProcessStep_057(s32 val_a, f32 scalar_a) {
    MichEnemyActor *self = actor_decode_ptr(val_a);
    MichEnemyTargetSlots *slots = actor_decode_ptr((s32)self->target_slots_addr);
    f32 best_dist = ACTOR_AI_INIT_DIST_SENTINEL;
    s32 best_idx = -1;
    s32 i;

    for (i = 0; i < 2; i++) {
        u32 tgt_addr = (i == 0) ? slots->target_00 : slots->target_04;
        const MichScenarioProgress *tgt = actor_decode_ptr((s32)tgt_addr);
        f32 tpos[3];
        f32 dx;
        f32 dy;
        f32 dz;
        f32 dist;

        Audio_GetOrSetField_043(actor_decode_ptr((s32)tgt_addr), tpos);
        dx = tpos[0] - self->pos[0];
        dy = tpos[1] - self->pos[1];
        dz = tpos[2] - self->pos[2];
        dist = sqrtf((dy * dy) + (dx * dx) + (dz * dz));
        if (dist < best_dist && dist < scalar_a && ScenarioProgress_IsPhaseActive(tgt) == 0) {
            best_dist = dist;
            best_idx = i;
        }
    }

    if (best_idx < 0) {
        self->alerted_flag = 0;
        return 0;
    }

    self->alerted_flag = 1;
    if (best_idx == 0) {
        self->cur_anim_addr = slots->target_00;
    } else {
        self->cur_anim_addr = slots->target_04;
        /* TODO: game_protos.h declares Audio_GetOrSetField_006(void); binary passes cur_anim_addr. */
        Audio_GetOrSetField_006();
    }

    if (ScenarioProgress_IsPhaseActive(actor_decode_ptr((s32)self->cur_anim_addr)) != 0) {
        self->alerted_flag = 0;
    } else {
        self->alerted_flag = 0;
    }
    return 0;
}

s32 Actor_ProcessStep_058(s32 val_a, s32 val_b) {
    MichEnemyActor *self = actor_decode_ptr(val_a);
    MichEnemyTargetSlots *slots = actor_decode_ptr((s32)self->target_slots_addr);
    f32 best_dist = ACTOR_AI_INIT_DIST_SENTINEL;
    s32 best_idx = -1;
    s32 count = (val_b == 0) ? 2 : 3;
    s32 i;

    for (i = 0; i < count; i++) {
        const MichScenarioProgress *tgt = NULL;
        f32 tpos[3];
        f32 dx;
        f32 dy;
        f32 dz;
        f32 dist;

        if (i == 0) {
            tgt = actor_decode_ptr((s32)slots->target_00);
            Audio_GetOrSetField_043(actor_decode_ptr((s32)slots->target_00), tpos);
        } else if (i == 1) {
            tgt = actor_decode_ptr((s32)slots->target_04);
            Audio_GetOrSetField_043(actor_decode_ptr((s32)slots->target_04), tpos);
        } else {
            tpos[0] = self->patrol_pos[0];
            tpos[1] = self->patrol_pos[1];
            tpos[2] = self->patrol_pos[2];
        }

        dx = tpos[0] - self->pos[0];
        dy = tpos[1] - self->pos[1];
        dz = tpos[2] - self->pos[2];
        dist = sqrtf((dy * dy) + (dx * dx) + (dz * dz));
        if (dist < best_dist && dist < 800.0f && ScenarioProgress_IsPhaseActive(tgt) == 0) {
            best_dist = dist;
            best_idx = i;
        }
    }

    if (best_idx < 0) {
        self->alerted_flag = 0;
        return 0;
    }

    self->alerted_flag = 1;
    if (best_idx == 0) {
        self->cur_anim_addr = slots->target_00;
    } else if (best_idx == 1) {
        self->cur_anim_addr = slots->target_04;
        /* TODO: game_protos.h declares Audio_GetOrSetField_006(void); binary passes cur_anim_addr. */
        Audio_GetOrSetField_006();
    } else {
        void *cur_anim;
        self->cur_anim_addr = slots->target_0c;
        cur_anim = actor_decode_ptr((s32)self->cur_anim_addr);
        Audio_UpdateHelper_035(cur_anim, self->patrol_pos);
        Audio_GetOrSetField_051(cur_anim, 0);
        Actor_GetOrSetField_040(cur_anim, 0);
    }

    if (ScenarioProgress_IsPhaseActive(actor_decode_ptr((s32)self->cur_anim_addr)) != 0) {
        self->alerted_flag = 0;
    }
    return 0;
}

s32 Actor_ProcessStep_059(void *obj_a) {
    MichEnemyActor *self = obj_a;
    f32 probe4[4];
    f32 delta4[4];
    f32 zero4[4];

    probe4[0] = self->prev_pos[0];
    probe4[1] = self->prev_pos[1] + self->scale_d50[1] + 0.1f;
    probe4[2] = self->prev_pos[2];
    probe4[3] = 1.0f;

    delta4[0] = self->pos[0] - self->prev_pos[0];
    delta4[1] = self->pos[1] - self->prev_pos[1];
    delta4[2] = self->pos[2] - self->prev_pos[2];
    delta4[3] = 1.0f;

    self->delta_13b0[0] = delta4[0];
    self->delta_13b0[1] = delta4[1];
    self->delta_13b0[2] = delta4[2];

    zero4[0] = 0.0f;
    zero4[1] = 0.0f;
    zero4[2] = 0.0f;
    zero4[3] = 1.0f;

    Render_ProcessStep_171(
        (s32)self->world_sub_dbc,
        actor_encode_ptr(delta4),
        actor_encode_ptr(probe4),
        actor_encode_ptr(zero4),
        actor_encode_ptr(self->anim_ctrl)
    );
    return 0;
}

s32 Actor_Vu0Transform_001(void *obj_a) {
    MichEnemyActor *self = obj_a;
    f32 probe4[4];
    f32 delta4[4];
    f32 rot4[4];
    f32 normal4[4];
    f32 pen;

    probe4[0] = self->prev_pos[0];
    probe4[1] = self->prev_pos[1] + self->scale_d50[1] + 0.1f;
    probe4[2] = self->prev_pos[2];
    probe4[3] = 1.0f;

    delta4[0] = self->pos[0] - self->prev_pos[0];
    delta4[1] = self->pos[1] - self->prev_pos[1];
    delta4[2] = self->pos[2] - self->prev_pos[2];
    delta4[3] = 1.0f;

    self->delta_13b0[0] = delta4[0];
    self->delta_13b0[1] = delta4[1];
    self->delta_13b0[2] = delta4[2];

    rot4[0] = 0.0f;
    rot4[1] = self->yaw;
    rot4[2] = 0.0f;
    rot4[3] = 1.0f;

    if (Render_ProcessStep_171(
            (s32)self->world_sub_dbc,
            actor_encode_ptr(delta4),
            actor_encode_ptr(probe4),
            actor_encode_ptr(rot4),
            actor_encode_ptr(self->anim_ctrl)
        ) == 0) {
        self->col_hit_142c = 0U;
        return 0;
    }

    Render_GetOrSetField_057(actor_decode_ptr((s32)self->world_sub_dbc), normal4);
    pen = Render_GetOrSetField_056(actor_decode_ptr((s32)self->world_sub_dbc));
    self->col_hit_142c = 1U;

    if (pen <= 0.0f) {
        Actor_ProcessStep_038(actor_encode_ptr(self), self->prev_pos[0], self->prev_pos[1], self->prev_pos[2]);
        return 1;
    }

    {
        f32 scaled_dir[4];
        f32 end_pos[4];
        f32 push_vec[4];
        f32 slide_vec[4];
        f32 normal_copy[4];
        f32 proj;

        Core_GetOrSetField_037();
        normal_copy[0] = normal4[0];
        normal_copy[1] = normal4[1];
        normal_copy[2] = normal4[2];
        normal_copy[3] = 1.0f;

        sceVu0ScaleVector(scaled_dir, delta4, pen);
        sceVu0AddVector(scaled_dir, scaled_dir, probe4);
        sceVu0AddVector(end_pos, probe4, delta4);
        sceVu0SubVector(push_vec, scaled_dir, end_pos);
        /* sceVu0InnerProduct returns float in $f0; SDK header declares void. */
        {
            f32 dot = push_vec[0] * normal_copy[0] + push_vec[1] * normal_copy[1] + push_vec[2] * normal_copy[2];
            proj = dot;
        }
        sceVu0ScaleVector(slide_vec, normal_copy, proj);
        sceVu0AddVector(probe4, probe4, slide_vec);
        probe4[1] = self->pos[1];
        Core_GetOrSetField_038();
        Actor_ProcessStep_038(actor_encode_ptr(self), probe4[0], probe4[1], probe4[2]);
    }
    return 1;
}

s32 Actor_ProcessStep_060(void *obj_a) {
    MichEnemyActor *self = obj_a;
    MichEnemyMeta *meta = actor_decode_ptr((s32)self->meta_addr);
    MichEnemyProbe probe;
    f32 target[3];
    f32 ray_origin[4];
    f32 ray_dir[4];
    f32 zero4[4];
    f32 target_yaw;
    f32 diff;
    f32 rel_yaw;

    Render_GetOrSetField_054((s32)self->world_sub_dbc);
    Actor_GetOrSetField_060(&probe);

    ray_origin[0] = self->pos[0];
    ray_origin[1] = self->pos[1] + 100.0f;
    ray_origin[2] = self->pos[2];
    ray_origin[3] = 1.0f;

    Audio_GetOrSetField_043(actor_decode_ptr((s32)self->cur_anim_addr), target);
    ray_dir[0] = target[0] - self->pos[0];
    ray_dir[1] = 0.0f;
    ray_dir[2] = target[2] - self->pos[2];

    target_yaw = atan2f(target[0] - self->pos[0], target[2] - self->pos[2]);
    rel_yaw = self->yaw;
    diff = target_yaw - rel_yaw;
    if (diff <= ACTOR_AI_PI) {
        if (diff < -ACTOR_AI_PI) {
            rel_yaw -= ACTOR_AI_TWO_PI;
        }
        rel_yaw -= target_yaw;
        if (rel_yaw < -ACTOR_AI_PI) {
            rel_yaw += ACTOR_AI_TWO_PI;
        } else if (rel_yaw > ACTOR_AI_PI) {
            rel_yaw -= ACTOR_AI_TWO_PI;
        }

        if ((f64)meta->fov_angle < fabs((f64)rel_yaw)) {
            return 1;
        }
    } else {
        rel_yaw += ACTOR_AI_TWO_PI;
        if ((f64)meta->yaw_angle_1c < fabs((f64)rel_yaw)) {
            return 1;
        }
    }

    zero4[0] = 0.0f;
    zero4[1] = 0.0f;
    zero4[2] = 0.0f;
    zero4[3] = 1.0f;

    if (Render_ProcessStep_171(
            (s32)self->world_sub_dbc,
            actor_encode_ptr(ray_dir),
            actor_encode_ptr(ray_origin),
            actor_encode_ptr(zero4),
            actor_encode_ptr(self->anim_ctrl)
        ) != 0) {
        return 1;
    }
    return 0;
}

s32 Actor_GetOrSetField_060(void *obj_a) {
    MichEnemyProbe *self = obj_a;

    self->tag_10 = 0;
    self->scalar_18 = 1.0f;
    self->hit_slot_a_1c = -1;
    self->hit_slot_b_20 = -1;
    return 0;
}

s32 Actor_ProcessStep_061(void *obj_a) {
    MichEnemyActor *self = obj_a;
    MichEnemyMeta *meta = actor_decode_ptr((s32)self->meta_addr);
    s32 anim_hint = 0;
    s32 anim_id = 0;

    switch (meta->type_id) {
        case 0:
        case 1:
        case 4:
        case 5:
        case 7:
        case 8:
        case 10:
            anim_id = 0;
            break;
        case 2:
        case 3:
            anim_id = ((anim_hint & 2) != 0) ? 1 : 0;
            break;
        case 6:
        case 11:
        case 0x21:
            anim_id = 2;
            break;
        default:
            anim_id = 0;
            break;
    }

    self->anim_state = anim_id;
    Render_ProcessStep_114(actor_encode_ptr(self), anim_id);
    self->ai_state = 4;
    return 0;
}

s32 Actor_ProcessStep_062(void *obj_a) {
    MichEnemyActor *self = obj_a;
    MichEnemyMeta *meta = actor_decode_ptr((s32)self->meta_addr);
    s32 anim_hint = 0;
    s32 anim_id = 1;

    switch (meta->type_id) {
        case 2:
        case 3:
            anim_id = ((anim_hint & 2) != 0) ? 5 : 6;
            break;
        case 4:
        case 5:
        case 9:
            anim_id = 1;
            break;
        case 6:
            anim_id = 1;
            break;
        case 8:
            anim_id = 1;
            break;
        case 10:
            anim_id = 4;
            break;
        default:
            anim_id = 1;
            break;
    }

    if (self->anim_state != anim_id) {
        self->anim_state = anim_id;
        Render_ProcessStep_115(actor_encode_ptr(self), anim_id, 0, 1);
    }
    return 0;
}

void Actor_ProcessStep_063(void *obj_a) {
    MichEnemyActor *self = obj_a;
    MichEnemyMeta *meta = actor_decode_ptr((s32)self->meta_addr);

    if (meta->type_id == 4 && self->anim_state != 4) {
        self->anim_state = 4;
        Render_ProcessStep_115(actor_encode_ptr(self), 4, 0, 1);
    }
}

s32 Actor_ProcessStep_064(void *obj_a) {
    MichEnemyActor *self = obj_a;
    MichEnemyMeta *meta = actor_decode_ptr((s32)self->meta_addr);
    s32 anim_hint = 0;
    s32 anim_id = 1;

    if (self->alerted_flag == 0) {
        return 0;
    }

    switch (meta->type_id) {
        case 1:
            anim_id = 1;
            break;
        case 2:
        case 3:
            anim_id = ((anim_hint & 2) != 0) ? 3 : 4;
            break;
        case 8:
            anim_id = 2;
            break;
        case 10:
            anim_id = ((anim_hint & 2) != 0) ? 5 : 6;
            break;
        case 0x1A:
            anim_id = 1;
            break;
        default:
            anim_id = (meta->type_id != 0) ? 1 : 0;
            break;
    }

    self->anim_state = anim_id;
    Render_ProcessStep_115(actor_encode_ptr(self), anim_id, 0, 1);
    self->ai_state = 5;
    return 0;
}

s32 Actor_ProcessStep_065(void *obj_a) {
    MichEnemyActor *self = obj_a;
    MichEnemyMeta *meta = actor_decode_ptr((s32)self->meta_addr);
    s32 anim_hint = 0;
    s32 anim_id = 2;

    switch (meta->type_id) {
        case 1:
        case 4:
        case 8:
        case 10:
        case 11:
            anim_id = 2;
            break;
        case 2:
            anim_id = ((anim_hint & 2) != 0) ? 1 : 2;
            break;
        case 3:
            anim_id = ((anim_hint & 2) != 0) ? 2 : 3;
            break;
        case 0x1A:
            self->anim_state = 3;
            Render_ProcessStep_115(actor_encode_ptr(self), 3, 0, 0);
            self->ai_state = 6;
            return 0;
        default:
            anim_id = (meta->type_id != 0) ? 1 : 2;
            break;
    }

    self->anim_state = anim_id;
    Render_ProcessStep_115(actor_encode_ptr(self), anim_id, 0, 1);
    self->ai_state = 6;
    return 0;
}
