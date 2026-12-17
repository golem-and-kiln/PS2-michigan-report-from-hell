/* Character controller state machines and projectile/movement helpers. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#include "sdk/ee_sdk.h"
#pragma clang diagnostic pop
#include "game_protos.h"
#include "actor/character_ctrl.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

static void *char_ctrl_decode_ptr(s32 addr) {
    void *ptr = NULL;
    u32 raw = (u32)addr;

    memcpy(&ptr, &raw, sizeof(raw));
    return ptr;
}

static s32 char_ctrl_encode_ptr(void *ptr) {
    u32 raw = 0;

    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)raw;
}

static f32 char_ctrl_wrap_angle(f32 angle) {
    if (angle < -CHAR_CTRL_PI) {
        return angle + CHAR_CTRL_TWO_PI;
    }
    if (angle > CHAR_CTRL_PI) {
        return angle - CHAR_CTRL_TWO_PI;
    }
    return angle;
}

static void char_ctrl_play_sfx(s32 bank, s32 sfx_id, s16 pan_left, s16 pan_right) {
    MichRectConfig pkt;

    ViewportRect_InitDefault(&pkt);
    pkt.origin_x = bank;
    pkt.origin_y = sfx_id;
    Audio_ProcessStep_009(char_ctrl_encode_ptr(&pkt), (s32)pan_left, (s32)pan_right);
}

static s32 char_ctrl_get_slot_state(MichCharActor *self) {
    s32 handle = Actor_GetOrSetField_037(char_ctrl_encode_ptr(self));
    u32 slot_val = ResourceHandle_GetSlotValue(char_ctrl_decode_ptr(handle), 0);

    return Actor_GetOrSetField_036(char_ctrl_decode_ptr((s32)slot_val));
}

static void char_ctrl_calc_probe(const MichVec3 *pos, s16 *pan_left, s16 *pan_right) {
    MichVec3 probe_pos;

    probe_pos = *pos;
    Core_GetOrSetField_037();
    Actor_TrigCalc_001(
        0x3FFF,
        char_ctrl_encode_ptr(&probe_pos),
        char_ctrl_encode_ptr(pan_left),
        char_ctrl_encode_ptr(pan_right),
        7,
        100.0f,
        1000.0f);
    Core_GetOrSetField_038();
}

static void char_ctrl_step_forward(MichCharActor *self) {
    MichVec3 next_pos;

    next_pos.x = self->pos_1380.x + (self->speed_13ec * sinf(self->yaw_13e4));
    next_pos.y = self->pos_1380.y;
    next_pos.z = self->pos_1380.z + (self->speed_13ec * cosf(self->yaw_13e4));
    Actor_UpdateHelper_017(char_ctrl_encode_ptr(self), char_ctrl_encode_ptr(&next_pos));
}

static void char_ctrl_commit_anim(MichCharActor *self) {
    MichVec4 anim_pos;
    MichVec4 anim_rot;

    anim_pos.x = self->pos_1380.x;
    anim_pos.y = self->pos_1380.y;
    anim_pos.z = self->pos_1380.z;
    anim_pos.w = 1.0f;
    anim_rot.x = 0.0f;
    anim_rot.y = 0.0f;
    anim_rot.z = 0.0f;
    anim_rot.w = 1.0f;
    Core_GetOrSetField_037();
    Anim_ProcessStep_029(
        char_ctrl_encode_ptr(&self->anim_d20),
        char_ctrl_encode_ptr(&anim_pos),
        char_ctrl_encode_ptr(&anim_rot),
        1);
    Core_GetOrSetField_038();
}

static void char_ctrl_update_render_pos(MichCharActor *self) {
    MichCharActorInfo *info = char_ctrl_decode_ptr(self->info_db0);

    /* game_protos.h declares Actor_GetOrSetField_009(void); binary passes (render_f30, pos_1380, g_ActorTable_001[type]). */
    (void)info;
    Actor_GetOrSetField_009();
}

static s32 char_ctrl_ray_probe(MichCharActor *self, f32 angle, f32 range, MichVec4 *origin) {
    MichVec4 dir;

    dir.x = (f32)((f64)sinf(angle) * (f64)range);
    dir.y = 0.0f;
    dir.z = (f32)((f64)cosf(angle) * (f64)range);
    dir.w = 1.0f;
    return Render_ProcessStep_172(
        self->sensor_dbc,
        char_ctrl_encode_ptr(&dir),
        char_ctrl_encode_ptr(origin));
}

static s32 char_ctrl_ray_probe_f32(MichCharActor *self, f32 angle, f32 range, MichVec4 *origin) {
    MichVec4 dir;

    dir.x = range * sinf(angle);
    dir.y = 0.0f;
    dir.z = range * cosf(angle);
    dir.w = 1.0f;
    return Render_ProcessStep_172(
        self->sensor_dbc,
        char_ctrl_encode_ptr(&dir),
        char_ctrl_encode_ptr(origin));
}

s32 Actor_TrigCalc_008(void *obj_a) {
    MichCharTask *task = obj_a;
    f32 init_quat[4];
    MichVec3 target_pos;
    MichVec3 secondary_pos;
    MichCharSpawnFx *fx;
    MichCharCamObj *cam_obj;
    void *actor;
    void *target;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 dist;
    f32 step_speed;
    f32 vert_speed;

    init_quat[0] = 0.0f;
    init_quat[1] = 0.0f;
    init_quat[2] = 0.0f;
    init_quat[3] = 1.0f;

    actor = char_ctrl_decode_ptr(task->actor_ptr_04);
    target = char_ctrl_decode_ptr(task->target_ptr_08);

    fx = char_ctrl_decode_ptr(Render_ProcessStep_121(
        char_ctrl_encode_ptr(g_ActorWorldTable),
        0x22,
        init_quat,
        char_ctrl_encode_ptr(init_quat)));
    cam_obj = char_ctrl_decode_ptr(Camera_ProcessStep_005(
        char_ctrl_decode_ptr(Render_UpdateHelper_034(Actor_GetOrSetField_028(task->actor_ptr_04))),
        CHAR_CTRL_CAM_TAG_SHOA));
    Audio_GetOrSetField_043(target, &target_pos);

    vert_speed = 5.0f;
    fx->pos_24.x = cam_obj->pos_70.x;
    fx->pos_24.y = cam_obj->pos_70.y;
    fx->pos_24.z = cam_obj->pos_70.z;

    dx = target_pos.x - cam_obj->pos_70.x;
    dy = target_pos.y - cam_obj->pos_70.y;
    dz = target_pos.z - cam_obj->pos_70.z;
    dist = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
    step_speed = dist / 20.0f;

    if (fx->pos_24.y <= 120.0f) {
        fx->pos_24.y = 120.0f;
    }

    while (fx->state_40 == 4) {
        f32 sdx;
        f32 sdy;
        f32 sdz;
        f32 sdist;

        Audio_GetOrSetField_044(target, &secondary_pos);
        sdx = secondary_pos.x - fx->pos_24.x;
        sdy = secondary_pos.y - fx->pos_24.y;
        sdz = secondary_pos.z - fx->pos_24.z;
        sdist = sqrtf((sdx * sdx) + (sdy * sdy) + (sdz * sdz));

        if (sdist < 200.0f) {
            MichCharCtrlBlock *owner = char_ctrl_decode_ptr(Actor_GetOrSetField_041(actor));

            if (FlagBitset_TestBit(char_ctrl_decode_ptr(owner->bitset_2524), 0x51) != 0) {
                MichCharCtrlBlock *owner_check = char_ctrl_decode_ptr(Actor_GetOrSetField_041(actor));
                MichCharActorTable *tbl = char_ctrl_decode_ptr(owner_check->actor_table_2520);

                if (task->target_ptr_08 == tbl->target_04) {
                    Actor_ProcessStep_067(actor);
                }
            }
            while (g_ActorBuffer_001 != 0) {
                Core_ProcessStep_088(task, 0, 0, 0);
            }
            Core_ProcessStep_088(task, 0, 0, 0);
        } else {
            do {
                f32 yaw = atan2f(target_pos.x - fx->pos_24.x, target_pos.z - fx->pos_24.z);

                fx->pos_24.x += step_speed * sinf(yaw);
                fx->pos_24.z += step_speed * cosf(yaw);
                fx->pos_24.y += vert_speed;
                vert_speed -= 1.0f;
                while (g_ActorBuffer_001 != 0) {
                    Core_ProcessStep_088(task, 0, 0, 0);
                }
                Core_ProcessStep_088(task, 0, 0, 0);
            } while (fx->pos_24.y > 120.0f);
            fx->pos_24.y = 120.0f;
        }
    }

    Actor_GetOrSetField_044(actor, Actor_GetOrSetField_045(actor));
    return Core_ProcessStep_087(task);
}

s32 Actor_GetOrSetField_044(void *obj_a, s32 val_b) {
    MichCharActor *self = obj_a;

    self->phase_mask_1408 = val_b;
    return val_b;
}

s32 Actor_GetOrSetField_045(void *obj_a) {
    MichCharActor *self = obj_a;

    return self->phase_mask_1408;
}

static void char_ctrl_step_42_substate(MichCharActor *self) {
    if (self->substate_1400 == 1) {
        if (self->timer_140c-- <= 0) {
            MichVec3 target_pos;
            f32 desired_yaw;
            f32 delta_yaw;

            Actor_ProcessStep_057(char_ctrl_encode_ptr(self), 1000.0f);
            if (self->alert_flag_1414 != 0) {
                self->substate_1400 = 2;
                return;
            }
            Audio_GetOrSetField_043(char_ctrl_decode_ptr(self->target_db8), &target_pos);
            desired_yaw = atan2f(target_pos.x - self->pos_1380.x, target_pos.z - self->pos_1380.z);
            delta_yaw = desired_yaw - self->yaw_13e4;
            if (delta_yaw <= CHAR_CTRL_PI) {
                if (delta_yaw < -CHAR_CTRL_PI) {
                    self->yaw_13e4 += CHAR_CTRL_TWO_PI;
                }
            } else {
                self->yaw_13e4 -= CHAR_CTRL_TWO_PI;
            }
            self->yaw_13e4 = char_ctrl_wrap_angle(
                self->yaw_13e4 + ((desired_yaw - self->yaw_13e4) / 5.0f));
            Actor_UpdateHelper_018(self, 0.0f, self->yaw_13e4, 0.0f);
            if (fabs((f64)(self->yaw_13e4 - desired_yaw)) < CHAR_CTRL_TURN_EPS_RAD) {
                self->substate_1400 = 4;
                self->hit_count_1418 = 0;
            } else {
                Actor_ProcessStep_065(self);
                self->substate_1400 = 0;
            }
        }
    } else if (self->substate_1400 == 2) {
        MichVec3 target_pos;
        f32 desired_yaw;
        f32 delta_yaw;

        Audio_GetOrSetField_043(char_ctrl_decode_ptr(self->target_db8), &target_pos);
        desired_yaw = atan2f(target_pos.x - self->pos_1380.x, target_pos.z - self->pos_1380.z);
        delta_yaw = desired_yaw - self->yaw_13e4;
        if (delta_yaw <= CHAR_CTRL_PI) {
            if (delta_yaw < -CHAR_CTRL_PI) {
                self->yaw_13e4 += CHAR_CTRL_TWO_PI;
            }
        } else {
            self->yaw_13e4 -= CHAR_CTRL_TWO_PI;
        }
        self->yaw_13e4 = char_ctrl_wrap_angle(
            self->yaw_13e4 + ((desired_yaw - self->yaw_13e4) / 5.0f));
        Actor_UpdateHelper_018(self, 0.0f, self->yaw_13e4, 0.0f);
        if (fabs((f64)(self->yaw_13e4 - desired_yaw)) < CHAR_CTRL_TURN_EPS_RAD) {
            self->substate_1400 = 4;
            self->hit_count_1418 = 0;
        } else {
            Actor_ProcessStep_065(self);
            self->substate_1400 = 0;
        }
    } else if (self->substate_1400 == 4) {
        Actor_ProcessStep_065(self);
        self->substate_1400 = 0;
    } else {
        self->alert_flag_1414 = 0;
        self->substate_1400 = 1;
        self->timer_140c = (rand() % 0x1E) * 2;
    }
}

s32 Actor_ProcessStep_042(void *obj_a) {
    MichCharActor *self = obj_a;
    MichVec3 probe_pos;
    s16 pan_left = 0;
    s16 pan_right = 0;
    s32 slot_state;

    if (self->cam_dc0 != 0) {
        MichCharCamObj *cam = char_ctrl_decode_ptr(self->cam_dc0);

        probe_pos = cam->pos_70;
    } else {
        probe_pos = self->pos_1380;
    }
    char_ctrl_calc_probe(&probe_pos, &pan_left, &pan_right);

    switch (self->state_13fc) {
        case 0:
        case 2:
            return Actor_UpdateHelper_019(self, 0);
        case 1:
            Actor_ProcessStep_055(self);
            return Actor_UpdateHelper_019(self, 1);
        case 3:
            char_ctrl_update_render_pos(self);
            self->state_13fc = 4;
            self->substate_1400 = 0;
            self->cam_dc0 = Camera_ProcessStep_005(
                char_ctrl_decode_ptr(Render_UpdateHelper_034(char_ctrl_encode_ptr(self))),
                CHAR_CTRL_CAM_TAG_SHOA);
            break;
        case 4:
            slot_state = Render_GetOrSetField_033(self);
            if (slot_state == 0x0A) {
                char_ctrl_play_sfx(0x5D, 0, pan_left, pan_right);
                char_ctrl_step_42_substate(self);
            } else if (slot_state == 0x01) {
                char_ctrl_step_42_substate(self);
            }
            break;
        case 5:
            char_ctrl_update_render_pos(self);
            break;
        case 6:
            if (Actor_UpdateHelper_025(char_ctrl_encode_ptr(self)) != 0) {
                Actor_ProcessStep_061(self);
                self->state_13fc = 4;
                char_ctrl_update_render_pos(self);
            } else {
                char_ctrl_update_render_pos(self);
                slot_state = Render_GetOrSetField_033(self);
                if (slot_state == 0x0B) {
                    char_ctrl_play_sfx(0x5D, 2, pan_left, pan_right);
                } else if (slot_state == 0x1B) {
                    char_ctrl_play_sfx(0x5D, 3, pan_left, pan_right);
                    /* TODO: game_protos.h declares Core_UpdateHelper_039(void); binary passes (Actor_TrigCalc_008, 0, 4, self, self->target_db8). */
                    Core_UpdateHelper_039();
                }
            }
            break;
        case 8:
            slot_state = Render_GetOrSetField_033(self);
            if (slot_state == 0x12) {
                char_ctrl_play_sfx(0x5D, 4, pan_left, pan_right);
            } else if (slot_state == 0x14C) {
                char_ctrl_play_sfx(0x5D, 8, pan_left, pan_right);
            } else if (slot_state == 0x3C || slot_state == 0x56 || slot_state == 0x6C ||
                       slot_state == 0x85 || slot_state == 0x99 || slot_state == 0xB4 ||
                       slot_state == 0xCD || slot_state == 0xE5 || slot_state == 0x127) {
                char_ctrl_play_sfx(0x5D, 5 + (rand() % 3), pan_left, pan_right);
            }
            break;
        case 9:
            self->state_13fc = 4;
            break;
        default:
            break;
    }

    Render_UpdateHelper_035(self);
    if (self->cam_dc0 != 0) {
        MichCharCamObj *cam = char_ctrl_decode_ptr(self->cam_dc0);
        MichVec4 cam_pos;
        MichVec4 cam_rot;

        cam_pos.x = cam->pos_70.x;
        cam_pos.y = cam->pos_70.y;
        cam_pos.z = cam->pos_70.z;
        cam_pos.w = 1.0f;
        cam_rot.x = 0.0f;
        cam_rot.y = 0.0f;
        cam_rot.z = 0.0f;
        cam_rot.w = 1.0f;
        Core_GetOrSetField_037();
        Anim_ProcessStep_029(
            char_ctrl_encode_ptr(&self->anim_d20),
            char_ctrl_encode_ptr(&cam_pos),
            char_ctrl_encode_ptr(&cam_rot),
            1);
        Core_GetOrSetField_038();
    } else {
        char_ctrl_commit_anim(self);
    }

    {
        MichCharCtrlBlock *ctrl = char_ctrl_decode_ptr(self->ctrl_dc8);

        if (FlagBitset_TestBit(char_ctrl_decode_ptr(ctrl->bitset_2524), 0x2C) != 0 &&
            self->state_13fc != 2) {
            FlagBitset_ClearBit(char_ctrl_decode_ptr(ctrl->bitset_2524), 0x2C);
            self->state_13fc = 2;
        }
    }
    return 0;
}

static void char_ctrl_step_09_path(MichCharActor *self) {
    if (self->path_substate_1404 == 0) {
        self->path_substate_1404 = 1;
        self->speed_13ec = 1.5f;
        Actor_ProcessStep_062(self);
    } else if (self->path_substate_1404 == 1) {
        MichCharWaypoint *wp = char_ctrl_decode_ptr(self->path_dc4);
        MichCharWaypoint *wp_node = char_ctrl_decode_ptr(wp->next_or_pos_04);
        f32 dx = wp_node->pos_08.x - self->pos_1380.x;
        f32 dy = wp_node->pos_08.y - self->pos_1380.y;
        f32 dz = wp_node->pos_08.z - self->pos_1380.z;
        f32 dist = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
        f32 desired_yaw = atan2f(dx, dz);
        f32 delta_yaw = desired_yaw - self->yaw_13e4;

        if (delta_yaw <= CHAR_CTRL_PI) {
            if (delta_yaw < -CHAR_CTRL_PI) {
                self->yaw_13e4 += CHAR_CTRL_TWO_PI;
            }
        } else {
            self->yaw_13e4 -= CHAR_CTRL_TWO_PI;
        }
        self->yaw_13e4 = char_ctrl_wrap_angle(
            self->yaw_13e4 + ((desired_yaw - self->yaw_13e4) / 10.0f));
        Actor_UpdateHelper_018(self, 0.0f, self->yaw_13e4, 0.0f);
        if (dist <= 50.0f) {
            self->path_substate_1404 = 3;
            return;
        }
        char_ctrl_step_forward(self);
        Actor_ProcessStep_057(char_ctrl_encode_ptr(self), 1000.0f);
        if (self->alert_flag_1414 != 0) {
            self->state_13fc = 5;
        }
        return;
    } else if (self->path_substate_1404 == 3) {
        MichCharWaypoint *wp = char_ctrl_decode_ptr(self->path_dc4);

        self->path_substate_1404 = 0;
        self->path_dc4 = wp->next_or_pos_04;
    } else {
        MichCharWaypoint *wp = char_ctrl_decode_ptr(self->path_dc4);

        self->path_substate_1404 = 0;
        self->path_dc4 = wp->next_or_pos_04;
    }

    Actor_ProcessStep_057(char_ctrl_encode_ptr(self), 1000.0f);
    if (self->alert_flag_1414 != 0) {
        self->state_13fc = 5;
    }
}

static void char_ctrl_step_09_finish_grab(MichCharActor *self) {
    void *target = char_ctrl_decode_ptr(self->target_db8);

    if (Actor_GetOrSetField_035(target) < 0) {
        Audio_ProcessStep_054(target);
    }
    self->anim_id_141c = 3;
    Render_ProcessStep_114(char_ctrl_encode_ptr(self), self->anim_id_141c);
    if (Actor_GetOrSetField_035(target) < 0) {
        self->state_13fc = 7;
        Audio_ProcessStep_054(target);
        Actor_GetOrSetField_034(target, 0);
    } else {
        Audio_GetOrSetField_055(target, 0xC, 0, 0);
        Actor_UpdateHelper_022(g_VtableBuffer_001);
        Actor_GetOrSetField_047(target);
        Actor_UpdateHelper_021(target, self->yaw_13e4, 5.0f);
        self->state_13fc = 7;
    }
}

s32 Actor_TrigCalc_009(void *obj_a) {
    MichCharActor *self = obj_a;
    s16 pan_left = 0;
    s16 pan_right = 0;
    s32 slot_state;

    char_ctrl_calc_probe(&self->pos_1380, &pan_left, &pan_right);

    switch (self->state_13fc) {
        case 0:
        case 2:
            return Actor_UpdateHelper_019(self, 0);
        case 1:
            Actor_ProcessStep_055(self);
            self->timer_140c = 0x3C;
            self->cam_dc0 = Camera_ProcessStep_005(
                char_ctrl_decode_ptr(Render_UpdateHelper_034(char_ctrl_encode_ptr(self))),
                CHAR_CTRL_CAM_TAG_KETUC);
            self->sound_1430.origin_x = 0x5B;
            self->sound_1430.origin_y = 0;
            return Audio_ProcessStep_007(char_ctrl_encode_ptr(&self->sound_1430));
        case 3:
            Audio_ProcessStep_010(char_ctrl_encode_ptr(&self->sound_1430), (s32)pan_left, (s32)pan_right);
            if (self->timer_140c-- == 0) {
                Audio_UpdateHelper_005(char_ctrl_encode_ptr(&self->sound_1430));
                Actor_UpdateHelper_019(self, 1);
                self->state_13fc = 4;
                self->path_substate_1404 = 0;
            }
            break;
        case 4:
            char_ctrl_step_09_path(self);
            break;
        case 5: {
            MichVec3 target_pos;

            Audio_GetOrSetField_043(char_ctrl_decode_ptr(self->target_db8), &target_pos);
            if (target_pos.z < -28500.0f) {
                self->alert_flag_1414 = 0;
                self->path_substate_1404 = 0;
                self->state_13fc = 4;
            } else {
                Actor_TrigCalc_016(self, 0);
                slot_state = char_ctrl_get_slot_state(self);
                if (slot_state == 0) {
                    char_ctrl_play_sfx(0x5B, 1, pan_left, pan_right);
                } else if (slot_state == 0x0A) {
                    char_ctrl_play_sfx(0x5B, 2, pan_left, pan_right);
                }
            }
            break;
        }
        case 6:
            slot_state = char_ctrl_get_slot_state(self);
            if (slot_state == 0 || slot_state == 0x0A || slot_state == 0x28) {
                char_ctrl_play_sfx(0x5B, 0x21, pan_left, pan_right);
            }
            if (Actor_UpdateHelper_025(char_ctrl_encode_ptr(self)) != 0) {
                char_ctrl_step_09_finish_grab(self);
            }
            break;
        case 7:
            slot_state = char_ctrl_get_slot_state(self);
            if (slot_state == 0x0A) {
                char_ctrl_play_sfx(0x5B, 0x1E + (rand() & 3), pan_left, pan_right);
            }
            Actor_TrigCalc_017(self);
            if (Actor_UpdateHelper_025(char_ctrl_encode_ptr(self)) != 0) {
                self->anim_id_141c = 4;
                Render_ProcessStep_114(char_ctrl_encode_ptr(self), self->anim_id_141c);
                Actor_ProcessStep_057(char_ctrl_encode_ptr(self), 300.0f);
                Actor_ProcessStep_064(self);
                self->substate_1400 = 0;
                self->timer_140c = ((rand() % 0x3C) * 2) + 0x78;
            }
            break;
        case 8:
            if (Actor_UpdateHelper_025(char_ctrl_encode_ptr(self)) != 0) {
                self->state_13fc = 2;
            } else {
                self->state_13fc = 4;
            }
            break;
        case 9:
            self->state_13fc = 4;
            break;
        default:
            break;
    }

    char_ctrl_commit_anim(self);
    char_ctrl_update_render_pos(self);
    Render_UpdateHelper_035(self);
    {
        MichCharCtrlBlock *ctrl = char_ctrl_decode_ptr(self->ctrl_dc8);

        if (FlagBitset_TestBit(char_ctrl_decode_ptr(ctrl->bitset_2524), 0x2D) != 0 &&
            self->state_13fc != 2 && self->state_13fc != 8) {
            self->state_13fc = 8;
            Actor_GetOrSetField_010(self->render_f30, 6);
            Actor_ProcessStep_066(self);
        }
    }
    return 0;
}

s32 Actor_UpdateHelper_021(void *obj_a, f32 scalar_a, f32 scalar_b) {
    MichCharActor *self = obj_a;

    self->target_yaw_3144 = scalar_a;
    self->yaw_turn_frames_3148 = (scalar_b == 0.0f) ? 1.0f : scalar_b;
    return Actor_GetOrSetField_046(obj_a, 1);
}

s32 Actor_GetOrSetField_046(void *obj_a, s32 val_b) {
    MichCharActor *self = obj_a;

    self->turn_mode_3140 = val_b;
    return 0;
}

s32 Actor_GetOrSetField_047(void *obj_a) {
    MichCharActor *self = obj_a;

    self->lock_flag_311c = 1;
    return 0;
}

s32 Actor_UpdateHelper_022(void *obj_a) {
    MichCharActor *self = obj_a;

    self->flags_bc &= CHAR_CTRL_FLAG_BIT31_MASK;
    return 0;
}

static void char_ctrl_step_10_roam(MichCharActor *self, s16 pan_left, s16 pan_right) {
    MichVec4 origin;
    f32 left_yaw;
    f32 right_yaw;
    s32 hit_center;
    s32 hit_left;
    s32 hit_right;
    MichCharCtrlBlock *ctrl;
    MichCharActorTable *tbl;
    MichVec3 target_pos;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 dist;
    s32 slot_state;

    origin.x = self->pos_1380.x;
    origin.y = self->pos_1380.y + 30.0f;
    origin.z = self->pos_1380.z;
    origin.w = 1.0f;

    hit_center = char_ctrl_ray_probe(self, self->yaw_13e4, 215.0f, &origin);
    left_yaw = char_ctrl_wrap_angle(self->yaw_13e4 - CHAR_CTRL_HALF_PI);
    hit_left = char_ctrl_ray_probe_f32(self, left_yaw, 500.0f, &origin);
    right_yaw = char_ctrl_wrap_angle(self->yaw_13e4 + CHAR_CTRL_HALF_PI);
    hit_right = char_ctrl_ray_probe_f32(self, right_yaw, 500.0f, &origin);

    if (hit_center == 0) {
        Actor_UpdateHelper_018(self, 0.0f, self->yaw_13e4, 0.0f);
        char_ctrl_step_forward(self);
    } else if ((rand() & 1) == 0) {
        if (hit_left != 0 && hit_right != 0) {
            f32 turn_yaw = char_ctrl_wrap_angle(self->yaw_13e4 + CHAR_CTRL_PI);

            Actor_UpdateHelper_018(self, 0.0f, turn_yaw, 0.0f);
        } else if (hit_left == 0) {
            Actor_UpdateHelper_018(self, 0.0f, left_yaw, 0.0f);
        } else {
            Actor_UpdateHelper_018(self, 0.0f, right_yaw, 0.0f);
        }
    } else {
        if (hit_right != 0 && hit_left != 0) {
            f32 turn_yaw = char_ctrl_wrap_angle(self->yaw_13e4 + CHAR_CTRL_PI);

            Actor_UpdateHelper_018(self, 0.0f, turn_yaw, 0.0f);
        } else if (hit_right == 0) {
            Actor_UpdateHelper_018(self, 0.0f, right_yaw, 0.0f);
        } else {
            Actor_UpdateHelper_018(self, 0.0f, left_yaw, 0.0f);
        }
    }

    ctrl = char_ctrl_decode_ptr(self->ctrl_dc8);
    tbl = char_ctrl_decode_ptr(ctrl->actor_table_2520);
    Audio_GetOrSetField_043(char_ctrl_decode_ptr(tbl->target_00), &target_pos);
    dx = target_pos.x - self->pos_1380.x;
    dy = target_pos.y - self->pos_1380.y;
    dz = target_pos.z - self->pos_1380.z;
    dist = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
    if (dist < 100.0f) {
        self->target_db8 = tbl->target_00;
        self->state_13fc = 6;
        /* binary passes a1=0; game_protos.h declares Actor_ProcessStep_065(void *obj_a). */
        Actor_ProcessStep_065(self);
    }

    slot_state = char_ctrl_get_slot_state(self);
    if (slot_state == 0) {
        char_ctrl_play_sfx(0x5B, 1, pan_left, pan_right);
    } else if (slot_state == 0x0A) {
        char_ctrl_play_sfx(0x5B, 2, pan_left, pan_right);
    }
}

s32 Actor_TrigCalc_010(void *obj_a) {
    MichCharActor *self = obj_a;
    s16 pan_left = 0;
    s16 pan_right = 0;
    s32 slot_state;

    char_ctrl_calc_probe(&self->pos_1380, &pan_left, &pan_right);

    switch (self->state_13fc) {
        case 0:
        case 2:
            return Actor_UpdateHelper_019(self, 0);
        case 1:
            Actor_ProcessStep_055(self);
            self->timer_140c = 0x3C;
            self->cam_dc0 = Camera_ProcessStep_005(
                char_ctrl_decode_ptr(Render_UpdateHelper_034(char_ctrl_encode_ptr(self))),
                CHAR_CTRL_CAM_TAG_KETUC);
            self->sound_1430.origin_x = 0x5B;
            self->sound_1430.origin_y = 0;
            return Audio_ProcessStep_007(char_ctrl_encode_ptr(&self->sound_1430));
        case 3:
            Audio_ProcessStep_010(char_ctrl_encode_ptr(&self->sound_1430), (s32)pan_left, (s32)pan_right);
            if (self->timer_140c-- == 0) {
                Audio_UpdateHelper_005(char_ctrl_encode_ptr(&self->sound_1430));
                Actor_UpdateHelper_019(self, 1);
                self->state_13fc = 4;
            }
            break;
        case 4:
            self->alert_flag_1414 = 1;
            /* binary passes a1=2; game_protos.h declares Actor_ProcessStep_064(void *obj_a). */
            Actor_ProcessStep_064(self);
            self->speed_13ec = 10.0f;
            break;
        case 5:
            char_ctrl_step_10_roam(self, pan_left, pan_right);
            break;
        case 6:
            slot_state = char_ctrl_get_slot_state(self);
            if (slot_state == 0 || slot_state == 0x0A || slot_state == 0x28) {
                char_ctrl_play_sfx(0x5B, 0x21, pan_left, pan_right);
            }
            if (Actor_UpdateHelper_025(char_ctrl_encode_ptr(self)) != 0) {
                void *target = char_ctrl_decode_ptr(self->target_db8);

                Actor_GetOrSetField_035(target);
                self->anim_id_141c = 3;
                Render_ProcessStep_114(char_ctrl_encode_ptr(self), self->anim_id_141c);
                if (Actor_GetOrSetField_035(target) >= 0) {
                    Audio_GetOrSetField_055(target, 0xC, 0, 0);
                    Actor_UpdateHelper_022(g_VtableBuffer_001);
                    Actor_GetOrSetField_047(target);
                    Actor_UpdateHelper_021(target, self->yaw_13e4, 5.0f);
                }
                self->state_13fc = 7;
            } else {
                Actor_GetOrSetField_035(char_ctrl_decode_ptr(self->target_db8));
            }
            break;
        case 7:
            slot_state = char_ctrl_get_slot_state(self);
            if (slot_state == 0x0A) {
                char_ctrl_play_sfx(0x5B, 0x1E + (rand() & 3), pan_left, pan_right);
            }
            Actor_TrigCalc_017(self);
            if (Actor_UpdateHelper_025(char_ctrl_encode_ptr(self)) != 0) {
                self->anim_id_141c = 4;
                Render_ProcessStep_114(char_ctrl_encode_ptr(self), self->anim_id_141c);
                Actor_ProcessStep_057(char_ctrl_encode_ptr(self), 300.0f);
                Actor_ProcessStep_064(self);
                self->substate_1400 = 0;
                self->timer_140c = ((rand() % 0x3C) * 2) + 0x78;
            }
            break;
        case 9: {
            MichVec3 knock_pos;

            Actor_GetOrSetField_031(self, &knock_pos);
            knock_pos.x += self->vel_x_1398;
            knock_pos.z += self->vel_z_13a0;
            self->vel_x_1398 *= 0.8f;
            self->vel_z_13a0 *= 0.8f;
            Actor_ProcessStep_038(char_ctrl_encode_ptr(self), knock_pos.x, knock_pos.y, knock_pos.z);
            if (self->vel_x_1398 < 1.0f && self->vel_z_13a0 < 1.0f) {
                self->state_13fc = 4;
            }
            break;
        }
        case 8:
        default:
            break;
    }

    char_ctrl_commit_anim(self);
    char_ctrl_update_render_pos(self);
    Audio_ProcessStep_010(char_ctrl_encode_ptr(&self->sound_1430), (s32)pan_left, (s32)pan_right);
    Render_UpdateHelper_035(self);
    {
        MichCharCtrlBlock *ctrl = char_ctrl_decode_ptr(self->ctrl_dc8);

        if (FlagBitset_TestBit(char_ctrl_decode_ptr(ctrl->bitset_2524), 0x1E) != 0 &&
            self->state_13fc != 2 && self->state_13fc != 8) {
            self->flags_d48 &= CHAR_CTRL_D48_LOW27_MASK;
            self->state_13fc = 2;
            Actor_GetOrSetField_010(self->render_f30, 6);
        }
    }
    return 0;
}
