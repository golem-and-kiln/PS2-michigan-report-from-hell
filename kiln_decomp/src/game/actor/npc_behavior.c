/* NPC behavior state machines, projectile arc tasks, and bitset/voice helpers. */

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
#include "actor/npc_behavior.h"

static s32 npc_pack_ptr(const void *ptr)
{
    u32 raw = 0U;

    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)raw;
}

static void *npc_unpack_ptr(s32 raw_addr)
{
    u32 raw = (u32)raw_addr;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static void npc_play_spatial_se(s32 bank, s32 se_id, s16 area_hi, s16 area_lo)
{
    MichRectConfig rect;

    ViewportRect_InitDefault(&rect);
    rect.origin_x = bank;
    rect.origin_y = se_id;
    Audio_ProcessStep_009(npc_pack_ptr(&rect), (s32)area_hi, (s32)area_lo);
}

static void npc_play_ui_se(s32 bank, s32 se_id)
{
    MichRectConfig rect;

    ViewportRect_InitDefault(&rect);
    rect.origin_x = bank;
    rect.origin_y = se_id;
    Audio_ProcessStep_007(npc_pack_ptr(&rect));
}

static s32 npc_get_anim_frame(MichNpcActor *self)
{
    s32 slot_addr = Actor_GetOrSetField_037(npc_pack_ptr(self));
    const MichResourceHandle *handle = npc_unpack_ptr(slot_addr);
    u32 entry_addr = ResourceHandle_GetSlotValue(handle, 0);

    return Actor_GetOrSetField_036(npc_unpack_ptr((s32)entry_addr));
}

static f32 npc_get_table_float(s32 index)
{
    f32 val = 0.0f;

    memcpy(&val, &g_ActorTable_001[index], sizeof(val));
    return val;
}

static void npc_spawn_effect(MichNpcActor *self, const MichVec3 *origin)
{
    MichVec4 fx_pos;
    MichVec4 fx_dir;

    fx_pos.x = origin->x;
    fx_pos.y = origin->y;
    fx_pos.z = origin->z;
    fx_pos.w = 1.0f;

    fx_dir.x = 0.0f;
    fx_dir.y = 0.0f;
    fx_dir.z = 0.0f;
    fx_dir.w = 1.0f;

    Core_GetOrSetField_037();
    Anim_ProcessStep_029(npc_pack_ptr(self->effect_d20), npc_pack_ptr(&fx_pos), npc_pack_ptr(&fx_dir), 1);
    Core_GetOrSetField_038();
}

static void npc_step_forward(MichNpcActor *self)
{
    MichVec3 next_pos;

    next_pos.x = self->pos.x + (self->move_speed * sinf(self->yaw));
    next_pos.y = self->pos.y;
    next_pos.z = self->pos.z + (self->move_speed * cosf(self->yaw));
    (void)Actor_UpdateHelper_017(npc_pack_ptr(self), npc_pack_ptr(&next_pos));
}

static void npc_alert_partner(MichNpcActor *self)
{
    MichNpcWorld *world = npc_unpack_ptr(self->world_ptr);
    s32 *actor_table = npc_unpack_ptr(world->actor_table_ptr);
    void *partner = npc_unpack_ptr(actor_table[1]);

    if ((s16)Actor_GetOrSetField_051(partner) != 0xC) {
        Audio_GetOrSetField_055(partner, 0xC, 0, 0);
    }
    Actor_UpdateHelper_022(g_VtableBuffer_001);
    Actor_GetOrSetField_047(partner);
    Actor_UpdateHelper_021(partner, self->yaw, 5.0f);
}

static void npc_arc_step_frame(void *task, MichNpcWorld *world, s32 slot_index,
                               const MichVec3 *target_pos, MichVec3 *origin,
                               f32 speed, f32 *step_y)
{
    f32 yaw = atan2f(target_pos->x - origin->x, target_pos->z - origin->z);

    origin->x += speed * sinf(yaw);
    origin->y += *step_y;
    origin->z += speed * cosf(yaw);
    *step_y -= 1.0f;
    (void)sinf(yaw);
    (void)cosf(yaw);

    Actor_UpdateHelper_011(world->sub_mgr_ptr, slot_index + 2, npc_pack_ptr(origin));
    while (g_ActorBuffer_001 != 0) {
        Core_ProcessStep_088(task, 0, 0, 0);
    }
    Core_ProcessStep_088(task, 0, 0, 0);
}

static void npc_sync_render_pos(MichNpcActor *self)
{
    MichNpcActorConfig *cfg = npc_unpack_ptr(self->config_ptr);
    f32 table_param = npc_get_table_float(cfg->actor_type);

    (void)table_param;
    /* TODO: game_protos.h declares Actor_GetOrSetField_009(void); binary passes (render_f30, pos, table[type]). */
    Actor_GetOrSetField_009();
}

static void npc_handle_012_c8_active(MichNpcActor *self, s16 area_hi, s16 area_lo)
{
    MichNpcWorld *world = npc_unpack_ptr(self->world_ptr);
    MichFlagBitset *bitset = npc_unpack_ptr(world->flag_bitset_ptr);
    MichNpcWaypointHolder *holder = npc_unpack_ptr(self->waypoint_ptr);
    MichNpcWaypoint *wp = npc_unpack_ptr(holder->wp_ptr);

    switch (self->step_phase) {
    case 0:
        self->step_phase = 1;
        self->move_speed = 1.5f;
        /* TODO: game_protos.h omits s32 move_mode ($a1 = 0) */
        Actor_ProcessStep_062(self);
        break;

    case 1:
    {
        f32 dx = wp->pos.x - self->pos.x;
        f32 dy = wp->pos.y - self->pos.y;
        f32 dz = wp->pos.z - self->pos.z;
        f32 dist3d = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
        f32 target_yaw = atan2f(dx, dz);

        if ((target_yaw - self->yaw) > ACTOR_NPC_PI_F) {
            self->yaw -= ACTOR_NPC_TWO_PI_F;
        } else if ((target_yaw - self->yaw) < -ACTOR_NPC_PI_F) {
            self->yaw += ACTOR_NPC_TWO_PI_F;
        }

        self->yaw += (target_yaw - self->yaw) / 10.0f;
        if (self->yaw < -ACTOR_NPC_PI_F) {
            self->yaw += ACTOR_NPC_TWO_PI_F;
        } else if (self->yaw > ACTOR_NPC_PI_F) {
            self->yaw -= ACTOR_NPC_TWO_PI_F;
        }
        Actor_UpdateHelper_018(self, 0.0f, self->yaw, 0.0f);

        if (dist3d <= 50.0f) {
            self->step_phase = 3;
            if ((npc_get_anim_frame(self) == 0x3C) && ((rand() & 1) != 0)) {
                npc_play_spatial_se(ACTOR_NPC_SE_BANK_CREATURE, 5, area_hi, area_lo);
            }
            Actor_UpdateHelper_024(npc_pack_ptr(g_VtableBuffer_001));
        } else {
            npc_step_forward(self);
            Actor_ProcessStep_057(npc_pack_ptr(self), 500.0f);
            if (self->active_flag != 0) {
                self->step_phase = 2;
                self->sub_state = 0;
            }
            if ((npc_get_anim_frame(self) == 0x3C) && ((rand() & 1) != 0)) {
                npc_play_spatial_se(ACTOR_NPC_SE_BANK_CREATURE, 5, area_hi, area_lo);
            }
            Actor_UpdateHelper_024(npc_pack_ptr(g_VtableBuffer_001));
        }
        break;
    }

    case 2:
        if (self->sub_state == 0) {
            self->state_timer = 0;
            self->sub_state = 1;
        } else if (self->sub_state == 1) {
            self->sub_state = 2;
            self->anim_id = 2;
            Render_ProcessStep_115(npc_pack_ptr(self), self->anim_id, 0, 0);
            npc_play_spatial_se(ACTOR_NPC_SE_BANK_CREATURE, 1, area_hi, area_lo);
        } else if (self->sub_state == 2) {
            if (npc_get_anim_frame(self) == 0x3C) {
                s32 *actor_table = npc_unpack_ptr(world->actor_table_ptr);
                MichVec3 probe_pos;
                f32 ang0;

                npc_play_spatial_se(ACTOR_NPC_SE_BANK_CREATURE, 2, area_hi, area_lo);
                Audio_GetOrSetField_043(npc_unpack_ptr(actor_table[1]), &probe_pos);
                (void)atan2f(probe_pos.x - self->pos.x, probe_pos.z - self->pos.z);
                Audio_GetOrSetField_043(npc_unpack_ptr(actor_table[0]), &probe_pos);
                ang0 = atan2f(probe_pos.x - self->pos.x, probe_pos.z - self->pos.z);
                (void)ang0;
            }
            if (Actor_UpdateHelper_025(npc_pack_ptr(self)) != 0) {
                self->step_phase = 0;
            }
        }
        break;

    case 3:
        self->step_phase = 4;
        self->sub_state = 0;
        break;

    case 4:
        switch (self->sub_state) {
        case 0:
            if (FlagBitset_TestBit(bitset, 0xCB) != 0) {
                Actor_UpdateHelper_023(world->flag_bitset_ptr, 0xCA);
                self->sub_state = 1;
                self->anim_id = 3;
                Render_ProcessStep_115(npc_pack_ptr(self), self->anim_id, 0, 0);
                npc_play_spatial_se(ACTOR_NPC_SE_BANK_CREATURE, 3, area_hi, area_lo);
            }
            break;

        case 1:
            if (npc_get_anim_frame(self) == 0x39) {
                npc_play_spatial_se(ACTOR_NPC_SE_BANK_CREATURE, 4, area_hi, area_lo);
                self->step_mask = 1;
                Actor_ProcessStep_033(npc_unpack_ptr(world->sub_mgr_ptr), 2);
                /* TODO: game_protos.h declares Core_UpdateHelper_039(void); binary passes (Actor_TrigCalc_011, 0, 4, self, 0). */
                Core_UpdateHelper_039();
                self->phase_flags = 1;
                self->sub_state += 1;
                self->anim_id = 3;
                Render_ProcessStep_115(npc_pack_ptr(self), self->anim_id, 0, 0);
            }
            break;

        case 2:
            if (npc_get_anim_frame(self) == 0x39) {
                self->step_mask |= 2;
                npc_play_spatial_se(ACTOR_NPC_SE_BANK_CREATURE, 4, area_hi, area_lo);
                Actor_ProcessStep_033(npc_unpack_ptr(world->sub_mgr_ptr), 3);
                /* TODO: game_protos.h declares Core_UpdateHelper_039(void); binary passes (Actor_TrigCalc_011, 0, 4, self, 1). */
                Core_UpdateHelper_039();
                self->phase_flags |= 2;
                self->sub_state = 4;
            }
            break;

        case 4:
            if (Actor_UpdateHelper_025(npc_pack_ptr(self)) != 0) {
                /* TODO: game_protos.h omits s32 flag ($a1 = 0) */
                Actor_ProcessStep_061(self);
            }
            if ((Actor_GetOrSetField_052(world->sub_mgr_ptr, 2) == 2) &&
                (Actor_GetOrSetField_052(world->sub_mgr_ptr, 3) == 2)) {
                self->sub_state = 0;
            }
            break;

        default:
            break;
        }
        break;

    default:
        self->step_phase = 0;
        self->waypoint_ptr = holder->wp_ptr;
        break;
    }
}

static void npc_handle_012_c8_inactive(MichNpcActor *self, s16 area_hi, s16 area_lo)
{
    MichNpcWorld *world = npc_unpack_ptr(self->world_ptr);

    switch (self->sub_state) {
    case 0:
        self->state_timer = 0;
        self->sub_state = 1;
        break;

    case 1:
    {
        s32 prev_timer = self->state_timer;
        self->state_timer = prev_timer + 1;
        if (prev_timer >= 0x12D) {
            self->sub_state = 2;
            self->anim_id = 2;
            Render_ProcessStep_115(npc_pack_ptr(self), self->anim_id, 0, 0);
            npc_play_spatial_se(ACTOR_NPC_SE_BANK_CREATURE, 1, area_hi, area_lo);
        }
        break;
    }

    case 2:
        if (npc_get_anim_frame(self) == 0x3C) {
            s32 *actor_table = npc_unpack_ptr(world->actor_table_ptr);
            MichVec3 partner_pos;
            f32 dx;
            f32 dz;
            f32 yaw_diff;

            npc_play_spatial_se(ACTOR_NPC_SE_BANK_CREATURE, 2, area_hi, area_lo);
            Audio_GetOrSetField_043(npc_unpack_ptr(actor_table[1]), &partner_pos);
            dx = partner_pos.x - self->pos.x;
            dz = partner_pos.z - self->pos.z;
            yaw_diff = (f32)fabs((f64)(self->yaw - atan2f(dx, dz)));
            if ((yaw_diff < ACTOR_NPC_DEG_40_RAD_F32) && (sqrtf((dz * dz) + (dx * dx)) < 700.0f)) {
                npc_alert_partner(self);
            }
        }
        if (Actor_UpdateHelper_025(npc_pack_ptr(self)) != 0) {
            /* TODO: game_protos.h omits s32 flag ($a1 = 0) */
            Actor_ProcessStep_061(self);
            self->sub_state = 0;
        }
        break;

    case 3:
        if (Actor_UpdateHelper_025(npc_pack_ptr(self)) != 0) {
            /* TODO: game_protos.h omits s32 flag ($a1 = 0) */
            Actor_ProcessStep_061(self);
            self->sub_state = 0;
            Actor_UpdateHelper_024(npc_pack_ptr(g_VtableBuffer_001));
        } else if (npc_get_anim_frame(self) == 3) {
            s32 bone;
            for (bone = 0x1E; bone <= 0x25; bone++) {
                Render_UpdateHelper_041(npc_pack_ptr(g_ActorWorldTable), bone, self->model_node);
            }
        }
        break;

    default:
        break;
    }
}

s32 Actor_ProcessStep_043(void *obj_a)
{
    MichNpcActor *self = obj_a;
    MichVec3 sound_pos;
    s16 area_hi = 0;
    s16 area_lo = 0;

    sound_pos.x = self->pos.x;
    sound_pos.y = self->pos.y;
    sound_pos.z = self->pos.z;

    Core_GetOrSetField_037();
    Actor_TrigCalc_001(
        ACTOR_NPC_RAY_MASK_ALL,
        npc_pack_ptr(&sound_pos),
        npc_pack_ptr(&area_hi),
        npc_pack_ptr(&area_lo),
        7,
        100.0f,
        3000.0f);
    Core_GetOrSetField_038();

    switch (self->ai_state) {
    case 0:
    case 2:
        Actor_UpdateHelper_019(self, 0);
        return 0;

    case 1:
        Actor_ProcessStep_055(self);
        Actor_UpdateHelper_019(self, 1);
        self->sub_state = 0;
        return 0;

    case 3:
        if (npc_get_anim_frame(self) == 2) {
            Render_UpdateHelper_041(npc_pack_ptr(g_ActorWorldTable), 0x23, self->model_node);
        }
        self->model_node = Camera_ProcessStep_005(
            npc_unpack_ptr(Render_UpdateHelper_034(Actor_GetOrSetField_028(npc_pack_ptr(self)))),
            ACTOR_NPC_TAG_NECK_LO);
        break;

    case 4:
        if (Actor_UpdateHelper_025(npc_pack_ptr(self)) != 0) {
            /* TODO: game_protos.h omits s32 flag ($a1 = 0) */
            Actor_ProcessStep_061(self);
        }
        break;

    case 5:
        Actor_TrigCalc_016(self, 1);
        break;

    case 6:
        if (Actor_UpdateHelper_025(npc_pack_ptr(self)) != 0) {
            MichVec3 target_pos;
            f32 dx;
            f32 dz;
            f32 dist;

            Audio_GetOrSetField_043(npc_unpack_ptr(self->target_actor), &target_pos);
            dx = target_pos.x - self->pos.x;
            dz = target_pos.z - self->pos.z;
            dist = sqrtf((dz * dz) + (dx * dx));
            self->target_dist = dist;
            if (dist > 150.0f) {
                /* TODO: game_protos.h omits s32 move_mode ($a1 = 0) */
                Actor_ProcessStep_064(self);
            }
        }
        break;

    case 7:
    case 8:
        break;

    case 9:
        self->ai_state = 4;
        break;

    default:
        break;
    }

    Render_UpdateHelper_035(self);
    {
        MichVec3 fx_origin;
        fx_origin.x = self->pos.x;
        fx_origin.y = self->pos.y - 500.0f;
        fx_origin.z = self->pos.z;
        npc_spawn_effect(self, &fx_origin);
    }

    if (((self->flags_d48 >> ACTOR_NPC_HIT_BITS_SHIFT) & ACTOR_NPC_HIT_BITS_MASK) != 0U) {
        s32 bone;

        for (bone = 0x26; bone <= 0x29; bone++) {
            Render_UpdateHelper_041(npc_pack_ptr(g_ActorWorldTable), bone, self->model_node);
        }
        self->sub_state += 1;
        self->flags_d48 &= ACTOR_NPC_HIT_BITS_CLEAR;
        Render_ProcessStep_115(npc_pack_ptr(self), 0, 0, 0);
        npc_play_ui_se(ACTOR_NPC_SE_BANK_HIT, ACTOR_NPC_SE_HIT_ID);

        if (self->sub_state >= 4) {
            MichNpcWorld *world = npc_unpack_ptr(self->world_ptr);
            void *bitset = npc_unpack_ptr(world->flag_bitset_ptr);

            if ((Audio_UpdateHelper_046(world->flag_bitset_ptr, 0x1F5) == 0) &&
                (Actor_UpdateHelper_035(world->flag_bitset_ptr) == 0)) {
                Actor_ProcessStep_108(bitset);
                Actor_ProcessStep_109(bitset, 0x1F5);
                Actor_GetOrSetField_033(bitset);
                self->step_phase = 0;
            }
        }
    }

    return 0;
}

s32 Actor_TrigCalc_011(void *obj_a, s32 val_b, s32 val_c)
{
    MichNpcTask *task = obj_a;
    void *actor = npc_unpack_ptr(task->actor_ptr);
    MichNpcWorld *world = npc_unpack_ptr(Actor_GetOrSetField_041(actor));
    s32 *actor_table = npc_unpack_ptr(world->actor_table_ptr);
    s32 slot_idx = task->slot_index;
    MichNpcModelNode *neck;
    MichVec4 player_pos;
    MichVec3 target_pos;
    MichVec3 origin;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 speed;
    f32 step_y;
    s32 prev_mask;

    (void)val_b;
    (void)val_c;
    (void)Actor_GetOrSetField_049(actor);
    neck = npc_unpack_ptr(Camera_ProcessStep_005(
        npc_unpack_ptr(Render_UpdateHelper_034(Actor_GetOrSetField_028(npc_pack_ptr(actor)))),
        ACTOR_NPC_TAG_NECK_LO));

    Audio_GetOrSetField_044(npc_unpack_ptr(actor_table[0]), &player_pos);
    target_pos.x = player_pos.x;
    target_pos.y = player_pos.y;
    target_pos.z = player_pos.z;

    origin = neck->pos;
    dx = target_pos.x - origin.x;
    dy = target_pos.y - origin.y;
    dz = target_pos.z - origin.z;
    speed = sqrtf((dx * dx) + (dy * dy) + (dz * dz)) / 72.0f;
    step_y = 40.0f;

    while (origin.y < 630.0f) {
        npc_arc_step_frame(task, world, slot_idx, &target_pos, &origin, speed, &step_y);
    }
    while (origin.y > 630.0f) {
        npc_arc_step_frame(task, world, slot_idx, &target_pos, &origin, speed, &step_y);
    }

    origin.y = 630.0f;
    Actor_UpdateHelper_011(world->sub_mgr_ptr, slot_idx + 2, npc_pack_ptr(&origin));
    Actor_GetOrSetField_029(
        npc_unpack_ptr(Actor_GetOrSetField_048(world->sub_mgr_ptr, slot_idx + 2)),
        4);
    prev_mask = Actor_GetOrSetField_045(actor);
    Actor_GetOrSetField_044(actor, prev_mask & ~(1 << slot_idx));
    Core_ProcessStep_087(task);
    return 0;
}

s32 Actor_GetOrSetField_048(s32 val_a, s32 val_b)
{
    return val_a + (val_b * 0x1460) + 0x10;
}

s32 Actor_GetOrSetField_049(void *obj_a)
{
    MichNpcActor *self = obj_a;

    return self->world_sub_dbc;
}

s32 Actor_GetOrSetField_050(s32 val_a)
{
    MichNpcVoiceParam *voice = npc_unpack_ptr(val_a);

    return voice->value_26f5c;
}

s32 Actor_TrigCalc_012(void *obj_a)
{
    MichNpcActor *self = obj_a;
    MichNpcWorld *world = npc_unpack_ptr(self->world_ptr);
    MichFlagBitset *bitset = npc_unpack_ptr(world->flag_bitset_ptr);
    MichVec3 sound_pos;
    s16 area_hi = 0;
    s16 area_lo = 0;

    sound_pos.x = self->pos.x;
    sound_pos.y = self->pos.y;
    sound_pos.z = self->pos.z;

    Core_GetOrSetField_037();
    Actor_TrigCalc_001(
        ACTOR_NPC_RAY_MASK_ALL,
        npc_pack_ptr(&sound_pos),
        npc_pack_ptr(&area_hi),
        npc_pack_ptr(&area_lo),
        7,
        100.0f,
        3000.0f);
    Core_GetOrSetField_038();

    switch (self->ai_state) {
    case 0:
    case 2:
        Actor_UpdateHelper_019(self, 0);
        return 0;

    case 1:
        Actor_ProcessStep_055(self);
        Actor_UpdateHelper_019(self, 1);
        self->step_phase = 0;
        return 0;

    case 3:
        npc_sync_render_pos(self);
        self->model_node = Camera_ProcessStep_005(
            npc_unpack_ptr(Render_UpdateHelper_034(npc_pack_ptr(self))),
            ACTOR_NPC_TAG_NECK_LO);
        if (FlagBitset_TestBit(bitset, 0xC9) != 0) {
            self->ai_state = 4;
            self->sub_state = 0;
        }
        break;

    case 4:
        if (FlagBitset_TestBit(bitset, 0xC8) != 0) {
            npc_handle_012_c8_active(self, area_hi, area_lo);
        } else {
            npc_handle_012_c8_inactive(self, area_hi, area_lo);
        }
        npc_sync_render_pos(self);
        break;

    case 5:
        Actor_TrigCalc_016(self, 1);
        npc_sync_render_pos(self);
        break;

    case 6:
        if (Actor_UpdateHelper_025(npc_pack_ptr(self)) != 0) {
            MichVec3 target_pos;
            f32 dx;
            f32 dz;
            f32 dist;

            Audio_GetOrSetField_043(npc_unpack_ptr(self->target_actor), &target_pos);
            dx = target_pos.x - self->pos.x;
            dz = target_pos.z - self->pos.z;
            dist = sqrtf((dz * dz) + (dx * dx));
            self->target_dist = dist;
            if (dist > 150.0f) {
                /* TODO: game_protos.h omits s32 move_mode ($a1 = 0) */
                Actor_ProcessStep_064(self);
            }
        }
        npc_sync_render_pos(self);
        break;

    case 7:
    case 8:
        break;

    case 9:
        self->ai_state = 4;
        break;

    default:
        break;
    }

    Render_UpdateHelper_035(self);
    {
        MichNpcModelNode *node = npc_unpack_ptr(self->model_node);
        npc_spawn_effect(self, &node->pos);
    }

    if (((self->flags_d48 >> ACTOR_NPC_HIT_BITS_SHIFT) & ACTOR_NPC_HIT_BITS_MASK) != 0U) {
        if (FlagBitset_TestBit(bitset, 0xC8) == 0) {
            self->flags_d48 &= ACTOR_NPC_HIT_BITS_CLEAR;
            npc_play_spatial_se(ACTOR_NPC_SE_BANK_CREATURE, (self->step_phase != 0) ? 6 : 7, area_hi, area_lo);
            self->anim_id = 4;
            Render_ProcessStep_116(npc_pack_ptr(self), self->anim_id, 0, 1, 0);
            self->step_phase += 1;
            self->sub_state = 3;

            if ((self->step_phase > 0) &&
                (Audio_UpdateHelper_046(world->flag_bitset_ptr, 0x1F4) == 0) &&
                (Actor_UpdateHelper_035(world->flag_bitset_ptr) == 0)) {
                Actor_ProcessStep_108(bitset);
                Actor_ProcessStep_109(bitset, 0x1F4);
                Actor_GetOrSetField_033(bitset);
                self->step_phase = 0;
            }
        }
        self->flags_d48 &= ACTOR_NPC_HIT_BITS_CLEAR;
    }

    return 0;
}

s32 Actor_GetOrSetField_051(void *obj_a)
{
    MichNpcPartnerView *view = obj_a;

    return (s32)view->state_2d80;
}

s32 Actor_GetOrSetField_052(s32 val_a, s32 val_b)
{
    return Actor_GetOrSetField_061(npc_unpack_ptr(val_a + (val_b * 0x1460) + 0x10));
}

s32 Actor_UpdateHelper_023(s32 val_a, s32 val_b)
{
    MichFlagBitset *bitset = npc_unpack_ptr(val_a);

    if (val_b < 0x4650) {
        s32 byte_idx = val_b >> 3;
        s32 bit_idx = val_b & 7;

        bitset->flag_bits[byte_idx] |= (u8)(1U << (u32)bit_idx);
    }
    return 0;
}

void Actor_UpdateHelper_024(s32 val_a)
{
    void *obj = npc_unpack_ptr(val_a);

    if ((s8)Actor_GetOrSetField_055(obj) == 1) {
        Actor_GetOrSetField_054(obj, 5);
        Actor_GetOrSetField_053(obj, 0);
    }
}

s32 Actor_GetOrSetField_053(void *obj_a, s32 val_b)
{
    MichNpcGlobalFlags *flags = obj_a;

    (void)val_b;
    flags->flags_bc = (flags->flags_bc & ACTOR_NPC_FLAG_BC_CLEAR) | ACTOR_NPC_FLAG_BC_ACTIVE;
    return (s32)flags->flags_bc;
}

s32 Actor_GetOrSetField_054(void *obj_a, s32 val_b)
{
    MichNpcGlobalFlags *flags = obj_a;

    flags->state_c0 = (s8)val_b;
    return (s32)(s8)val_b;
}

s32 Actor_GetOrSetField_055(void *obj_a)
{
    MichNpcGlobalFlags *flags = obj_a;

    return (s32)flags->state_c0;
}

s32 Actor_ProcessStep_044(s32 val_a)
{
    void *task = npc_unpack_ptr(val_a);
    s32 frame;

    for (frame = 0; frame < 6; frame++) {
        while (g_ActorBuffer_001 != 0) {
            Core_ProcessStep_088(task, 0, 0, 0);
        }
        Core_ProcessStep_088(task, 0, 0, 0);
    }

    npc_play_ui_se(ACTOR_NPC_SE_BANK_SPECIAL, 0xA);
    Core_ProcessStep_087(task);
    return 0;
}

static void npc_handle_045_state6(MichNpcActor *self, s16 area_hi, s16 area_lo)
{
    MichNpcWorld *world = npc_unpack_ptr(self->world_ptr);
    s32 *actor_table = npc_unpack_ptr(world->actor_table_ptr);
    s32 frame = npc_get_anim_frame(self);

    if (frame == 0xF) {
        npc_play_spatial_se(ACTOR_NPC_SE_BANK_SPECIAL, 4, area_hi, area_lo);
    } else if (frame == 0x3C) {
        s32 bone;
        npc_play_spatial_se(ACTOR_NPC_SE_BANK_SPECIAL, 0x23, area_hi, area_lo);
        npc_play_spatial_se(ACTOR_NPC_SE_BANK_SPECIAL, 5, area_hi, area_lo);
        for (bone = 0x25; bone <= 0x2E; bone++) {
            Render_UpdateHelper_041(npc_pack_ptr(g_ActorWorldTable), bone, self->model_node);
        }
    } else if (frame == 0x6E) {
        npc_play_spatial_se(ACTOR_NPC_SE_BANK_SPECIAL, 6, area_hi, area_lo);
    } else if (frame == 0x82) {
        npc_play_spatial_se(ACTOR_NPC_SE_BANK_SPECIAL, 7, area_hi, area_lo);
    }

    if (npc_get_anim_frame(self) == 0x76) {
        void *partner = npc_unpack_ptr(actor_table[1]);
        Actor_UpdateHelper_022(g_VtableBuffer_001);
        Audio_GetOrSetField_051(partner, 0);
        Actor_GetOrSetField_040(partner, 0);
        Render_UpdateHelper_076(world->actor_table_ptr, 0, 0);
    }

    if (Actor_UpdateHelper_025(npc_pack_ptr(self)) != 0) {
        void *partner = npc_unpack_ptr(actor_table[1]);
        if (Actor_GetOrSetField_035(partner) >= 0) {
            npc_alert_partner(self);
        }
        /* TODO: game_protos.h omits s32 flag ($a1 = 0) */
        Actor_ProcessStep_061(self);
        self->ai_state = 4;
        self->sub_state = -0x708;
    }

    npc_sync_render_pos(self);
}

s32 Actor_ProcessStep_045(void *obj_a)
{
    MichNpcActor *self = obj_a;
    MichNpcWorld *world = npc_unpack_ptr(self->world_ptr);
    s32 *actor_table = npc_unpack_ptr(world->actor_table_ptr);
    MichVec3 sound_pos;
    s16 area_hi = 0;
    s16 area_lo = 0;

    sound_pos.x = self->pos.x;
    sound_pos.y = self->pos.y;
    sound_pos.z = self->pos.z;

    Core_GetOrSetField_037();
    Actor_TrigCalc_001(
        ACTOR_NPC_RAY_MASK_ALL,
        npc_pack_ptr(&sound_pos),
        npc_pack_ptr(&area_hi),
        npc_pack_ptr(&area_lo),
        7,
        100.0f,
        3000.0f);
    Core_GetOrSetField_038();

    switch (self->ai_state) {
    case 0:
    case 2:
        Actor_UpdateHelper_019(self, 0);
        return 0;

    case 1:
        Actor_ProcessStep_055(self);
        Actor_UpdateHelper_019(self, 1);
        self->model_node = Camera_ProcessStep_005(
            npc_unpack_ptr(Render_UpdateHelper_034(npc_pack_ptr(self))),
            ACTOR_NPC_TAG_I);
        return 0;

    case 3:
        npc_sync_render_pos(self);
        self->ai_state = 4;
        self->state_timer = 0;
        self->rect_1430.origin_x = ACTOR_NPC_SE_BANK_SPECIAL;
        self->rect_1430.origin_y = 0;
        Audio_ProcessStep_007(npc_pack_ptr(&self->rect_1430));
        break;

    case 4:
    {
        s32 prev_sub = self->sub_state;
        self->sub_state = prev_sub + 1;
        if (prev_sub >= 0x259) {
            MichVec3 partner_pos;

            Actor_UpdateHelper_022(g_VtableBuffer_001);
            Actor_GetOrSetField_047(npc_unpack_ptr(actor_table[1]));
            self->anim_id = 1;
            Render_ProcessStep_115(npc_pack_ptr(self), self->anim_id, 0, 0);
            self->ai_state = 6;
            Audio_GetOrSetField_043(npc_unpack_ptr(actor_table[1]), &partner_pos);
            self->yaw = atan2f(partner_pos.x - self->pos.x, partner_pos.z - self->pos.z);
            Actor_UpdateHelper_018(self, 0.0f, self->yaw, 0.0f);
            switch (self->sub_state) {
            case 0x1E:
            case 0x78:
            case 0x96:
            case 0x12C:
            case 0x186:
            case 0x1C2:
            case 0x21C:
                npc_play_spatial_se(ACTOR_NPC_SE_BANK_SPECIAL, 1, area_hi, area_lo);
                break;
            default:
                break;
            }
        } else {
            switch (self->sub_state) {
            case 0x1E:
            case 0x78:
            case 0x96:
            case 0x12C:
            case 0x186:
            case 0x1C2:
            case 0x21C:
                npc_play_spatial_se(ACTOR_NPC_SE_BANK_SPECIAL, 1, area_hi, area_lo);
                break;
            default:
                break;
            }
            npc_sync_render_pos(self);
        }
        break;
    }

    case 5:
        Actor_TrigCalc_016(self, 1);
        npc_sync_render_pos(self);
        break;

    case 6:
        npc_handle_045_state6(self, area_hi, area_lo);
        break;

    case 7:
    case 8:
        break;

    case 9:
        self->ai_state = 4;
        break;

    default:
        break;
    }

    Render_UpdateHelper_035(self);
    {
        MichNpcModelNode *node = npc_unpack_ptr(self->model_node);
        npc_spawn_effect(self, &node->pos);
    }

    if (((self->flags_d48 >> ACTOR_NPC_HIT_BITS_SHIFT) & ACTOR_NPC_HIT_BITS_MASK) != 0U) {
        s32 pick = rand() % 3;
        s32 root_model = Render_UpdateHelper_034(npc_pack_ptr(self));
        s32 bone;

        if (pick == 0) {
            self->model_node = Camera_ProcessStep_005(npc_unpack_ptr(root_model), ACTOR_NPC_TAG_S);
        } else if (pick == 1) {
            self->model_node = Camera_ProcessStep_005(npc_unpack_ptr(root_model), ACTOR_NPC_TAG_I);
        } else if (pick == 2) {
            self->model_node = Camera_ProcessStep_005(npc_unpack_ptr(root_model), ACTOR_NPC_TAG_N);
        } else {
            self->model_node = Camera_ProcessStep_005(npc_unpack_ptr(root_model), ACTOR_NPC_TAG_Z);
        }

        self->model_node = Camera_ProcessStep_005(npc_unpack_ptr(root_model), ACTOR_NPC_TAG_Z);
        for (bone = 0x1E; bone <= 0x24; bone += 2) {
            Render_UpdateHelper_041(npc_pack_ptr(g_ActorWorldTable), bone, self->model_node);
        }
        self->model_node = Camera_ProcessStep_005(npc_unpack_ptr(root_model), ACTOR_NPC_TAG_N);

        self->flags_d48 &= ACTOR_NPC_HIT_BITS_CLEAR;
        self->sub_state = 0;
        /* TODO: game_protos.h declares Core_UpdateHelper_039(void); binary passes (Actor_ProcessStep_044, 0, 4, 0, 0). */
        Core_UpdateHelper_039();

        self->state_timer += 1;
        if (self->state_timer >= 3) {
            Actor_ProcessStep_066(self);
            Actor_GetOrSetField_010(self->render_f30, 6);
            npc_play_spatial_se(ACTOR_NPC_SE_BANK_SPECIAL, 0xB, area_hi, area_lo);
            Audio_UpdateHelper_005(npc_pack_ptr(&self->rect_1430));
        }
    }

    return 0;
}
