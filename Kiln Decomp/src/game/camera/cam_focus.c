/* Camera focus/door interaction sequencing, actor/target pose updates, and door audio triggers. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "sdk/ee_sdk.h"
#include "game_protos.h"
#include "camera/cam_focus.h"

static void *cam_focus_unpack_obj(s32 handle) {
    uintptr_t raw = (uintptr_t)(u32)handle;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static s32 cam_focus_pack_obj(void *obj) {
    uintptr_t raw = 0;

    memcpy(&raw, &obj, sizeof(raw));
    return (s32)(u32)raw;
}

static f32 cam_focus_apply_wrapped_angle(MichCamFocusActor *self, MichVec4 *dst, f32 even_y, f32 odd_y) {
    MichVec4 offset;

    if (self->door_dir == 0 || self->door_dir == 2) {
        Camera_GetOrSetField_005(&offset, 0.0f, even_y, 0.0f);
    } else {
        Camera_GetOrSetField_005(&offset, 0.0f, odd_y, 0.0f);
    }

    dst->x = self->vec_c0.x + offset.x;
    dst->y = self->vec_c0.y + offset.y;
    dst->z = self->vec_c0.z + offset.z;
    dst->w = 1.0f;
    Camera_ProcessStep_033(&dst->x);
    Camera_ProcessStep_033(&dst->y);
    Camera_ProcessStep_033(&dst->z);
    return dst->z;
}

static f32 cam_focus_apply_rotated_offset(
    MichCamFocusActor *self,
    MichVec4 *dst,
    f32 even_x,
    f32 even_y,
    f32 even_z,
    f32 odd_x,
    f32 odd_y,
    f32 odd_z
) {
    MichVec4 local_vec;
    MichVec4 world_offset;

    if (self->door_dir == 0 || self->door_dir == 2) {
        Camera_GetOrSetField_005(&local_vec, even_x, even_y, even_z);
    } else {
        Camera_GetOrSetField_005(&local_vec, odd_x, odd_y, odd_z);
    }

    Camera_Vu0Transform_006(
        cam_focus_pack_obj(&world_offset),
        cam_focus_pack_obj(&local_vec),
        cam_focus_pack_obj(&self->vec_b0)
    );
    dst->x = self->vec_a0.x + world_offset.x;
    dst->y = self->vec_a0.y + world_offset.y;
    dst->z = self->vec_a0.z + world_offset.z;
    dst->w = 1.0f;
    return dst->z;
}

s32 Camera_ProcessStep_040(void *obj_a) {
    MichCamFocusActor *self = obj_a;

    cam_focus_apply_wrapped_angle(self, &self->vec_120, 3.1415927f, 0.0f);
    return 0;
}

s32 Camera_ProcessStep_041(void *obj_a) {
    MichCamFocusActor *self = obj_a;

    cam_focus_apply_rotated_offset(self, &self->vec_130, 50.0f, 0.0f, -80.0f, 50.0f, 0.0f, 80.0f);
    return 0;
}

s32 Camera_ProcessStep_042(void *obj_a) {
    MichCamFocusActor *self = obj_a;

    cam_focus_apply_wrapped_angle(self, &self->vec_140, 3.1415927f, 0.0f);
    return 0;
}

s32 Camera_ProcessStep_043(void *obj_a) {
    MichCamFocusActor *self = obj_a;

    cam_focus_apply_rotated_offset(self, &self->vec_150, 50.0f, 155.0f, 50.0f, 50.0f, 155.0f, -50.0f);
    return 0;
}

s32 Camera_ProcessStep_044(void *obj_a) {
    MichCamFocusActor *self = obj_a;

    cam_focus_apply_wrapped_angle(self, &self->vec_160, 3.1415927f, 0.0f);
    return 0;
}

f32 Camera_ProcessStep_045(void *obj_a) {
    MichCamFocusActor *self = obj_a;

    return cam_focus_apply_rotated_offset(self, &self->vec_170, 50.0f, 155.0f, -80.0f, 50.0f, 155.0f, 80.0f);
}

f32 Camera_ProcessStep_046(void *obj_a) {
    MichCamFocusActor *self = obj_a;

    return cam_focus_apply_wrapped_angle(self, &self->vec_180, 3.1415927f, 0.0f);
}

f32 Camera_ProcessStep_047(void *obj_a) {
    MichCamFocusActor *self = obj_a;

    return cam_focus_apply_rotated_offset(self, &self->vec_190, 62.9f, 160.0f, -8.2f, 110.9f, 160.0f, 41.2f);
}

f32 Camera_ProcessStep_048(void *obj_a) {
    MichCamFocusActor *self = obj_a;

    return cam_focus_apply_wrapped_angle(self, &self->vec_1a0, -2.4783676f, 0.83775806f);
}

s32 Camera_ProcessStep_049(s32 val_a, s32 val_b) {
    f32 ratio;

    if (val_b < 0) {
        ratio = 0.0f;
    } else if (val_b >= 41) {
        ratio = 1.0f;
    } else {
        ratio = (f32)val_b / 40.0f;
    }

    Camera_ProcessStep_051(cam_focus_unpack_obj(val_a), -0.55850536f * ratio);
    return 0;
}

s32 Camera_TrigCalc_002(void *obj_a) {
    MichCamFocusActor *self = obj_a;

    Render_GetOrSetField_030(cam_focus_pack_obj(self->player_model_14), &self->vec_110);
    Render_GetOrSetField_031(cam_focus_pack_obj(self->player_model_14), &self->vec_120);
    Anim_UpdateHelper_009(self->anim_handle_1c, &self->vec_150);
    Anim_UpdateHelper_011(self->anim_handle_1c, &self->vec_80);

    if (Camera_GetOrSetField_012(self->player_actor_08) == 0) {
        f32 ang = self->vec_120.y + 3.1415927f;

        if (ang > 3.1415927f) {
            ang -= 6.2831855f;
        }
        self->vec_110.x += 40.0f * sinf(ang);
        self->vec_110.z += 40.0f * cosf(ang);
        Audio_UpdateHelper_034(self->player_actor_08, &self->vec_110);
        Audio_UpdateHelper_036(self->player_actor_08, &self->vec_120);
        Render_ProcessStep_214(cam_focus_pack_obj(self->player_actor_08), &self->vec_110);
    }

    Camera_ProcessStep_051(self, 0.0f);
    self->state_04 = 8;
    self->cam_active_34 = 1;
    return 0;
}

s32 Camera_GetOrSetField_012(void *obj_a) {
    MichCamFocusPlayer *player = obj_a;

    return player->state_3128;
}

s32 Camera_ProcessStep_050(void *obj_a) {
    MichCamFocusActor *self = obj_a;

    Render_GetOrSetField_030(cam_focus_pack_obj(self->player_model_14), &self->vec_130);
    Render_GetOrSetField_031(cam_focus_pack_obj(self->player_model_14), &self->vec_140);
    Anim_UpdateHelper_009(self->anim_handle_1c, &self->vec_170);
    Anim_UpdateHelper_011(self->anim_handle_1c, &self->vec_80);
    Camera_ProcessStep_051(self, 0.0f);
    Camera_GetOrSetField_013(self->partner_actor_0c);
    self->state_04 = 8;
    return 0;
}

s32 Camera_GetOrSetField_013(void *obj_a) {
    MichCamFocusPlayer *player = obj_a;

    player->state_30b8 = 7;
    return 0;
}

s32 Camera_UpdateHelper_013(void *obj_a, s32 val_b) {
    MichCamFocusActor *self = obj_a;

    if (self->door_obj != NULL) {
        Camera_GetOrSetField_014(self->door_obj, cam_focus_unpack_obj(val_b));
    } else {
        Core_UpdateHelper_005(g_RenderBuffer_007, 0, self->door_id, val_b);
    }
    return 0;
}

f32 Camera_GetOrSetField_014(void *obj_a, void *obj_b) {
    MichCamFocusDoorObj *door = obj_a;
    MichVec3 *out_pos = obj_b;

    out_pos->x = door->pos_x;
    out_pos->y = door->pos_y;
    out_pos->z = door->pos_z;
    return door->pos_z;
}

s32 Camera_UpdateHelper_014(void *obj_a, s32 val_b) {
    MichCamFocusActor *self = obj_a;

    if (self->door_obj != NULL) {
        Camera_GetOrSetField_015(self->door_obj, cam_focus_unpack_obj(val_b));
    } else {
        Core_UpdateHelper_006(g_RenderBuffer_007, 0, self->door_id, val_b);
    }
    return 0;
}

f32 Camera_GetOrSetField_015(void *obj_a, void *obj_b) {
    MichCamFocusDoorObj *door = obj_a;
    MichVec3 *out_rot = obj_b;

    out_rot->x = door->rot_x;
    out_rot->y = door->rot_y;
    out_rot->z = door->rot_z;
    return door->rot_z;
}

s32 Camera_ProcessStep_051(void *obj_a, f32 scalar_a) {
    MichCamFocusActor *self = obj_a;

    if (self->door_obj == NULL) {
        Core_UpdateHelper_007(g_RenderBuffer_007, 0, self->door_id);
    } else {
        f32 yaw = self->vec_b0.y + scalar_a;
        Camera_ProcessStep_033(&yaw);
        Camera_GetOrSetField_016(self->door_obj, self->vec_b0.x, yaw, self->vec_b0.z);
    }
    return 0;
}

void Camera_GetOrSetField_016(void *obj_a, f32 scalar_a, f32 scalar_b, f32 scalar_c) {
    MichCamFocusDoorObj *door = obj_a;

    door->rot_x = scalar_a;
    door->rot_y = scalar_b;
    door->rot_z = scalar_c;
}

static void cam_focus_select_door_sound(MichCamFocusActor *self) {
    switch (self->door_type) {
    case 0:
        self->sound_id = 2;
        break;
    case 1:
        switch (self->door_subtype) {
        case 1:
            self->sound_id = 8;
            break;
        case 2:
            self->sound_id = 10;
            break;
        case 3:
            self->sound_id = 12;
            break;
        case 5:
            self->sound_id = 16;
            break;
        case 7:
            self->sound_id = 20;
            break;
        case 8:
            self->sound_id = 22;
            break;
        default:
            break;
        }
        break;
    case 2:
        if (self->door_subtype == 5) {
            self->sound_id = 26;
        } else if (self->door_subtype == 4) {
            self->sound_id = 32;
        } else if (self->door_subtype == 1) {
            self->sound_id = 34;
        }
        break;
    case 3:
        if (self->door_subtype == 7) {
            self->sound_id = 46;
        } else if (self->door_subtype == 5) {
            self->sound_id = 50;
        }
        break;
    case 4:
        if (self->door_subtype == 5) {
            self->sound_id = 56;
        } else if (self->door_subtype == 4) {
            self->sound_id = 58;
        } else if (self->door_subtype == 3) {
            self->sound_id = 60;
        } else if (self->door_subtype == 2) {
            self->sound_id = 62;
        }
        break;
    case 5:
        self->sound_id = 66;
        break;
    default:
        break;
    }
}

s32 Camera_ProcessStep_052(void *obj_a) {
    MichCamFocusActor *self = obj_a;
    MichVec4 work_vec;
    MichVec4 mtx_row_a;
    MichVec4 mtx_row_b;
    MichVec4 mtx_row_c;
    MichVec4 mtx_row_d;

    if (self->player_model_14 == NULL || self->anim_handle_1c == NULL || self->door_model_18 == NULL) {
        return 0;
    }

    self->active_00 = 0U;
    self->ready_01 = 0U;

    Render_UpdateHelper_028(cam_focus_pack_obj(&mtx_row_a), cam_focus_pack_obj(self->player_model_14));
    Actor_GetOrSetField_022(&work_vec, &mtx_row_a);
    Camera_GetOrSetField_005(&self->vec_d0, work_vec.x, work_vec.y, work_vec.z);

    Render_UpdateHelper_030(cam_focus_pack_obj(&mtx_row_b), cam_focus_pack_obj(self->player_model_14));
    Actor_GetOrSetField_022(&work_vec, &mtx_row_b);
    Camera_GetOrSetField_005(&self->vec_e0, work_vec.x, work_vec.y, work_vec.z);

    Render_UpdateHelper_028(cam_focus_pack_obj(&mtx_row_c), cam_focus_pack_obj(self->door_model_18));
    Actor_GetOrSetField_022(&work_vec, &mtx_row_c);
    Camera_GetOrSetField_005(&self->vec_50, work_vec.x, work_vec.y, work_vec.z);

    Render_UpdateHelper_030(cam_focus_pack_obj(&mtx_row_d), cam_focus_pack_obj(self->door_model_18));
    Actor_GetOrSetField_022(&work_vec, &mtx_row_d);
    Camera_GetOrSetField_005(&self->vec_60, work_vec.x, work_vec.y, work_vec.z);

    Audio_GetOrSetField_054(self->player_actor_08, 0);

    Anim_GetOrSetField_017(self->anim_handle_1c, &work_vec.x, &work_vec.y, &work_vec.z);
    Camera_GetOrSetField_005(&self->vec_70, work_vec.x, work_vec.y, work_vec.z);

    Anim_GetOrSetField_015(self->anim_handle_1c, &work_vec.x, &work_vec.y, &work_vec.z);
    Camera_GetOrSetField_005(&self->vec_90, work_vec.x, work_vec.y, work_vec.z);
    Camera_GetOrSetField_005(&self->vec_80, work_vec.x, work_vec.y, work_vec.z);

    Camera_UpdateHelper_013(self, cam_focus_pack_obj(&self->vec_a0));
    Camera_UpdateHelper_014(self, cam_focus_pack_obj(&self->vec_b0));

    Camera_GetOrSetField_005(&self->vec_c0, self->vec_b0.x, self->vec_b0.y + 3.1415927f, self->vec_b0.z);
    Camera_ProcessStep_033(&self->vec_c0.y);

    Camera_ProcessStep_037(self);
    Camera_ProcessStep_038(self);
    Camera_ProcessStep_039(self);
    Camera_ProcessStep_040(self);
    Camera_ProcessStep_041(self);
    Camera_ProcessStep_042(self);
    Camera_ProcessStep_043(self);
    Camera_ProcessStep_044(self);
    Camera_ProcessStep_045(self);
    Camera_ProcessStep_046(self);
    Camera_ProcessStep_047(self);
    Camera_ProcessStep_048(self);
    Camera_GetOrSetField_005(&self->vec_1b0, 0.0f, 0.0f, 0.0f);

    if (fabs((f64)(self->vec_50.x - self->vec_f0.x)) > 10.0 ||
        fabs((f64)(self->vec_50.y - self->vec_f0.y)) > 10.0 ||
        fabs((f64)(self->vec_50.z - self->vec_f0.z)) > 10.0 ||
        fabs((f64)(self->vec_60.x - self->vec_100.x)) > 0.3490658402442932 ||
        fabs((f64)(self->vec_60.y - self->vec_100.y)) > 0.3490658402442932) {
        self->snap_mode_30 = 0;
    } else {
        (void)fabs((f64)(self->vec_60.z - self->vec_100.z));
        self->snap_mode_30 = 0;
    }

    cam_focus_select_door_sound(self);

    if (self->door_dir == 1) {
        Audio_UpdateHelper_003(0x4E, 0x1B);
        self->state_04 = 1;
    } else if (self->door_dir == 0) {
        self->state_04 = 2;
    } else {
        Audio_UpdateHelper_003(self->sound_id, 0x74);
        self->state_04 = 2;
    }
    self->lock_flag_44 = 0U;
    return 0;
}
