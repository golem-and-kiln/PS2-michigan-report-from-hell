/* Actor ground/wall collision steering, jump arcs, and multi-stage hit reactions. */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "sdk/ee_sdk.h"
#include "game_protos.h"
#include "actor/collision_step.h"

static void *actor_col_decode_ptr(s32 addr) {
    u64 wide = (u64)(u32)addr;
    void *ptr = NULL;
    memcpy(&ptr, &wide, sizeof(ptr));
    return ptr;
}

static s32 actor_col_encode_ptr(const void *ptr) {
    u32 raw = 0;
    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)raw;
}

static s32 actor_col_query_anim_step(MichColActor *self) {
    MichResourceHandle *res = actor_col_decode_ptr(Actor_GetOrSetField_037(actor_col_encode_ptr(self)));
    u32 slot_val = ResourceHandle_GetSlotValue(res, 0);
    return Actor_GetOrSetField_036(actor_col_decode_ptr((s32)slot_val));
}

static void actor_col_play_sfx_009(s32 bank, s32 sfx_id, s16 zone_a, s16 zone_b) {
    MichRectConfig req;
    ViewportRect_InitDefault(&req);
    req.origin_x = bank;
    req.origin_y = sfx_id;
    Audio_ProcessStep_009(actor_col_encode_ptr(&req), zone_a, zone_b);
}

static void actor_col_play_sfx_007(s32 bank, s32 sfx_id) {
    MichRectConfig req;
    ViewportRect_InitDefault(&req);
    req.origin_x = bank;
    req.origin_y = sfx_id;
    Audio_ProcessStep_007(actor_col_encode_ptr(&req));
}

static f32 actor_col_wrap_angle(f32 angle) {
    if (angle < -ACTOR_COL_PI) {
        angle += ACTOR_COL_TWO_PI;
    } else if (angle > ACTOR_COL_PI) {
        angle -= ACTOR_COL_TWO_PI;
    }
    return angle;
}

static f32 actor_col_turn_rate_step(f32 current, f32 target, f32 inv_divisor) {
    f32 diff = target - current;
    if (diff > ACTOR_COL_PI) {
        target += ACTOR_COL_TWO_PI;
    } else if (diff < -ACTOR_COL_PI) {
        current -= ACTOR_COL_TWO_PI;
    }
    return actor_col_wrap_angle(current + (target - current) * inv_divisor);
}

static void actor_col_005_case5(MichColActor *self, s16 zone_a, s16 zone_b) {
    MichColWorld *world = actor_col_decode_ptr((s32)self->world_addr);
    u32 *anim_pair = actor_col_decode_ptr((s32)world->anim_pair_addr);

    switch (self->sub_state) {
    case 0:
        self->move_speed = 4.0f;
        (void)actor_col_query_anim_step(self);
        self->scale_d50[0] = 100.0f;
        self->scale_d50[1] = 90.0f;
        self->scale_d50[2] = 100.0f;
        Actor_TrigCalc_016(self, 1);
        if (Actor_ProcessStep_060(self) != 0) {
            Actor_ProcessStep_064(self);
            self->sub_state = 1;
            self->timer = 0;
        } else {
            Audio_GetOrSetField_043(actor_col_decode_ptr((s32)anim_pair[0]), self->goal_pos);
            self->scale_d50[0] = 30.0f;
            self->scale_d50[1] = 60.0f;
            self->scale_d50[2] = 30.0f;
        }
        break;

    case 1: {
        s32 step;
        f32 target_yaw;
        f32 step_pos[3];
        f32 dx;
        f32 dy;
        f32 dz;

        self->move_speed = 4.0f;
        if (self->timer++ < 0x97) {
            step = actor_col_query_anim_step(self);
            if (step == 0x12 || step == 9) {
                s32 r = rand() & 3;
                actor_col_play_sfx_009(0x69, r + 3, zone_a, zone_b);
            }
            self->scale_d50[0] = 30.0f;
            self->scale_d50[1] = 60.0f;
            self->scale_d50[2] = 30.0f;
            if (Actor_ProcessStep_060(self) == 0) {
                Audio_GetOrSetField_043(actor_col_decode_ptr((s32)anim_pair[0]), self->goal_pos);
            }
            target_yaw = atan2f(self->goal_pos[0] - self->pos[0],
                                self->goal_pos[2] - self->pos[2]);
            self->yaw = actor_col_turn_rate_step(self->yaw, target_yaw, 0.1f);
            Actor_UpdateHelper_018(self, 0.0f, self->yaw, 0.0f);
            step_pos[0] = self->pos[0] + self->move_speed * sinf(self->yaw);
            step_pos[1] = self->pos[1];
            step_pos[2] = self->pos[2] + self->move_speed * cosf(self->yaw);
            Actor_UpdateHelper_017(actor_col_encode_ptr(self), actor_col_encode_ptr(step_pos));
            Audio_GetOrSetField_043(actor_col_decode_ptr((s32)anim_pair[0]), step_pos);
            dx = step_pos[0] - self->pos[0];
            dy = step_pos[1] - self->pos[1];
            dz = step_pos[2] - self->pos[2];
            if (sqrtf((dz * dz) + (dx * dx) + (dy * dy)) < 100.0f) {
                MichFlagBitset *bitset = actor_col_decode_ptr((s32)world->bitset_addr);
                if (Actor_UpdateHelper_035(actor_col_encode_ptr(bitset)) == 0) {
                    self->ai_state = 6;
                    self->anim_state = 5;
                    Render_ProcessStep_114(actor_col_encode_ptr(self), self->anim_state);
                }
            }
            if (self->col_hit_142c != 0) {
                self->timer++;
                if (self->timer >= 0x12D) {
                    self->scale_d50[0] = 0.0f;
                    self->scale_d50[1] = 0.0f;
                    self->scale_d50[2] = 0.0f;
                }
            } else {
                self->timer = 0;
                self->scale_d50[0] = 30.0f;
                self->scale_d50[1] = 60.0f;
                self->scale_d50[2] = 30.0f;
            }
        } else if (Actor_ProcessStep_060(self) != 0) {
            Actor_ProcessStep_064(self);
            self->sub_state = 0;
            self->timer = 0;
        } else {
            Actor_ProcessStep_064(self);
            self->sub_state = 0;
            self->timer = 0;
        }
        break;
    }

    case 2:
        self->move_speed = 0.0f;
        if (self->col_hit_142c != 0 && Actor_ProcessStep_060(self) != 0) {
            Actor_TrigCalc_016(self, 1);
        } else {
            Actor_ProcessStep_064(self);
            self->sub_state = 0;
            self->timer = 0;
            Actor_ProcessStep_064(self);
            self->sub_state = 1;
            self->timer = 0;
        }
        break;

    default:
        break;
    }
}

static void actor_col_005_case7(MichColActor *self, s16 zone_a, s16 zone_b) {
    s32 step = actor_col_query_anim_step(self);
    s32 model_id;

    if (step == 0x12) {
        Audio_GetOrSetField_056(actor_col_decode_ptr((s32)self->cur_anim_addr), 0xC);
        if (Actor_GetOrSetField_035(actor_col_decode_ptr((s32)self->cur_anim_addr)) >= 6) {
            Audio_GetOrSetField_056(actor_col_decode_ptr((s32)self->cur_anim_addr), 0xC);
        }
        model_id = Render_UpdateHelper_034((s32)self->cur_anim_addr);
        if (model_id != 0) {
            (void)rand();
            Render_UpdateHelper_042(actor_col_encode_ptr(g_ActorWorldTable), model_id);
        }
    } else if (step == 0xA) {
        actor_col_play_sfx_009(0x5B, (rand() & 3) + 0xC, zone_a, zone_b);
    }

    self->timer++;
    if ((self->timer % 0x5A) == 0) {
        s32 head_id = Render_UpdateHelper_034((s32)self->cur_anim_addr);
        if (head_id != 0) {
            MichColModel *head = actor_col_decode_ptr(head_id);
            f32 drop_pos[3];
            Audio_GetOrSetField_044(actor_col_decode_ptr((s32)self->cur_anim_addr), drop_pos);
            drop_pos[0] = head->pos[0];
            drop_pos[1] += 5.0f;
            drop_pos[2] = head->pos[2];
            Render_ProcessStep_125(actor_col_encode_ptr(g_ActorWorldTable), drop_pos);
        }
    }

    Actor_TrigCalc_017(self);
    if (Actor_UpdateHelper_025(actor_col_encode_ptr(self)) != 0) {
        self->anim_state = 4;
        Render_ProcessStep_114(actor_col_encode_ptr(self), self->anim_state);
        Actor_ProcessStep_057(actor_col_encode_ptr(self), 300.0f);
        Actor_ProcessStep_064(self);
        self->sub_state = 0;
        self->timer = (rand() % 0x3C) * 2 + 0x78;
    }
}

static void actor_col_005_case9(MichColActor *self) {
    f32 next_pos[3];
    f32 vel_arg[4];
    f32 pos_arg[4];
    f32 rot_arg[4];
    MichColHitInfo *hit;

    self->scale_d50[0] = 50.0f;
    self->scale_d50[1] = 30.0f;
    self->scale_d50[2] = 50.0f;

    next_pos[0] = self->pos[0] + self->vel[0];
    next_pos[1] = self->pos[1] + self->vel[1];
    next_pos[2] = self->pos[2] + self->vel[2];

    self->vel[0] *= 0.8f;
    self->vel[2] *= 0.8f;
    self->vel[1] -= 1.0f;

    if (next_pos[1] < self->base_y) {
        Actor_UpdateHelper_017(actor_col_encode_ptr(self), actor_col_encode_ptr(next_pos));
        return;
    }

    vel_arg[0] = self->vel[0];
    vel_arg[1] = self->vel[1];
    vel_arg[2] = self->vel[2];
    vel_arg[3] = 1.0f;
    pos_arg[0] = self->pos[0];
    pos_arg[1] = self->pos[1];
    pos_arg[2] = self->pos[2];
    pos_arg[3] = 17.0f;
    rot_arg[0] = 1.0f;
    rot_arg[1] = self->yaw;
    rot_arg[2] = 1.0f;
    rot_arg[3] = 1.0f;

    self->scale_d50[0] = 60.0f;
    self->scale_d50[1] = 30.0f;
    self->scale_d50[2] = 60.0f;

    hit = actor_col_decode_ptr(Render_ProcessStep_177(
        (s32)self->world_sub_dbc,
        actor_col_encode_ptr(vel_arg),
        actor_col_encode_ptr(pos_arg),
        actor_col_encode_ptr(rot_arg),
        actor_col_encode_ptr(self->anim_prefix)));

    if (hit != NULL && hit->tag_2c == 0xD &&
        ((hit->flags_28 >> ACTOR_COL_HIT_SURF_SHIFT) & ACTOR_COL_HIT_SURF_MASK) ==
            ACTOR_COL_HIT_SURF_WATER) {
        self->ai_state = 8;
        self->audio_req2.origin_x = 0x42;
        self->audio_req2.origin_y = 0x59;
        Audio_ProcessStep_007(actor_col_encode_ptr(&self->audio_req2));
        Render_ProcessStep_127(actor_col_encode_ptr(g_ActorWorldTable), (s32)self->model_addr);
        self->anim_state = 0xA;
        Render_ProcessStep_115(actor_col_encode_ptr(self), self->anim_state, 0, 0);
        return;
    }

    self->scale_d50[0] = 50.0f;
    self->scale_d50[1] = 30.0f;
    self->scale_d50[2] = 50.0f;
    next_pos[1] = self->base_y;
    self->ai_state = 4;
    Actor_UpdateHelper_017(actor_col_encode_ptr(self), actor_col_encode_ptr(next_pos));
}

s32 Actor_TrigCalc_005(void *obj_a) {
    MichColActor *self = obj_a;
    f32 probe_pos[3];
    s16 zone_a = 0;
    s16 zone_b = 0;

    probe_pos[0] = self->pos[0];
    probe_pos[1] = self->pos[1];
    probe_pos[2] = self->pos[2];

    Core_GetOrSetField_037();
    Actor_TrigCalc_001(0x3FFF, actor_col_encode_ptr(probe_pos),
                       actor_col_encode_ptr(&zone_a),
                       actor_col_encode_ptr(&zone_b), 7, 100.0f, 1000.0f);
    Core_GetOrSetField_038();

    switch (self->ai_state) {
    case 0:
        Actor_UpdateHelper_019(self, 0);
        return 0;

    case 1: {
        s32 handle;
        self->timer = 1;
        Actor_ProcessStep_055(self);
        handle = Render_UpdateHelper_034(actor_col_encode_ptr(self));
        self->model_addr = Camera_ProcessStep_005(actor_col_decode_ptr(handle),
                                                  (s32)ACTOR_COL_TAG_AGOG);
        self->audio_req.origin_x = 0x5B;
        self->audio_req.origin_y = 0;
        Audio_ProcessStep_007(actor_col_encode_ptr(&self->audio_req));
        return 0;
    }

    case 2:
        Audio_UpdateHelper_005(actor_col_encode_ptr(&self->audio_req2));
        Actor_UpdateHelper_019(self, 0);
        return 0;

    case 3:
        Audio_ProcessStep_010(actor_col_encode_ptr(&self->audio_req), zone_a, zone_b);
        self->scale_d50[0] = 25.0f;
        self->scale_d50[1] = 30.0f;
        self->scale_d50[2] = 50.0f;
        self->slot_1408 = 0;
        if (self->timer-- == 0) {
            Audio_UpdateHelper_005(actor_col_encode_ptr(&self->audio_req));
            Actor_UpdateHelper_019(self, 1);
            self->ai_state = 4;
        }
        break;

    case 4: {
        MichColWorld *world = actor_col_decode_ptr((s32)self->world_addr);
        u32 *anim_pair = actor_col_decode_ptr((s32)world->anim_pair_addr);
        self->cur_anim_addr = anim_pair[0];
        self->alerted_flag = 1;
        Actor_ProcessStep_064(self);
        self->sub_state = 0;
        self->timer = 2;
        break;
    }

    case 5:
        actor_col_005_case5(self, zone_a, zone_b);
        break;

    case 6: {
        s32 step = actor_col_query_anim_step(self);
        if (step == 0xA || step == 0) {
            actor_col_play_sfx_009(0x5B, 0x21, zone_a, zone_b);
        }
        if (Actor_UpdateHelper_025(actor_col_encode_ptr(self)) != 0) {
            void *cur_anim = actor_col_decode_ptr((s32)self->cur_anim_addr);
            if (Actor_GetOrSetField_035(cur_anim) < 0) {
                Audio_ProcessStep_054(cur_anim);
            }
            self->anim_state = 3;
            Render_ProcessStep_114(actor_col_encode_ptr(self), self->anim_state);
            self->ai_state = 7;
            (void)Actor_GetOrSetField_035(cur_anim);
        }
        break;
    }

    case 7:
        actor_col_005_case7(self, zone_a, zone_b);
        break;

    case 8: {
        MichColWorld *world = actor_col_decode_ptr((s32)self->world_addr);
        MichFlagBitset *bitset = actor_col_decode_ptr((s32)world->bitset_addr);
        if (FlagBitset_TestBit(bitset, 0xC) != 0) {
            f32 move_pos[3];
            Audio_ProcessStep_010(actor_col_encode_ptr(&self->audio_req2), 0, 0);
            Audio_UpdateHelper_005(actor_col_encode_ptr(&self->audio_req2));
            self->pos[1] = 1000000.0f;
            self->prev_pos[0] = self->pos[0];
            self->prev_pos[1] = self->pos[1];
            self->prev_pos[2] = self->pos[2];
            move_pos[0] = self->pos[0];
            move_pos[1] = self->pos[1];
            move_pos[2] = self->pos[2];
            Actor_UpdateHelper_017(actor_col_encode_ptr(self), actor_col_encode_ptr(move_pos));
        }
        break;
    }

    case 9:
        actor_col_005_case9(self);
        break;

    default:
        break;
    }

    {
        f32 anim_pos[4];
        f32 anim_rot[4];
        MichColMeta *meta = actor_col_decode_ptr((s32)self->meta_addr);
        f32 shadow_scale = 0.0f;

        anim_pos[0] = self->pos[0];
        anim_pos[1] = self->pos[1];
        anim_pos[2] = self->pos[2];
        anim_pos[3] = 1.0f;
        anim_rot[0] = 0.0f;
        anim_rot[1] = 0.0f;
        anim_rot[2] = 0.0f;
        anim_rot[3] = 1.0f;

        Core_GetOrSetField_037();
        Anim_ProcessStep_029(actor_col_encode_ptr(self->anim_prefix),
                             actor_col_encode_ptr(anim_pos),
                             actor_col_encode_ptr(anim_rot), 1);
        Core_GetOrSetField_038();

        memcpy(&shadow_scale, &g_ActorTable_001[meta->type_id], sizeof(shadow_scale));
        (void)shadow_scale;
        Actor_GetOrSetField_009();

        Core_GetOrSetField_008(self->shadow_dcc, self->pos[0], self->pos[1] + 100.0f,
                               self->pos[2], self->yaw, self->move_speed);
        Render_UpdateHelper_035(self);

        if (self->ai_state != 8) {
            Actor_Vu0Transform_001(self);
        }
        if ((self->flags_d48 >> ACTOR_COL_FLAGS_D48_TOP5_SH) != 0) {
            self->flags_d48 &= ACTOR_COL_FLAGS_D48_CLR_TOP5;
            Actor_ProcessStep_057(actor_col_encode_ptr(self), 2000.0f);
            Actor_ProcessStep_064(self);
        }
    }

    return 0;
}

s32 Actor_TrigCalc_006(void *obj_a) {
    MichColTaskCtx *task = obj_a;
    void *actor = actor_col_decode_ptr(task->actor_addr);
    MichColWorld *world = actor_col_decode_ptr(Actor_GetOrSetField_041(actor));
    u32 *anim_pair = actor_col_decode_ptr((s32)world->anim_pair_addr);
    void *target_a = actor_col_decode_ptr((s32)anim_pair[1]);
    void *target_b = actor_col_decode_ptr((s32)anim_pair[4]);
    MichColModel *model = actor_col_decode_ptr(
        Render_ProcessStep_051(actor_col_decode_ptr(Actor_GetOrSetField_037(actor_col_encode_ptr(target_a))),
                               (s32)ACTOR_COL_TAG_MIKEOYA));
    s32 frame = 0;
    f32 fx_pos[3];
    f32 cur_pos[3];
    f32 zero_rot[3];
    f32 vel_y = 8.0f;
    f32 step_xz;

    while (frame < 0x1C) {
        while (g_ActorBuffer_001 != 0) {
            Core_ProcessStep_088(task, 0, 0, 0);
        }
        Core_ProcessStep_088(task, 0, 0, 0);
        frame++;
    }

    fx_pos[0] = model->pos[0];
    fx_pos[1] = model->pos[1];
    fx_pos[2] = model->pos[2];
    Actor_GetOrSetField_040(target_b, 1);
    Audio_UpdateHelper_033(target_b, fx_pos[0], fx_pos[1], fx_pos[2]);
    Actor_GetOrSetField_031(actor, cur_pos);

    {
        f32 dx = fx_pos[0] - cur_pos[0];
        f32 dy = fx_pos[1] - cur_pos[1];
        f32 dz = fx_pos[2] - cur_pos[2];
        step_xz = sqrtf((dx * dx) + (dy * dy) + (dz * dz)) / 22.0f;
    }

    while (fx_pos[1] > 0.0f) {
        f32 yaw;
        f32 dist;

        Audio_GetOrSetField_043(target_b, fx_pos);
        yaw = atan2f(cur_pos[0] - fx_pos[0], cur_pos[2] - fx_pos[2]);
        fx_pos[0] += step_xz * sinf(yaw);
        fx_pos[1] += vel_y;
        vel_y -= 1.0f;
        fx_pos[2] += step_xz * cosf(yaw);
        Audio_UpdateHelper_033(target_b, fx_pos[0], fx_pos[1], fx_pos[2]);

        Actor_GetOrSetField_031(actor, cur_pos);
        {
            f32 dx = cur_pos[0] - fx_pos[0];
            f32 dy = cur_pos[1] - fx_pos[1];
            f32 dz = cur_pos[2] - fx_pos[2];
            dist = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
        }

        if (dist < 100.0f) {
            u32 old_hits = g_ActorGpState_004;
            g_ActorGpState_004 = old_hits + 1U;
            if ((s32)old_hits >= 4) {
                Actor_GetOrSetField_029(actor, 8);
                Actor_GetOrSetField_039(actor, 1);
                g_ActorGpState_004 = 0U;
            }
            actor_col_play_sfx_007(0x67, 0xA);
            break;
        }

        while (g_ActorBuffer_001 != 0) {
            Core_ProcessStep_088(task, 0, 0, 0);
        }
        Core_ProcessStep_088(task, 0, 0, 0);
        Audio_GetOrSetField_043(target_b, fx_pos);
    }

    if (fx_pos[1] < 0.0f) {
        actor_col_play_sfx_007(0x67, 0xB);
    }

    Actor_GetOrSetField_040(target_b, 0);
    if ((s32)g_ActorGpState_004 < 4) {
        zero_rot[0] = 0.0f;
        zero_rot[1] = 0.0f;
        zero_rot[2] = 0.0f;
        Render_ProcessStep_120(actor_col_encode_ptr(g_ActorWorldTable), 0x1E, fx_pos, zero_rot);
        Render_ProcessStep_120(actor_col_encode_ptr(g_ActorWorldTable), 0x1F, fx_pos, zero_rot);
    }

    Core_ProcessStep_087(task);
    return 0;
}

void Actor_GetOrSetField_039(void *obj_a, s32 val_b) {
    MichColActor *self = obj_a;
    self->anim_state = val_b;
    Render_ProcessStep_114(actor_col_encode_ptr(self), self->anim_state);
}

s32 Actor_GetOrSetField_040(void *obj_a, s32 val_b) {
    MichColTargetObj *target = obj_a;
    target->interact_flag_313c = val_b;
    return val_b;
}

s32 Actor_GetOrSetField_041(void *obj_a) {
    MichColActor *self = obj_a;
    return (s32)self->world_addr;
}

static void actor_col_007_case4(MichColActor *self, s16 zone_a, s16 zone_b) {
    static const f32 s_wp_a[3] = { 171.0f, 0.0f, -891.0f };
    f32 target[3];
    f32 dx;
    f32 dy;
    f32 dz;
    f32 cur_pos[3];
    f32 yaw_to;
    f32 inv_move;

    Audio_GetOrSetField_043(actor_col_decode_ptr((s32)self->cur_anim_addr), target);
    dx = s_wp_a[0] - target[0];
    dy = s_wp_a[1] - target[1];
    dz = s_wp_a[2] - target[2];

    if (sqrtf((dx * dx) + (dy * dy) + (dz * dz)) < 500.0f) {
        self->ai_state = 5;
        self->alerted_flag = 1;
        Actor_ProcessStep_064(self);
        actor_col_play_sfx_009(0x67, 2, zone_a, zone_b);
        return;
    }

    yaw_to = atan2f(target[0] - self->pos[0], target[2] - self->pos[2]);
    self->yaw = actor_col_turn_rate_step(self->yaw, yaw_to, 1.0f / self->turn_rate);
    Actor_UpdateHelper_018(self, 0.0f, self->yaw, 0.0f);

    Actor_GetOrSetField_031(self, cur_pos);
    inv_move = 1.0f / self->move_speed;
    cur_pos[0] += (s_wp_a[0] - cur_pos[0]) * inv_move;
    cur_pos[1] += (s_wp_a[1] - cur_pos[1]) * inv_move;
    cur_pos[2] += (s_wp_a[2] - cur_pos[2]) * inv_move;
    Actor_ProcessStep_038(actor_col_encode_ptr(self), cur_pos[0], cur_pos[1], cur_pos[2]);

    dx = s_wp_a[0] - cur_pos[0];
    dy = s_wp_a[1] - cur_pos[1];
    dz = s_wp_a[2] - cur_pos[2];
    if (sqrtf((dx * dx) + (dy * dy) + (dz * dz)) > 100.0f) {
        s32 step;
        Actor_ProcessStep_062(self);
        step = actor_col_query_anim_step(self);
        if (step == 0x51) {
            actor_col_play_sfx_009(0x67, 1, zone_a, zone_b);
        } else if (step == 0x11) {
            actor_col_play_sfx_009(0x67, 3, zone_a, zone_b);
        }
    }
}

static void actor_col_007_case5(MichColActor *self, s16 zone_a, s16 zone_b) {
    static const f32 s_wp_a[3] = { 171.0f, 0.0f, -891.0f };
    f32 target[3];
    f32 dx;
    f32 dy;
    f32 dz;
    f32 yaw_to;
    f32 cur_pos[3];
    f32 inv_move;
    f32 dist;

    Audio_GetOrSetField_043(actor_col_decode_ptr((s32)self->cur_anim_addr), target);
    dx = s_wp_a[0] - target[0];
    dy = s_wp_a[1] - target[1];
    dz = s_wp_a[2] - target[2];

    if (sqrtf((dx * dx) + (dy * dy) + (dz * dz)) < 800.0f) {
        yaw_to = atan2f(target[0] - self->pos[0], target[2] - self->pos[2]);
        Actor_UpdateHelper_018(self, 0.0f, yaw_to, 0.0f);
        Actor_GetOrSetField_031(self, cur_pos);
        dx = target[0] - cur_pos[0];
        dy = target[1] - cur_pos[1];
        dz = target[2] - cur_pos[2];
        dist = sqrtf((dx * dx) + (dy * dy) + (dz * dz));

        inv_move = 1.0f / self->move_speed;
        cur_pos[0] += dx * inv_move;
        cur_pos[1] += dy * inv_move;
        cur_pos[2] += dz * inv_move;
        if (cur_pos[0] > 300.0f) {
            cur_pos[0] = 300.0f;
        }
        Actor_ProcessStep_038(actor_col_encode_ptr(self), cur_pos[0], cur_pos[1], cur_pos[2]);

        if (dist < 200.0f) {
            if (actor_col_query_anim_step(self) >= 0x24) {
                actor_col_play_sfx_009(0x67, 5, zone_a, zone_b);
                Audio_ProcessStep_054(actor_col_decode_ptr((s32)self->cur_anim_addr));
                self->ai_state = 7;
            } else {
                actor_col_play_sfx_009(0x67, 5, zone_a, zone_b);
            }
        }
    } else {
        s32 step = actor_col_query_anim_step(self);
        if (step == 0x24) {
            actor_col_play_sfx_009(0x67, 5, zone_a, zone_b);
        } else if (Actor_UpdateHelper_025(actor_col_encode_ptr(self)) != 0) {
            self->ai_state = 4;
            Actor_ProcessStep_061(self);
        }
    }
}

static void actor_col_007_case8(MichColActor *self, s16 zone_a, s16 zone_b) {
    static const f32 s_wp_b[3] = { -470.0f, 0.0f, -533.0f };
    MichColWorld *world = actor_col_decode_ptr((s32)self->world_addr);
    MichFlagBitset *bitset = actor_col_decode_ptr((s32)world->bitset_addr);

    if (FlagBitset_TestBit(bitset, 0x54) != 0) {
        self->slot_1404 = 1;
        self->anim_state = 3;
        Render_ProcessStep_115(actor_col_encode_ptr(self), self->anim_state, 0, 0);
        FlagBitset_ClearBit(bitset, 0x54);
        Audio_UpdateHelper_005(actor_col_encode_ptr(&self->audio_req));
    }

    switch (self->slot_1404) {
    case 0: {
        f32 cur_pos[3];
        f32 dx;
        f32 dz;
        f32 yaw_to;
        s32 step;
        Actor_GetOrSetField_031(self, cur_pos);
        cur_pos[1] = -cur_pos[1];
        dx = 661.0f - cur_pos[0];
        dz = -563.0f - cur_pos[2];
        yaw_to = atan2f(dx, dz);
        Actor_UpdateHelper_018(self, 0.0f, yaw_to, 0.0f);
        Actor_GetOrSetField_031(self, cur_pos);
        cur_pos[0] += 0.2f * (661.0f - cur_pos[0]);
        cur_pos[1] += 0.2f * (-cur_pos[1]);
        cur_pos[2] += 0.2f * (-563.0f - cur_pos[2]);
        if (cur_pos[0] > 200.0f) {
            cur_pos[0] = 200.0f;
        }
        Actor_ProcessStep_038(actor_col_encode_ptr(self), cur_pos[0], cur_pos[1], cur_pos[2]);
        step = actor_col_query_anim_step(self);
        if (step == 0x51) {
            actor_col_play_sfx_009(0x67, 8, zone_a, zone_b);
        } else if (step == 0x11) {
            actor_col_play_sfx_009(0x67, 9, zone_a, zone_b);
        }
        break;
    }

    case 1: {
        f32 cur_pos[3];
        f32 dx;
        f32 dz;
        s32 step;
        s32 handle;
        Actor_GetOrSetField_031(self, cur_pos);
        dx = s_wp_b[0] - cur_pos[0];
        dz = s_wp_b[2] - cur_pos[2];
        step = actor_col_query_anim_step(self);
        if (step == 0x7D) {
            actor_col_play_sfx_009(0x67, 5, zone_a, zone_b);
        } else if (step == 0x34) {
            actor_col_play_sfx_009(0x67, 7, zone_a, zone_b);
        } else if (step == 0x24) {
            actor_col_play_sfx_009(0x67, 5, zone_a, zone_b);
        }

        if (sqrtf((dz * dz) + (dx * dx)) < 100.0f) {
            handle = Render_UpdateHelper_034(actor_col_encode_ptr(self));
            self->model_addr = Camera_ProcessStep_005(actor_col_decode_ptr(handle), (s32)ACTOR_COL_TAG_AGOUF);
            Render_UpdateHelper_041(actor_col_encode_ptr(g_ActorWorldTable), 0x24, (s32)self->model_addr);
            handle = Render_UpdateHelper_034(actor_col_encode_ptr(self));
            self->model_addr = Camera_ProcessStep_005(actor_col_decode_ptr(handle), (s32)ACTOR_COL_TAG_AGOUB);
            Render_UpdateHelper_041(actor_col_encode_ptr(g_ActorWorldTable), 0x25, (s32)self->model_addr);
            handle = Render_UpdateHelper_034(actor_col_encode_ptr(self));
            self->model_addr = Camera_ProcessStep_005(actor_col_decode_ptr(handle), (s32)ACTOR_COL_TAG_ARMD);
            Render_UpdateHelper_041(actor_col_encode_ptr(g_ActorWorldTable), 0x26, (s32)self->model_addr);
            handle = Render_UpdateHelper_034(actor_col_encode_ptr(self));
            self->model_addr = Camera_ProcessStep_005(actor_col_decode_ptr(handle), (s32)ACTOR_COL_TAG_LLEGC);
            Render_UpdateHelper_041(actor_col_encode_ptr(g_ActorWorldTable), 0x27, (s32)self->model_addr);
            handle = Render_UpdateHelper_034(actor_col_encode_ptr(self));
            self->model_addr = Camera_ProcessStep_005(actor_col_decode_ptr(handle), (s32)ACTOR_COL_TAG_RLEGF);
            Render_UpdateHelper_041(actor_col_encode_ptr(g_ActorWorldTable), 0x28, (s32)self->model_addr);

            self->slot_1404 = 2;
            self->sub_state = 0;
            actor_col_play_sfx_009(0x67, 6, zone_a, zone_b);
            self->audio_req.origin_x = 0x67;
            self->audio_req.origin_y = 0xC;
            Audio_ProcessStep_007(actor_col_encode_ptr(&self->audio_req));
        }

        {
            f32 yaw_to = atan2f(dx, dz);
            Actor_UpdateHelper_018(self, 0.0f, yaw_to, 0.0f);
            Actor_GetOrSetField_031(self, cur_pos);
            cur_pos[0] += ACTOR_COL_MIN_MOVE_DIST * (s_wp_b[0] - cur_pos[0]);
            cur_pos[1] += ACTOR_COL_MIN_MOVE_DIST * (s_wp_b[1] - cur_pos[1]);
            cur_pos[2] += ACTOR_COL_MIN_MOVE_DIST * (s_wp_b[2] - cur_pos[2]);
            Actor_ProcessStep_038(actor_col_encode_ptr(self), cur_pos[0], cur_pos[1], cur_pos[2]);
        }
        break;
    }

    case 2:
        if (self->sub_state++ == 0x96) {
            Audio_UpdateHelper_005(actor_col_encode_ptr(&self->audio_req));
        }
        break;

    default:
        break;
    }
}

s32 Actor_TrigCalc_007(void *obj_a) {
    MichColActor *self = obj_a;
    f32 probe_pos[3];
    s16 zone_a = 0;
    s16 zone_b = 0;

    probe_pos[0] = self->pos[0];
    probe_pos[1] = self->pos[1];
    probe_pos[2] = self->pos[2];

    Core_GetOrSetField_037();
    Actor_TrigCalc_001(0xFFF, actor_col_encode_ptr(probe_pos),
                       actor_col_encode_ptr(&zone_a),
                       actor_col_encode_ptr(&zone_b), 7, 100.0f, 1000.0f);
    Core_GetOrSetField_038();

    switch (self->ai_state) {
    case 0:
    case 2:
        Actor_UpdateHelper_019(self, 0);
        return 0;

    case 1:
        Actor_ProcessStep_055(self);
        g_ActorGpState_004 = 0U;
        self->timer = 1;
        return 0;

    case 3:
        if (self->timer-- == 0) {
            MichColWorld *world = actor_col_decode_ptr((s32)self->world_addr);
            u32 *anim_pair = actor_col_decode_ptr((s32)world->anim_pair_addr);
            self->cur_anim_addr = anim_pair[0];
            Actor_UpdateHelper_019(self, 1);
            self->ai_state = 4;
            self->slot_1404 = 0;
            self->move_speed = 100.0f;
            self->turn_rate = 5.0f;
            self->slot_1420 = 0;
        }
        break;

    case 4:
        actor_col_007_case4(self, zone_a, zone_b);
        break;

    case 5:
        actor_col_007_case5(self, zone_a, zone_b);
        break;

    case 6:
        (void)Actor_UpdateHelper_025(actor_col_encode_ptr(self));
        break;

    case 7:
        break;

    case 8:
        actor_col_007_case8(self, zone_a, zone_b);
        break;

    case 9:
        self->ai_state = 4;
        break;

    default:
        break;
    }

    Audio_ProcessStep_010(actor_col_encode_ptr(&self->audio_req), zone_a, zone_b);

    {
        f32 fwd_pos[4];
        f32 zero_rot[4];
        MichColWorld *world = actor_col_decode_ptr((s32)self->world_addr);
        MichFlagBitset *bitset = actor_col_decode_ptr((s32)world->bitset_addr);

        fwd_pos[0] = self->pos[0] + 100.0f * sinf(self->yaw);
        fwd_pos[1] = self->pos[1];
        fwd_pos[2] = self->pos[2] + 100.0f * cosf(self->yaw);
        fwd_pos[3] = 1.0f;
        self->anim_blend_d4c = (self->ai_state == 5) ? -16 : -1;

        zero_rot[0] = 0.0f;
        zero_rot[1] = 0.0f;
        zero_rot[2] = 0.0f;
        zero_rot[3] = 1.0f;

        Core_GetOrSetField_037();
        Anim_ProcessStep_029(actor_col_encode_ptr(self->anim_prefix),
                             actor_col_encode_ptr(fwd_pos),
                             actor_col_encode_ptr(zero_rot), 1);
        Core_GetOrSetField_038();

        Render_UpdateHelper_035(self);

        if (FlagBitset_TestBit(bitset, 0x53) != 0) {
            Actor_GetOrSetField_043(g_VtableBuffer_001, 0);
        }

        if ((self->flags_d48 >> ACTOR_COL_FLAGS_D48_TOP5_SH) != 0 &&
            self->ai_state != 6 && self->ai_state != 2 && self->ai_state != 8) {
            if (Actor_GetOrSetField_042(g_VtableBuffer_001) != 0) {
                Core_UpdateHelper_039(); /* task callback Actor_TrigCalc_006 */
            }
            self->flags_d48 &= ACTOR_COL_FLAGS_D48_CLR_TOP5;
        }
    }

    return 0;
}

s32 Actor_GetOrSetField_042(void *obj_a) {
    MichColVtableObj *obj = obj_a;
    return (((obj->flags_bc >> 7) & 3U) == 2U) ? 1 : 0;
}

void Actor_GetOrSetField_043(void *obj_a, s32 val_b) {
    MichColVtableObj *obj = obj_a;
    (void)val_b;
    obj->flags_bc = (obj->flags_bc & ACTOR_COL_VTABLE_MASK) | ACTOR_COL_VTABLE_FLAG_BIT8;
}
