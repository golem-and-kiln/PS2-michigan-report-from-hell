/* Character sprite overlays, drone/follow camera updates, and particle effect emitters. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#include "sdk/ee_sdk.h"
#pragma clang diagnostic pop
#include "game_protos.h"
#include "actor/character_ctrl_c.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

static void *char_c_decode_ptr(s32 addr) {
    void *ptr = NULL;
    u32 raw = (u32)addr;

    memcpy(&ptr, &raw, sizeof(raw));
    return ptr;
}

static s32 char_c_encode_ptr(void *ptr) {
    u32 raw = 0;

    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)raw;
}

static f32 char_c_wrap_angle(f32 angle) {
    if (angle < -CHAR_CTRL_C_PI) {
        return angle + CHAR_CTRL_C_TWO_PI;
    }
    if (angle > CHAR_CTRL_C_PI) {
        return angle - CHAR_CTRL_C_TWO_PI;
    }
    return angle;
}

static f32 char_c_approach_angle(f32 current, f32 target, f32 factor) {
    f32 diff = target - current;

    if (diff <= CHAR_CTRL_C_PI) {
        if (diff < -CHAR_CTRL_C_PI) {
            current += CHAR_CTRL_C_TWO_PI;
        }
    } else {
        current -= CHAR_CTRL_C_TWO_PI;
    }
    return char_c_wrap_angle(current + ((target - current) * factor));
}

void Actor_UpdateHelper_028(void *obj_a, s32 val_b) {
    MichCharCSprite *self = obj_a;

    self->alpha_ac = val_b;
    if (self->alpha_ac < 0) {
        self->alpha_ac = 0;
    } else if (self->alpha_ac >= 0xFF) {
        self->alpha_ac = 0xFE;
    }
}

void Actor_ProcessStep_069(s32 val_a, s32 val_b, f32 scalar_a, f32 scalar_b) {
    MichCharCSprite *self = char_c_decode_ptr(val_a);
    s32 ivec[4];
    f32 fvec[4];
    s32 half_h;

    fvec[0] = scalar_a;
    fvec[1] = scalar_b;
    fvec[2] = 0.0f;
    fvec[3] = 0.0f;
    sceVu0FTOI4Vector(ivec, fvec);

    self->x_5c = ivec[0] + 0x6C00;
    half_h = ((s32)g_MathBuffer_001 << 4) / 2;
    self->y_60 = (ivec[1] - half_h) + 0x8000;
    self->tag_48 = val_b;
    self->flags_58 |= 1U;
}

s32 Actor_GetOrSetField_064(void *obj_a, s32 val_b) {
    MichCharCSprite *self = obj_a;

    self->draw_priority_54 = val_b;
    return 0;
}

s32 Actor_ProcessStep_070(void *obj_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e, s32 val_f) {
    MichCharCSprite *self = obj_a;
    s32 base = val_b * 4;

    if (val_b >= 0 && val_b <= 3) {
        self->color_bytes_b0[base + 0] = (u8)val_c;
        self->color_bytes_b0[base + 1] = (u8)val_d;
        self->color_bytes_b0[base + 2] = (u8)val_e;
        self->color_bytes_b0[base + 3] = (u8)val_f;
    }
    return 0;
}

s32 Actor_ProcessStep_071(void *obj_a, s32 val_b, s32 val_c, s32 val_d) {
    MichCharCSprite *self = obj_a;
    s32 base = val_b * 2;

    if (val_b >= 0 && val_b <= 3) {
        self->uv_pair_84[base + 0] = val_c;
        self->uv_pair_84[base + 1] = val_d;
    }
    return 0;
}

static s32 char_c_update_drone_aim(MichCharCDrone *self, s32 trigger_attack) {
    MichVec3 model_pos;
    MichVec3 target_pos;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 desired_yaw;
    f32 horiz_dist;
    f32 desired_pitch;

    Render_UpdateHelper_028(char_c_encode_ptr(&model_pos), self->model_ptr_18);
    Actor_GetOrSetField_022(&target_pos, &model_pos);
    target_pos.y += 130.0f;

    dx = target_pos.x - self->cam_pos_70.x;
    dy = target_pos.y - self->cam_pos_70.y;
    dz = target_pos.z - self->cam_pos_70.z;

    desired_yaw = atan2f(dx, dz);
    self->rot_90.y = char_c_approach_angle(self->rot_90.y, desired_yaw, 0.2f);

    horiz_dist = sqrtf((dx * dx) + (dz * dz));
    desired_pitch = atan2f(dy, horiz_dist);
    self->rot_90.x = char_c_approach_angle(self->rot_90.x, desired_pitch, 0.2f);

    Actor_ProcessStep_080(char_c_encode_ptr(self), char_c_encode_ptr(&self->rot_90), 1);

    if (sqrtf(dx + (dy * dy)) < 50.0f) {
        Render_GetOrSetField_037(char_c_decode_ptr(self->model_ptr_18), 0);
    }

    if (trigger_attack != 0) {
        if (self->ready_flag_34 == 0) {
            Render_ProcessStep_114(self->model_ptr_18, 0);
            Audio_UpdateHelper_003(0x4E, 0x3C);
            self->timer_30 = 0x28;
            self->state_04 = 6;
            self->active_00 = 1;
            self->attack_trigger_01 = 0;
        } else {
            if (self->sound_variant_2c == 0 || self->sound_variant_2c == 1) {
                Audio_UpdateHelper_003(self->voice_id_38, 0x75 + (rand() & 1));
                Render_UpdateHelper_033(self->model_ptr_18);
                self->state_04 = 2;
                Render_ProcessStep_114(self->model_ptr_18, 0);
            } else if (self->sound_variant_2c == 2 || self->sound_variant_2c == 3) {
                Render_UpdateHelper_033(self->model_ptr_18);
                self->state_04 = 2;
                Render_ProcessStep_114(self->model_ptr_18, 0);
            } else {
                self->state_04 = 2;
            }
        }
    }
    return 0;
}

s32 Actor_ProcessStep_072(void *obj_a) {
    MichCharCDrone *self = obj_a;
    s32 trigger_attack = 0;

    switch (self->phase_44) {
        case 0: {
            MichCharCCtrlBlock *ctrl = char_c_decode_ptr(
                Actor_GetOrSetField_065(char_c_decode_ptr(self->player_ptr_0c)));
            MichCharCActorTable *tbl = char_c_decode_ptr(ctrl->actor_table_2520);

            if (Actor_GetOrSetField_066(g_VtableBuffer_001) == 0 &&
                (s16)Actor_GetOrSetField_051(char_c_decode_ptr(tbl->target_04)) != 0x0A) {
                self->phase_44 = 1;
            } else {
                Audio_GetOrSetField_044(char_c_decode_ptr(tbl->target_04), &self->pos_50);
                Render_GetOrSetField_030(self->model_ptr_18, &self->pos_50);
            }
            break;
        }
        case 1: {
            f32 dx = self->anchor_f0.x - self->pos_50.x;
            f32 dz = self->anchor_f0.z - self->pos_50.z;
            f32 horiz_dist = sqrtf((dz * dz) + (dx * dx));
            f32 desired_yaw = atan2f(dx, dz);
            MichVec3 cur_rot;
            MichVec3 next_rot;

            Render_UpdateHelper_030(char_c_encode_ptr(&cur_rot), self->model_ptr_18);
            Actor_GetOrSetField_022(&next_rot, &cur_rot);
            next_rot.y = char_c_approach_angle(next_rot.y, desired_yaw, 0.2f);
            Render_UpdateHelper_027(self->model_ptr_18, &next_rot);
            if (fabs((f64)(desired_yaw - next_rot.y)) < CHAR_CTRL_C_TURN_EPS_RAD) {
                self->phase_44 = 2;
                if (horiz_dist > 100.0f) {
                    Render_ProcessStep_114(self->model_ptr_18, 0x0A);
                }
            }
            break;
        }
        case 2:
            if (Render_GetOrSetField_033(char_c_decode_ptr(self->model_ptr_18)) >= 0x0A) {
                self->phase_44 = 3;
            }
            break;
        case 3: {
            f32 dx = self->anchor_f0.x - self->pos_50.x;
            f32 dz = self->anchor_f0.z - self->pos_50.z;
            f32 horiz_dist = sqrtf((dz * dz) + (dx * dx));

            if (horiz_dist >= 80.0f) {
                Camera_Vu0Transform_007(
                    char_c_encode_ptr(&self->pos_50),
                    &self->pos_50,
                    &self->anchor_f0,
                    5.0f);
                Render_GetOrSetField_030(self->model_ptr_18, &self->pos_50);
            } else {
                self->phase_44 = 4;
                Render_ProcessStep_114(self->model_ptr_18, 0);
            }
            break;
        }
        case 4:
            if (Render_GetOrSetField_033(char_c_decode_ptr(self->model_ptr_18)) >= 0x14) {
                self->phase_44 = 5;
                Render_ProcessStep_114(self->model_ptr_18, 0x28);
            }
            break;
        case 5:
            if (Render_GetOrSetField_033(char_c_decode_ptr(self->model_ptr_18)) >= 0x12) {
                if (self->ready_flag_34 == 2) {
                    self->phase_44 = 6;
                    Render_UpdateHelper_033(self->model_ptr_18);
                    Audio_UpdateHelper_003(0x4E, 0x40);
                    self->timer_30 = 0;
                } else {
                    self->phase_44 = 6;
                    if (self->ready_flag_34 == 1) {
                        trigger_attack = 1;
                    } else if (self->timer_30++ >= 0x1F) {
                        trigger_attack = 1;
                    }
                }
            }
            break;
        case 6:
            if (self->timer_30++ >= 0x1F) {
                trigger_attack = 1;
            }
            break;
        default:
            break;
    }

    return char_c_update_drone_aim(self, trigger_attack);
}

s32 Actor_GetOrSetField_065(void *obj_a) {
    MichCharCPlayerOwner *player = obj_a;

    return player->ctrl_32ec;
}

s32 Actor_GetOrSetField_066(void *obj_a) {
    MichCharCActorFlagObj *obj = obj_a;

    return ((obj->flags_bc >> 13) & 1U) != 0U ? 1 : 0;
}

s32 Actor_ProcessStep_073(void *obj_a) {
    MichCharCDrone *self = obj_a;
    s32 finished;

    Camera_ProcessStep_049(char_c_encode_ptr(self), self->timer_30);
    self->timer_30++;
    if (self->timer_30 == 3) {
        Render_ProcessStep_114(self->model_ptr_18, 0);
    }
    finished = (self->timer_30 >= 0x28) ? 1 : 0;
    if ((Actor_TrigCalc_019(self) & 0xFF) != 0 && finished != 0) {
        self->state_04 = 3;
    }
    return self->timer_30;
}

s32 Actor_ProcessStep_074(void *obj_a) {
    MichCharCDrone *self = obj_a;

    switch (self->sound_variant_2c) {
        case 0:
        case 2:
            return (self->mode_28 * 2) + 0x321;
        case 1:
        case 3:
            return (self->mode_28 * 2) + 0x322;
        default:
            return -1;
    }
}

void Actor_ProcessStep_075(s32 val_a) {
    MichCharCDrone *self = char_c_decode_ptr(val_a);
    MichCharCCtrlBlock *ctrl;

    Actor_TrigCalc_019(self);
    ctrl = char_c_decode_ptr(self->ctrl_ptr_24);
    if (ctrl->stage_id_2580 == 4 && ctrl->scene_id_2584 == 5 &&
        FlagBitset_TestBit(char_c_decode_ptr(ctrl->bitset_2524), 0x10) != 0) {
        void *pad_raw = g_ActivePadState;
        MichCharCPadOverlay *pad = pad_raw;

        if ((pad->edge_132 & g_RenderConst_001) != 0U) {
            Audio_UpdateHelper_003(0x4E, 7);
            self->state_04 = 4;
            self->timer_30 = 0;
            self->active_00 = 1;
            self->attack_trigger_01 = 1;
        } else if ((pad->edge_132 & g_RenderConst_002) != 0U) {
            self->timer_30 = 0x28;
            self->state_04 = 6;
            self->active_00 = 1;
            self->attack_trigger_01 = 0;
        }
    }
}

s32 Actor_ProcessStep_076(s32 val_a, s32 val_b, s32 val_c) {
    MichCharCDrone *self = char_c_decode_ptr(val_a);
    MichVec3 model_pos;
    MichVec3 target_pos;
    s32 finished;
    f32 dx;
    f32 dy;
    f32 dz;

    (void)val_b;
    (void)val_c;

    Camera_ProcessStep_051(self, CHAR_CTRL_C_PI);
    finished = (self->timer_30++ >= 0x28) ? 1 : 0;

    Render_UpdateHelper_028(char_c_encode_ptr(&model_pos), self->model_ptr_18);
    Actor_GetOrSetField_022(&target_pos, &model_pos);
    target_pos.y += 130.0f;

    dx = target_pos.x - self->cam_pos_70.x;
    dy = target_pos.y - self->cam_pos_70.y;
    dz = target_pos.z - self->cam_pos_70.z;
    if (sqrtf((dz * dz) + (dx * dx) + (dy * dy)) < 50.0f) {
        Render_GetOrSetField_037(char_c_decode_ptr(self->model_ptr_18), 0);
    }

    if ((Actor_TrigCalc_020(self) & 0xFF) != 0 && finished != 0) {
        if (self->sound_variant_2c == 0 || self->sound_variant_2c == 1) {
            Audio_UpdateHelper_003(self->voice_id_38, 0x78 + (rand() % 3));
        }
        self->state_04 = 5;
    }
    return 0;
}

void Actor_UpdateHelper_029(s32 val_a) {
    MichCharCDrone *self = char_c_decode_ptr(val_a);

    Camera_TrigCalc_002(self);
    self->state_04 = 8;
}

s32 Actor_ProcessStep_077(void *obj_a, s32 val_b, s32 val_c) {
    MichCharCDrone *self = obj_a;
    MichVec3 model_pos;
    MichVec3 target_pos;
    s32 finished;
    s32 cam_done;
    f32 dx;
    f32 dy;
    f32 dz;

    (void)val_b;
    (void)val_c;

    if (self->ready_flag_34 != 0) {
        Camera_ProcessStep_049(char_c_encode_ptr(self), self->timer_30);
    }

    self->timer_30--;
    finished = (self->timer_30 <= 0) ? 1 : 0;

    Render_UpdateHelper_028(char_c_encode_ptr(&model_pos), self->model_ptr_18);
    Actor_GetOrSetField_022(&target_pos, &model_pos);
    target_pos.y += 130.0f;

    dx = target_pos.x - self->cam_pos_70.x;
    dy = target_pos.y - self->cam_pos_70.y;
    dz = target_pos.z - self->cam_pos_70.z;
    if (sqrtf((dz * dz) + (dx * dx) + (dy * dy)) < 40.0f) {
        Render_GetOrSetField_037(char_c_decode_ptr(self->model_ptr_18), 0);
    }

    cam_done = (self->ready_flag_34 != 0) ? (Actor_TrigCalc_021(self) & 0xFF) : 1;
    if (cam_done != 0 && finished != 0) {
        if (self->ready_flag_34 != 0 &&
            (self->sound_variant_2c == 0 || self->sound_variant_2c == 1)) {
            Audio_UpdateHelper_003(self->voice_id_38, 0x77);
        }
        self->state_04 = 7;
    }
    return 0;
}

s32 Actor_ProcessStep_078(void *obj_a) {
    MichCharCDrone *self = obj_a;

    self->state_04 = 8;
    if (self->ready_flag_34 != 0) {
        Camera_ProcessStep_050(self);
        Camera_GetOrSetField_013(char_c_decode_ptr(self->player_ptr_0c));
        self->ready_flag_34 = 1;
    } else {
        Actor_ProcessStep_079(self->player_ptr_0c, 1);
        self->ready_flag_34 = 1;
    }
    Audio_UpdateHelper_034(char_c_decode_ptr(self->sub_ptr_10), &self->pos_50);
    Audio_UpdateHelper_034(char_c_decode_ptr(self->player_ptr_0c), &self->cam_pos_70);
    return 0;
}

f32 Actor_ProcessStep_079(s32 val_a, s32 val_b) {
    MichCharCPlayerOwner *player = char_c_decode_ptr(val_a);

    Audio_GetOrSetField_047(player, 2);
    g_ActorGpState_007 = 0;
    g_ActorBuffer_004 = 0;

    if (val_b == 0) {
        Actor_GetOrSetField_034(player, 0);
        Audio_UpdateHelper_005(char_c_encode_ptr(player->sound_d50));
        player->state_30b8 = 2;
        player->cam_state_3034 = 0;
        player->cam_pitch_303c = 0;
        player->cam_roll_3040 = 0.0f;
        player->aim_pitch_d88 = 0;
    } else if (val_b == 1) {
        Audio_UpdateHelper_005(char_c_encode_ptr(player->sound_d50));
        player->state_30b8 = 2;
        player->cam_state_3034 = 0;
        player->cam_pitch_303c = 0;
        player->cam_yaw_delta_3038 = 0;
        player->aim_pitch_d88 = 0;
        player->cam_saved_pitch_3024 = 0;
        player->yaw_3020 = player->yaw_d8c;
        player->cam_lock_30e4 = 0;
        player->cam_roll_3040 = CHAR_CTRL_C_PI;
    } else {
        player->state_30b8 = 0x0D;
        Audio_UpdateHelper_005(char_c_encode_ptr(player->sound_d50));
    }
    return 0.0f;
}

static s32 char_c_update_follow_cam(
    MichCharCDrone *self,
    MichVec3 *pos_off,
    MichVec3 *rot_off,
    f32 pos_speed_scale,
    s32 use_dist_speed) {
    MichVec3 target_cam_pos;
    MichVec3 target_rot;
    MichVec3 cam_look;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 dist;
    f32 step_x;
    f32 step_y;
    f32 step_z;
    f32 move_speed;
    f32 yaw_adj;
    void *cam = char_c_decode_ptr(self->cam_ptr_1c);

    Camera_GetOrSetField_005(
        &target_cam_pos,
        self->cam_pos_70.x - pos_off->x,
        self->cam_pos_70.y - pos_off->y,
        self->cam_pos_70.z - pos_off->z);
    dist = sqrtf(
        (target_cam_pos.y * target_cam_pos.y) +
        (target_cam_pos.x * target_cam_pos.x) +
        (target_cam_pos.z * target_cam_pos.z));

    dx = self->rot_90.x - rot_off->x;
    dy = self->rot_90.y - rot_off->y;
    dz = self->rot_90.z - rot_off->z;
    Camera_GetOrSetField_005(&target_rot, dx, dy, dz);
    step_x = Camera_ProcessStep_033(&target_rot.x);
    step_y = Camera_ProcessStep_033(&target_rot.y);
    step_z = Camera_ProcessStep_033(&target_rot.z);

    self->rot_90.x = Camera_ProcessStep_034(
        char_c_encode_ptr(&self->rot_90.x), self->rot_90.x, rot_off->x, 0.12f * step_x);
    self->rot_90.y = Camera_ProcessStep_034(
        char_c_encode_ptr(&self->rot_90.y), self->rot_90.y, rot_off->y, 0.12f * step_y);
    self->rot_90.z = Camera_ProcessStep_034(
        char_c_encode_ptr(&self->rot_90.z), self->rot_90.z, rot_off->z, 0.12f * step_z);

    Actor_ProcessStep_080(char_c_encode_ptr(self), char_c_encode_ptr(&self->rot_90), 1);
    Anim_GetOrSetField_017(cam, &self->cam_pos_70.x, &self->cam_pos_70.y, &self->cam_pos_70.z);

    move_speed = use_dist_speed ? (0.1f * dist) : pos_speed_scale;
    Camera_Vu0Transform_007(
        char_c_encode_ptr(&self->cam_pos_70),
        &self->cam_pos_70,
        pos_off,
        move_speed);
    Anim_UpdateHelper_009(cam, &self->cam_pos_70);
    Camera_UpdateHelper_011(&cam_look, &self->cam_pos_70);

    yaw_adj = self->rot_90.y - CHAR_CTRL_C_HALF_PI;
    Camera_ProcessStep_033(&yaw_adj);
    cam_look.x += ((f32)g_ActivePadState->stick_axis_x / 127.0f) * (3.0f * sinf(yaw_adj));
    cam_look.z += ((f32)g_ActivePadState->stick_axis_x / 127.0f) * (3.0f * cosf(yaw_adj));
    Anim_UpdateHelper_009(cam, &cam_look);
    return 1;
}

s32 Actor_TrigCalc_019(void *obj_a) {
    MichCharCDrone *self = obj_a;

    return char_c_update_follow_cam(self, &self->offset_e_190, &self->offset_f_1a0, 0.0f, 1);
}

s32 Actor_TrigCalc_020(void *obj_a) {
    MichCharCDrone *self = obj_a;

    return char_c_update_follow_cam(self, &self->offset_a_150, &self->offset_b_160, 5.0f, 0);
}

s32 Actor_TrigCalc_021(void *obj_a) {
    MichCharCDrone *self = obj_a;

    return char_c_update_follow_cam(self, &self->offset_c_170, &self->offset_d_180, 5.0f, 0);
}

f32 Actor_ProcessStep_080(s32 val_a, s32 val_b, s32 val_c) {
    MichCharCDrone *self = char_c_decode_ptr(val_a);
    MichVec3 *base_rot = char_c_decode_ptr(val_b);
    MichVec3 target_eye;
    MichVec3 delta_eye;
    f32 step_x;
    f32 step_y;
    f32 out_x;
    f32 out_y;

    if (val_c == 0) {
        Camera_GetOrSetField_005(&target_eye, 0.0f, 0.0f, 0.0f);
    } else {
        MichPadState *pad = g_ActivePadState;
        f32 stick_pitch = (CHAR_CTRL_C_PITCH_SCALE * (f32)pad->stick_axis_y) / 127.0f;
        f32 stick_yaw = (CHAR_CTRL_C_YAW_SCALE * (f32)pad->stick_axis_x) / 127.0f;

        Camera_GetOrSetField_005(&target_eye, stick_pitch, stick_yaw, 0.0f);
    }

    Camera_GetOrSetField_005(
        &delta_eye,
        self->eye_offset_1b0.x - target_eye.x,
        self->eye_offset_1b0.y - target_eye.y,
        self->eye_offset_1b0.z - target_eye.z);
    step_x = Camera_ProcessStep_033(&delta_eye.x);
    step_y = Camera_ProcessStep_033(&delta_eye.y);
    Camera_ProcessStep_033(&delta_eye.z);

    self->eye_offset_1b0.x = Camera_ProcessStep_034(
        char_c_encode_ptr(&self->eye_offset_1b0.x),
        self->eye_offset_1b0.x,
        target_eye.x,
        0.12f * step_x);
    self->eye_offset_1b0.y = Camera_ProcessStep_034(
        char_c_encode_ptr(&self->eye_offset_1b0.y),
        self->eye_offset_1b0.y,
        target_eye.y,
        0.12f * step_y);

    out_x = base_rot->x + self->eye_offset_1b0.x;
    out_y = base_rot->y + self->eye_offset_1b0.y;
    Camera_ProcessStep_033(&out_x);
    Camera_ProcessStep_033(&out_y);
    Anim_UpdateHelper_012(char_c_decode_ptr(self->cam_ptr_1c), out_x, out_y, base_rot->z);
    return 0.0f;
}

void Actor_ProcessStep_081(void *obj_a) {
    MichCharCEffect *self = obj_a;

    self->buf_200 = 0;
    self->buf_ec0 = 0;
    Audio_GetOrSetField_024(self->sub_be0);
    Audio_GetOrSetField_013();
    Audio_GetOrSetField_015();
    Audio_GetOrSetField_017();
    Audio_GetOrSetField_007(self->sub_e10);
    Audio_GetOrSetField_011();
    Actor_GetOrSetField_067(self->delay_218);
    Actor_ProcessStep_082(char_c_encode_ptr(self));
}

void Actor_GetOrSetField_067(void *obj_a) {
    MichCharCDelayObj *obj = obj_a;

    obj->count_9c0 = 0x271;
}

void Actor_ProcessStep_082(s32 val_a) {
    MichCharCEffect *self = char_c_decode_ptr(val_a);

    Camera_GetOrSetField_005(&self->vec_00, 0.0f, 0.0f, 0.0f);
    Camera_GetOrSetField_005(&self->vec_10, 0.0f, 0.0f, 0.0f);
    Camera_GetOrSetField_005(&self->vec_1e0, 0.0f, 0.0f, 0.0f);
    Camera_GetOrSetField_005(&self->vec_1f0, 0.0f, 0.0f, 0.0f);

    if (self->buf_200 != 0) {
        Boot_ProcessStep_009(self->buf_200);
    }
    self->buf_200 = 0;
    self->eff_slot_b_aux_buf_204 = 0;
    Audio_GetOrSetField_010(self->sub_e10);

    if (self->buf_ec0 != 0) {
        Boot_ProcessStep_009(self->buf_ec0);
    }
    self->buf_ec0 = 0;
    self->eff_slot_b_param_208 = 0;
    self->eff_slot_b_param_20c = 0;
    self->eff_slot_b_param_210 = 0;
    self->eff_slot_b_param_214 = 0;
    Audio_UpdateHelper_017(self->sub_be0);
    self->eff_slot_b_state_c00 = 0;
}

void Actor_ProcessStep_083(void *obj_a, s32 val_b) {
    MichCharCEffect *self = obj_a;

    self->buf_5b8 = 0;
    self->handle_2f0 = 0;
    self->mode_f88 = val_b;
    Audio_GetOrSetField_024(self->sub_300);
    Audio_GetOrSetField_013();
    Audio_GetOrSetField_015();
    Audio_GetOrSetField_015();
    Audio_GetOrSetField_017();
    Audio_GetOrSetField_017();
    Audio_GetOrSetField_007(self->sub_240);
    Audio_GetOrSetField_011();
    Actor_ProcessStep_084(char_c_encode_ptr(self));
}

void Actor_ProcessStep_084(s32 val_a) {
    MichCharCEffect *self = char_c_decode_ptr(val_a);

    Camera_GetOrSetField_005(&self->vec_3b0, 0.0f, 0.0f, 0.0f);
    Camera_GetOrSetField_005(&self->vec_3c0, 0.0f, 0.0f, 0.0f);
    Camera_GetOrSetField_005(&self->vec_590, 0.0f, 0.0f, 0.0f);
    self->eff_slot_a_timer_5a0 = 0;

    if (self->buf_5b8 != 0) {
        Boot_ProcessStep_009(self->buf_5b8);
    }
    self->buf_5b8 = 0;
    self->eff_slot_a_aux_buf_5bc = 0;
    Audio_GetOrSetField_010(self->sub_240);

    if (self->handle_2f0 != 0) {
        Boot_ProcessStep_009(self->handle_2f0);
    }
    self->handle_2f0 = 0;
    self->state_f84 = 0;
    Audio_UpdateHelper_017(self->sub_300);
    self->eff_slot_a_state_320 = 0;
}

s32 Actor_ProcessStep_085(void *obj_a, s32 val_b, s32 val_c) {
    MichCharCEffect *self = obj_a;

    if (self->state_f84 == 0) {
        s32 arg = (self->mode_f88 != 0) ? 0xC8 : 0xFF;

        Actor_Vu0Transform_002(char_c_encode_ptr(self), arg);
        self->state_f84 = 1;
    } else if (self->state_f84 == 1) {
        self->handle_2f0 = 0;
        self->task_2f4 = Core_ProcessStep_063(
            char_c_decode_ptr(val_b), val_c, &self->handle_2f0, 0);
        if (self->task_2f4 <= 0) {
            self->state_f84 = 2;
        }
    } else if (self->state_f84 == 2) {
        if (Core_UpdateHelper_016(self->task_2f4) != 0) {
            void *disp_raw = g_DisplayBufferState;
            u8 *disp_bytes = disp_raw;

            Audio_UpdateHelper_009(self->sub_240, self->handle_2f0);
            Audio_ProcessStep_012(self->sub_290, self->sub_240);
            Audio_GetOrSetField_008(
                char_c_encode_ptr(self->sub_240),
                char_c_encode_ptr(disp_bytes + (g_RenderViewContext << 12) + 0x50));
            self->state_f84 = 3;
        }
    }
    return 0;
}
