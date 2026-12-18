/* Camera view frustum culling, VU0 plane/matrix math, Mersenne Twister RNG, and door/viewfinder state helpers. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "sdk/ee_sdk.h"
#include "game_protos.h"
#include "camera/cam_viewfinder.h"

static const u32 k_MtMag01[2] = {
    0x00000000U, 0x9908D0BFU
};

static const s32 k_DoorObjTags[16] = {
    0x4F4F4450, 0x4F4F4450, 0x4F4F4450, 0x4F4F4450,
    0x4F4F4450, 0x4F4F4450, 0x4F4F4450, 0x4F4F4450,
    0x4F4F4450, 0x4F4F4450, 0x4F4F4450, 0x4F4F4450,
    0x4F4F4450, 0x4F4F4450, 0x4F4F4450, 0x4F4F4450
};

static void *cam_vf_unpack_obj(s32 handle) {
    uintptr_t raw = (uintptr_t)(u32)handle;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static s32 cam_vf_pack_obj(void *obj) {
    uintptr_t raw = 0;

    memcpy(&raw, &obj, sizeof(raw));
    return (s32)(u32)raw;
}

static s32 cam_vf_find_tree_node(MichVfTreeNode *node, s32 tag_val) {
    u16 i;

    if (node->tag == (u64)(u32)tag_val) {
        return cam_vf_pack_obj(node);
    }
    for (i = 0U; i < node->child_count; i++) {
        s32 found = cam_vf_find_tree_node(node->children[i], tag_val);
        if (found != 0) {
            return found;
        }
    }
    return 0;
}

static void cam_vf_build_frustum(MichVfFrustum *frustum, f32 fov, f32 aspect, f32 near_z, f32 far_z) {
    f32 half_tan = tanf(fov / 2.0f);
    f32 near_h = near_z * half_tan;
    f32 near_w = near_h / aspect;
    f32 far_h = far_z * half_tan;
    f32 far_w = far_h / aspect;
    f32 neg_far = -far_z;
    f32 neg_near = -near_z;
    MichVec4 pt;
    MichVec4 normal;

    Camera_GetOrSetField_005(&frustum->corners[0], -far_w, far_h, neg_far);
    Camera_GetOrSetField_005(&frustum->corners[1], -far_w, -far_h, neg_far);
    Camera_GetOrSetField_005(&frustum->corners[2], far_w, -far_h, neg_far);
    Camera_GetOrSetField_005(&frustum->corners[3], far_w, far_h, neg_far);
    Camera_GetOrSetField_005(&frustum->corners[4], -near_w, near_h, neg_near);
    Camera_GetOrSetField_005(&frustum->corners[5], -near_w, -near_h, neg_near);
    Camera_GetOrSetField_005(&frustum->corners[6], near_w, -near_h, neg_near);
    Camera_GetOrSetField_005(&frustum->corners[7], near_w, near_h, neg_near);

    Camera_GetOrSetField_005(&pt, 0.0f, 0.0f, neg_near);
    Camera_GetOrSetField_005(&normal, 0.0f, 0.0f, -1.0f);
    Camera_Vu0Transform_003(cam_vf_pack_obj(&frustum->local_planes[0]), cam_vf_pack_obj(&pt), &normal);

    Camera_GetOrSetField_005(&pt, 0.0f, 0.0f, neg_far);
    Camera_GetOrSetField_005(&normal, 0.0f, 0.0f, 1.0f);
    Camera_Vu0Transform_003(cam_vf_pack_obj(&frustum->local_planes[1]), cam_vf_pack_obj(&pt), &normal);

    Camera_GetOrSetField_005(&pt, 0.0f, 0.0f, 0.0f);
    Camera_Vu0Transform_002(cam_vf_pack_obj(&frustum->local_planes[2]), &pt, &frustum->corners[1], &frustum->corners[0]);
    Camera_Vu0Transform_002(cam_vf_pack_obj(&frustum->local_planes[3]), &pt, &frustum->corners[3], &frustum->corners[2]);
    Camera_Vu0Transform_002(cam_vf_pack_obj(&frustum->local_planes[4]), &pt, &frustum->corners[2], &frustum->corners[1]);
    Camera_Vu0Transform_002(cam_vf_pack_obj(&frustum->local_planes[5]), &pt, &frustum->corners[0], &frustum->corners[3]);
}

static void cam_vf_build_frustum_offset(MichVfFrustum *frustum, f32 fov, f32 aspect, f32 near_z, f32 far_z, f32 margin) {
    f32 half_tan = tanf(fov / 2.0f);
    f32 near_tan = near_z * half_tan;
    f32 far_tan = far_z * half_tan;
    f32 near_w = (near_tan / aspect) + margin;
    f32 far_w = (far_tan / aspect) + margin;
    f32 near_h = near_tan + margin;
    f32 far_h = far_tan + margin;
    f32 neg_far = -far_z;
    f32 neg_near = -near_z;
    MichVec4 pt;
    MichVec4 normal;

    Camera_GetOrSetField_005(&frustum->corners[0], -far_w, far_h, neg_far);
    Camera_GetOrSetField_005(&frustum->corners[1], -far_w, -far_h, neg_far);
    Camera_GetOrSetField_005(&frustum->corners[2], far_w, -far_h, neg_far);
    Camera_GetOrSetField_005(&frustum->corners[3], far_w, far_h, neg_far);
    Camera_GetOrSetField_005(&frustum->corners[4], -near_w, near_h, neg_near);
    Camera_GetOrSetField_005(&frustum->corners[5], -near_w, -near_h, neg_near);
    Camera_GetOrSetField_005(&frustum->corners[6], near_w, -near_h, neg_near);
    Camera_GetOrSetField_005(&frustum->corners[7], near_w, near_h, neg_near);

    Camera_GetOrSetField_005(&pt, 0.0f, 0.0f, neg_near);
    Camera_GetOrSetField_005(&normal, 0.0f, 0.0f, -1.0f);
    Camera_Vu0Transform_003(cam_vf_pack_obj(&frustum->local_planes[0]), cam_vf_pack_obj(&pt), &normal);

    Camera_GetOrSetField_005(&pt, 0.0f, 0.0f, neg_far);
    Camera_GetOrSetField_005(&normal, 0.0f, 0.0f, 1.0f);
    Camera_Vu0Transform_003(cam_vf_pack_obj(&frustum->local_planes[1]), cam_vf_pack_obj(&pt), &normal);

    Camera_Vu0Transform_002(cam_vf_pack_obj(&frustum->local_planes[2]), &frustum->corners[5], &frustum->corners[1], &frustum->corners[0]);
    Camera_Vu0Transform_002(cam_vf_pack_obj(&frustum->local_planes[3]), &frustum->corners[7], &frustum->corners[3], &frustum->corners[2]);
    Camera_Vu0Transform_002(cam_vf_pack_obj(&frustum->local_planes[4]), &frustum->corners[6], &frustum->corners[2], &frustum->corners[1]);
    Camera_Vu0Transform_002(cam_vf_pack_obj(&frustum->local_planes[5]), &frustum->corners[4], &frustum->corners[0], &frustum->corners[3]);
}

static void cam_vf_set_far_plane(MichVfFrustum *frustum, f32 far_z) {
    MichVec4 pt;
    MichVec4 normal;

    Camera_GetOrSetField_005(&pt, 0.0f, 0.0f, -far_z);
    Camera_GetOrSetField_005(&normal, 0.0f, 0.0f, 1.0f);
    Camera_Vu0Transform_003(cam_vf_pack_obj(&frustum->local_planes[1]), cam_vf_pack_obj(&pt), &normal);
}

static s32 cam_vf_point_in_front(MichVec4 *plane, MichVec4 *pt) {
    return (Camera_UpdateHelper_009(plane, pt) >= 0.0f) ? 1 : 0;
}

static u32 cam_vf_mt_twist_word(u32 upper_word, u32 lower_word, u32 mid_word) {
    u32 y = (upper_word & 0x80000000U) | (lower_word & 0x7FFFFFFFU);

    return mid_word ^ (y >> 1) ^ k_MtMag01[y & 1U];
}

s32 Camera_UpdateHelper_008(void *obj_a, s32 val_b) {
    MichVfMotionHandle *handle = obj_a;

    if (handle->load_state != 1) {
        return 0;
    }
    return (s32)handle->data->mask_words[val_b];
}

s32 Camera_ProcessStep_026(void *obj_a, s32 val_b, f32 scalar_a, f32 scalar_b, f32 scalar_c, f32 scalar_d) {
    if (scalar_b != 0.0f) {
        cam_vf_build_frustum(obj_a, scalar_a, scalar_b, scalar_c, scalar_d);
        return 0;
    }
    return cam_vf_find_tree_node(obj_a, val_b);
}

f32 Camera_ProcessStep_027(s32 val_a, f32 scalar_a, f32 scalar_b, f32 scalar_c, f32 scalar_d, f32 scalar_e) {
    MichVfFrustum *frustum = cam_vf_unpack_obj(val_a);

    if (scalar_b == 0.0f && scalar_c == 0.0f && scalar_d == 0.0f && scalar_e == 0.0f) {
        cam_vf_set_far_plane(frustum, scalar_a);
        return 0.0f;
    }
    cam_vf_build_frustum_offset(frustum, scalar_a, scalar_b, scalar_c, scalar_d, scalar_e);
    return 0.0f;
}

void Camera_Vu0Transform_001(s32 val_a) {
    MichVfFrustum *frustum = cam_vf_unpack_obj(val_a);
    MichMat44 inv_mat;
    MichMat44 inv_trans_mat;
    s32 i;

    /* Note: game_protos.h omits the 2nd matrix argument passed in $a1; initialize identity locally. */
    sceVu0UnitMatrix(&inv_mat);
    sceVu0InversMatrix(&inv_mat, &inv_mat);
    sceVu0TransposeMatrix(&inv_trans_mat, &inv_mat);

    for (i = 0; i < 6; i++) {
        Camera_Vu0Transform_004(
            cam_vf_pack_obj(&frustum->world_planes[i]),
            cam_vf_pack_obj(&frustum->local_planes[i]),
            cam_vf_pack_obj(&inv_trans_mat)
        );
    }
}

s32 Camera_ProcessStep_028(s32 val_a, s32 val_b) {
    MichVfFrustum *frustum = cam_vf_unpack_obj(val_a);
    void *box = cam_vf_unpack_obj(val_b);
    s32 i;

    for (i = 0; i < 6; i++) {
        if (Camera_ProcessStep_030(cam_vf_pack_obj(&frustum->world_planes[i]), box) == 0) {
            return 0;
        }
    }
    return 1;
}

s32 Camera_ProcessStep_029(s32 val_a, s32 val_b) {
    MichVfFrustum *frustum = cam_vf_unpack_obj(val_a);
    MichVec4 *pt = cam_vf_unpack_obj(val_b);
    s32 i;

    for (i = 0; i < 6; i++) {
        if (cam_vf_point_in_front(&frustum->world_planes[i], pt) == 0) {
            return 0;
        }
    }
    return 1;
}

void Camera_GetOrSetField_003(s32 val_a) {
    MichVfFrustum *frustum = cam_vf_unpack_obj(val_a);

    if (frustum != NULL) {
        Camera_UpdateHelper_009(&frustum->world_planes[0], &frustum->world_planes[0]);
    }
}

f32 Camera_UpdateHelper_009(void *obj_a, void *obj_b) {
    MichVec4 *plane = obj_a;
    MichVec3 *pt = obj_b;

    return plane->x * pt->x + plane->y * pt->y + plane->z * pt->z + plane->w;
}

void Camera_GetOrSetField_004(s32 val_a) {
    MichVfFrustum *frustum = cam_vf_unpack_obj(val_a);

    if (frustum != NULL) {
        Camera_UpdateHelper_009(&frustum->world_planes[1], &frustum->world_planes[1]);
    }
}

s32 Camera_Vu0Transform_002(s32 val_a, void *obj_b, void *obj_c, void *obj_d) {
    MichVec4 *out_plane = cam_vf_unpack_obj(val_a);
    MichVec3 *p0 = obj_b;
    MichVec3 *p1 = obj_c;
    MichVec3 *p2 = obj_d;
    MichVec4 v1;
    MichVec4 v2;
    MichVec4 cross;

    v1.x = p1->x - p0->x;
    v1.y = p1->y - p0->y;
    v1.z = p1->z - p0->z;
    v1.w = 1.0f;

    v2.x = p2->x - p0->x;
    v2.y = p2->y - p0->y;
    v2.z = p2->z - p0->z;
    v2.w = 1.0f;

    sceVu0OuterProduct(&cross, &v1, &v2);
    cross.w = 1.0f;
    SCE__sceVu0Normalize(out_plane, &cross);
    out_plane->w = -(out_plane->x * p0->x + out_plane->y * p0->y + out_plane->z * p0->z);
    return 0;
}

f32 Camera_Vu0Transform_003(s32 val_a, s32 val_b, void *obj_c) {
    MichVec4 *out_plane = cam_vf_unpack_obj(val_a);
    MichVec3 *pt = cam_vf_unpack_obj(val_b);
    MichVec4 *normal = obj_c;

    normal->w = 1.0f;
    SCE__sceVu0Normalize(out_plane, normal);
    out_plane->w = -(out_plane->x * pt->x + out_plane->y * pt->y + out_plane->z * pt->z);
    return out_plane->w;
}

s32 Camera_UpdateHelper_010(void) {
    MichVec4 zero_vec = { 0.0f, 0.0f, 0.0f, 0.0f };

    return cam_vf_point_in_front(&zero_vec, &zero_vec);
}

s32 Camera_ProcessStep_030(s32 val_a, void *obj_b) {
    MichVec4 *plane = cam_vf_unpack_obj(val_a);
    MichVfBoxBounds *box = obj_b;
    MichVec4 corner;
    s32 ix;
    s32 iy;
    s32 iz;

    corner.w = 1.0f;
    for (ix = 0; ix < 2; ix++) {
        corner.x = (ix == 0) ? box->max_x : box->min_x;
        for (iy = 0; iy < 2; iy++) {
            corner.y = (iy == 0) ? box->max_y : box->min_y;
            for (iz = 0; iz < 2; iz++) {
                corner.z = (iz == 0) ? box->max_z : box->min_z;
                if (cam_vf_point_in_front(plane, &corner) != 0) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

s32 Camera_Vu0Transform_004(s32 val_a, s32 val_b, s32 val_c) {
    sceVu0ApplyMatrix(
        cam_vf_unpack_obj(val_a),
        cam_vf_unpack_obj(val_c),
        cam_vf_unpack_obj(val_b)
    );
    return 0;
}

s32 Camera_ProcessStep_031(void *obj_a, s32 val_b) {
    MichVfRngState *rng = obj_a;

    rng->mt[0] = (u32)val_b;
    for (rng->mti = 1; rng->mti < 624; rng->mti++) {
        u32 prev = rng->mt[rng->mti - 1];
        rng->mt[rng->mti] = 1812433253U * (prev ^ (prev >> 30)) + (u32)rng->mti;
    }
    return 0;
}

s32 Camera_ProcessStep_032(void *obj_a) {
    MichVfRngState *rng = obj_a;
    u32 y;

    if (rng->mti >= 624) {
        s32 kk;

        if (rng->mti == 625) {
            Camera_ProcessStep_031(rng, 5489);
        }

        for (kk = 0; kk < 227; kk++) {
            rng->mt[kk] = cam_vf_mt_twist_word(rng->mt[kk], rng->mt[kk + 1], rng->mt[kk + 397]);
        }
        for (kk = 227; kk < 623; kk++) {
            rng->mt[kk] = cam_vf_mt_twist_word(rng->mt[kk], rng->mt[kk + 1], rng->mt[kk - 227]);
        }
        rng->mt[623] = cam_vf_mt_twist_word(rng->mt[623], rng->mt[0], rng->mt[396]);
        rng->mti = 0;
    }

    y = rng->mt[rng->mti++];
    y ^= (y >> 11);
    y ^= (y << 7) & 0x9D2C5680U;
    y ^= (y << 15) & 0xEFC60000U;
    y ^= (y >> 18);
    return (s32)y;
}

s32 Camera_GetOrSetField_005(void *obj_a, f32 scalar_a, f32 scalar_b, f32 scalar_c) {
    MichVec4 *vec = obj_a;

    vec->x = scalar_a;
    vec->y = scalar_b;
    vec->z = scalar_c;
    vec->w = 1.0f;
    return 0;
}

s32 Camera_UpdateHelper_011(void *obj_a, void *obj_b) {
    MichVec4 *dst = obj_a;
    MichVec3 *src = obj_b;

    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
    dst->w = 1.0f;
    return 0;
}

s32 Camera_Vu0Transform_005(s32 val_a, s32 val_b, s32 val_c) {
    MichVec4 *out_vec = cam_vf_unpack_obj(val_a);
    MichVec4 proj;

    sceVu0ApplyMatrix(&proj, cam_vf_unpack_obj(val_c), cam_vf_unpack_obj(val_b));
    out_vec->x = proj.x / proj.w;
    out_vec->y = proj.y / proj.w;
    out_vec->z = proj.z / proj.w;
    out_vec->w = 1.0f;
    return 0;
}

void Camera_Vu0Transform_006(s32 val_a, s32 val_b, s32 val_c) {
    MichVec3 *rot = cam_vf_unpack_obj(val_c);
    MichMat44 mat_a;
    MichMat44 mat_b;

    sceVu0UnitMatrix(&mat_a);
    sceVu0RotMatrixZ(&mat_b, &mat_a, rot->z);
    sceVu0RotMatrixX(&mat_a, &mat_b, rot->x);
    sceVu0RotMatrixY(&mat_b, &mat_a, rot->y);
    Camera_Vu0Transform_005(val_a, val_b, cam_vf_pack_obj(&mat_b));
}

static f32 cam_vf_advance_axis(f32 start, f32 target, f32 step) {
    f32 next = start + step;

    if (start < target) {
        return (next > target) ? target : next;
    }
    return (next < target) ? target : next;
}

s32 Camera_Vu0Transform_007(s32 val_a, void *obj_b, void *obj_c, f32 scalar_a) {
    MichVec4 *out_vec = cam_vf_unpack_obj(val_a);
    MichVec3 *start = obj_b;
    MichVec3 *target = obj_c;
    MichVec4 diff;
    MichVec4 dir;
    f32 rx;
    f32 ry;
    f32 rz;

    diff.x = target->x - start->x;
    diff.y = target->y - start->y;
    diff.z = target->z - start->z;
    diff.w = 1.0f;
    SCE__sceVu0Normalize(&dir, &diff);

    rx = cam_vf_advance_axis(start->x, target->x, dir.x * scalar_a);
    ry = cam_vf_advance_axis(start->y, target->y, dir.y * scalar_a);
    rz = cam_vf_advance_axis(start->z, target->z, dir.z * scalar_a);

    out_vec->x = rx;
    out_vec->y = ry;
    out_vec->z = rz;
    out_vec->w = 1.0f;

    if (rx == target->x && ry == target->y && rz == target->z) {
        return 1;
    }
    return 0;
}

f32 Camera_ProcessStep_033(void *obj_a) {
    f32 *angle = obj_a;
    const f32 pi_val = 3.1415927f;
    const f32 two_pi = 6.2831855f;

    while (*angle > pi_val) {
        *angle -= two_pi;
    }
    while (*angle < -pi_val) {
        *angle += two_pi;
    }
    return *angle;
}

f32 Camera_ProcessStep_034(s32 val_a, f32 scalar_a, f32 scalar_b, f32 scalar_c) {
    f32 *out_angle = cam_vf_unpack_obj(val_a);
    const f32 pi_val = 3.1415927f;
    const f32 two_pi = 6.2831855f;
    f32 cur = scalar_a;
    f32 target = scalar_b;
    f32 step = scalar_c;

    Camera_ProcessStep_033(&cur);
    Camera_ProcessStep_033(&target);
    Camera_ProcessStep_033(&step);

    if (cur < 0.0f) {
        cur += two_pi;
    }
    if (target < 0.0f) {
        target += two_pi;
    }
    if (step < 0.0f) {
        step = -step;
    }

    if (cur < target) {
        if ((target - cur) <= pi_val) {
            cur += step;
            if (cur > target) {
                cur = target;
            }
        } else {
            cur += (two_pi - step);
            if (cur < target) {
                cur = target;
            }
        }
    } else {
        if ((cur - target) <= pi_val) {
            cur -= step;
            if (cur < target) {
                cur = target;
            }
        } else {
            cur += (step - two_pi);
            if (cur > target) {
                cur = target;
            }
        }
    }

    Camera_ProcessStep_033(&cur);
    *out_angle = cur;
    return cur;
}

void Camera_GetOrSetField_006(void *obj_a, s32 val_b) {
    MichVfFlagObj *self = obj_a;

    self->flags_dba = (u16)((self->flags_dba & ~2U) | (((u32)val_b & 1U) << 1));
}

void Camera_GetOrSetField_007(void *obj_a, s32 val_b) {
    MichVfFlagObj *self = obj_a;

    self->vf_mode_b0 = val_b;
}

s32 Camera_GetOrSetField_008(void *obj_a) {
    MichVfFlagObj *self = obj_a;

    return self->vf_state_1e0;
}

void Camera_GetOrSetField_009(void *obj_a, s32 val_b) {
    MichVfFlagObj *self = obj_a;

    self->flags_10 = (self->flags_10 & ~1U) | ((u32)val_b & 1U);
}

void Camera_UpdateHelper_012(void *obj_a) {
    MichVfDoorActor *self = obj_a;

    self->state_04 = 0;
    self->player_model_14 = NULL;
    self->anim_handle_1c = NULL;
    self->door_model_18 = NULL;
    self->sub_obj_10 = NULL;
    self->door_obj = NULL;
    self->active_00 = 0U;
    self->ready_01 = 0U;
    self->cam_active_34 = 1;
}

void Camera_GetOrSetField_010(void *obj_a) {
    MichVfDoorActor *self = obj_a;

    self->state_04 = 0;
    self->player_model_14 = NULL;
    self->anim_handle_1c = NULL;
    self->door_model_18 = NULL;
    self->door_obj = NULL;
}

s32 Camera_ProcessStep_035(void *obj_a, s32 val_b, s32 val_c) {
    MichVfDoorActor *self = obj_a;

    self->door_id = val_b;
    self->door_dir = val_c;

    if ((u32)val_b < 16U) {
        void *scene_node = cam_vf_unpack_obj(Camera_GetOrSetField_011(g_RenderBuffer_007));
        self->door_obj = cam_vf_unpack_obj(Render_ProcessStep_051(scene_node, k_DoorObjTags[val_b]));
    } else {
        scePrintf("\x83h\x83\x41\x91\xE5\x90\x99\x81\x42\x64\x6F\x6F\x72\x5F\x69\x64\x20\x3D\x20\x25\x64\n", val_b);
        if (self->door_obj == NULL) {
            scePrintf("SWAP_OBJ \x82\xA9\x82\xE7\x83h\x83\x41\x82\xF0\x8C\x9F\x8D\xF5\x81\x49\n");
        }
    }
    return 0;
}

s32 Camera_GetOrSetField_011(void *obj_a) {
    MichVfFlagObj *self = obj_a;

    return self->scene_node_208;
}

void Camera_ProcessStep_036(void *obj_a) {
    MichVfDoorActor *self = obj_a;

    switch (self->state_04) {
    case 0:
        Camera_ProcessStep_052(self);
        break;
    case 1:
        Actor_ProcessStep_072(self);
        break;
    case 2:
        Actor_ProcessStep_073(self);
        break;
    case 3:
        Actor_ProcessStep_075(cam_vf_pack_obj(self));
        break;
    case 4:
        Actor_ProcessStep_076(cam_vf_pack_obj(self), 0, 0);
        break;
    case 5:
        Actor_UpdateHelper_029(cam_vf_pack_obj(self));
        break;
    case 6:
        Actor_ProcessStep_077(self, 0, 0);
        break;
    case 7:
        Actor_ProcessStep_078(self);
        break;
    default:
        break;
    }
}

s32 Camera_ProcessStep_037(void *obj_a) {
    MichVfDoorActor *self = obj_a;
    MichVec4 local_vec;
    MichVec4 world_offset;

    if (self->door_dir == 0 || self->door_dir == 2) {
        Camera_GetOrSetField_005(&local_vec, 60.9f, 0.0f, -0.0f);
    } else {
        Camera_GetOrSetField_005(&local_vec, 100.0f, 0.0f, 11.9f);
    }

    Camera_Vu0Transform_006(
        cam_vf_pack_obj(&world_offset),
        cam_vf_pack_obj(&local_vec),
        cam_vf_pack_obj(&self->vec_b0)
    );
    self->vec_f0.x = self->vec_a0.x + world_offset.x;
    self->vec_f0.y = self->vec_a0.y + world_offset.y;
    self->vec_f0.z = self->vec_a0.z + world_offset.z;
    self->vec_f0.w = 1.0f;
    return 0;
}

s32 Camera_ProcessStep_038(void *obj_a) {
    MichVfDoorActor *self = obj_a;
    MichVec4 offset;

    if (self->door_dir == 0 || self->door_dir == 2) {
        Camera_GetOrSetField_005(&offset, 0.0f, 3.1415927f, 0.0f);
    } else {
        Camera_GetOrSetField_005(&offset, 0.0f, 0.0f, 0.0f);
    }

    self->vec_100.x = self->vec_c0.x + offset.x;
    self->vec_100.y = self->vec_c0.y + offset.y;
    self->vec_100.z = self->vec_c0.z + offset.z;
    self->vec_100.w = 1.0f;
    Camera_ProcessStep_033(&self->vec_100.x);
    Camera_ProcessStep_033(&self->vec_100.y);
    Camera_ProcessStep_033(&self->vec_100.z);
    return 0;
}

s32 Camera_ProcessStep_039(void *obj_a) {
    MichVfDoorActor *self = obj_a;
    MichVec4 local_vec;
    MichVec4 world_offset;

    if (self->door_dir == 0 || self->door_dir == 2) {
        Camera_GetOrSetField_005(&local_vec, 50.0f, 0.0f, 120.0f);
    } else {
        Camera_GetOrSetField_005(&local_vec, 50.0f, 0.0f, -120.0f);
    }

    Camera_Vu0Transform_006(
        cam_vf_pack_obj(&world_offset),
        cam_vf_pack_obj(&local_vec),
        cam_vf_pack_obj(&self->vec_b0)
    );
    self->vec_110.x = self->vec_a0.x + world_offset.x;
    self->vec_110.y = self->vec_a0.y + world_offset.y;
    self->vec_110.z = self->vec_a0.z + world_offset.z;
    self->vec_110.w = 1.0f;
    return 0;
}
