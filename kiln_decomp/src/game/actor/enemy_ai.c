/* Enemy actor manager dispatch, state-machine update steps, and field helpers. */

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
#include "actor/enemy_ai.h"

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

static s32 actor_get_anim_event_code(MichActor *self) {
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

static void actor_enter_alert_state(MichActor *self, MichActorWorld *world) {
    MichActorAnimPair *pairs = actor_decode_ptr((s32)world->anim_pair_addr);

    self->sub_state = 2;
    self->anim_state = 2;
    Render_ProcessStep_114(actor_encode_ptr(self), 2);
    (void)pairs;
}

static void actor_enter_damage_state(MichActor *self) {
    self->anim_state = 3;
    Render_ProcessStep_114(actor_encode_ptr(self), 3);
    Actor_ProcessStep_067(self);
    self->ai_state = 7;
}

static void actor_step_040_state5_sub1(
    MichActor *self,
    s16 hit_x,
    s16 hit_z
) {
    s32 ev = actor_get_anim_event_code(self);

    if (ev == 0x4E || ev == 0x26) {
        s32 r = actor_rand_mod4();
        if (r >= 0 && r <= 3) {
            actor_play_sfx_at(0x5B, 9 + r, hit_x, hit_z);
        }
    }

    if (Actor_UpdateHelper_025(actor_encode_ptr(self)) != 0) {
        actor_enter_damage_state(self);
        {
            void *cur_anim = actor_decode_ptr((s32)self->cur_anim_addr);
            if (Actor_GetOrSetField_035(cur_anim) < 0) {
                Audio_ProcessStep_054(cur_anim);
                Actor_GetOrSetField_034(cur_anim, 0);
            }
        }
        return;
    }

    {
        void *cur_anim = actor_decode_ptr((s32)self->cur_anim_addr);
        if (Actor_GetOrSetField_035(cur_anim) < 0) {
            Audio_ProcessStep_054(cur_anim);
            Actor_GetOrSetField_034(cur_anim, 0);
        }
    }
}

static void actor_step_040_state7(MichActor *self, s16 hit_x, s16 hit_z) {
    s32 ev = actor_get_anim_event_code(self);

    if (ev == 0x0A) {
        void *cur_anim = actor_decode_ptr((s32)self->cur_anim_addr);
        s32 handle;

        rand();
        handle = Render_UpdateHelper_034(actor_encode_ptr(cur_anim));
        if (handle != 0) {
            Render_UpdateHelper_042(actor_encode_ptr(g_ActorWorldTable), handle);
        }
    }

    if (Actor_GetOrSetField_035(actor_decode_ptr((s32)self->cur_anim_addr)) >= 0) {
        return;
    }

    self->timer++;
    if (self->timer % 90 == 0) {
        void *cur_anim = actor_decode_ptr((s32)self->cur_anim_addr);
        s32 handle = Render_UpdateHelper_034(actor_encode_ptr(cur_anim));

        if (handle != 0) {
            MichActorHitHandle *hit = actor_decode_ptr(handle);
            f32 pos[4];

            Audio_GetOrSetField_044(cur_anim, pos);
            pos[1] += 5.0f;
            pos[0] = hit->hit_x;
            pos[2] = hit->hit_z;
            Render_ProcessStep_125(actor_encode_ptr(g_ActorWorldTable), pos);
        }
    }

    if (self->timer % 75 == 0) {
        s32 r = actor_rand_mod4();
        if (r >= 0 && r <= 3) {
            actor_play_sfx_at(0x69, 0x1E + r, hit_x, hit_z);
        }
    }

    Actor_TrigCalc_017(self);
    if (Actor_UpdateHelper_025(actor_encode_ptr(self)) != 0) {
        self->anim_state = 4;
        Render_ProcessStep_114(actor_encode_ptr(self), 4);
    }
}

static void actor_step_040_render_tail(MichActor *self) {
    MichActorMeta *meta = actor_decode_ptr((s32)self->meta_addr);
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
    Render_UpdateHelper_035(self);

    if (self->ai_state == 9) {
        self->scale_d50[0] = 80.0f;
        self->scale_d50[1] = 80.0f;
        self->scale_d50[2] = 80.0f;
    } else {
        self->scale_d50[0] = 30.0f;
        self->scale_d50[1] = 50.0f;
        self->scale_d50[2] = 30.0f;
    }
    Actor_Vu0Transform_001(self);

    if ((self->flags_d48 >> ACTOR_FLAGS_D48_TOP5_SHIFT) != 0U) {
        self->flags_d48 &= ACTOR_FLAGS_D48_CLEAR_TOP5;
        Actor_ProcessStep_066(self);
    }
}

static void actor_step_041_render_tail(MichActor *self) {
    f32 pos4[4];
    f32 zero4[4];

    pos4[0] = self->pos[0];
    pos4[1] = self->pos[1] + self->scale_d50[1] + 0.1f;
    pos4[2] = self->pos[2];
    pos4[3] = 1.0f;
    zero4[0] = 0.0f;
    zero4[1] = 0.0f;
    zero4[2] = 0.0f;
    zero4[3] = 1.0f;

    Core_GetOrSetField_037();
    Anim_ProcessStep_029(actor_encode_ptr(self->anim_ctrl), actor_encode_ptr(pos4), actor_encode_ptr(zero4), 1);
    Core_GetOrSetField_038();

    Core_GetOrSetField_008(
        self->shadow_dcc,
        self->pos[0],
        self->pos[1] + 100.0f,
        self->pos[2],
        self->yaw,
        self->move_speed
    );
    Render_UpdateHelper_035(self);

    if (self->ai_state == 9) {
        self->scale_d50[0] = 80.0f;
        self->scale_d50[1] = 80.0f;
        self->scale_d50[2] = 80.0f;
    } else {
        self->scale_d50[0] = 30.0f;
        self->scale_d50[1] = 50.0f;
        self->scale_d50[2] = 30.0f;
    }
    Actor_Vu0Transform_001(self);

    if ((self->flags_d48 >> ACTOR_FLAGS_D48_TOP5_SHIFT) != 0U) {
        self->flags_d48 &= ACTOR_FLAGS_D48_CLEAR_TOP5;
        self->anim_state = 0;
        Render_ProcessStep_114(actor_encode_ptr(self), 0);
        self->ai_state = 11;
        Audio_UpdateHelper_005(actor_encode_ptr(&self->audio_1430));
    }
}

static void actor_step_041_fall_step(MichActor *self) {
    f32 next_pos[3];

    if (self->anim_state != 3) {
        return;
    }

    next_pos[0] = self->pos[0] + self->vel[0];
    next_pos[1] = self->pos[1] + self->vel[1];
    next_pos[2] = self->pos[2] + self->vel[2];
    self->vel[0] *= 0.8f;
    self->vel[2] *= 0.8f;
    self->vel[1] -= 1.0f;

    if (next_pos[1] < self->ground_y && Actor_UpdateHelper_025(actor_encode_ptr(self)) == 0) {
        next_pos[1] = self->ground_y;
        Actor_UpdateHelper_017(actor_encode_ptr(self), actor_encode_ptr(next_pos));
        self->timer = 0;
        self->ai_state = 10;
        self->anim_state = 0;
        Render_ProcessStep_114(actor_encode_ptr(self), 0);
        next_pos[1] = self->ground_y;
    }
    Actor_UpdateHelper_017(actor_encode_ptr(self), actor_encode_ptr(next_pos));
}

s32 Actor_ProcessStep_033(void *obj_a, s32 val_b) {
    MichActorManager *self = obj_a;
    MichActorSpawnTable *spawn_tbl = actor_decode_ptr((s32)self->spawn_table_addr);
    u8 *entries_base = actor_decode_ptr((s32)spawn_tbl->entries_addr);
    u8 *entry = &entries_base[val_b << 6];
    s32 slot_idx = 0;

    while (slot_idx < spawn_tbl->count) {
        if (Actor_GetOrSetField_059(&self->actors[slot_idx], actor_encode_ptr(entry)) != 0) {
            break;
        }
        slot_idx++;
    }

    if (slot_idx >= spawn_tbl->count) {
        return 0;
    }

    if (self->spawn_lock == 0) {
        MichActorWorld *player = actor_decode_ptr((s32)self->player_state_addr);

        if (player->state_2580 != 1 || player->state_2584 != 1) {
            Audio_ProcessStep_096(actor_encode_ptr(g_MathFieldWork), 0xD8, 0x2000, 0x2000, 1);
        }
    }

    self->spawn_lock = 1;
    Actor_GetOrSetField_027(&self->actors[slot_idx]);
    self->active_slots[slot_idx] = 1;
    return actor_encode_ptr(entry);
}

void Actor_GetOrSetField_027(void *obj_a) {
    MichActor *self = obj_a;

    self->ai_state = 1;
}

s32 Actor_ProcessStep_034(s32 val_a, s32 val_b, s32 val_c) {
    MichActorManager *mgr = actor_decode_ptr(val_a);
    f32 *out_pos = actor_decode_ptr(val_c);

    if (mgr->active_slots[val_b] == 0) {
        out_pos[0] = ACTOR_SENTINEL_POS_F32;
        out_pos[1] = ACTOR_SENTINEL_POS_F32;
        out_pos[2] = ACTOR_SENTINEL_POS_F32;
        out_pos[3] = 1.0f;
        return 0;
    }

    {
        MichActor *actor = &mgr->actors[val_b];

        if (Actor_GetOrSetField_061(actor) == 2) {
            out_pos[0] = ACTOR_SENTINEL_POS_F32;
            out_pos[1] = ACTOR_SENTINEL_POS_F32;
            out_pos[2] = ACTOR_SENTINEL_POS_F32;
            out_pos[3] = 1.0f;
        } else {
            f32 pos[3];

            Actor_GetOrSetField_031(actor, pos);
            out_pos[0] = pos[0];
            out_pos[1] = pos[1];
            out_pos[2] = pos[2];
            out_pos[3] = 1.0f;
        }
    }
    return 0;
}

s32 Actor_UpdateHelper_010(s32 val_a, s32 val_b) {
    MichActorManager *mgr = actor_decode_ptr(val_a);

    if (mgr->active_slots[val_b] != 0) {
        return Actor_TrigCalc_018(&mgr->actors[val_b], 0.0f, 0.0f);
    }
    return 0;
}

s32 Actor_UpdateHelper_011(s32 val_a, s32 val_b, s32 val_c) {
    MichActorManager *mgr = actor_decode_ptr(val_a);

    if (mgr->active_slots[val_b] != 0) {
        return (s32)Actor_UpdateHelper_017(actor_encode_ptr(&mgr->actors[val_b]), val_c);
    }
    return 0;
}

s32 Actor_UpdateHelper_012(s32 val_a, s32 val_b, f32 scalar_a) {
    MichActorManager *mgr = actor_decode_ptr(val_a);

    if (mgr->active_slots[val_b] != 0) {
        return Actor_UpdateHelper_018(&mgr->actors[val_b], 0.0f, scalar_a, 0.0f);
    }
    return 0;
}

s32 Actor_UpdateHelper_013(s32 val_a, s32 val_b) {
    MichActorManager *mgr = actor_decode_ptr(val_a);

    if (mgr->active_slots[val_b] != 0) {
        return Actor_GetOrSetField_028(actor_encode_ptr(&mgr->actors[val_b]));
    }
    return 0;
}

s32 Actor_GetOrSetField_028(s32 val_a) {
    return val_a;
}

s32 Actor_ProcessStep_035(s32 val_a, s32 val_b) {
    MichActorManager *mgr = actor_decode_ptr(val_a);

    if (mgr->active_slots[val_b] != 0) {
        MichActor *actor = &mgr->actors[val_b];

        if (Actor_GetOrSetField_061(actor) != 0) {
            return Actor_GetOrSetField_025(actor_encode_ptr(actor));
        }
    }
    return 0;
}

s32 Actor_GetOrSetField_029(void *obj_a, s32 val_b) {
    MichActor *self = obj_a;

    self->ai_state = val_b;
    return 0;
}

s32 Actor_ProcessStep_036(s32 val_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e, s32 val_f) {
    MichActorManager *mgr = actor_decode_ptr(val_a);
    s32 actor_addr = Actor_GetOrSetField_028(actor_encode_ptr(&mgr->actors[val_b]));

    return Render_ProcessStep_116(
        actor_addr,
        val_c,
        val_d,
        (val_f != 0) ? 1 : 0,
        (val_e != 0) ? 1 : 0
    );
}

s32 Actor_GetOrSetField_030(s32 val_a, s32 val_b, s32 val_c, s32 val_d) {
    MichActorManager *mgr = actor_decode_ptr(val_a);
    MichActor *actor = &mgr->actors[val_b];
    const f32 *target = actor_decode_ptr(val_d);

    actor->move_mode = 1;
    actor->move_speed = (f32)val_c;
    actor->target_pos[0] = target[0];
    actor->target_pos[1] = target[1];
    actor->target_pos[2] = target[2];
    return 0;
}

s32 Actor_UpdateHelper_014(s32 val_a, s32 val_b, void *obj_c, f32 scalar_a) {
    MichActorManager *mgr = actor_decode_ptr(val_a);
    MichActor *actor = &mgr->actors[val_b];
    (void)obj_c;

    actor->move_mode = 2;
    actor->target_yaw = scalar_a;
    return 0;
}

s32 Actor_UpdateHelper_015(s32 val_a, s32 val_b) {
    MichActor *self = actor_decode_ptr(val_a);
    MichActorWorld *world = actor_decode_ptr(val_b);

    Render_ProcessStep_112(self, world);
    self->world_addr = (u32)val_b;
    self->world_sub_db4 = world->anim_pair_addr;
    self->world_sub_dbc = world->sub_251c;
    ViewportRect_InitDefault(actor_decode_ptr(actor_encode_ptr(&self->audio_1430)));
    ViewportRect_InitDefault(actor_decode_ptr(actor_encode_ptr(self->audio_1444)));
    return 0;
}

void Actor_UpdateHelper_016(s32 val_a) {
    MichActor *self = actor_decode_ptr(val_a);

    Audio_UpdateHelper_005(actor_encode_ptr(&self->audio_1430));
    Audio_UpdateHelper_005(actor_encode_ptr(self->audio_1444));
    Render_GetOrSetField_027(self);
    Render_GetOrSetField_028();
    Render_UpdateHelper_023(self);
    Render_ProcessStep_137(actor_encode_ptr(self->render_f30), 0);
}

s32 Actor_ProcessStep_037(void *obj_a, s32 val_b, s32 val_c) {
    MichActor *self = obj_a;
    MichActorMeta *meta = actor_decode_ptr(val_c);

    self->ai_state = 0;
    self->yaw = 0.0f;
    Actor_GetOrSetField_058(self, val_c);
    if (meta->type_id >= 0) {
        Render_UpdateHelper_021(actor_encode_ptr(self), meta->type_id + 0x0C);
    }
    Render_UpdateHelper_022(self);
    Render_ProcessStep_135(actor_encode_ptr(self->render_f30), val_b, 0x2F, 0);
    Actor_ProcessStep_038(actor_encode_ptr(self), 0.0f, 0.0f, 0.0f);
    Actor_UpdateHelper_018(self, 0.0f, 0.0f, 0.0f);
    Actor_UpdateHelper_019(self, 0);
    Anim_ProcessStep_028(self->anim_ctrl, actor_encode_ptr(self->anim_ctrl), 0, 0, 0);

    self->bounds_d90[0] = 50.0f;
    self->bounds_d90[1] = 125.0f;
    self->bounds_d90[2] = 50.0f;
    self->scale_d50[0] = 50.0f;
    self->scale_d50[1] = 50.0f;
    self->scale_d50[2] = 100.0f;
    self->anim_blend_d4c = -16;
    self->flags_d48 = (self->flags_d48 & ACTOR_FLAGS_D48_MASK) | ACTOR_FLAGS_D48_INIT_BITS;
    self->flags_d48 &= ACTOR_FLAGS_D48_CLEAR_TOP5;
    return 0;
}

f32 Actor_UpdateHelper_017(s32 val_a, s32 val_b) {
    MichActor *self = actor_decode_ptr(val_a);
    const f32 *new_pos = actor_decode_ptr(val_b);

    Actor_GetOrSetField_022(self->prev_pos, self->pos);
    self->pos[0] = new_pos[0];
    self->pos[1] = new_pos[1];
    self->pos[2] = new_pos[2];
    Render_GetOrSetField_030(val_a, actor_decode_ptr(val_b));
    return new_pos[2];
}

s32 Actor_ProcessStep_038(s32 val_a, f32 scalar_a, f32 scalar_b, f32 scalar_c) {
    MichActor *self = actor_decode_ptr(val_a);

    Actor_GetOrSetField_022(self->prev_pos, self->pos);
    self->pos[0] = scalar_a;
    self->pos[1] = scalar_b;
    self->pos[2] = scalar_c;
    return Render_UpdateHelper_026(val_a, self->pos);
}

s32 Actor_GetOrSetField_031(void *obj_a, void *obj_b) {
    MichActor *self = obj_a;
    f32 *out_pos = obj_b;

    out_pos[0] = self->pos[0];
    out_pos[1] = self->pos[1];
    out_pos[2] = self->pos[2];
    return 0;
}

s32 Actor_UpdateHelper_018(void *obj_a, f32 scalar_a, f32 scalar_b, f32 scalar_c) {
    MichActor *self = obj_a;
    f32 rot[3];

    self->yaw = scalar_b;
    rot[0] = scalar_a;
    rot[1] = scalar_b;
    rot[2] = scalar_c;
    return Render_UpdateHelper_027(actor_encode_ptr(self), rot);
}

s32 Actor_UpdateHelper_019(void *obj_a, s32 val_b) {
    MichActor *self = obj_a;

    if (self->meta_addr != 0U) {
        return Render_GetOrSetField_037(self, val_b & 0xFF);
    }
    return Render_GetOrSetField_037(self, 0);
}

f32 Actor_UpdateHelper_020(s32 val_a, s32 val_b, s32 val_c) {
    MichActor *self = actor_decode_ptr(val_a);
    void *tail_raw = self->render_f30;
    MichActorRenderTail *tail = tail_raw;
    f32 ret = Render_GetOrSetField_036(val_a, val_b, val_c);

    Actor_GetOrSetField_032(tail, (f32)val_b, (f32)val_c);
    return ret;
}

void Actor_GetOrSetField_032(void *obj_a, f32 scalar_a, f32 scalar_b) {
    MichActorRenderTail *tail = obj_a;

    tail->hit_param_a_390 = scalar_a;
    tail->hit_param_b_394 = scalar_b;
}

s32 Actor_ProcessStep_039(void *obj_a, s32 val_b) {
    MichActor *self = obj_a;
    MichActorMeta *meta = actor_decode_ptr((s32)self->meta_addr);

    self->step_arg = val_b;
    switch (meta->type_id) {
        case -1:
            Actor_ProcessStep_050(self);
            break;
        case 0:
            switch (meta->subtype_id) {
                case -1:
                case 7:
                    Actor_TrigCalc_013(self);
                    break;
                case 1:
                    Actor_TrigCalc_013(self);
                    break;
                case 13:
                    Actor_ProcessStep_052(self);
                    break;
                default:
                    break;
            }
            break;
        case 1:
        case 2:
            if (meta->subtype_id == 8) {
                Actor_TrigCalc_014(self);
            } else if (meta->subtype_id == 9) {
                Actor_TrigCalc_010(self);
            }
            break;
        case 3:
            switch (meta->subtype_id) {
                case 1:
                    Actor_TrigCalc_005(self);
                    break;
                case 2:
                    Actor_ProcessStep_040(self);
                    break;
                case 3:
                    Actor_ProcessStep_046(self);
                    break;
                case 4:
                    Actor_ProcessStep_054(self);
                    break;
                case 6:
                    Actor_TrigCalc_015(self);
                    break;
                case 11:
                    Actor_ProcessStep_053(self);
                    break;
                case 12:
                    Actor_TrigCalc_014(self);
                    break;
                default:
                    break;
            }
            break;
        case 4:
            if (meta->subtype_id == 0) {
                Actor_ProcessStep_051(self);
            } else if (meta->subtype_id == 3) {
                Actor_ProcessStep_042(self);
            }
            break;
        case 5:
            Actor_ProcessStep_048(self);
            break;
        case 6:
            if (meta->subtype_id == 9) {
                Actor_TrigCalc_009(self);
            }
            break;
        case 7:
            Actor_TrigCalc_012(self);
            break;
        case 8:
            Actor_TrigCalc_007(self);
            break;
        case 9:
            Actor_ProcessStep_053(self);
            break;
        case 10:
            Actor_TrigCalc_004(self);
            break;
        case 11:
            Actor_ProcessStep_045(self);
            break;
        case 26:
            Actor_ProcessStep_041(self);
            break;
        case 33:
            Actor_ProcessStep_043(self);
            break;
        default:
            break;
    }

    if (self->ai_state == 8) {
        s32 ev = meta->event_id;
        if (ev != 0 && ev != -1) {
            MichActorWorld *world = actor_decode_ptr((s32)self->world_addr);
            s32 host = (s32)world->bitset_addr;

            if (Audio_UpdateHelper_046(host, ev) == 0 && Actor_UpdateHelper_035(host) == 0) {
                Actor_ProcessStep_108(actor_decode_ptr(host));
                Actor_ProcessStep_109(actor_decode_ptr(host), (s16)meta->event_id);
                Actor_GetOrSetField_033(actor_decode_ptr(host));
            }
        }
    }
    return 0;
}

s32 Actor_GetOrSetField_033(void *obj_a) {
    MichActorAnimObj *host_tail = obj_a;

    /* Offset +0x7D4 in MichEventScriptCtx / MichActorScriptHost */
    u8 *base = obj_a;
    s32 *flag_ptr;
    void *raw = &base[0x7D4];

    (void)host_tail;
    flag_ptr = raw;
    *flag_ptr = 1;
    return 1;
}

s32 Actor_ProcessStep_040(void *obj_a) {
    MichActor *self = obj_a;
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
            self->timer = 1;
            handle = Render_UpdateHelper_034(actor_encode_ptr(self));
            self->model_addr = (u32)Camera_ProcessStep_005(actor_decode_ptr(handle), ACTOR_WORLD_TAG_AGOG);
            self->audio_1430.bank_id = 0x5B;
            self->audio_1430.voice_id = 0;
            Audio_ProcessStep_007(actor_encode_ptr(&self->audio_1430));
            return 0;
        }
        case 3: {
            s32 prev_timer = self->timer;

            Audio_ProcessStep_010(actor_encode_ptr(&self->audio_1430), hit_x, hit_z);
            self->timer = prev_timer - 1;
            if (prev_timer == 0) {
                Audio_UpdateHelper_005(actor_encode_ptr(&self->audio_1430));
                Actor_UpdateHelper_019(self, 1);
                self->ai_state = 4;
                self->scale_d50[0] = 30.0f;
                self->scale_d50[1] = 90.0f;
                self->scale_d50[2] = 30.0f;
            }
            break;
        }
        case 4: {
            MichActorWorld *world = actor_decode_ptr((s32)self->world_addr);
            s32 enter_alert = 0;

            if (world->state_2584 == 7 &&
                FlagBitset_TestBit(actor_decode_ptr((s32)world->bitset_addr), 0x98) != 0) {
                enter_alert = 1;
            } else {
                Actor_ProcessStep_056(actor_encode_ptr(self));
                if (self->alerted_flag != 0) {
                    MichActorAnimPair *pairs = actor_decode_ptr((s32)world->anim_pair_addr);

                    if (self->cur_anim_addr != pairs->anim_00) {
                        self->cur_anim_addr = pairs->anim_04;
                        Actor_ProcessStep_064(self);
                    }
                    self->sub_state = 0;
                    self->timer = (rand() % 60) * 2 + 120;
                }
            }

            if (enter_alert != 0) {
                MichActorAnimPair *pairs;

                Actor_ProcessStep_056(actor_encode_ptr(self));
                world = actor_decode_ptr((s32)self->world_addr);
                pairs = actor_decode_ptr((s32)world->anim_pair_addr);
                self->cur_anim_addr = pairs->anim_04;
                Actor_ProcessStep_064(self);
                self->sub_state = 0;
                self->timer = (rand() % 60) * 2 + 120;
            }
            break;
        }
        case 5: {
            MichActorWorld *world = actor_decode_ptr((s32)self->world_addr);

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
                        actor_enter_alert_state(self, world);
                    }
                    actor_step_040_state5_sub1(self, hit_x, hit_z);
                    break;
                }
                case 1:
                    actor_step_040_state5_sub1(self, hit_x, hit_z);
                    break;
                case 2: {
                    s32 ev;

                    self->move_speed = 4.0f;
                    ev = actor_get_anim_event_code(self);
                    if (ev == 0x0A) {
                        actor_play_sfx_at(0x5B, 1, hit_x, hit_z);
                    } else if (ev == 0) {
                        actor_play_sfx_at(0x5B, 2, hit_x, hit_z);
                    }
                    if (Actor_UpdateHelper_025(actor_encode_ptr(self)) != 0) {
                        MichActorAnimPair *pairs = actor_decode_ptr((s32)world->anim_pair_addr);

                        self->sub_state = 1;
                        self->timer = (rand() % 100) * 2 + 120;
                        Actor_ProcessStep_064(self);
                        self->cur_anim_addr = pairs->anim_04;
                        Actor_TrigCalc_016(self, 1);
                    }
                    break;
                }
                default:
                    break;
            }
            break;
        }
        case 6: {
            s32 ev = actor_get_anim_event_code(self);

            if (ev == 0x28 || ev == 0x0A || ev == 0) {
                actor_play_sfx_at(0x5B, 0x21, hit_x, hit_z);
            }
            if (Actor_UpdateHelper_025(actor_encode_ptr(self)) != 0) {
                actor_enter_damage_state(self);
            }
            {
                void *cur_anim = actor_decode_ptr((s32)self->cur_anim_addr);
                if (Actor_GetOrSetField_035(cur_anim) < 0) {
                    Audio_ProcessStep_054(cur_anim);
                    Actor_GetOrSetField_034(cur_anim, 0);
                }
            }
            break;
        }
        case 7:
            actor_step_040_state7(self, hit_x, hit_z);
            break;
        case 8:
            return 0;
        case 9:
            self->ai_state = 4;
            break;
        default:
            return 0;
    }

    actor_step_040_render_tail(self);
    return 0;
}

s32 Actor_GetOrSetField_034(void *obj_a, s32 val_b) {
    MichActorAnimObj *self = obj_a;

    self->anim_override_3090 = val_b;
    return 0;
}

s32 Actor_GetOrSetField_035(void *obj_a) {
    MichActorAnimObj *self = obj_a;

    return self->frame_d68;
}

s32 Actor_GetOrSetField_036(void *obj_a) {
    MichActorAnimObj *self = obj_a;

    return self->event_code_3c4;
}

s32 Actor_GetOrSetField_037(s32 val_a) {
    return val_a + 0x20;
}

s32 Actor_ProcessStep_041(void *obj_a) {
    MichActor *self = obj_a;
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
        case 1:
            Actor_ProcessStep_055(self);
            self->timer = 1;
            self->model_addr = (u32)Render_UpdateHelper_034(actor_encode_ptr(self));
            return 0;
        case 3:
            self->audio_1430.bank_id = 0x73;
            self->audio_1430.voice_id = 0;
            Audio_ProcessStep_007(actor_encode_ptr(&self->audio_1430));
            Actor_UpdateHelper_019(self, 1);
            self->hit_flag = 0;
            self->ai_state = 4;
            self->timer = 0;
            break;
        case 4: {
            MichActorWorld *world = actor_decode_ptr((s32)self->world_addr);

            if (FlagBitset_TestBit(actor_decode_ptr((s32)world->bitset_addr), 0x45) != 0) {
                s32 prev_timer = self->timer;
                self->timer = prev_timer + 1;
                if (prev_timer >= 0x97) {
                    MichActorAnimPair *pairs = actor_decode_ptr((s32)world->anim_pair_addr);

                    self->alerted_flag = 1;
                    Actor_ProcessStep_064(self);
                    self->sub_state = 0;
                    self->cur_anim_addr = pairs->anim_04;
                }
            }
            if (actor_get_anim_event_code(self) == 0x15) {
                actor_play_sfx_at(0x73, 1, hit_x, hit_z);
            }
            break;
        }
        case 5: {
            MichActorWorld *world = actor_decode_ptr((s32)self->world_addr);
            MichActorAnimPair *pairs = actor_decode_ptr((s32)world->anim_pair_addr);
            s32 ev;

            self->move_speed = 1.5f;
            ev = actor_get_anim_event_code(self);
            if (ev == 0x4F || ev == 0x46) {
                actor_play_sfx_at(0x73, 2 + (rand() & 1), hit_x, hit_z);
            } else if (ev == 0x1B) {
                actor_play_sfx_at(0x73, 4 + (rand() & 1), hit_x, hit_z);
            }
            self->cur_anim_addr = pairs->anim_04;
            Actor_TrigCalc_016(self, 1);
            break;
        }
        case 6: {
            s32 ev = actor_get_anim_event_code(self);

            if (ev == 0x38) {
                actor_play_sfx_at(0x73, 6, hit_x, hit_z);
            } else if (ev == 0x19) {
                actor_play_sfx_at(0x73, 7, hit_x, hit_z);
            } else if (ev == 0x0B) {
                actor_play_sfx_at(0x73, 8, hit_x, hit_z);
            }

            if (Actor_UpdateHelper_025(actor_encode_ptr(self)) != 0) {
                MichActorWorld *world = actor_decode_ptr((s32)self->world_addr);

                self->anim_state = 3;
                Render_ProcessStep_114(actor_encode_ptr(self), 3);
                if (FlagBitset_TestBit(actor_decode_ptr((s32)world->bitset_addr), 0x47) != 0) {
                    self->ai_state = 7;
                    ev = actor_get_anim_event_code(self);
                    if (ev == 0x12 || ev == 0x0A) {
                        if (FlagBitset_TestBit(actor_decode_ptr((s32)world->bitset_addr), 0x47) == 0) {
                            Audio_GetOrSetField_056(actor_decode_ptr((s32)self->cur_anim_addr), 0x0C);
                        }
                    }
                    Actor_TrigCalc_017(self);
                    if (Actor_UpdateHelper_025(actor_encode_ptr(self)) != 0) {
                        self->anim_state = 0;
                        Render_ProcessStep_114(actor_encode_ptr(self), 0);
                    }
                } else {
                    Actor_ProcessStep_067(self);
                    self->anim_state = 7;
                    Render_ProcessStep_115(actor_encode_ptr(self), 7, 0, 0);
                    actor_play_sfx_at(0x73, 9 + (rand() & 1), hit_x, hit_z);
                    actor_step_041_fall_step(self);
                }
            }
            break;
        }
        case 7: {
            MichActorWorld *world = actor_decode_ptr((s32)self->world_addr);
            s32 ev = actor_get_anim_event_code(self);

            if (ev == 0x12 || ev == 0x0A) {
                if (FlagBitset_TestBit(actor_decode_ptr((s32)world->bitset_addr), 0x47) == 0) {
                    Audio_GetOrSetField_056(actor_decode_ptr((s32)self->cur_anim_addr), 0x0C);
                }
            }
            Actor_TrigCalc_017(self);
            if (Actor_UpdateHelper_025(actor_encode_ptr(self)) != 0) {
                self->anim_state = 0;
                Render_ProcessStep_114(actor_encode_ptr(self), 0);
            }
            break;
        }
        case 8:
        case 11:
            break;
        case 9:
            actor_step_041_fall_step(self);
            break;
        case 10: {
            s32 prev_timer = self->timer;
            self->timer = prev_timer + 1;
            if (prev_timer >= 0x97) {
                self->ai_state = 4;
            }
            break;
        }
        default:
            return 0;
    }

    actor_step_041_render_tail(self);
    return 0;
}
