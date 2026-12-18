/* Actor movement physics, ground/wall collision projection, and input state helpers. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "audio/sfx_mixer.h"
#include "game_protos.h"

#define SFX_PI        3.1415927410125732f
#define SFX_TWO_PI    6.2831854820251465f
#define SFX_HALF_PI   1.5707963705062866f
#define SFX_DEG_5     0.0872664600610733f
#define SFX_DEG_85    1.483529806137085f
#define SFX_DEG_95    1.6580628156661987f
#define SFX_DEG_175   3.054326057434082f
#define SFX_DEG_2     0.03490658476948738f
#define SFX_DEG_50    0.8726646304130554f
#define SFX_DEG_10    0.1745329201221466f
#define SFX_DEG_40    0.6981316804885864f

static void *sfx_unpack_ptr(u32 raw_addr) {
    uintptr_t raw = (uintptr_t)raw_addr;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static s32 sfx_pack_ptr(void *ptr) {
    uintptr_t raw = 0;

    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)(u32)raw;
}

static f32 sfx_snap_cardinal_angle(f32 angle) {
    if (angle < SFX_DEG_5 && angle > -SFX_DEG_5) {
        return 0.0f;
    }
    if (angle < SFX_DEG_95 && angle > SFX_DEG_85) {
        return SFX_HALF_PI;
    }
    if (angle > SFX_DEG_175 || angle < -SFX_DEG_175) {
        return SFX_PI;
    }
    if (angle > -SFX_DEG_95 && angle < -SFX_DEG_85) {
        return -SFX_HALF_PI;
    }
    return angle;
}

static f32 sfx_wrap_angle_pi(f32 angle) {
    if (angle > SFX_PI) {
        return angle - SFX_TWO_PI;
    }
    if (angle < -SFX_PI) {
        return angle + SFX_TWO_PI;
    }
    return angle;
}

s32 Audio_TrigCalc_001(void *obj_a) {
    MichSfxActor *self = obj_a;
    f32 ray_dir[4];
    f32 ray_origin[4];
    f32 out_vec[4];
    f32 angle;

    self->prev_pos = self->pos;
    self->prev_rot = self->rot;
    angle = Audio_ProcessStep_053(self);

    if (self->stick_x == 0.0f && self->turn_x == 0.0f && self->stick_y == 0.0f) {
        self->move_speed = 0.0f;
        self->idle_step_2da4 = 0;
        Audio_ProcessStep_052(self);
    } else {
        f32 sin_val;
        f32 cos_val;
        f32 turn_delta;
        f32 step_x;
        f32 step_z;

        angle = sfx_snap_cardinal_angle(angle);
        sin_val = sinf(angle);
        cos_val = cosf(angle);

        if (self->mode_2d88 == 7) {
            self->move_speed = 0.0f;
            self->stick_y = 0.0f;
            turn_delta = SFX_DEG_2 * (-self->turn_x);
        } else {
            f32 stick_mag = (f32)(fabs((f64)self->stick_y) + fabs((f64)self->stick_x));

            if (stick_mag > 1.0f) {
                stick_mag = 1.0f;
            }
            if (self->slow_move_32e8 != 0) {
                self->move_speed = 4.0f * stick_mag;
            } else {
                switch (self->speed_mode) {
                    case 0:
                        self->move_speed = 3.0f * stick_mag;
                        break;
                    case 1:
                        self->move_speed = 6.0f * stick_mag;
                        break;
                    case 2:
                        self->move_speed = 13.0f * stick_mag;
                        break;
                    default:
                        break;
                }
            }
            turn_delta = (SFX_DEG_5 * (-self->turn_x) * self->turn_scale) / SFX_DEG_50;
        }

        step_x = sin_val * self->move_speed;
        step_z = cos_val * self->move_speed;
        self->rot.y = sfx_wrap_angle_pi(self->rot.y + turn_delta);
        self->pos.x += step_x;
        self->pos.z += step_z;
        Audio_ProcessStep_052(self);
    }

    ray_origin[0] = self->prev_pos.x;
    ray_origin[1] = self->prev_pos.y + self->height_offset + 0.1f;
    ray_origin[2] = self->prev_pos.z;
    ray_origin[3] = 1.0f;

    out_vec[0] = 0.0f;
    out_vec[1] = 0.0f;
    out_vec[2] = 0.0f;
    out_vec[3] = 1.0f;

    ray_dir[0] = self->pos.x - self->prev_pos.x;
    ray_dir[1] = 0.0f;
    ray_dir[2] = self->pos.z - self->prev_pos.z;
    ray_dir[3] = 1.0f;

    Audio_Vu0Transform_001(
        self,
        sfx_pack_ptr(ray_dir),
        sfx_pack_ptr(ray_origin),
        sfx_pack_ptr(out_vec),
        0
    );

    if (self->ground_hit_3118 != 0) {
        ray_origin[0] = self->pos.x;
        ray_origin[1] = self->pos.y + self->height_offset;
        ray_origin[2] = self->pos.z;
        ray_origin[3] = 1.0f;

        ray_dir[0] = 0.0f;
        ray_dir[1] = -30.0f;
        ray_dir[2] = 0.0f;
        ray_dir[3] = 1.0f;

        if (self->mode_2d88 != 7) {
            Audio_ProcessStep_051(self, sfx_pack_ptr(ray_dir));
        }
    }

    ray_origin[0] = self->pos.x;
    ray_origin[1] = self->pos.y + self->height_offset;
    ray_origin[2] = self->pos.z;
    ray_origin[3] = 1.0f;

    ray_dir[0] = 0.0f;
    ray_dir[1] = 0.1f;
    ray_dir[2] = 0.0f;
    ray_dir[3] = 1.0f;

    switch (self->sub_mode_2d8c) {
        case 1:
            self->hit_2ff0 = Render_ProcessStep_177(
                self->world_col_addr,
                sfx_pack_ptr(ray_dir),
                sfx_pack_ptr(ray_origin),
                sfx_pack_ptr(out_vec),
                sfx_pack_ptr(self->col_result_2db0)
            );
            break;
        case 0:
        case 2:
        case 3:
        case 4:
            self->hit_2ff0 = 0;
            break;
        default:
            break;
    }

    ray_origin[1] = self->pos.y + self->height_offset;
    ray_dir[1] = -(30.0f + self->height_offset);
    self->hit_2ff4 = Render_ProcessStep_178(
        self->world_col_addr,
        sfx_pack_ptr(ray_dir),
        sfx_pack_ptr(ray_origin),
        sfx_pack_ptr(out_vec),
        sfx_pack_ptr(self->col_result_2db0)
    );

    ray_origin[1] = self->pos.y + self->height_offset;
    ray_dir[1] = 0.1f;
    self->hit_2ffc = Render_ProcessStep_180(
        self->world_col_addr,
        sfx_pack_ptr(ray_dir),
        sfx_pack_ptr(ray_origin),
        sfx_pack_ptr(out_vec),
        sfx_pack_ptr(self->col_result_2db0)
    );
    return self->hit_2ffc;
}

f32 Audio_ProcessStep_051(void *obj_a, s32 val_b) {
    MichSfxActor *self = obj_a;
    f32 *ray_dir = sfx_unpack_ptr((u32)val_b);
    f32 hit_raw;
    u32 hit_addr = 0;
    MichSfxColHit *hit;

    /* TODO: game_protos.h declares Render_ProcessStep_171 as returning f32 instead of s32/pointer. */
    hit_raw = Render_ProcessStep_171(
        self->world_col_addr,
        val_b,
        0,
        0,
        sfx_pack_ptr(self->col_result_2db0)
    );
    memcpy(&hit_addr, &hit_raw, sizeof(hit_addr));
    hit = sfx_unpack_ptr(hit_addr);

    if (hit != NULL) {
        Render_GetOrSetField_056(sfx_unpack_ptr((u32)self->world_col_addr));
        self->pos.y = hit->hit_y + hit->hit_y_offset;
        self->airborne_flag_3120 = 0;
    } else {
        self->pos.y += ray_dir[1];
    }
    return 0.0f;
}

s32 Audio_Vu0Transform_001(void *obj_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e) {
    MichSfxActor *self = obj_a;
    f32 *ray_dir = sfx_unpack_ptr((u32)val_b);
    f32 *ray_origin = sfx_unpack_ptr((u32)val_c);
    f32 hit_raw;
    u32 hit_addr = 0;
    MichSfxColHit *hit;

    self->ground_hit_3118 = 0;
    /* TODO: game_protos.h declares Render_ProcessStep_171 as returning f32 instead of s32/pointer. */
    hit_raw = Render_ProcessStep_171(
        self->world_col_addr,
        val_b,
        val_c,
        val_d,
        sfx_pack_ptr(self->col_result_2db0)
    );
    memcpy(&hit_addr, &hit_raw, sizeof(hit_addr));
    hit = sfx_unpack_ptr(hit_addr);

    if (hit == NULL) {
        return 0;
    }

    if (val_e == 0) {
        f32 hit_y = hit->hit_y + hit->hit_y_offset;

        if (hit_y - self->pos.y < 35.0f) {
            self->pos.x = self->prev_pos.x;
            self->pos.y = hit_y;
            self->pos.z = self->prev_pos.z;
            self->prev_pos.y = hit_y;
            self->ground_hit_3118 = 1;
            return 0;
        }
    }

    {
        f32 push_scale = Render_GetOrSetField_056(sfx_unpack_ptr((u32)self->world_col_addr));
        f32 normal_buf[4];
        f32 normal[4];
        f32 delta[4];
        f32 inner;

        Render_GetOrSetField_057(sfx_unpack_ptr((u32)self->world_col_addr), normal_buf);
        normal[0] = normal_buf[0];
        normal[1] = normal_buf[1];
        normal[2] = normal_buf[2];
        normal[3] = 1.0f;

        delta[0] = (ray_origin[0] + ray_dir[0] * push_scale) - (ray_origin[0] + ray_dir[0]);
        delta[1] = 0.0f;
        delta[2] = (ray_origin[2] + ray_dir[2] * push_scale) - (ray_origin[2] + ray_dir[2]);
        delta[3] = 1.0f;

        Core_GetOrSetField_037();
        sceVu0InnerProduct(delta, normal);
        /* ee_sdk.h declares sceVu0InnerProduct as void; compute inner product in C99. */
        inner = delta[0] * normal[0] + delta[1] * normal[1] + delta[2] * normal[2];
        Core_GetOrSetField_038();

        self->pos.x += normal[0] * inner;
        self->pos.z += normal[2] * inner;

        if (val_e + 1 >= 3) {
            self->pos = self->prev_pos;
            ray_origin[0] = self->prev_pos.x;
            ray_origin[1] = self->prev_pos.y;
            ray_origin[2] = self->prev_pos.z;
        } else {
            f32 next_dir[4];

            next_dir[0] = self->pos.x - self->prev_pos.x;
            next_dir[1] = self->pos.y - self->prev_pos.y;
            next_dir[2] = self->pos.z - self->prev_pos.z;
            next_dir[3] = 1.0f;
            Audio_Vu0Transform_001(self, sfx_pack_ptr(next_dir), val_c, val_d, val_e + 1);
        }
    }
    return 0;
}

s32 Audio_ProcessStep_052(void *obj_a) {
    MichSfxActor *self = obj_a;

    if (self->stick_x == 0.0f && self->stick_y == 0.0f) {
        if (self->anim_state != 0) {
            self->prev_anim_state = self->anim_state;
            self->anim_state = 0;
        }
        return 0;
    }

    if (self->walk_lock_30bc != 0 && self->sprint_override_3114 == 0) {
        if (self->anim_state != 1) {
            self->move_speed = 10.0f;
            self->prev_anim_state = self->anim_state;
            self->anim_state = 1;
        }
    } else {
        f32 sq_mag = self->stick_y * self->stick_y + self->stick_x * self->stick_x;

        if (sq_mag >= 0.98f) {
            if (self->anim_state != 2) {
                self->move_speed = 20.0f;
                self->prev_anim_state = self->anim_state;
                self->anim_state = 2;
            }
        } else if (self->anim_state != 1) {
            self->move_speed = 10.0f;
            self->prev_anim_state = self->anim_state;
            self->anim_state = 1;
        }
    }
    self->step_counter++;
    return 0;
}

f32 Audio_ProcessStep_053(void *obj_a) {
    MichSfxActor *self = obj_a;
    f32 len;
    f32 angle;

    switch (self->mode_30b8) {
        case 9:
            self->stick_x = 0.0f;
            self->stick_y = 0.0f;
            self->turn_x = 0.0f;
            break;
        case 10:
            self->stick_x = (f32)self->raw_stick_x / 127.0f;
            self->stick_y = (f32)self->raw_stick_y / 127.0f;
            self->extra_y = 0.0f;
            self->turn_x = 0.0f;
            break;
        case 4:
            if ((self->input_flags & 0x10) != 0) {
                self->turn_x = (f32)self->raw_stick_x / 127.0f;
                self->stick_x = 0.0f;
                self->stick_y = 0.0f;
                self->extra_y = 0.0f;
            } else {
                self->turn_x = (f32)self->raw_turn_x / 127.0f;
                self->stick_x = (f32)self->raw_stick_x / 127.0f;
                self->stick_y = (f32)self->raw_stick_y / 127.0f;
                self->extra_y = (f32)self->raw_extra_y / 127.0f;
            }
            break;
        default:
            self->turn_x = (f32)self->raw_turn_x / 127.0f;
            self->stick_x = (f32)self->raw_stick_x / 127.0f;
            self->stick_y = (f32)self->raw_stick_y / 127.0f;
            self->extra_y = (f32)self->raw_extra_y / 127.0f;
            break;
    }

    len = sqrtf(self->stick_y * self->stick_y + self->stick_x * self->stick_x);
    if (self->stick_x == 0.0f && self->stick_y == 0.0f) {
        return 0.0f;
    }

    if (len == 0.0f) {
        angle = 0.0f;
    } else {
        f32 ratio = self->stick_x / len;

        if (ratio < -1.0f) {
            ratio = -1.0f;
        }
        if (ratio > 1.0f) {
            ratio = 1.0f;
        }
        angle = acosf(ratio);
        if (self->stick_y >= 0.0f) {
            angle = -angle;
        }
        angle += (self->rot.y - SFX_HALF_PI);
    }

    return sfx_wrap_angle_pi(angle);
}

s32 Audio_ProcessStep_054(void *obj_a) {
    MichSfxActor *self = obj_a;
    MichSfxSceneCtx *scene = sfx_unpack_ptr((u32)self->scene_ctx_addr);
    s32 reset_stamina = 1;

    if (scene->state_a == 1 && scene->state_b == 1) {
        reset_stamina = 0;
    }
    if (scene->state_a == 4 && scene->state_b == 2) {
        reset_stamina = 0;
    }
    if (scene->state_a == 5 && scene->state_b == 1) {
        reset_stamina = 0;
    }
    if (reset_stamina != 0) {
        self->stamina_d6c = 100;
    }

    if (self->stamina_d6c == 0) {
        if (Actor_UpdateHelper_035(scene->event_mgr_addr) == 0) {
            if (Audio_UpdateHelper_046(scene->event_mgr_addr, 0x385) == 0) {
                void *event_mgr = sfx_unpack_ptr((u32)scene->event_mgr_addr);

                Actor_ProcessStep_108(event_mgr);
                Actor_ProcessStep_109(event_mgr, 0x385);
                Actor_GetOrSetField_033(event_mgr);
            }
        }
    }
    return 0;
}

void Audio_UpdateHelper_032(void *obj_a, s32 val_b) {
    MichSfxActor *self = obj_a;

    self->stamina_d6c += val_b;
    if (self->stamina_d6c >= 1000) {
        self->stamina_d6c = 1000;
    } else if (self->stamina_d6c <= 0) {
        self->stamina_d6c = 0;
    }
}

s32 Audio_GetOrSetField_039(void *obj_a) {
    MichSfxActor *self = obj_a;
    return self->step_event_3130;
}

void Audio_GetOrSetField_040(void *obj_a) {
    MichSfxActor *self = obj_a;
    self->step_event_3130 = 0;
}

s32 Audio_GetOrSetField_041(void *obj_a) {
    MichSfxActor *self = obj_a;
    return self->stamina_d6c;
}

s32 Audio_UpdateHelper_033(void *obj_a, f32 scalar_a, f32 scalar_b, f32 scalar_c) {
    MichSfxActor *self = obj_a;

    self->pos.x = scalar_a;
    self->pos.y = scalar_b;
    self->pos.z = scalar_c;
    self->prev_pos.x = scalar_a;
    self->prev_pos.y = scalar_b + 0.1f;
    self->prev_pos.z = scalar_c;
    return 0;
}

s32 Audio_UpdateHelper_034(void *obj_a, void *obj_b) {
    MichSfxActor *self = obj_a;
    MichSfxVec3 *src = obj_b;

    self->pos = *src;
    self->prev_pos.x = src->x;
    self->prev_pos.y = src->y + 0.1f;
    self->prev_pos.z = src->z;
    return 0;
}

s32 Audio_UpdateHelper_035(void *obj_a, void *obj_b) {
    MichSfxActor *self = obj_a;
    MichSfxVec3 *src = obj_b;

    self->pos = *src;
    self->prev_pos.x = src->x;
    self->prev_pos.y = src->y + 0.1f;
    self->prev_pos.z = src->z;
    return 0;
}

void Audio_GetOrSetField_042(void *obj_a, f32 scalar_a, f32 scalar_b, f32 scalar_c) {
    MichSfxActor *self = obj_a;

    self->rot.x = scalar_a;
    self->rot.y = scalar_b;
    self->rot.z = scalar_c;
    self->prev_rot.x = scalar_a;
    self->prev_rot.y = scalar_b;
    self->prev_rot.z = scalar_c;
}

f32 Audio_UpdateHelper_036(void *obj_a, void *obj_b) {
    MichSfxActor *self = obj_a;
    MichSfxVec3 *src = obj_b;

    self->rot = *src;
    self->prev_rot = *src;
    return src->z;
}

s32 Audio_UpdateHelper_037(void *obj_a, void *obj_b) {
    MichSfxActor *self = obj_a;
    MichSfxVec3 *src = obj_b;

    self->rot = *src;
    self->prev_rot = *src;
    return 0;
}

f32 Audio_GetOrSetField_043(void *obj_a, void *obj_b) {
    MichSfxActor *self = obj_a;
    MichSfxVec3 *dst = obj_b;

    *dst = self->pos;
    return self->pos.z;
}

f32 Audio_GetOrSetField_044(void *obj_a, void *obj_b) {
    MichSfxActor *self = obj_a;
    MichSfxVec3 *dst = obj_b;

    *dst = self->pos;
    return self->pos.z;
}

s32 Audio_GetOrSetField_045(void *obj_a, void *obj_b) {
    MichSfxActor *self = obj_a;
    MichSfxVec3 *dst = obj_b;

    *dst = self->rot;
    return 0;
}

f32 Audio_GetOrSetField_046(void *obj_a, void *obj_b) {
    MichSfxActor *self = obj_a;
    MichSfxVec3 *dst = obj_b;

    *dst = self->rot;
    return self->rot.z;
}

s32 Audio_GetOrSetField_047(void *obj_a, s32 val_b) {
    MichSfxActor *self = obj_a;
    self->mode_2d88 = (s16)val_b;
    return 0;
}

s32 Audio_GetOrSetField_048(void *obj_a) {
    MichSfxActor *self = obj_a;
    return self->hit_2ff0;
}

s32 Audio_GetOrSetField_049(void *obj_a) {
    MichSfxActor *self = obj_a;
    return self->hit_2ff4;
}

s32 Audio_GetOrSetField_050(void *obj_a) {
    MichSfxActor *self = obj_a;
    return self->target_2ff8;
}

s32 Audio_GetOrSetField_051(void *obj_a, s32 val_b) {
    MichSfxActor *self = obj_a;

    self->visible_flag_32ea = (val_b != 0) ? 1U : 0U;
    return Render_GetOrSetField_037(self, val_b);
}

s32 Audio_GetOrSetField_052(void *obj_a) {
    MichSfxActor *self = obj_a;
    return self->pose_state_2d8a;
}

s32 Audio_ProcessStep_055(void *obj_a, s32 val_b) {
    MichSfxActor *self = obj_a;
    MichSfxInputPad *pad;

    if ((u32)val_b >= 16U) {
        return 0;
    }
    pad = sfx_unpack_ptr((u32)self->input_pad_addr);
    return ((pad->button_mask >> (u32)val_b) & 1U) != 0U ? 1 : 0;
}

void Audio_GetOrSetField_053(void) {
    /* Tail-jumps to secondary entry point inside Render_ProcessStep_113; omitted under (void) prototype. */
}

s32 Audio_GetOrSetField_054(void *obj_a, s32 val_b) {
    MichSfxActor *self = obj_a;

    self->prev_anim_state = self->anim_state;
    self->anim_state = (s16)val_b;
    return Render_ProcessStep_114(sfx_pack_ptr(self), val_b);
}

s32 Audio_GetOrSetField_055(void *obj_a, s32 val_b, s32 val_c, s32 val_d) {
    MichSfxActor *self = obj_a;

    self->prev_anim_state = self->anim_state;
    self->anim_state = (s16)val_b;
    return Render_ProcessStep_116(sfx_pack_ptr(self), val_b, 0, val_c, val_d);
}

s32 Audio_GetOrSetField_056(void *obj_a, s32 val_b) {
    MichSfxActor *self = obj_a;

    self->prev_anim_state = self->anim_state;
    self->anim_state = (s16)val_b;
    return Render_ProcessStep_116(sfx_pack_ptr(self), val_b, 0, 0, 0);
}

void Audio_GetOrSetField_057(void) {
    /* Tail-jumps to Render_UpdateHelper_033; omitted under (void) prototype in game_protos.h. */
}

s32 Audio_UpdateHelper_038(void *obj_a) {
    MichSfxActor *self = obj_a;
    s32 target = Render_GetOrSetField_032(sfx_pack_ptr(self), self->anim_state);
    s32 current = Render_GetOrSetField_033(self);

    return (current >= target) ? 1 : 0;
}

s32 Audio_UpdateHelper_039(void *obj_a) {
    MichSfxActor *self = obj_a;
    return (s32)(100.0f - 100.0f * ((self->turn_scale - SFX_DEG_10) / SFX_DEG_40));
}

s32 Audio_ProcessStep_056(void *obj_a) {
    MichSfxActor *self = obj_a;
    MichSfxTargetObj *target;
    u32 sub_kind;

    if (self->mode_30b8 != 4) {
        return 0;
    }
    target = sfx_unpack_ptr((u32)self->target_2ff8);
    if (target == NULL || target->type_2c != 0xE) {
        return 0;
    }
    sub_kind = (target->flags_28 >> 19) & 0xFFU;
    if (sub_kind == 2U || sub_kind == 4U) {
        return 1;
    }
    return 0;
}
