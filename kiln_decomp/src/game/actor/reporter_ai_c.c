/* Reporter AI behavior state machines (Actor_TrigCalc_014 and Actor_TrigCalc_015). */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "sdk/ee_sdk.h"
#include "game_protos.h"
#include "actor/reporter_ai_c.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

static void *repc_unpack_ptr(s32 raw) {
    u32 addr = (u32)raw;
    u64 addr64 = (u64)addr;
    void *ptr = NULL;

    if (sizeof(ptr) == 4) {
        memcpy(&ptr, &addr, sizeof(addr));
    } else {
        memcpy(&ptr, &addr64, sizeof(addr64));
    }
    return ptr;
}

static s32 repc_pack_ptr(void *ptr) {
    u32 addr = 0;

    if (sizeof(ptr) == 4) {
        memcpy(&addr, &ptr, sizeof(addr));
    } else {
        u64 addr64 = 0;
        memcpy(&addr64, &ptr, sizeof(addr64));
        addr = (u32)addr64;
    }
    return (s32)addr;
}

static MichReporterCWaypoint s_repc_wp_ring_a[4] = {
    { 0, 0, 400.0f, 5.0f, 463.0f },
    { 0, 0, -728.0f, 5.0f, 503.0f },
    { 0, 0, 441.0f, 5.0f, 521.0f },
    { 0, 0, 1284.0f, 5.0f, 535.0f }
};
static s32 s_repc_wp_init = 0;

static void repc_ensure_wp_ring_a(void) {
    if (s_repc_wp_init != 0) {
        return;
    }
    s_repc_wp_ring_a[0].next_ptr = (u32)repc_pack_ptr(&s_repc_wp_ring_a[3]);
    s_repc_wp_ring_a[0].prev_ptr = (u32)repc_pack_ptr(&s_repc_wp_ring_a[1]);
    s_repc_wp_ring_a[1].next_ptr = (u32)repc_pack_ptr(&s_repc_wp_ring_a[0]);
    s_repc_wp_ring_a[1].prev_ptr = (u32)repc_pack_ptr(&s_repc_wp_ring_a[2]);
    s_repc_wp_ring_a[2].next_ptr = (u32)repc_pack_ptr(&s_repc_wp_ring_a[1]);
    s_repc_wp_ring_a[2].prev_ptr = (u32)repc_pack_ptr(&s_repc_wp_ring_a[3]);
    s_repc_wp_ring_a[3].next_ptr = (u32)repc_pack_ptr(&s_repc_wp_ring_a[2]);
    s_repc_wp_ring_a[3].prev_ptr = (u32)repc_pack_ptr(&s_repc_wp_ring_a[0]);
    s_repc_wp_init = 1;
}

static s32 repc_is_ring_a_endpoint(MichReporterCWaypoint *wp) {
    if (wp == &s_repc_wp_ring_a[0] || wp == &s_repc_wp_ring_a[3]) {
        return 1;
    }
    if ((wp->x == 400.0f && wp->z == 463.0f) || (wp->x == 1284.0f && wp->z == 535.0f)) {
        return 1;
    }
    return 0;
}

static void repc_play_sfx(s32 sfx_id, s16 pan_left, s16 pan_right) {
    MichRectConfig rect;

    ViewportRect_InitDefault(&rect);
    rect.origin_x = REPC_AUDIO_SFX_GROUP;
    rect.origin_y = sfx_id;
    Audio_ProcessStep_009(repc_pack_ptr(&rect), (s32)pan_left, (s32)pan_right);
}

static s32 repc_get_anim_kind(MichReporterCActor *self) {
    const MichResourceHandle *handle = repc_unpack_ptr(Actor_GetOrSetField_037(repc_pack_ptr(self)));
    void *slot = repc_unpack_ptr((s32)ResourceHandle_GetSlotValue(handle, 0));

    return Actor_GetOrSetField_036(slot);
}

static void repc_call_field009(MichReporterCActor *self) {
    MichReporterCAux *aux = repc_unpack_ptr((s32)self->aux_db0_ptr);
    f32 radius = 0.0f;

    memcpy(&radius, &g_ActorTable_001[aux->size_kind_0c], sizeof(radius));
    (void)radius;
    /* TODO: game_protos.h declares 0-arg Actor_GetOrSetField_009; binary passes $f12, &field_f30, &pos_x. */
    Actor_GetOrSetField_009();
}

static f32 repc_wrap_angle(f32 angle) {
    if (angle < -REPC_PI) {
        return angle + REPC_TWO_PI;
    }
    if (angle > REPC_PI) {
        return angle - REPC_TWO_PI;
    }
    return angle;
}

static s32 repc_steer_to_waypoint(MichReporterCActor *self) {
    MichReporterCWaypoint *cur_wp = repc_unpack_ptr((s32)self->wp_dc4_ptr);
    MichReporterCWaypoint *prev_wp = repc_unpack_ptr((s32)cur_wp->prev_ptr);
    f32 dx = prev_wp->x - self->pos_x;
    f32 dz = prev_wp->z - self->pos_z;
    f32 dist = sqrtf((dx * dx) + (dz * dz));
    f32 target_yaw = atan2f(dx, dz);
    f32 diff = target_yaw - self->yaw_13e4;

    if (diff > REPC_PI) {
        self->yaw_13e4 += REPC_TWO_PI;
    } else if (diff < -REPC_PI) {
        self->yaw_13e4 -= REPC_TWO_PI;
    }

    self->yaw_13e4 = repc_wrap_angle(self->yaw_13e4 + ((target_yaw - self->yaw_13e4) / 10.0f));
    Actor_UpdateHelper_018(self, 0.0f, self->yaw_13e4, 0.0f);

    if (dist <= REPC_REACH_RADIUS) {
        self->sub_state_1404 = 3;
        return 1;
    }
    return 0;
}

static void repc_advance_forward(MichReporterCActor *self) {
    f32 next_pos[3];

    next_pos[0] = self->pos_x + (self->move_speed_13ec * sinf(self->yaw_13e4));
    next_pos[1] = self->pos_y;
    next_pos[2] = self->pos_z + (self->move_speed_13ec * cosf(self->yaw_13e4));
    Actor_UpdateHelper_017(repc_pack_ptr(self), repc_pack_ptr(next_pos));
}

static void repc_step14_case4(MichReporterCActor *self, s16 pan_left, s16 pan_right) {
    MichReporterCWorld *world = repc_unpack_ptr((s32)self->world_dc8_ptr);
    s32 kind;

    switch (self->sub_state_1404) {
    case 0:
        self->sub_state_1404 = 1;
        self->move_speed_13ec = 1.0f;
        /* TODO: game_protos.h omits $a1 (0) for Actor_ProcessStep_062. */
        Actor_ProcessStep_062(self);
        break;
    case 1:
        if (repc_steer_to_waypoint(self) == 0) {
            repc_advance_forward(self);
        }
        break;
    case 3:
    default:
        self->sub_state_1404 = 0;
        {
            MichReporterCWaypoint *wp = repc_unpack_ptr((s32)self->wp_dc4_ptr);
            self->wp_dc4_ptr = wp->prev_ptr;
        }
        break;
    }

    kind = repc_get_anim_kind(self);
    if (kind == 0x26 || kind == 0x4E) {
        repc_play_sfx((rand() % 4) + 9, pan_left, pan_right);
    }
    self->sub_phase_1400 = 0;

    if (world->state_2580 == 4 && world->state_2584 == 3) {
        self->timer_140c = ((rand() % 60) * 2) + 0x384;
        if (FlagBitset_TestBit(repc_unpack_ptr((s32)world->bitset_ptr), REPC_FLAG_TRIGGER_A) == 0) {
            MichReporterCPlayerTable *players = repc_unpack_ptr((s32)world->players_ptr);

            Actor_ProcessStep_056(repc_pack_ptr(self));
            self->target_db8 = players->p1;
            /* TODO: game_protos.h omits $a1 (0) for Actor_ProcessStep_064. */
            Actor_ProcessStep_064(self);
        }
    } else {
        Actor_ProcessStep_056(repc_pack_ptr(self));
        Actor_ProcessStep_064(self);
        self->timer_140c = ((rand() % 60) * 2) + 0x78;
    }

    repc_call_field009(self);
}

static void repc_step14_case5(MichReporterCActor *self, s16 pan_left, s16 pan_right) {
    MichReporterCWorld *world = repc_unpack_ptr((s32)self->world_dc8_ptr);
    MichReporterCPlayerTable *players;
    s32 kind;

    switch (self->sub_phase_1400) {
    case 0:
        self->move_speed_13ec = 1.0f;
        kind = repc_get_anim_kind(self);
        if (kind == 2 || kind == 0x14) {
            repc_play_sfx((rand() % 4) + 7, pan_left, pan_right);
        }
        if (FlagBitset_TestBit(repc_unpack_ptr((s32)world->bitset_ptr), REPC_FLAG_TRIGGER_A) == 0) {
            s32 prev = self->timer_140c;
            self->timer_140c = prev - 1;
            if (prev == 0) {
                self->sub_phase_1400 = 2;
                self->anim_id_141c = 2;
                Render_ProcessStep_116(repc_pack_ptr(self), self->anim_id_141c, 0, 0, 0);
            }
        }
        break;
    case 1:
        self->move_speed_13ec = 4.0f;
        kind = repc_get_anim_kind(self);
        if (kind == 0 || kind == 0xA) {
            repc_play_sfx((rand() % 4) + 3, pan_left, pan_right);
        }
        break;
    case 2:
        /* TODO: game_protos.h omits $a1 (anim_id_141c) for Actor_UpdateHelper_025. */
        if (Actor_UpdateHelper_025(repc_pack_ptr(self)) != 0) {
            self->sub_phase_1400 = 1;
            self->timer_140c = ((rand() % 100) * 2) + 0x78;
            /* TODO: game_protos.h omits $a1 (2) for Actor_ProcessStep_064. */
            Actor_ProcessStep_064(self);
        }
        break;
    default:
        break;
    }

    Actor_ProcessStep_057(repc_pack_ptr(self), REPC_STOP_HIGH_RAD);
    players = repc_unpack_ptr((s32)world->players_ptr);
    self->target_db8 = players->p1;
    if (Actor_TrigCalc_016(self, 1) != 0) {
        self->anim_id_141c = 4;
        Render_ProcessStep_114(repc_pack_ptr(self), self->anim_id_141c);
        Actor_ProcessStep_057(repc_pack_ptr(self), REPC_STOP_LOW_RAD);
        Actor_ProcessStep_064(self);
        self->sub_phase_1400 = 0;
    }
    repc_call_field009(self);
}

static void repc_step14_case6(MichReporterCActor *self, s16 pan_left, s16 pan_right) {
    MichReporterCWorld *world = repc_unpack_ptr((s32)self->world_dc8_ptr);
    s32 kind;

    Render_ProcessStep_182((s32)self->render_dbc, 0x137, 0);
    kind = repc_get_anim_kind(self);
    if (kind == 0 || kind == 0xA || kind == 0x28) {
        repc_play_sfx(0x21, pan_left, pan_right);
    }

    if (Actor_UpdateHelper_025(repc_pack_ptr(self)) != 0 &&
        FlagBitset_TestBit(repc_unpack_ptr((s32)world->bitset_ptr), REPC_FLAG_TRIGGER_A) == 0) {
        if (Actor_UpdateHelper_035((s32)world->bitset_ptr) == 0) {
            Actor_ProcessStep_067(self);
            self->state_13fc = 7;
            self->timer_140c = 0;
        } else {
            self->anim_id_141c = 4;
            Render_ProcessStep_114(repc_pack_ptr(self), self->anim_id_141c);
        }
    }
    repc_call_field009(self);
}

static void repc_step14_case7(MichReporterCActor *self, s16 pan_left, s16 pan_right) {
    s32 kind = repc_get_anim_kind(self);

    if (kind == 0xA) {
        s32 node = Render_UpdateHelper_034((s32)self->target_db8);
        if (node != 0) {
            (void)rand();
            Render_UpdateHelper_042(repc_pack_ptr(g_ActorWorldTable), node);
        }
    } else if (kind == 0x12) {
        if (Actor_GetOrSetField_035(repc_unpack_ptr((s32)self->target_db8)) >= 6 &&
            Audio_UpdateHelper_038(repc_unpack_ptr((s32)self->target_db8)) != 0) {
            /* TODO: game_protos.h omits $a2/$a3/$t0 (0, 1, 0) for Audio_GetOrSetField_056. */
            Audio_GetOrSetField_056(repc_unpack_ptr((s32)self->target_db8), 0x12);
        }
    }

    self->timer_140c++;
    if ((self->timer_140c % 90) == 0) {
        s32 node_id = Render_UpdateHelper_034((s32)self->target_db8);
        if (node_id != 0) {
            MichReporterCRenderNode *node = repc_unpack_ptr(node_id);
            MichVec4 pos_tmp;

            Audio_GetOrSetField_044(repc_unpack_ptr((s32)self->target_db8), &pos_tmp);
            pos_tmp.x = node->x_70;
            pos_tmp.y += 5.0f;
            pos_tmp.z = node->z_78;
            Render_ProcessStep_125(repc_pack_ptr(g_ActorWorldTable), &pos_tmp);
        }
    }
    if ((self->timer_140c % 75) == 0) {
        repc_play_sfx((rand() % 4) + 0x1E, pan_left, pan_right);
    }

    Actor_TrigCalc_017(self);
    if (Actor_UpdateHelper_025(repc_pack_ptr(self)) != 0) {
        self->anim_id_141c = 4;
        Render_ProcessStep_114(repc_pack_ptr(self), self->anim_id_141c);
        Actor_ProcessStep_057(repc_pack_ptr(self), REPC_STOP_LOW_RAD);
        Actor_ProcessStep_064(self);
        self->sub_phase_1400 = 0;
    }
    repc_call_field009(self);
}

static void repc_step14_common_tail(MichReporterCActor *self, s16 pan_left, s16 pan_right) {
    MichReporterCWorld *world = repc_unpack_ptr((s32)self->world_dc8_ptr);
    MichVec4 anim_pos;
    MichVec4 anim_rot;

    if (world->state_2580 == 4 && world->state_2584 == 3) {
        MichFlagBitset *bitset = repc_unpack_ptr((s32)world->bitset_ptr);
        MichReporterCWaypoint *wp;

        if (FlagBitset_TestBit(bitset, REPC_FLAG_SCRIPT_64) != 0) {
            FlagBitset_ClearBit(bitset, REPC_FLAG_SCRIPT_64);
            self->wp_dc4_ptr = (u32)repc_pack_ptr(&s_repc_wp_ring_a[0]);
            self->move_speed_13ec = 8.0f;
        }
        if (FlagBitset_TestBit(bitset, REPC_FLAG_SCRIPT_65) != 0) {
            Render_ProcessStep_116(repc_pack_ptr(self), 7, 0x3F, 1, 0);
            Actor_UpdateHelper_023(repc_pack_ptr(bitset), REPC_FLAG_SCRIPT_64);
            self->state_13fc = 10;
            Actor_ProcessStep_038(repc_pack_ptr(self), 400.0f, 5.0f, 522.0f);
            Actor_UpdateHelper_018(self, 0.0f, -1.57f, 0.0f);
        }

        wp = repc_unpack_ptr((s32)self->wp_dc4_ptr);
        if (repc_is_ring_a_endpoint(wp) != 0 && self->pos_x < 700.0f &&
            Audio_UpdateHelper_046(repc_pack_ptr(bitset), REPC_FLAG_SCRIPT_15F) == 0) {
            if (Actor_UpdateHelper_035(repc_pack_ptr(bitset)) == 0) {
                Actor_ProcessStep_108(bitset);
                Actor_ProcessStep_109(bitset, REPC_FLAG_SCRIPT_15F);
                Actor_GetOrSetField_033(bitset);
            } else {
                Audio_ProcessStep_064(repc_pack_ptr(bitset), REPC_FLAG_SCRIPT_15F);
            }
        }
    }

    anim_pos.x = self->pos_x;
    anim_pos.y = self->pos_y;
    anim_pos.z = self->pos_z;
    anim_pos.w = 1.0f;
    anim_rot.x = 0.0f;
    anim_rot.y = 0.0f;
    anim_rot.z = 0.0f;
    anim_rot.w = 1.0f;

    Core_GetOrSetField_037();
    Anim_ProcessStep_029(repc_pack_ptr(self->anim_d20), repc_pack_ptr(&anim_pos), repc_pack_ptr(&anim_rot), 1);
    Core_GetOrSetField_038();
    Audio_ProcessStep_010(repc_pack_ptr(&self->sound_1430), (s32)pan_left, (s32)pan_right);
    Render_UpdateHelper_035(self);
    Actor_Vu0Transform_001(self);

    if ((self->flags_d48 >> 27) != 0U) {
        MichReporterCPlayerTable *plist = repc_unpack_ptr((s32)self->plist_db4_ptr);

        self->flags_d48 &= REPC_FLAGS_MASK_CLEAR_TOP5;
        Actor_ProcessStep_057(repc_pack_ptr(self), REPC_STOP_MID_RAD);
        self->target_db8 = plist->p1;
        /* TODO: game_protos.h omits $a1 (0) for Actor_ProcessStep_064. */
        Actor_ProcessStep_064(self);
    }
}

s32 Actor_TrigCalc_014(void *obj_a) {
    MichReporterCActor *self = obj_a;
    MichVec4 probe_pos;
    s16 pan_left = 0;
    s16 pan_right = 0;
    s32 prev_timer;
    MichReporterCWorld *world;

    repc_ensure_wp_ring_a();
    probe_pos.x = self->pos_x;
    probe_pos.y = self->pos_y;
    probe_pos.z = self->pos_z;
    probe_pos.w = 0.0f;
    Core_GetOrSetField_037();
    Actor_TrigCalc_001(
        0x3FFF,
        repc_pack_ptr(&probe_pos),
        repc_pack_ptr(&pan_left),
        repc_pack_ptr(&pan_right),
        7,
        REPC_AUDIO_RANGE_NEAR,
        REPC_AUDIO_RANGE_FAR
    );
    Core_GetOrSetField_038();

    switch (self->state_13fc) {
    case 0:
    case 2:
        Actor_UpdateHelper_019(self, 0);
        return 0;
    case 1:
        Actor_ProcessStep_055(self);
        self->cam_dc0 = Camera_ProcessStep_005(repc_unpack_ptr(Render_UpdateHelper_034(repc_pack_ptr(self))), REPC_TAG_KETUC);
        self->sub_state_1404 = 0;
        self->timer_140c = 0x12C;
        return 0;
    case 3:
        Audio_ProcessStep_010(repc_pack_ptr(&self->sound_1430), (s32)pan_left, (s32)pan_right);
        Actor_UpdateHelper_019(self, 1);
        prev_timer = self->timer_140c;
        self->timer_140c = prev_timer - 1;
        if (prev_timer <= 0) {
            self->state_13fc = 4;
            Audio_UpdateHelper_005(repc_pack_ptr(&self->sound_1430));
            self->sub_state_1404 = 0;
        }
        break;
    case 4:
        repc_step14_case4(self, pan_left, pan_right);
        break;
    case 5:
        repc_step14_case5(self, pan_left, pan_right);
        break;
    case 6:
        repc_step14_case6(self, pan_left, pan_right);
        break;
    case 7:
        repc_step14_case7(self, pan_left, pan_right);
        break;
    case 8:
        repc_call_field009(self);
        world = repc_unpack_ptr((s32)self->world_dc8_ptr);
        if (FlagBitset_TestBit(repc_unpack_ptr((s32)world->bitset_ptr), REPC_FLAG_SCRIPT_66) != 0) {
            Actor_GetOrSetField_010(self->render_f30, 6);
        }
        return 0;
    case 9:
        self->state_13fc = 4;
        break;
    case 10:
        repc_call_field009(self);
        world = repc_unpack_ptr((s32)self->world_dc8_ptr);
        if (FlagBitset_TestBit(repc_unpack_ptr((s32)world->bitset_ptr), REPC_FLAG_SCRIPT_66) != 0) {
            Actor_GetOrSetField_010(self->render_f30, 6);
            self->state_13fc = 8;
        }
        return 0;
    default:
        break;
    }

    repc_step14_common_tail(self, pan_left, pan_right);
    return 0;
}

static void repc_step15_case4(MichReporterCActor *self, s16 pan_left, s16 pan_right) {
    MichReporterCWorld *world = repc_unpack_ptr((s32)self->world_dc8_ptr);
    s32 prev_timer;
    s32 kind;

    switch (self->sub_state_1404) {
    case 0:
        prev_timer = self->timer_140c;
        self->timer_140c = prev_timer - 1;
        if (prev_timer <= 0) {
            self->sub_state_1404 = 1;
            self->move_speed_13ec = 1.5f;
            /* TODO: game_protos.h omits $a1 (0) for Actor_ProcessStep_062. */
            Actor_ProcessStep_062(self);
        }
        break;
    case 1:
        kind = repc_get_anim_kind(self);
        if (kind == 0x1B || kind == 0x38 || kind == 0x6E || kind == 0x82) {
            repc_play_sfx((rand() % 3) + 7, pan_left, pan_right);
        }
        if (repc_steer_to_waypoint(self) == 0) {
            repc_advance_forward(self);
        }
        break;
    case 3: {
        MichReporterCWaypoint *wp;

        self->sub_state_1404 = 0;
        self->timer_140c = 1;
        wp = repc_unpack_ptr((s32)self->wp_dc4_ptr);
        self->wp_dc4_ptr = wp->prev_ptr;
        wp = repc_unpack_ptr((s32)self->wp_dc4_ptr);
        if (wp->prev_ptr == (u32)repc_pack_ptr(wp)) {
            self->state_13fc = 6;
        }
        break;
    }
    default:
        self->sub_state_1404 = 0;
        {
            MichReporterCWaypoint *wp = repc_unpack_ptr((s32)self->wp_dc4_ptr);
            self->wp_dc4_ptr = wp->prev_ptr;
        }
        break;
    }

    if (self->sub_state_1404 != 0) {
        self->target_vec_x = 18111.0f;
        self->target_vec_y = 5.0f;
        self->target_vec_z = -673.0f;
        Actor_ProcessStep_058(repc_pack_ptr(self), 1);
        if (self->alert_flag_1414 != 0) {
            MichReporterCPlayerTable *players = repc_unpack_ptr((s32)world->players_ptr);

            if (players->p3 != self->target_db8) {
                self->target_db8 = players->p1;
            }
            Actor_ProcessStep_064(self);
            if (self->state_13fc == 5) {
                self->sub_phase_1400 = 0;
                self->timer_140c = 0x1C2;
            }
        }
    }
}

static void repc_step15_case5(MichReporterCActor *self, s16 pan_left, s16 pan_right) {
    MichReporterCWorld *world = repc_unpack_ptr((s32)self->world_dc8_ptr);
    MichReporterCPlayerTable *players;
    s32 kind;

    switch (self->sub_phase_1400) {
    case 0:
        self->move_speed_13ec = 1.5f;
        kind = repc_get_anim_kind(self);
        if (kind == 0x1B || kind == 0x38 || kind == 0x6E || kind == 0x82) {
            repc_play_sfx((rand() % 3) + 7, pan_left, pan_right);
        } else {
            s32 prev = self->timer_140c;
            self->timer_140c = prev - 1;
            if (prev <= 0) {
                self->sub_phase_1400 = 2;
                self->anim_id_141c = 2;
                Render_ProcessStep_116(repc_pack_ptr(self), self->anim_id_141c, 0, 0, 0);
            }
        }
        break;
    case 1:
        self->move_speed_13ec = 8.0f;
        kind = repc_get_anim_kind(self);
        if (kind == 9 || kind == 0x12) {
            repc_play_sfx((rand() % 3) + 3, pan_left, pan_right);
        }
        break;
    case 2:
        if (Actor_UpdateHelper_025(repc_pack_ptr(self)) != 0) {
            self->sub_phase_1400 = 1;
            self->timer_140c = ((rand() % 100) * 2) + 0x78;
            Actor_ProcessStep_064(self);
        }
        break;
    default:
        break;
    }

    self->target_vec_x = 18111.0f;
    self->target_vec_y = 5.0f;
    self->target_vec_z = -673.0f;
    Actor_ProcessStep_058(repc_pack_ptr(self), 1);

    players = repc_unpack_ptr((s32)world->players_ptr);
    if (players->p3 != self->target_db8) {
        self->target_db8 = players->p1;
    }
    Actor_TrigCalc_016(self, 0);
}

static void repc_step15_case6(MichReporterCActor *self, s16 pan_left, s16 pan_right) {
    MichReporterCWorld *world = repc_unpack_ptr((s32)self->world_dc8_ptr);
    MichReporterCPlayerTable *players;
    s32 kind = repc_get_anim_kind(self);

    if (kind == 0 || kind == 0xA) {
        repc_play_sfx(1, pan_left, pan_right);
    } else if (kind == 0x28) {
        repc_play_sfx(0xB, pan_left, pan_right);
    }

    if (Actor_UpdateHelper_025(repc_pack_ptr(self)) == 0) {
        return;
    }

    players = repc_unpack_ptr((s32)world->players_ptr);
    if (players->p1 == self->target_db8) {
        if (Actor_UpdateHelper_035((s32)world->bitset_ptr) != 0) {
            return;
        }
    }
    if (players->p3 == self->target_db8) {
        Audio_ProcessStep_066((s32)world->bitset_ptr, REPC_AUDIO_EVT_DONE);
    } else {
        self->target_db8 = players->p1;
    }

    self->anim_id_141c = 3;
    Render_ProcessStep_114(repc_pack_ptr(self), self->anim_id_141c);
    self->state_13fc = 7;
    Actor_ProcessStep_067(self);
}

static void repc_step15_case7(MichReporterCActor *self, s16 pan_left, s16 pan_right) {
    s32 kind = repc_get_anim_kind(self);

    if (kind == 0xA) {
        s32 node;

        (void)rand();
        if (Actor_GetOrSetField_035(repc_unpack_ptr((s32)self->target_db8)) >= 6 &&
            Audio_UpdateHelper_038(repc_unpack_ptr((s32)self->target_db8)) != 0) {
            Audio_GetOrSetField_056(repc_unpack_ptr((s32)self->target_db8), 0x12);
        }
        node = Render_UpdateHelper_034((s32)self->target_db8);
        if (node != 0) {
            MichReporterCPlayerTable *plist = repc_unpack_ptr((s32)self->plist_db4_ptr);

            (void)rand();
            if (plist->p3 != self->target_db8) {
                MichVec4 pos_tmp;
                Audio_GetOrSetField_044(repc_unpack_ptr((s32)self->target_db8), &pos_tmp);
                Render_UpdateHelper_042(repc_pack_ptr(g_ActorWorldTable), node);
            }
        }
    }

    self->timer_140c++;
    if ((self->timer_140c % 75) == 0) {
        repc_play_sfx((rand() % 4) + 0x1E, pan_left, pan_right);
    }
    Actor_TrigCalc_017(self);
    if (Actor_UpdateHelper_025(repc_pack_ptr(self)) != 0) {
        self->anim_id_141c = 4;
        Render_ProcessStep_114(repc_pack_ptr(self), self->anim_id_141c);
        self->sub_phase_1400 = 0;
        self->timer_140c = ((rand() % 60) * 2) + 0x78;
    }
}

s32 Actor_TrigCalc_015(void *obj_a) {
    MichReporterCActor *self = obj_a;
    MichVec4 probe_pos;
    MichVec4 anim_pos;
    MichVec4 anim_rot;
    s16 pan_left = 0;
    s16 pan_right = 0;
    s32 prev_timer;

    probe_pos.x = self->pos_x;
    probe_pos.y = self->pos_y;
    probe_pos.z = self->pos_z;
    probe_pos.w = 0.0f;
    Core_GetOrSetField_037();
    Actor_TrigCalc_001(
        0x3FFF,
        repc_pack_ptr(&probe_pos),
        repc_pack_ptr(&pan_left),
        repc_pack_ptr(&pan_right),
        7,
        REPC_AUDIO_RANGE_NEAR,
        REPC_AUDIO_RANGE_FAR
    );
    Core_GetOrSetField_038();

    switch (self->state_13fc) {
    case 0:
    case 2:
        Actor_UpdateHelper_019(self, 0);
        return 0;
    case 1:
        Actor_ProcessStep_055(self);
        self->cam_dc0 = Camera_ProcessStep_005(repc_unpack_ptr(Render_UpdateHelper_034(repc_pack_ptr(self))), REPC_TAG_AGOG);
        self->sub_state_1404 = 0;
        self->timer_140c = 0x96;
        self->sound_1430 = REPC_AUDIO_SFX_GROUP;
        self->sound_1434 = 0;
        Audio_ProcessStep_007(repc_pack_ptr(&self->sound_1430));
        return 0;
    case 3:
        Audio_ProcessStep_010(repc_pack_ptr(&self->sound_1430), (s32)pan_left, (s32)pan_right);
        Actor_UpdateHelper_019(self, 1);
        prev_timer = self->timer_140c;
        self->timer_140c = prev_timer - 1;
        if (prev_timer <= 0) {
            Audio_UpdateHelper_005(repc_pack_ptr(&self->sound_1430));
            self->state_13fc = 4;
            self->timer_140c = 0x1C2;
        }
        break;
    case 4:
        repc_step15_case4(self, pan_left, pan_right);
        break;
    case 5:
        repc_step15_case5(self, pan_left, pan_right);
        break;
    case 6:
        repc_step15_case6(self, pan_left, pan_right);
        break;
    case 7:
        repc_step15_case7(self, pan_left, pan_right);
        break;
    case 8:
        return 0;
    case 9:
        if (self->anim_id_141c == 4) {
            self->state_13fc = 7;
        } else {
            self->sub_state_1404 = 0;
            self->state_13fc = 9;
            /* TODO: game_protos.h omits $a1 (0) for Actor_ProcessStep_061. */
            Actor_ProcessStep_061(self);
        }
        break;
    default:
        break;
    }

    anim_pos.x = self->pos_x;
    anim_pos.y = self->pos_y;
    anim_pos.z = self->pos_z;
    anim_pos.w = 1.0f;
    anim_rot.x = 0.0f;
    anim_rot.y = 0.0f;
    anim_rot.z = 0.0f;
    anim_rot.w = 1.0f;

    Core_GetOrSetField_037();
    Anim_ProcessStep_029(repc_pack_ptr(self->anim_d20), repc_pack_ptr(&anim_pos), repc_pack_ptr(&anim_rot), 1);
    Core_GetOrSetField_038();
    repc_call_field009(self);
    Core_GetOrSetField_008(
        self->core_dcc,
        self->pos_x,
        100.0f + self->pos_y,
        self->pos_z,
        self->yaw_13e4,
        self->move_speed_13ec
    );
    Render_UpdateHelper_035(self);

    if ((self->flags_d48 >> 27) != 0U) {
        self->flags_d48 &= REPC_FLAGS_MASK_CLEAR_TOP5;
        Actor_ProcessStep_057(repc_pack_ptr(self), REPC_STOP_MID_RAD);
        /* TODO: game_protos.h omits $a1 (0) for Actor_ProcessStep_064. */
        Actor_ProcessStep_064(self);
    }
    return 0;
}
