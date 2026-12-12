/* Camera projection, matrix stack push/pop, VU0 transform helpers, and semaphore guards. */
#include <math.h>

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
#include "core/resource_table.h"

static void *res_unpack_ptr(s32 addr) {
    uintptr_t raw = (uintptr_t)(u32)addr;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static f32 res_wrap_angle_pi(f32 angle) {
    if (angle > CORE_CAM_PI_RAD) {
        while (angle > CORE_CAM_PI_RAD) {
            angle -= CORE_CAM_TWO_PI_RAD;
        }
    } else {
        while (angle <= -CORE_CAM_PI_RAD) {
            angle += CORE_CAM_TWO_PI_RAD;
        }
    }
    return angle;
}

static void res_rot_axis_mul(s8 axis, f32 angle) {
    f32 rot_mat[4][4];
    void *depth_mat = res_unpack_ptr(g_RenderMatrixDepth);
    void *base_mat = res_unpack_ptr(g_AnimBuffer_001);

    switch (axis) {
        case 'X':
        case 'x':
            sceVu0RotMatrixX(rot_mat, base_mat, angle);
            sceVu0MulMatrix(depth_mat, depth_mat, rot_mat);
            break;

        case 'Y':
        case 'y':
            sceVu0RotMatrixY(rot_mat, base_mat, angle);
            sceVu0MulMatrix(depth_mat, depth_mat, rot_mat);
            break;

        case 'Z':
        case 'z':
            sceVu0RotMatrixZ(rot_mat, base_mat, angle);
            sceVu0MulMatrix(depth_mat, depth_mat, rot_mat);
            break;

        default:
            break;
    }
}

void Core_GetOrSetField_030(void) {
    /* TODO: game_protos.h omits dst ($a0) from Core_GetOrSetField_030. */
    Core_UpdateHelper_044(NULL, res_unpack_ptr(g_CoreBuffer_009));
}

s32 Core_Vu0Transform_009(s32 val_a, s32 val_b, s32 val_c, s32 val_d) {
    f32 model_mat[4][4];
    f32 light_mat[4][4];

    Core_UpdateHelper_044(model_mat, res_unpack_ptr(g_RenderMatrixDepth));
    sceVu0NormalLightMatrix(light_mat, res_unpack_ptr(val_b), res_unpack_ptr(val_c), res_unpack_ptr(val_d));
    sceVu0MulMatrix(res_unpack_ptr(val_a), light_mat, model_mat);
    return 0;
}

s32 Core_UpdateHelper_047(void) {
    CoreMatrixStack *stack = res_unpack_ptr(g_CoreGpState_027);
    void *depth_mat = res_unpack_ptr(g_RenderMatrixDepth);

    memcpy(stack->entries[stack->depth], depth_mat, 0x40U);
    stack->depth++;
    return 0;
}

s32 Core_UpdateHelper_048(void) {
    CoreMatrixStack *stack = res_unpack_ptr(g_CoreGpState_027);
    void *depth_mat = res_unpack_ptr(g_RenderMatrixDepth);

    stack->depth--;
    memcpy(depth_mat, stack->entries[stack->depth], 0x40U);
    return 0;
}

f32 Core_TrigCalc_001(f32 scalar_a, f32 scalar_b, f32 scalar_c, f32 scalar_d) {
    f32 fov = scalar_a;
    f32 tan_fov;
    f32 tan_half;
    f32 focal_dist;

    if (fov > CORE_CAM_FOV_MAX_RAD) {
        fov = CORE_CAM_FOV_MAX_RAD;
    } else if (fov < CORE_CAM_FOV_MIN_RAD) {
        fov = CORE_CAM_FOV_MIN_RAD;
    }

    g_RenderGpState_013 = fov;
    g_CoreGpState_057 = cosf(fov);
    tan_fov = tanf(g_RenderGpState_013);
    g_CoreGpState_058 = tan_fov;
    g_RenderGpState_014 = (f32)atan((f64)(CORE_CAM_ASPECT_RATIO * tan_fov));

    tan_half = tanf(fov / 2.0f);
    focal_dist = g_CoreGpState_051 / (2.0f * tan_half);

    g_CoreGpState_043 = scalar_b;
    g_CoreGpState_046 = scalar_c;
    g_CoreGpState_047 = scalar_d;
    g_CoreGpState_042 = focal_dist;
    return focal_dist;
}

void Core_GetOrSetField_031(f32 scalar_a, f32 scalar_b, f32 scalar_c, f32 scalar_d) {
    g_CoreGpState_048 = scalar_a;
    g_CoreGpState_049 = scalar_b;
    g_CoreGpState_050 = scalar_c;
    g_CoreGpState_051 = scalar_d;
}

s32 Core_GetOrSetField_032(f32 scalar_a, f32 scalar_b, f32 scalar_c, f32 scalar_d) {
    g_CoreGpState_061 = scalar_a;
    g_CoreGpState_062 = scalar_b;
    g_CoreGpState_063 = scalar_c;
    g_CoreGpState_064 = scalar_d;
    return 0;
}

s32 Core_GetOrSetField_033(f32 scalar_a, f32 scalar_b, f32 scalar_c, f32 scalar_d) {
    g_CoreGpState_052 = scalar_a;
    g_CoreGpState_053 = scalar_b;
    g_CoreGpState_054 = scalar_c;
    g_CoreGpState_055 = scalar_d;
    return 0;
}

s32 Core_GetOrSetField_034(f32 scalar_a, f32 scalar_b, f32 scalar_c, f32 scalar_d) {
    g_CoreGpState_065 = scalar_a;
    g_CoreGpState_066 = scalar_b;
    g_CoreGpState_067 = scalar_c;
    g_CoreGpState_068 = scalar_d;
    return 0;
}

f32 Core_ProcessStep_094(f32 scalar_a, f32 scalar_b, f32 scalar_c, f32 scalar_d) {
    /* TODO: game_protos.h omits at_y, at_z, roll ($f16..$f18) from Core_ProcessStep_094. */
    f32 at_y = 0.0f;
    f32 at_z = 0.0f;
    f32 roll = 0.0f;
    f32 dx = scalar_d - scalar_a;
    f32 dz = at_z - scalar_c;
    f32 yaw = atan2f(dx, dz);
    f32 horiz_dist = sqrtf((dz * dz) + (dx * dx));
    f32 pitch = atan2f(at_y - scalar_b, horiz_dist);

    (void)Core_Vu0Transform_011(scalar_a, scalar_b, scalar_c, pitch, yaw, roll);
    return 0.0f;
}

s32 Core_Vu0Transform_010(void) {
    f32 roll_angle = res_wrap_angle_pi(CORE_CAM_PI_RAD + g_FieldGpState_009);
    f32 *mat_view = res_unpack_ptr(g_CoreBuffer_007);
    f32 *mat_clip = res_unpack_ptr(g_CoreBuffer_008);
    f32 *mat_vp = res_unpack_ptr(g_CoreBuffer_009);
    f32 *mat_inv = res_unpack_ptr(g_CoreBuffer_011);
    f32 *mat_cam = res_unpack_ptr(g_CoreBuffer_012);
    f32 d = g_CoreGpState_042;
    f32 aspect = g_CoreGpState_043;
    f32 z_near = g_CoreGpState_044;
    f32 z_far = g_CoreGpState_045;
    f32 w_min = g_CoreGpState_046;
    f32 w_max = g_CoreGpState_047;
    f32 scr_cx = g_CoreGpState_048;
    f32 scr_cy = g_CoreGpState_049;
    f32 scr_w = g_CoreGpState_050;
    f32 scr_h = g_CoreGpState_051;
    f32 vp_x = g_CoreGpState_052;
    f32 vp_y = g_CoreGpState_053;
    f32 vp_w = g_CoreGpState_054;
    f32 vp_h = g_CoreGpState_055;
    f32 w_span = w_max - w_min;
    f32 inv_scale;

    mat_view[0] = (vp_w * (aspect * d)) / scr_w;
    mat_view[5] = (d * vp_h) / scr_h;
    mat_view[8] = vp_x - ((scr_cx * vp_w) / scr_w);
    mat_view[9] = vp_y - ((scr_cy * vp_h) / scr_h);
    mat_view[10] = ((z_near * w_max) - (z_far * w_min)) / w_span;
    mat_view[14] = ((w_max * w_min) * (z_far - z_near)) / w_span;

    mat_clip[0] = (2.0f * d) / scr_w;
    mat_clip[5] = (2.0f * d) / scr_h;
    mat_clip[8] = (scr_w + (scr_cx + scr_cx)) / scr_w;
    mat_clip[9] = (scr_h + (scr_cy + scr_cy)) / scr_h;
    mat_clip[10] = (w_max + w_min) / w_span;
    mat_clip[14] = ((-2.0f * w_max) * w_min) / w_span;

    mat_vp[0] = (aspect * vp_w) / 2.0f;
    mat_vp[5] = vp_h / 2.0f;
    mat_vp[10] = (z_near - z_far) / 2.0f;
    mat_vp[14] = (z_near + z_far) / 2.0f;
    mat_vp[12] = vp_x + (vp_w / 2.0f);
    mat_vp[13] = vp_y + (vp_h / 2.0f);

    mat_inv[0] = scr_w / (vp_w * (aspect * d));
    mat_inv[5] = scr_h / (d * vp_h);
    mat_inv[12] = (scr_cx - ((vp_x * scr_w) / vp_w)) / d;
    mat_inv[13] = (scr_cy - ((vp_y * scr_h) / vp_h)) / d;
    inv_scale = 1.0f / ((w_max * w_min) * (z_far - z_near));
    mat_inv[15] = inv_scale * ((z_far * w_min) - (z_near * w_max));
    mat_inv[11] = inv_scale * w_span;

    sceVu0RotMatrixZ(mat_cam, res_unpack_ptr(g_AnimBuffer_001), roll_angle);
    sceVu0RotMatrixX(mat_cam, mat_cam, -g_FieldGpState_003);
    sceVu0RotMatrixY(mat_cam, mat_cam, g_FieldGpState_008);
    mat_cam[12] = g_RenderGpState_015;
    mat_cam[13] = g_RenderGpState_016;
    mat_cam[14] = g_RenderGpState_017;
    return 0;
}

s32 Core_Vu0Transform_011(f32 scalar_a, f32 scalar_b, f32 scalar_c, f32 scalar_d, f32 scalar_e, f32 scalar_f) {
    f32 roll_wrapped;
    f32 *trans_mat = res_unpack_ptr(g_CoreBuffer_010);
    void *out_mat = res_unpack_ptr(g_CoreBuffer_006);

    g_FieldGpState_009 = scalar_f;
    roll_wrapped = res_wrap_angle_pi(-scalar_f - CORE_CAM_PI_RAD);
    g_FieldGpState_003 = scalar_d;
    g_FieldGpState_008 = scalar_e;
    g_RenderGpState_015 = scalar_a;
    g_RenderGpState_016 = scalar_b;
    g_RenderGpState_017 = scalar_c;

    trans_mat[12] = -scalar_a;
    trans_mat[13] = -scalar_b;
    trans_mat[14] = -scalar_c;

    sceVu0RotMatrixY(out_mat, trans_mat, -scalar_e);
    sceVu0RotMatrixX(out_mat, out_mat, scalar_d);
    sceVu0RotMatrixZ(out_mat, out_mat, roll_wrapped);
    return Core_Vu0Transform_010();
}

s32 Core_Vu0Transform_012(f32 scalar_a, f32 scalar_b, f32 scalar_c) {
    f32 *trans_mat = res_unpack_ptr(g_CoreGpState_026);
    void *depth_mat = res_unpack_ptr(g_RenderMatrixDepth);

    trans_mat[12] = scalar_a;
    trans_mat[13] = scalar_b;
    trans_mat[14] = scalar_c;
    sceVu0MulMatrix(depth_mat, depth_mat, trans_mat);
    return 0;
}

s32 Core_Vu0Transform_013(f32 scalar_a, f32 scalar_b, f32 scalar_c) {
    f32 *scale_mat = res_unpack_ptr(g_CoreGpState_025);
    void *depth_mat = res_unpack_ptr(g_RenderMatrixDepth);

    scale_mat[0] = scalar_a;
    scale_mat[5] = scalar_b;
    scale_mat[10] = scalar_c;
    sceVu0MulMatrix(depth_mat, depth_mat, scale_mat);
    return 0;
}

s32 Core_Vu0Transform_014(s32 val_a) {
    /* TODO: game_protos.h omits f32 angle ($f12) from Core_Vu0Transform_014. */
    f32 angle = 0.0f;

    res_rot_axis_mul((s8)val_a, angle);
    return 0;
}

s32 Core_UpdateHelper_049(f32 scalar_a, f32 scalar_b, f32 scalar_c) {
    res_rot_axis_mul('y', scalar_b);
    res_rot_axis_mul('x', scalar_a);
    res_rot_axis_mul('z', scalar_c);
    return 0;
}

s32 Core_GetOrSetField_035(f32 scalar_a, f32 scalar_b) {
    g_CoreGpState_044 = scalar_a;
    g_CoreGpState_045 = scalar_b;
    return 0;
}

void Core_GetOrSetField_036(f32 scalar_a, f32 scalar_b) {
    g_CoreGpState_059 = scalar_a;
    g_CoreGpState_060 = scalar_b;
}

s32 Core_GetOrSetField_037(void) {
    return WaitSema(g_CoreGpState_056);
}

s32 Core_GetOrSetField_038(void) {
    return SignalSema(g_CoreGpState_056);
}
