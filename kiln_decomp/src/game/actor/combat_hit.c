/* Combat hit reaction, damage state transitions, and hit-effect task routines. */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "sdk/ee_sdk.h"
#include "game_protos.h"
#include "actor/combat_hit.h"

static void *actor_hit_decode_ptr(s32 addr) {
    u64 wide = (u64)(u32)addr;
    void *ptr = NULL;
    memcpy(&ptr, &wide, sizeof(ptr));
    return ptr;
}

static s32 actor_hit_encode_ptr(const void *ptr) {
    u32 raw = 0;
    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)raw;
}

static s32 actor_hit_query_anim_step(MichHitActor *self) {
    MichResourceHandle *res = actor_hit_decode_ptr(Actor_GetOrSetField_037(actor_hit_encode_ptr(self)));
    u32 slot_val = ResourceHandle_GetSlotValue(res, 0);
    return Actor_GetOrSetField_036(actor_hit_decode_ptr((s32)slot_val));
}

static void actor_hit_play_sfx_009(s32 bank, s32 sfx_id, s16 zone_a, s16 zone_b) {
    MichRectConfig req;
    ViewportRect_InitDefault(&req);
    req.origin_x = bank;
    req.origin_y = sfx_id;
    Audio_ProcessStep_009(actor_hit_encode_ptr(&req), zone_a, zone_b);
}

static void actor_hit_play_sfx_007(s32 bank, s32 sfx_id) {
    MichRectConfig req;
    ViewportRect_InitDefault(&req);
    req.origin_x = bank;
    req.origin_y = sfx_id;
    Audio_ProcessStep_007(actor_hit_encode_ptr(&req));
}

static f32 actor_hit_wrap_angle(f32 angle) {
    if (angle < -ACTOR_HIT_PI) {
        angle += ACTOR_HIT_TWO_PI;
    } else if (angle > ACTOR_HIT_PI) {
        angle -= ACTOR_HIT_TWO_PI;
    }
    return angle;
}

static s32 actor_hit_steer_toward(MichHitActor *self, f32 target_yaw) {
    f32 diff = target_yaw - self->yaw;
    f32 next_yaw;

    if (diff > ACTOR_HIT_PI) {
        target_yaw -= ACTOR_HIT_TWO_PI;
    } else if (diff < -ACTOR_HIT_PI) {
        self->yaw -= ACTOR_HIT_TWO_PI;
    }

    next_yaw = actor_hit_wrap_angle(self->yaw + (target_yaw - self->yaw) / 10.0f);
    self->yaw = next_yaw;
    Actor_UpdateHelper_018(self, 0.0f, next_yaw, 0.0f);
    return (fabs((f64)(self->yaw - target_yaw)) < ACTOR_HIT_RAD_1_DEG);
}

static void actor_hit_task_wait_frames(void *task_obj, s32 *frame_idx, s32 target_frame) {
    while (*frame_idx < target_frame) {
        while (g_ActorBuffer_001 != 0) {
            Core_ProcessStep_088(task_obj, 0, 0, 0);
        }
        Core_ProcessStep_088(task_obj, 0, 0, 0);
        (*frame_idx)++;
    }
}

s32 Actor_ProcessStep_046(void *obj_a) {
    MichHitActor *self = obj_a;
    f32 probe_pos[3];
    s16 zone_a = 0;
    s16 zone_b = 0;

    probe_pos[0] = self->pos[0];
    probe_pos[1] = self->pos[1];
    probe_pos[2] = self->pos[2];

    Core_GetOrSetField_037();
    Actor_TrigCalc_001(0x3FFF, actor_hit_encode_ptr(probe_pos),
                       actor_hit_encode_ptr(&zone_a),
                       actor_hit_encode_ptr(&zone_b), 7, 100.0f, 1000.0f);
    Core_GetOrSetField_038();

    switch (self->ai_state) {
    case 0:
    case 2:
        Actor_UpdateHelper_019(self, 0);
        return 0;

    case 1: {
        s32 handle;
        self->timer = 0x3C;
        Actor_ProcessStep_055(self);
        handle = Render_UpdateHelper_034(actor_hit_encode_ptr(self));
        self->model_addr = Camera_ProcessStep_005(actor_hit_decode_ptr(handle),
                                                  (s32)ACTOR_HIT_TAG_AGOG);
        self->audio_req.origin_x = 0x5B;
        self->audio_req.origin_y = 0;
        Audio_ProcessStep_007(actor_hit_encode_ptr(&self->audio_req));
        return 0;
    }

    case 3:
        Audio_ProcessStep_010(actor_hit_encode_ptr(&self->audio_req), zone_a, zone_b);
        if (self->timer-- == 0) {
            Audio_UpdateHelper_005(actor_hit_encode_ptr(&self->audio_req));
            Actor_UpdateHelper_019(self, 1);
            self->ai_state = 4;
        }
        break;

    case 4:
        Actor_ProcessStep_056(actor_hit_encode_ptr(self));
        Actor_ProcessStep_064(self);
        self->sub_state = 0;
        self->timer = (rand() % 0x3C) * 2 + 0x3C;
        break;

    case 5: {
        s32 step;
        switch (self->sub_state) {
        case 0:
            self->move_speed = 1.5f;
            step = actor_hit_query_anim_step(self);
            if (step == 0x14) {
                actor_hit_play_sfx_009(0x5B, 9, zone_a, zone_b);
            } else if (step == 2) {
                actor_hit_play_sfx_009(0x5B, 0xA, zone_a, zone_b);
            }
            if (self->timer-- == 0) {
                self->sub_state = 2;
                self->anim_state = 2;
                Render_ProcessStep_116(actor_hit_encode_ptr(self), self->anim_state, 0, 0, 0);
            }
            break;

        case 1:
            self->move_speed = 4.0f;
            step = actor_hit_query_anim_step(self);
            if (step == 0xA) {
                actor_hit_play_sfx_009(0x5B, 1, zone_a, zone_b);
            } else if (step == 0) {
                actor_hit_play_sfx_009(0x5B, 2, zone_a, zone_b);
            }
            break;

        case 2:
            if (Actor_UpdateHelper_025(actor_hit_encode_ptr(self)) != 0) {
                self->sub_state = 1;
                self->timer = (rand() % 0x64) * 2 + 0x78;
                Actor_ProcessStep_064(self);
            }
            break;

        default:
            break;
        }
        Actor_TrigCalc_016(self, 1);
        break;
    }

    case 6: {
        s32 step = actor_hit_query_anim_step(self);
        void *cur_anim = actor_hit_decode_ptr((s32)self->cur_anim_addr);
        if (step == 0x28 || step == 0xA) {
            actor_hit_play_sfx_009(0x5B, 0x21, zone_a, zone_b);
        }
        if (Actor_UpdateHelper_025(actor_hit_encode_ptr(self)) != 0) {
            if (Actor_GetOrSetField_035(cur_anim) < 0) {
                Audio_ProcessStep_054(cur_anim);
            }
            self->anim_state = 3;
            Render_ProcessStep_114(actor_hit_encode_ptr(self), self->anim_state);
            if (Actor_GetOrSetField_035(cur_anim) >= 0) {
                Audio_GetOrSetField_055(cur_anim, 0xC, 0, 0);
                Actor_UpdateHelper_022(g_VtableBuffer_001);
                Actor_GetOrSetField_047(cur_anim);
                Actor_UpdateHelper_021(cur_anim, self->yaw, 5.0f);
                self->ai_state = 7;
            }
        }
        if (Actor_GetOrSetField_035(cur_anim) < 0) {
            Audio_ProcessStep_054(cur_anim);
            Actor_GetOrSetField_034(cur_anim, 0);
        } else {
            Audio_GetOrSetField_055(cur_anim, 0xC, 0, 0);
            Actor_UpdateHelper_022(g_VtableBuffer_001);
            Actor_GetOrSetField_047(cur_anim);
            Actor_UpdateHelper_021(cur_anim, self->yaw, 5.0f);
            self->ai_state = 7;
            Audio_ProcessStep_054(cur_anim);
            Actor_GetOrSetField_034(cur_anim, 0);
        }
        break;
    }

    case 7: {
        s32 step = actor_hit_query_anim_step(self);
        if (step == 0xA) {
            actor_hit_play_sfx_009(0x5B, 0x1E + (rand() & 3), zone_a, zone_b);
        }
        Actor_TrigCalc_017(self);
        if (Actor_UpdateHelper_025(actor_hit_encode_ptr(self)) != 0) {
            self->anim_state = 4;
            Render_ProcessStep_114(actor_hit_encode_ptr(self), self->anim_state);
            Actor_ProcessStep_057(actor_hit_encode_ptr(self), 300.0f);
            Actor_ProcessStep_064(self);
            self->sub_state = 0;
            self->timer = (rand() % 0x3C) * 2 + 0x78;
            self->ai_state = 4;
        }
        break;
    }

    case 8:
        break;

    case 9:
        self->ai_state = 4;
        break;

    default:
        return 0;
    }

    {
        f32 anim_pos[4];
        f32 anim_rot[4];
        anim_pos[0] = self->pos[0];
        anim_pos[1] = self->pos[1];
        anim_pos[2] = self->pos[2];
        anim_pos[3] = 1.0f;
        anim_rot[0] = 0.0f;
        anim_rot[1] = 0.0f;
        anim_rot[2] = 0.0f;
        anim_rot[3] = 1.0f;
        Core_GetOrSetField_037();
        Anim_ProcessStep_029(actor_hit_encode_ptr(self->anim_prefix),
                             actor_hit_encode_ptr(anim_pos),
                             actor_hit_encode_ptr(anim_rot), 1);
        Core_GetOrSetField_038();
    }

    Actor_GetOrSetField_009();

    if (self->ai_state != 8) {
        Core_GetOrSetField_008(self->shadow_dcc, self->pos[0], self->pos[1] + 100.0f,
                               self->pos[2], self->yaw, self->move_speed);
        Audio_ProcessStep_010(actor_hit_encode_ptr(&self->audio_req), zone_a, zone_b);
    }

    Render_UpdateHelper_035(self);

    if ((self->flags_d48 >> ACTOR_HIT_FLAGS_D48_TOP5_SH) != 0 && (rand() & 3) == 0) {
        self->flags_d48 &= ACTOR_HIT_FLAGS_D48_CLR_TOP5;
        self->ai_state = 8;
        Actor_GetOrSetField_010(self->render_f30, 6);
        Actor_ProcessStep_066(self);
    }
    return 0;
}

s32 Actor_ProcessStep_047(void *obj_a) {
    MichHitTaskCtx *task = obj_a;
    s32 model_id = Render_UpdateHelper_034(Actor_GetOrSetField_028(task->actor_addr));
    s32 sec_model = Camera_ProcessStep_005(actor_hit_decode_ptr(model_id), (s32)ACTOR_HIT_TAG_SEC);
    s32 frame = 0;

    actor_hit_task_wait_frames(task, &frame, 2);
    Render_UpdateHelper_041(actor_hit_encode_ptr(g_ActorWorldTable), 0x1E, sec_model);
    Render_UpdateHelper_041(actor_hit_encode_ptr(g_ActorWorldTable), 0x20, sec_model);
    Render_UpdateHelper_041(actor_hit_encode_ptr(g_ActorWorldTable), 0x22, sec_model);

    actor_hit_task_wait_frames(task, &frame, 4);
    Render_UpdateHelper_041(actor_hit_encode_ptr(g_ActorWorldTable), 0x24, sec_model);

    actor_hit_task_wait_frames(task, &frame, 0x14);
    Render_UpdateHelper_041(actor_hit_encode_ptr(g_ActorWorldTable), 0x27, sec_model);

    actor_hit_task_wait_frames(task, &frame, 0x3C);
    Render_UpdateHelper_041(actor_hit_encode_ptr(g_ActorWorldTable), 0x2E, sec_model);

    actor_hit_task_wait_frames(task, &frame, 0x5B);
    Render_UpdateHelper_041(actor_hit_encode_ptr(g_ActorWorldTable), 0x31, sec_model);

    actor_hit_task_wait_frames(task, &frame, 0x67);
    Render_UpdateHelper_041(actor_hit_encode_ptr(g_ActorWorldTable), 0x2A, sec_model);

    Core_ProcessStep_087(task);
    return 0;
}

static void actor_hit_048_case4(MichHitActor *self) {
    MichHitWorld *world = actor_hit_decode_ptr((s32)self->world_addr);
    u32 *anim_pair = actor_hit_decode_ptr((s32)world->anim_pair_addr);
    f32 target[3];
    f32 dx;
    f32 dy;
    f32 dz;
    f32 yaw_to;
    f32 diff;
    f32 yaw;

    Actor_ProcessStep_057(actor_hit_encode_ptr(self), 300.0f);
    self->cur_anim_addr = anim_pair[0];
    Actor_GetOrSetField_036(actor_hit_decode_ptr((s32)ResourceHandle_GetSlotValue(
        actor_hit_decode_ptr(Actor_GetOrSetField_037(actor_hit_encode_ptr(self))), 0)));

    if (self->alerted_flag == 0) {
        return;
    }

    Audio_GetOrSetField_043(actor_hit_decode_ptr((s32)self->cur_anim_addr), target);
    dx = target[0] - self->pos[0];
    dy = target[1] - self->pos[1];
    dz = target[2] - self->pos[2];
    self->target_dist = sqrtf((dz * dz) + (dx * dx) + (dy * dy));
    yaw_to = atan2f(dx, dz);
    yaw = self->yaw;
    diff = yaw_to - yaw;

    if (diff > ACTOR_HIT_PI) {
        yaw_to += ACTOR_HIT_TWO_PI;
    } else if (diff < -ACTOR_HIT_PI) {
        yaw_to -= ACTOR_HIT_TWO_PI;
    }
    yaw = actor_hit_wrap_angle(yaw - yaw_to);
    if (fabs((f64)yaw) < ACTOR_HIT_RAD_80_DEG && self->target_dist < 500.0f) {
        MichFlagBitset *bitset = actor_hit_decode_ptr((s32)world->bitset_addr);
        if (Actor_UpdateHelper_035(actor_hit_encode_ptr(bitset)) == 0) {
            self->ai_state = 6;
            self->anim_state = 1;
            Render_ProcessStep_114(actor_hit_encode_ptr(self), self->anim_state);
            if (Actor_GetOrSetField_035(actor_hit_decode_ptr((s32)self->cur_anim_addr)) < 0) {
                Actor_GetOrSetField_056(actor_hit_decode_ptr((s32)self->cur_anim_addr), 0);
            }
        }
    }
}

static void actor_hit_048_case6(MichHitActor *self) {
    s32 step = actor_hit_query_anim_step(self);
    if (step == 0x40) {
        actor_hit_play_sfx_007(0x6F, 4);
    } else if (step == 0) {
        actor_hit_play_sfx_007(0x6F, 6);
    }
    if (Actor_UpdateHelper_025(actor_hit_encode_ptr(self)) != 0 ||
        actor_hit_query_anim_step(self) != 0x43) {
        Actor_ProcessStep_067(self);
        self->ai_state = 7;
    }
}

static void actor_hit_048_case7(MichHitActor *self) {
    f32 target[3];
    f32 dx;
    f32 dz;
    Audio_GetOrSetField_043(actor_hit_decode_ptr((s32)self->cur_anim_addr), target);
    dx = target[0] - self->pos[0];
    dz = target[2] - self->pos[2];
    self->target_dist = sqrtf((dz * dz) + (dx * dx));
    if (self->target_dist <= 300.0f) {
        if (actor_hit_query_anim_step(self) == 0x55) {
            actor_hit_play_sfx_007(0x6F, 0xD);
        }
        self->ai_state = 4;
    } else {
        self->ai_state = 1;
    }
}

s32 Actor_ProcessStep_048(void *obj_a) {
    MichHitActor *self = obj_a;
    f32 probe_pos[3];
    s16 zone_a = 0;
    s16 zone_b = 0;

    probe_pos[0] = self->pos[0];
    probe_pos[1] = self->pos[1];
    probe_pos[2] = self->pos[2];

    Core_GetOrSetField_037();
    Actor_TrigCalc_001(0x3FFF, actor_hit_encode_ptr(probe_pos),
                       actor_hit_encode_ptr(&zone_a),
                       actor_hit_encode_ptr(&zone_b), 7, 100.0f, 1000.0f);
    Core_GetOrSetField_038();

    switch (self->ai_state) {
    case 0:
    case 2:
        Actor_UpdateHelper_019(self, 0);
        return 0;

    case 1:
        Actor_ProcessStep_055(self);
        Actor_UpdateHelper_019(self, 1);
        return 0;

    case 3:
        self->audio_req.origin_x = 0x6F;
        self->audio_req.origin_y = 0;
        Audio_ProcessStep_007(actor_hit_encode_ptr(&self->audio_req));
        self->ai_state = 4;
        self->slot_1404 = 0;
        break;

    case 4:
        actor_hit_048_case4(self);
        break;

    case 5:
    case 8:
        break;

    case 6:
        actor_hit_048_case6(self);
        break;

    case 7:
        actor_hit_048_case7(self);
        break;

    case 9:
        self->ai_state = 4;
        break;

    default:
        return 0;
    }

    Render_UpdateHelper_035(self);
    {
        f32 anim_pos[4];
        f32 anim_rot[4];
        anim_pos[0] = self->pos[0];
        anim_pos[1] = self->pos[1] + 100.0f;
        anim_pos[2] = self->pos[2];
        anim_pos[3] = 1.0f;
        anim_rot[0] = 0.0f;
        anim_rot[1] = 0.0f;
        anim_rot[2] = 0.0f;
        anim_rot[3] = 1.0f;
        Core_GetOrSetField_037();
        Anim_ProcessStep_029(actor_hit_encode_ptr(self->anim_prefix),
                             actor_hit_encode_ptr(anim_pos),
                             actor_hit_encode_ptr(anim_rot), 1);
        Core_GetOrSetField_038();
    }

    if (self->ai_state != 0 && self->ai_state != 2 && self->ai_state != 8) {
        Audio_ProcessStep_010(actor_hit_encode_ptr(&self->audio_req), zone_a, zone_b);
    }

    if ((self->flags_d48 >> ACTOR_HIT_FLAGS_D48_TOP5_SH) != 0) {
        MichHitWorld *world = actor_hit_decode_ptr((s32)self->world_addr);
        MichFlagBitset *bitset = actor_hit_decode_ptr((s32)world->bitset_addr);
        self->flags_d48 &= ACTOR_HIT_FLAGS_D48_CLR_TOP5;
        if (FlagBitset_TestBit(bitset, 0x52) != 0 && self->ai_state != 8) {
            actor_hit_play_sfx_007(0x6F, 0xA);
            if (self->slot_1404 < 2) {
                self->slot_1404++;
            } else {
                self->slot_1404++;
                Actor_ProcessStep_066(self);
                Audio_UpdateHelper_005(actor_hit_encode_ptr(&self->audio_req));
                Actor_GetOrSetField_010(self->render_f30, 6);
                Core_UpdateHelper_039(); /* task callback Actor_ProcessStep_047 */
            }
        }
    }

    return 0;
}

s32 Actor_GetOrSetField_056(void *obj_a, s32 val_b) {
    MichHitCurAnim *anim = obj_a;
    anim->input_mode_2d8c = (s16)val_b;
    return val_b;
}

s32 Actor_ProcessStep_049(void *obj_a) {
    MichHitTaskCtx *task = obj_a;
    s32 actor_addr = task->actor_addr;
    s32 countdown = task->countdown;
    s32 render_obj = Actor_GetOrSetField_049(actor_hit_decode_ptr(actor_addr));

    Render_ProcessStep_182(render_obj, 0x131, 0);
    while (countdown >= 0) {
        while (g_ActorBuffer_001 != 0) {
            Core_ProcessStep_088(task, 0, 0, 0);
        }
        Core_ProcessStep_088(task, 0, 0, 0);
        countdown--;
    }

    render_obj = Actor_GetOrSetField_049(actor_hit_decode_ptr(actor_addr));
    Render_ProcessStep_182(render_obj, 0x131, 1);
    Actor_GetOrSetField_044(actor_hit_decode_ptr(actor_addr), 0);
    Core_ProcessStep_087(task);
    return 0;
}

s32 Actor_ProcessStep_050(void *obj_a) {
    MichHitActor *self = obj_a;
    s32 state = self->ai_state;

    if (state == 0 || state == 2) {
        Actor_UpdateHelper_019(self, 0);
        return 0;
    }
    if (state == 1) {
        Actor_ProcessStep_055(self);
        Actor_UpdateHelper_019(self, 1);
        return 0;
    }
    if (state == 8) {
        return 0;
    }

    while ((self->flags_d48 >> ACTOR_HIT_FLAGS_D48_TOP5_SH) == 0) {
        f32 anim_pos[4];
        f32 anim_rot[4];
        s32 idx;

        anim_pos[0] = self->pos[0];
        anim_pos[1] = self->pos[1];
        anim_pos[2] = self->pos[2];
        anim_pos[3] = 1.0f;
        anim_rot[0] = 0.0f;
        anim_rot[1] = 0.0f;
        anim_rot[2] = 0.0f;
        anim_rot[3] = 1.0f;
        Core_GetOrSetField_037();
        Anim_ProcessStep_029(actor_hit_encode_ptr(self->anim_prefix),
                             actor_hit_encode_ptr(anim_pos),
                             actor_hit_encode_ptr(anim_rot), 1);
        Core_GetOrSetField_038();

        if ((self->flags_d48 >> ACTOR_HIT_FLAGS_D48_TOP5_SH) == 0) {
            break;
        }

        self->flags_d48 &= ACTOR_HIT_FLAGS_D48_CLR_TOP5;
        self->ai_state = 8;
        actor_hit_play_sfx_007(0xC, 0x23);
        for (idx = 0x24; idx <= 0x28; idx++) {
            Render_ProcessStep_121(actor_hit_encode_ptr(g_ActorWorldTable), idx, anim_pos,
                                   actor_hit_encode_ptr(anim_rot));
        }
        return 0;
    }

    return 0;
}

static void actor_hit_051_case4(MichHitActor *self, s16 zone_a, s16 zone_b) {
    static const f32 s_patrol_points[11][4] = {
        { 0.0f, 0.0f, 0.0f, 0.0f },
        { 0.0f, 0.0f, 0.0f, 0.0f },
        { 0.0f, 0.0f, 0.0f, 0.0f },
        { 20.0f, 20.0f, 40.0f, 40.0f },
        { 0.0f, 0.0f, 0.0f, 1.0f },
        { 290.0f, 0.0f, 1260.0f, 1.0f },
        { 318.0f, 0.0f, 1020.0f, 1.0f },
        { 470.0f, 0.0f, 810.0f, 1.0f },
        { 785.0f, 0.0f, 820.0f, 1.0f },
        { 970.0f, 0.0f, 1000.0f, 1.0f },
        { 950.0f, 0.0f, 1280.0f, 1.0f }
    };
    static const s32 s_wp_ids[5] = { 15, 16, 17, 37, 38 };
    MichHitWorld *world = actor_hit_decode_ptr((s32)self->world_addr);
    u32 *anim_pair = actor_hit_decode_ptr((s32)world->anim_pair_addr);
    MichHitMeta *meta = actor_hit_decode_ptr((s32)self->meta_addr);

    if (Render_GetOrSetField_033(self) == 0xA) {
        actor_hit_play_sfx_009(0x5D, 0, zone_a, zone_b);
    }

    switch (self->sub_state) {
    case 0:
        self->alerted_flag = 0;
        self->sub_state = 1;
        self->timer = rand() % 0x12C;
        Actor_GetOrSetField_009();
        break;

    case 1:
        Actor_ProcessStep_057(actor_hit_encode_ptr(self), 1000.0f);
        self->cur_anim_addr = anim_pair[1];
        if (self->alerted_flag == 0) {
            Actor_GetOrSetField_009();
            break;
        }
        if (Actor_GetOrSetField_035(actor_hit_decode_ptr((s32)self->cur_anim_addr)) == -1) {
            self->sub_state = 2;
            Actor_GetOrSetField_009();
            break;
        }
        if (self->timer-- > 0) {
            Actor_GetOrSetField_009();
            break;
        }
        {
            s32 active_id = Actor_GetOrSetField_057(g_VtableBuffer_001);
            s32 idx;
            for (idx = 0; idx < 5; idx++) {
                if (active_id == s_wp_ids[idx]) {
                    break;
                }
            }
            if (idx >= 2) {
                s32 r = rand() & 3;
                if (r == 0 || r == 1) {
                    idx = 5;
                }
            }
            self->alerted_flag = idx + 5;
            self->sub_state = 3;
            Actor_ProcessStep_063(self);
            Actor_GetOrSetField_009();
        }
        break;

    case 2: {
        f32 target[3];
        f32 yaw_to;
        Audio_GetOrSetField_043(actor_hit_decode_ptr((s32)self->cur_anim_addr), target);
        yaw_to = atan2f(target[0] - self->pos[0], target[2] - self->pos[2]);
        if (actor_hit_steer_toward(self, yaw_to)) {
            self->sub_state = 4;
            self->slot_1418 = 0;
        }
        (void)meta;
        break;
    }

    case 3: {
        s32 wp = self->alerted_flag;
        f32 yaw_to = atan2f(s_patrol_points[wp][0] - self->pos[0],
                            s_patrol_points[wp][2] - self->pos[2]);
        if (actor_hit_steer_toward(self, yaw_to)) {
            if (wp != 10) {
                self->sub_state = 4;
                self->slot_1418 = 1;
            } else {
                self->sub_state = 0;
                Actor_ProcessStep_065(self);
                Actor_GetOrSetField_009();
            }
        } else if (wp != 10) {
            Actor_ProcessStep_065(self);
            self->sub_state = 0;
            Actor_GetOrSetField_009();
        } else {
            self->sub_state = 0;
            Actor_ProcessStep_065(self);
            Actor_GetOrSetField_009();
        }
        break;
    }

    default:
        Actor_GetOrSetField_009();
        break;
    }
}

static void actor_hit_051_case6(MichHitActor *self, s16 zone_a, s16 zone_b) {
    if (Actor_UpdateHelper_025(actor_hit_encode_ptr(self)) != 0) {
        Actor_ProcessStep_061(self);
        self->ai_state = 4;
    }

    Actor_GetOrSetField_009();

    switch (self->slot_1418) {
    case 0:
        if (Render_GetOrSetField_033(self) == 0x63) {
            f32 target[3];
            f32 yaw_to;
            Audio_GetOrSetField_043(actor_hit_decode_ptr((s32)self->cur_anim_addr), target);
            yaw_to = atan2f(target[0] - self->pos[0], target[2] - self->pos[2]);
            (void)(fabs((f64)(self->yaw - yaw_to)) < ACTOR_HIT_RAD_20_DEG);
        }
        break;

    case 1:
        if (Render_GetOrSetField_033(self) == 0x5F) {
            actor_hit_play_sfx_009(0x5D, 1, zone_a, zone_b);
        }
        if (Render_GetOrSetField_033(self) == 0x63) {
            f32 target[3];
            f32 dx;
            f32 dz;
            f32 yaw_to;
            Audio_GetOrSetField_043(actor_hit_decode_ptr((s32)self->cur_anim_addr), target);
            dx = target[0] - self->pos[0];
            dz = target[2] - self->pos[2];
            yaw_to = atan2f(dx, dz);
            if (fabs((f64)(self->yaw - yaw_to)) < ACTOR_HIT_RAD_10_DEG &&
                sqrtf((dz * dz) + (dx * dx)) < 400.0f) {
                Menu_ProcessStep_027(g_VtableBuffer_001, 5.0f);
            }
        }
        break;

    case 2: {
        static const f32 s_fx_pos[4] = { 950.0f, 0.0f, 1280.0f, 1.0f };
        static const f32 s_fx_rot[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
        s32 frame = Render_GetOrSetField_033(self);
        s32 model = (s32)self->model_addr;
        if (frame == 0x1B) {
            actor_hit_play_sfx_009(0x5D, 2, zone_a, zone_b);
        } else if (frame == 0xB) {
            actor_hit_play_sfx_009(0x5D, 3, zone_a, zone_b);
        }
        Render_UpdateHelper_041(actor_hit_encode_ptr(g_ActorWorldTable), 0x1E, model);
        Render_UpdateHelper_041(actor_hit_encode_ptr(g_ActorWorldTable), 0x1F, model);
        Render_UpdateHelper_041(actor_hit_encode_ptr(g_ActorWorldTable), 0x20, model);
        Render_UpdateHelper_041(actor_hit_encode_ptr(g_ActorWorldTable), 0x21, model);
        if (self->slot_1408 == 0) {
            f32 local_pos[4];
            f32 local_rot[4];
            Actor_GetOrSetField_044(self, 1);
            Core_UpdateHelper_039(); /* task callback Actor_ProcessStep_049 */
            local_pos[0] = s_fx_pos[0];
            local_pos[1] = s_fx_pos[1];
            local_pos[2] = s_fx_pos[2];
            local_pos[3] = s_fx_pos[3];
            local_rot[0] = s_fx_rot[0];
            local_rot[1] = s_fx_rot[1];
            local_rot[2] = s_fx_rot[2];
            local_rot[3] = s_fx_rot[3];
            Render_ProcessStep_121(actor_hit_encode_ptr(g_ActorWorldTable), 0x1E,
                                   local_pos, actor_hit_encode_ptr(local_rot));
        }
        break;
    }

    default:
        break;
    }
}

static void actor_hit_051_case8(MichHitActor *self, s16 zone_a, s16 zone_b) {
    s32 frame = Render_GetOrSetField_033(self);
    if (frame == 0x14C) {
        actor_hit_play_sfx_009(0x5D, 8, zone_a, zone_b);
    } else if (frame == 0x127 || frame == 0xE5 || frame == 0xCD || frame == 0xB4 ||
               frame == 0x99 || frame == 0x85 || frame == 0x6C || frame == 0x56 ||
               frame == 0x3C) {
        actor_hit_play_sfx_009(0x5D, 5 + (rand() % 3), zone_a, zone_b);
    } else if (frame == 0x12) {
        actor_hit_play_sfx_009(0x5D, 4, zone_a, zone_b);
    }
}

s32 Actor_ProcessStep_051(void *obj_a) {
    MichHitActor *self = obj_a;
    f32 probe_pos[3];
    s16 zone_a = 0;
    s16 zone_b = 0;

    if (self->model_addr != 0) {
        MichHitModel *model = actor_hit_decode_ptr((s32)self->model_addr);
        probe_pos[0] = model->pos[0];
        probe_pos[1] = model->pos[1];
        probe_pos[2] = model->pos[2];
    } else {
        probe_pos[0] = self->pos[0];
        probe_pos[1] = self->pos[1];
        probe_pos[2] = self->pos[2];
    }

    Core_GetOrSetField_037();
    Actor_TrigCalc_001(0x3FFF, actor_hit_encode_ptr(probe_pos),
                       actor_hit_encode_ptr(&zone_a),
                       actor_hit_encode_ptr(&zone_b), 7, 100.0f, 1000.0f);
    Core_GetOrSetField_038();

    switch (self->ai_state) {
    case 0:
    case 2:
        Actor_UpdateHelper_019(self, 0);
        return 0;

    case 1:
        Actor_ProcessStep_055(self);
        Actor_UpdateHelper_019(self, 1);
        return 0;

    case 3: {
        MichHitWorld *world = actor_hit_decode_ptr((s32)self->world_addr);
        MichFlagBitset *bitset = actor_hit_decode_ptr((s32)world->bitset_addr);
        Actor_GetOrSetField_009();
        if (FlagBitset_TestBit(bitset, 0x384) != 0) {
            FlagBitset_ClearBit(bitset, 0x64);
            self->ai_state = 4;
        }
        {
            s32 handle = Render_UpdateHelper_034(actor_hit_encode_ptr(self));
            self->model_addr = Camera_ProcessStep_005(actor_hit_decode_ptr(handle),
                                                      (s32)ACTOR_HIT_TAG_SHOA);
        }
        break;
    }

    case 4:
        actor_hit_051_case4(self, zone_a, zone_b);
        break;

    case 5:
        Actor_GetOrSetField_009();
        break;

    case 6:
        actor_hit_051_case6(self, zone_a, zone_b);
        break;

    case 7:
        break;

    case 8:
        actor_hit_051_case8(self, zone_a, zone_b);
        break;

    case 9:
        self->ai_state = 4;
        break;

    default:
        break;
    }

    Render_UpdateHelper_035(self);

    {
        MichHitModel *model = actor_hit_decode_ptr((s32)self->model_addr);
        f32 anim_pos[4];
        f32 anim_rot[4];
        MichHitWorld *world = actor_hit_decode_ptr((s32)self->world_addr);

        anim_pos[0] = model->pos[0];
        anim_pos[1] = model->pos[1];
        anim_pos[2] = model->pos[2];
        anim_pos[3] = 1.0f;
        anim_rot[0] = 0.0f;
        anim_rot[1] = 0.0f;
        anim_rot[2] = 0.0f;
        anim_rot[3] = 1.0f;
        Core_GetOrSetField_037();
        Anim_ProcessStep_029(actor_hit_encode_ptr(self->anim_prefix),
                             actor_hit_encode_ptr(anim_pos),
                             actor_hit_encode_ptr(anim_rot), 1);
        Core_GetOrSetField_038();

        if (Actor_GetOrSetField_052(world->slot_2528, 1) == 8 &&
            (self->flags_d48 >> ACTOR_HIT_FLAGS_D48_TOP5_SH) != 0) {
            s32 handle;
            Actor_ProcessStep_066(self);

            handle = Render_UpdateHelper_034(actor_hit_encode_ptr(self));
            self->model_addr = Camera_ProcessStep_005(actor_hit_decode_ptr(handle),
                                                      (s32)ACTOR_HIT_TAG_HITOC);
            Render_UpdateHelper_043(actor_hit_encode_ptr(g_ActorWorldTable),
                                    (s32)self->model_addr);

            handle = Render_UpdateHelper_034(actor_hit_encode_ptr(self));
            self->model_addr = Camera_ProcessStep_005(actor_hit_decode_ptr(handle),
                                                      (s32)ACTOR_HIT_TAG_NECKM);
            Render_UpdateHelper_043(actor_hit_encode_ptr(g_ActorWorldTable),
                                    (s32)self->model_addr);
            Render_GetOrSetField_044((s32)self->model_addr);

            handle = Render_UpdateHelper_034(actor_hit_encode_ptr(self));
            self->model_addr = Camera_ProcessStep_005(actor_hit_decode_ptr(handle),
                                                      (s32)ACTOR_HIT_TAG_RLEGB);
            Render_UpdateHelper_044(actor_hit_encode_ptr(g_ActorWorldTable),
                                    (s32)self->model_addr);
            Render_GetOrSetField_044((s32)self->model_addr);
            Render_GetOrSetField_044((s32)self->model_addr);

            actor_hit_play_sfx_009(0x5D, 9, zone_a, zone_b);
        }

        self->flags_d48 &= ACTOR_HIT_FLAGS_D48_CLR_TOP5;
    }

    return 0;
}

s32 Actor_GetOrSetField_057(void *obj_a) {
    MichHitVtableObj *obj = obj_a;
    return obj->now_pos_38;
}
