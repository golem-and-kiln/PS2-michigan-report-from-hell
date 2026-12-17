/* Monster/entity motion state machine, navigation raycasts, and hit reactions. */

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
#include "actor/entity_motion.h"

static s32 em_pack_ptr(const void *ptr)
{
    u32 raw = 0U;

    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)raw;
}

static void *em_unpack_ptr(s32 raw_addr)
{
    u32 raw = (u32)raw_addr;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static f32 em_wrap_pi(f32 angle)
{
    if (angle > ACTOR_EM_PI_F) {
        angle -= ACTOR_EM_TWO_PI_F;
    } else if (angle < -ACTOR_EM_PI_F) {
        angle += ACTOR_EM_TWO_PI_F;
    }
    return angle;
}

static void em_play_spatial_se(s32 bank, s32 se_id, s16 area_hi, s16 area_lo)
{
    MichRectConfig rect;

    ViewportRect_InitDefault(&rect);
    rect.origin_x = bank;
    rect.origin_y = se_id;
    Audio_ProcessStep_009(em_pack_ptr(&rect), (s32)area_hi, (s32)area_lo);
}

static s32 em_raycast_dir(MichEntityMotionActor *self, f32 yaw_rad, f32 dist, s32 use_double)
{
    MichVec4 ray_dir;
    MichVec4 ray_origin;

    ray_origin.x = self->pos.x;
    ray_origin.y = self->pos.y + 30.0f;
    ray_origin.z = self->pos.z;
    ray_origin.w = 1.0f;

    if (use_double != 0) {
        ray_dir.x = (f32)((f64)sinf(yaw_rad) * (f64)dist);
        ray_dir.y = 0.0f;
        ray_dir.z = (f32)((f64)cosf(yaw_rad) * (f64)dist);
    } else {
        ray_dir.x = dist * sinf(yaw_rad);
        ray_dir.y = 0.0f;
        ray_dir.z = dist * cosf(yaw_rad);
    }
    ray_dir.w = 1.0f;

    return Render_ProcessStep_172(self->world_col_ctx, em_pack_ptr(&ray_dir), em_pack_ptr(&ray_origin));
}

static void em_step_forward(MichEntityMotionActor *self)
{
    MichVec3 step_pos;

    step_pos.x = self->pos.x + (self->move_speed * sinf(self->yaw));
    step_pos.y = self->pos.y;
    step_pos.z = self->pos.z + (self->move_speed * cosf(self->yaw));
    (void)Actor_UpdateHelper_017(em_pack_ptr(self), em_pack_ptr(&step_pos));
}

static void em_play_state5_anim_se(MichEntityMotionActor *self, s16 area_hi, s16 area_lo)
{
    s32 frame = Actor_GetOrSetField_036(
        em_unpack_ptr((s32)ResourceHandle_GetSlotValue(
            em_unpack_ptr(Actor_GetOrSetField_037(em_pack_ptr(self))), 0)));
    s32 se_id = -1;

    switch (frame) {
    case 0x0D:
    case 0x3F:
    case 0x7F:
    case 0xAB:
    case 0xDA:
        se_id = (rand() & 1) + 2;
        break;
    case 0x2A:
    case 0x53:
    case 0x68:
    case 0x91:
    case 0xC5:
        se_id = rand() & 1;
        break;
    default:
        break;
    }

    if (se_id >= 0) {
        em_play_spatial_se(ACTOR_EM_SE_BANK_MONSTER, se_id, area_hi, area_lo);
    }
}

static void em_play_state5_run_se(MichEntityMotionActor *self, s16 area_hi, s16 area_lo)
{
    s32 frame = Actor_GetOrSetField_036(
        em_unpack_ptr((s32)ResourceHandle_GetSlotValue(
            em_unpack_ptr(Actor_GetOrSetField_037(em_pack_ptr(self))), 0)));

    if (frame == 0x06) {
        em_play_spatial_se(ACTOR_EM_SE_BANK_MONSTER, (rand() & 1) + 6, area_hi, area_lo);
    } else if (frame == 0x0F) {
        em_play_spatial_se(ACTOR_EM_SE_BANK_MONSTER, (rand() & 1) + 4, area_hi, area_lo);
    }
}

static void em_play_state6_frame_se(MichEntityMotionActor *self, s16 area_hi, s16 area_lo)
{
    s32 frame = Actor_GetOrSetField_036(
        em_unpack_ptr((s32)ResourceHandle_GetSlotValue(
            em_unpack_ptr(Actor_GetOrSetField_037(em_pack_ptr(self))), 0)));
    MichEntityMotionSceneCtx *scene = em_unpack_ptr(self->scene_ctx);
    s32 *actor_table = em_unpack_ptr(scene->actor_table_ptr);
    MichVec3 probe_pos;
    f32 dx;
    f32 dz;
    f32 dist;

    switch (frame) {
    case 0x00:
        em_play_spatial_se(ACTOR_EM_SE_BANK_MONSTER, 11, area_hi, area_lo);
        break;
    case 0x41:
        em_play_spatial_se(ACTOR_EM_SE_BANK_MONSTER, (rand() & 1) + 15, area_hi, area_lo);
        break;
    case 0x58:
        em_play_spatial_se(ACTOR_EM_SE_BANK_MONSTER, (rand() & 1) + 17, area_hi, area_lo);
        break;
    case 0x68:
        em_play_spatial_se(ACTOR_EM_SE_BANK_MONSTER, (rand() & 1) + 15, area_hi, area_lo);
        break;
    case 0x6D:
        em_play_spatial_se(ACTOR_EM_SE_BANK_MONSTER, 13, area_hi, area_lo);
        break;
    case 0xA5:
    case 0xAD:
    case 0xB8:
    case 0x112:
        em_play_spatial_se(ACTOR_EM_SE_BANK_MONSTER, (rand() & 1) + 17, area_hi, area_lo);
        break;
    case 0xBE:
        em_play_spatial_se(ACTOR_EM_SE_BANK_MONSTER, 14, area_hi, area_lo);
        break;
    case 0x105:
        em_play_spatial_se(ACTOR_EM_SE_BANK_MONSTER, (rand() & 1) + 15, area_hi, area_lo);
        break;
    case 0x42:
        Audio_GetOrSetField_043(em_unpack_ptr(actor_table[1]), &probe_pos);
        dx = probe_pos.x - self->pos.x;
        dz = probe_pos.z - self->pos.z;
        dist = sqrtf((dz * dz) + (dx * dx));
        if (dist >= 100.0f) {
            self->state_timer = 0;
            /* TODO: game_protos.h omits s32 move_mode ($a1 = 2) */
            Actor_ProcessStep_064(self);
            self->sub_state = 1;
        }
        break;
    case 0x0A:
    case 0x28:
    default:
        break;
    }

    if (Actor_UpdateHelper_025(em_pack_ptr(self)) != 0) {
        self->state_timer = 0;
        /* TODO: game_protos.h omits s32 move_mode ($a1 = 2) */
        Actor_ProcessStep_064(self);
        self->sub_state = 1;
    }
}

static void em_handle_state_5(MichEntityMotionActor *self, s16 area_hi, s16 area_lo)
{
    MichEntityMotionSceneCtx *scene = em_unpack_ptr(self->scene_ctx);
    s32 *actor_table = em_unpack_ptr(scene->actor_table_ptr);

    switch (self->sub_state) {
    case 0:
        self->move_speed = 1.5f;
        em_play_state5_anim_se(self, area_hi, area_lo);
        self->bounds_size.x = 100.0f;
        self->bounds_size.y = 90.0f;
        self->bounds_size.z = 100.0f;
        Actor_TrigCalc_016(self, 1);
        if (Actor_ProcessStep_060(self) != 0) {
            /* TODO: game_protos.h omits s32 move_mode ($a1 = 2) */
            Actor_ProcessStep_064(self);
            self->sub_state = 3;
        } else {
            self->state_timer = 0;
            /* TODO: game_protos.h omits s32 move_mode ($a1 = 2) */
            Actor_ProcessStep_064(self);
            self->sub_state = 1;
            self->bounds_size.x = 30.0f;
            self->bounds_size.y = 60.0f;
            self->bounds_size.z = 30.0f;
        }
        break;

    case 1:
    {
        MichVec3 player_pos;
        f32 dx;
        f32 dy;
        f32 dz;
        f32 target_yaw;
        f32 dist;
        s32 prev_timer;

        self->move_speed = 13.0f;
        prev_timer = self->state_timer;
        self->state_timer = prev_timer + 1;
        if ((prev_timer >= 0x97) && (Actor_ProcessStep_060(self) == 0)) {
            /* TODO: game_protos.h omits s32 move_mode ($a1 = 0) */
            Actor_ProcessStep_064(self);
            self->sub_state = 0;
            self->state_timer = 0;
            if (self->blocked_flag != 0U) {
                self->state_timer = 0;
                self->sub_state = 2;
                self->anim_id = 2;
                Render_ProcessStep_114(em_pack_ptr(self), self->anim_id);
            }
            break;
        }

        if (Actor_ProcessStep_060(self) == 0) {
            Audio_GetOrSetField_043(em_unpack_ptr(actor_table[1]), &self->target_pos);
        }
        target_yaw = atan2f(self->target_pos.x - self->pos.x, self->target_pos.z - self->pos.z);
        if ((target_yaw - self->yaw) > ACTOR_EM_PI_F) {
            self->yaw += ACTOR_EM_TWO_PI_F;
        } else if ((target_yaw - self->yaw) < -ACTOR_EM_PI_F) {
            self->yaw -= ACTOR_EM_TWO_PI_F;
        }
        self->yaw = em_wrap_pi(self->yaw + ((target_yaw - self->yaw) / 10.0f));
        Actor_UpdateHelper_018(self, 0.0f, self->yaw, 0.0f);

        Audio_GetOrSetField_043(em_unpack_ptr(actor_table[1]), &player_pos);
        dx = player_pos.x - self->pos.x;
        dy = player_pos.y - self->pos.y;
        dz = player_pos.z - self->pos.z;
        dist = sqrtf((dz * dz) + (dy * dy) + (dx * dx));
        if (dist < 100.0f) {
            self->ai_state = 6;
            self->anim_id = 5;
            Render_ProcessStep_114(em_pack_ptr(self), self->anim_id);
        } else {
            em_step_forward(self);
            if (self->blocked_flag != 0U) {
                self->state_timer = 0;
                self->sub_state = 2;
                self->anim_id = 2;
                Render_ProcessStep_114(em_pack_ptr(self), self->anim_id);
            }
        }
        break;
    }

    case 2:
        self->move_speed = 0.0f;
        if (self->blocked_flag != 0U) {
            if (Actor_ProcessStep_060(self) == 0) {
                s32 prev_timer = self->state_timer;
                self->state_timer = prev_timer + 1;
                if (prev_timer >= 0x97) {
                    self->state_timer = 0;
                    /* TODO: game_protos.h omits s32 move_mode ($a1 = 0) */
                    Actor_ProcessStep_064(self);
                    self->sub_state = 0;
                }
            }
        } else {
            s32 prev_timer = self->state_timer;
            self->state_timer = prev_timer + 1;
            if (prev_timer >= 0x97) {
                self->state_timer = 0;
                /* TODO: game_protos.h omits s32 move_mode ($a1 = 0) */
                Actor_ProcessStep_064(self);
                self->sub_state = 0;
            }
        }
        Actor_TrigCalc_016(self, 1);
        break;

    case 3:
    {
        s32 prev_timer;
        s32 hit_center;
        s32 hit_left;
        s32 hit_right;
        f32 left_yaw;
        f32 right_yaw;

        self->move_speed = 13.0f;
        prev_timer = self->state_timer;
        self->state_timer = prev_timer + 1;
        if (prev_timer >= 0x12D) {
            self->state_timer = 0;
            /* TODO: game_protos.h omits s32 move_mode ($a1 = 0) */
            Actor_ProcessStep_064(self);
            self->sub_state = 0;
            break;
        }

        hit_center = em_raycast_dir(self, self->yaw, (f32)ACTOR_EM_RAY_CENTER_DIST, 1);
        left_yaw = em_wrap_pi(self->yaw - ACTOR_EM_HALF_PI_F);
        hit_left = em_raycast_dir(self, left_yaw, ACTOR_EM_RAY_SIDE_DIST, 0);
        right_yaw = em_wrap_pi(self->yaw + ACTOR_EM_HALF_PI_F);
        hit_right = em_raycast_dir(self, right_yaw, ACTOR_EM_RAY_SIDE_DIST, 0);

        if (hit_center == 0) {
            Actor_UpdateHelper_018(self, 0.0f, self->yaw, 0.0f);
            em_step_forward(self);
        } else {
            s32 turn_dir = rand() & 1;
            if (turn_dir == 0) {
                if (hit_left == 0) {
                    Actor_UpdateHelper_018(self, 0.0f, left_yaw, 0.0f);
                } else if (hit_right == 0) {
                    Actor_UpdateHelper_018(self, 0.0f, right_yaw, 0.0f);
                } else {
                    Actor_UpdateHelper_018(self, 0.0f, em_wrap_pi(self->yaw + ACTOR_EM_PI_F), 0.0f);
                }
            } else if (turn_dir == 1) {
                if (hit_right == 0) {
                    Actor_UpdateHelper_018(self, 0.0f, right_yaw, 0.0f);
                } else if (hit_left == 0) {
                    Actor_UpdateHelper_018(self, 0.0f, left_yaw, 0.0f);
                } else {
                    Actor_UpdateHelper_018(self, 0.0f, em_wrap_pi(self->yaw + ACTOR_EM_PI_F), 0.0f);
                }
            }
        }
        em_play_state5_run_se(self, area_hi, area_lo);
        break;
    }

    default:
        break;
    }
}

static void em_handle_state_9(MichEntityMotionActor *self, s16 area_hi, s16 area_lo)
{
    if (self->anim_id != 6) {
        self->anim_id = 6;
        Render_ProcessStep_115(em_pack_ptr(self), self->anim_id, 0, 0);
    }

    {
        s32 frame = Actor_GetOrSetField_036(
            em_unpack_ptr((s32)ResourceHandle_GetSlotValue(
                em_unpack_ptr(Actor_GetOrSetField_037(em_pack_ptr(self))), 0)));
        s32 se_id = -1;

        switch (frame) {
        case 0x00:
            se_id = 19;
            break;
        case 0x12:
            se_id = 5;
            break;
        case 0x1F:
        case 0x8B:
            se_id = 2;
            break;
        case 0x28:
            se_id = 8;
            break;
        case 0x2B:
        case 0x52:
            se_id = 11;
            break;
        case 0x30:
            se_id = 10;
            break;
        case 0x38:
        case 0x68:
            se_id = 1;
            break;
        case 0x4B:
            se_id = 0;
            break;
        case 0x5F:
            se_id = 3;
            break;
        case 0x72:
            se_id = 1;
            break;
        default:
            break;
        }

        if (se_id >= 0) {
            em_play_spatial_se(ACTOR_EM_SE_BANK_MONSTER, se_id, area_hi, area_lo);
        }
    }

    self->bounds_size.x = 100.0f;
    self->bounds_size.y = 60.0f;
    self->bounds_size.z = 100.0f;

    if (Actor_UpdateHelper_025(em_pack_ptr(self)) != 0) {
        self->state_timer = 0;
        self->anim_id = 8;
        self->ai_state = 10;
        Render_ProcessStep_114(em_pack_ptr(self), self->anim_id);
        self->bounds_size.x = 30.0f;
        self->bounds_size.y = 60.0f;
        self->bounds_size.z = 30.0f;
    }
}

static void em_handle_state_10(MichEntityMotionActor *self, s16 area_hi, s16 area_lo)
{
    if (self->anim_id == 7) {
        if (Actor_UpdateHelper_025(em_pack_ptr(self)) != 0) {
            self->ai_state = 11;
            self->move_mode = 0;
            self->sub_state = 0;
            self->anim_id = 0;
            Render_ProcessStep_116(em_pack_ptr(self), self->anim_id, 0, 1, 1);
        }
    } else if (self->anim_id == 8) {
        s32 prev_timer = self->state_timer;
        self->state_timer = prev_timer + 1;
        if (prev_timer >= 0x12D) {
            self->ai_state = 4;
        }
    } else if (self->anim_id == 11) {
        if (Actor_UpdateHelper_025(em_pack_ptr(self)) != 0) {
            self->ai_state = 8;
            self->anim_id = 10;
            Render_ProcessStep_116(em_pack_ptr(self), self->anim_id, 0, 1, 1);
        } else {
            s32 frame = Actor_GetOrSetField_036(
                em_unpack_ptr((s32)ResourceHandle_GetSlotValue(
                    em_unpack_ptr(Actor_GetOrSetField_037(em_pack_ptr(self))), 0)));

            if (frame == 0x11) {
                em_play_spatial_se(ACTOR_EM_SE_BANK_MONSTER, 11, area_hi, area_lo);
            } else if (frame == 0x2A) {
                em_play_spatial_se(ACTOR_EM_SE_BANK_MONSTER, 10, area_hi, area_lo);
            }
        }
    }
}

static void em_handle_state_11(MichEntityMotionActor *self)
{
    MichEntityMotionSceneCtx *scene = em_unpack_ptr(self->scene_ctx);
    MichFlagBitset *bitset = em_unpack_ptr(scene->flag_bitset_ptr);
    MichVec3 step_pos;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 target_yaw;
    f32 horiz_dist;
    f32 pitch;

    if (FlagBitset_TestBit(bitset, 0) != 0) {
        self->ai_state = 4;
        self->move_mode = 0;
        self->sub_state = 0;
        FlagBitset_ClearBit(bitset, 0);
        return;
    }

    if (self->move_mode == 1) {
        dx = self->chase_pos.x - self->pos.x;
        dy = self->chase_pos.y - self->pos.y;
        dz = self->chase_pos.z - self->pos.z;
        target_yaw = atan2f(dx, dz);
        horiz_dist = sqrtf((dz * dz) + (dx * dx));
        pitch = atan2f(dy, horiz_dist);

        if (self->sub_state == 0) {
            if ((target_yaw - self->yaw) > ACTOR_EM_PI_F) {
                self->yaw -= ACTOR_EM_TWO_PI_F;
            } else if ((target_yaw - self->yaw) < -ACTOR_EM_PI_F) {
                self->yaw += ACTOR_EM_TWO_PI_F;
            }
            self->yaw += (target_yaw - self->yaw) * 0.2f;
            if (self->yaw > ACTOR_EM_PI_F) {
                self->yaw -= ACTOR_EM_TWO_PI_F;
            } else if (self->yaw < -ACTOR_EM_PI_F) {
                self->yaw += ACTOR_EM_TWO_PI_F;
            }
            Actor_UpdateHelper_018(self, 0.0f, self->yaw, 0.0f);
            if (fabs((f64)(self->yaw - target_yaw)) < ACTOR_EM_DEG_1_RAD_F64) {
                self->sub_state = 1;
                Actor_GetOrSetField_038(scene->flag_bitset_ptr, 5, 1);
            } else {
                Actor_GetOrSetField_038(scene->flag_bitset_ptr, 5, 1);
            }
        } else if (self->sub_state == 1) {
            step_pos.x = self->pos.x + (self->move_speed * cosf(pitch) * sinf(target_yaw));
            step_pos.y = self->pos.y + (self->move_speed * sinf(pitch));
            step_pos.z = self->pos.z + (self->move_speed * cosf(pitch) * cosf(target_yaw));
            self->pos.x = step_pos.x;
            self->pos.y = step_pos.y;
            self->pos.z = step_pos.z;
            (void)Actor_UpdateHelper_017(em_pack_ptr(self), em_pack_ptr(&step_pos));
            if (horiz_dist < (self->move_speed * 1.5f)) {
                self->move_mode = 0;
                self->sub_state = 0;
                Actor_GetOrSetField_038(scene->flag_bitset_ptr, 5, 0);
            } else {
                Actor_GetOrSetField_038(scene->flag_bitset_ptr, 5, 1);
            }
        }
    } else if (self->move_mode == 2) {
        if ((self->target_yaw - self->yaw) > ACTOR_EM_PI_F) {
            self->yaw -= ACTOR_EM_TWO_PI_F;
        } else if ((self->target_yaw - self->yaw) < -ACTOR_EM_PI_F) {
            self->yaw += ACTOR_EM_TWO_PI_F;
        }
        self->yaw += (self->target_yaw - self->yaw) * 0.2f;
        if (self->yaw > ACTOR_EM_PI_F) {
            self->yaw -= ACTOR_EM_TWO_PI_F;
        } else if (self->yaw < -ACTOR_EM_PI_F) {
            self->yaw += ACTOR_EM_TWO_PI_F;
        }
        if (fabs((f64)(self->yaw - self->target_yaw)) < ACTOR_EM_DEG_1_RAD_F64) {
            self->move_mode = 0;
        }
    }
}

static void em_handle_post_update_and_hit(MichEntityMotionActor *self, s16 area_hi, s16 area_lo)
{
    MichVec4 fx_pos;
    MichVec4 fx_dir;
    u32 hit_bits;

    fx_pos.x = self->pos.x;
    fx_pos.y = (self->pos.y + self->bounds_size.y) + 0.01f;
    fx_pos.z = self->pos.z;
    fx_pos.w = 1.0f;

    fx_dir.x = 0.0f;
    fx_dir.y = 0.0f;
    fx_dir.z = 0.0f;
    fx_dir.w = 1.0f;

    Core_GetOrSetField_037();
    Anim_ProcessStep_029(em_pack_ptr(&self->effect_d20), em_pack_ptr(&fx_pos), em_pack_ptr(&fx_dir), 1);
    Core_GetOrSetField_038();
    Render_UpdateHelper_035(self);

    hit_bits = (self->action_flags >> ACTOR_EM_HIT_BITS_SHIFT) & ACTOR_EM_HIT_BITS_MASK;
    if (hit_bits != 0U) {
        s32 coin;

        self->action_flags &= ACTOR_EM_HIT_BITS_CLEAR;
        self->ai_state = 10;
        self->hit_count += 1;
        em_play_spatial_se(ACTOR_EM_SE_BANK_HIT, ACTOR_EM_SE_HIT_ID, area_hi, area_lo);

        coin = rand() & 1;
        if (coin == 0) {
            self->active_bone_node = Camera_ProcessStep_005(
                em_unpack_ptr(Render_UpdateHelper_034(em_pack_ptr(self))),
                ACTOR_EM_NODE_TAG_SPC);
        } else if (coin == 1) {
            self->active_bone_node = Camera_ProcessStep_005(
                em_unpack_ptr(Render_UpdateHelper_034(em_pack_ptr(self))),
                ACTOR_EM_NODE_TAG_LARMB_LO);
        }
        Render_ProcessStep_128(em_pack_ptr(g_ActorWorldTable), self->active_bone_node);

        if (self->hit_count < 3) {
            self->move_mode = 0;
            self->ai_state = 11;
            self->anim_id = 7;
            Render_ProcessStep_114(em_pack_ptr(self), self->anim_id);
        } else {
            self->anim_id = 11;
            Render_ProcessStep_116(em_pack_ptr(self), self->anim_id, 0, 1, 0);
        }
    }
}

s32 Actor_TrigCalc_004(void *obj_a)
{
    MichEntityMotionActor *self = obj_a;
    MichVec3 sound_pos;
    s16 area_hi = 0;
    s16 area_lo = 0;

    sound_pos.x = self->pos.x;
    sound_pos.y = self->pos.y;
    sound_pos.z = self->pos.z;

    Core_GetOrSetField_037();
    Actor_TrigCalc_001(
        ACTOR_EM_RAY_MASK_ALL,
        em_pack_ptr(&sound_pos),
        em_pack_ptr(&area_hi),
        em_pack_ptr(&area_lo),
        7,
        100.0f,
        1000.0f);
    Core_GetOrSetField_038();

    switch (self->ai_state) {
    case 0:
    case 2:
        Actor_UpdateHelper_019(self, 0);
        return 0;

    case 1:
        Actor_ProcessStep_055(self);
        self->state_timer = 1;
        return 0;

    case 3:
        self->state_flag_1408 = 0;
        Actor_UpdateHelper_019(self, 1);
        self->ai_state = 11;
        self->hit_count = 0;
        break;

    case 4:
    {
        MichEntityMotionSceneCtx *scene = em_unpack_ptr(self->scene_ctx);
        s32 *actor_table = em_unpack_ptr(scene->actor_table_ptr);

        self->target_actor = actor_table[1];
        self->active_flag = 1;
        /* TODO: game_protos.h omits s32 move_mode ($a1 = 0) */
        Actor_ProcessStep_064(self);
        self->sub_state = 0;
        self->state_timer = 2;
        break;
    }

    case 5:
        em_handle_state_5(self, area_hi, area_lo);
        break;

    case 6:
        if (Actor_ProcessStep_060(self) == 0) {
            MichEntityMotionSceneCtx *scene = em_unpack_ptr(self->scene_ctx);
            s32 *actor_table = em_unpack_ptr(scene->actor_table_ptr);
            Audio_GetOrSetField_043(em_unpack_ptr(actor_table[0]), &self->target_pos);
        }
        em_play_state6_frame_se(self, area_hi, area_lo);
        break;

    case 7:
    case 8:
        break;

    case 9:
        em_handle_state_9(self, area_hi, area_lo);
        break;

    case 10:
        em_handle_state_10(self, area_hi, area_lo);
        break;

    case 11:
        em_handle_state_11(self);
        break;

    default:
        break;
    }

    em_handle_post_update_and_hit(self, area_hi, area_lo);
    return 0;
}

s32 Actor_GetOrSetField_038(s32 val_a, s32 val_b, s32 val_c)
{
    MichEntityMotionFlagSlots *slots = em_unpack_ptr(val_a);

    slots->slot_values[val_b] = val_c;
    return val_c;
}
