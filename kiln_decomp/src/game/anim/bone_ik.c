/* Camera pose slerp blending, GLIF asset loading/relocation, and YCbCr color helpers. */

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
#include "anim/bone_ik.h"

static void *anim_ik_decode_ptr(s32 raw)
{
    uintptr_t addr = (uintptr_t)(u32)raw;
    void *ptr = NULL;

    memcpy(&ptr, &addr, sizeof(ptr));
    return ptr;
}

static s32 anim_ik_encode_ptr(void *ptr)
{
    uintptr_t addr = 0;

    memcpy(&addr, &ptr, sizeof(addr));
    return (s32)addr;
}

static f32 anim_ik_wrap_angle(f32 angle)
{
    while (angle < -ANIM_IK_PI_F) {
        angle += ANIM_IK_TWO_PI_F;
    }
    while (angle >= ANIM_IK_PI_F) {
        angle -= ANIM_IK_TWO_PI_F;
    }
    return angle;
}

static f32 anim_ik_clamp_rgb(f32 val)
{
    if (val > ANIM_RGB_MAX_F) {
        val = ANIM_RGB_MAX_F;
    }
    if (val < 0.0f) {
        val = 0.0f;
    }
    return val;
}

s32 Anim_Vu0Transform_003(void *obj_a, s32 val_b)
{
    MichAnimIkPoseMixer *mixer = obj_a;
    MichVec4 *pos_offset = anim_ik_decode_ptr(val_b);
    /* TODO: game_protos.h omits 3rd arg (rot_offset); MichAnimCamFollowState places it at pos_offset[1] */
    MichVec4 *rot_offset = &pos_offset[1];
    MichMat44 *rot_base = anim_ik_decode_ptr(g_AnimBuffer_001);
    MichMat44 *cam_mat_out = anim_ik_decode_ptr(g_CoreBuffer_010);
    MichMat44 *view_mat_out = anim_ik_decode_ptr(g_CoreBuffer_006);
    MichMat44 mat0;
    MichMat44 mat1;
    MichMat44 mat_rot;
    MichVec4 quat0;
    MichVec4 quat1;
    MichVec4 quat_slerp;
    MichVec4 euler_out;
    f32 t = 0.0f;
    f32 r0_x = 0.0f;
    f32 r0_y = 0.0f;
    f32 r0_z = 0.0f;
    f32 r1_x = 0.0f;
    f32 r1_y = 0.0f;
    f32 r1_z = 0.0f;

    if (mixer->blend_cur == 0U) {
        return 0;
    }

    t = (f32)mixer->blend_cur / (f32)mixer->blend_total;

    r0_x = mixer->slot0.rot.x;
    r0_y = -mixer->slot0.rot.y;
    r0_z = -mixer->slot0.rot.z - ANIM_IK_PI_F;

    r1_x = mixer->slot1.rot.x;
    r1_y = -mixer->slot1.rot.y;
    r1_z = -mixer->slot1.rot.z - ANIM_IK_PI_F;

    if ((mixer->blend_flags & 0x20U) != 0U) {
        r0_y += rot_offset->y;
        r1_y += rot_offset->y;
    }

    r0_y = anim_ik_wrap_angle(r0_y);
    r1_y = anim_ik_wrap_angle(r1_y);
    r0_z = anim_ik_wrap_angle(r0_z);
    r1_z = anim_ik_wrap_angle(r1_z);

    sceVu0RotMatrixY(mat1.cells, rot_base->cells, r1_y);
    sceVu0RotMatrixX(mat1.cells, mat1.cells, r1_x);
    sceVu0RotMatrixZ(mat1.cells, mat1.cells, r1_z);

    sceVu0RotMatrixY(mat0.cells, rot_base->cells, r0_y);
    sceVu0RotMatrixX(mat0.cells, mat0.cells, r0_x);
    sceVu0RotMatrixZ(mat0.cells, mat0.cells, r0_z);

    Camera_ProcessStep_017(anim_ik_encode_ptr(&quat0), &mat0);
    Camera_ProcessStep_017(anim_ik_encode_ptr(&quat1), &mat1);
    Camera_TrigCalc_001(anim_ik_encode_ptr(&quat_slerp), &quat1, &quat0, t);

    MichMat44_SetIdentity(&mat_rot);
    Camera_ProcessStep_016(&mat_rot, &quat_slerp);

    cam_mat_out->cells[3][0] = (-t * mixer->slot0.pos.x) + ((t - 1.0f) * mixer->slot1.pos.x);
    cam_mat_out->cells[3][1] = (-t * mixer->slot0.pos.y) + ((t - 1.0f) * mixer->slot1.pos.y);
    cam_mat_out->cells[3][2] = (-t * mixer->slot0.pos.z) + ((t - 1.0f) * mixer->slot1.pos.z);

    if ((mixer->blend_flags & 0x02U) != 0U) {
        cam_mat_out->cells[3][0] -= pos_offset->x;
    }
    if ((mixer->blend_flags & 0x04U) != 0U) {
        cam_mat_out->cells[3][1] -= pos_offset->y;
    }
    if ((mixer->blend_flags & 0x08U) != 0U) {
        cam_mat_out->cells[3][2] -= pos_offset->z;
    }

    g_RenderGpState_015 = -cam_mat_out->cells[3][0];
    g_RenderGpState_016 = -cam_mat_out->cells[3][1];
    g_RenderGpState_017 = -cam_mat_out->cells[3][2];

    sceVu0MulMatrix(view_mat_out->cells, mat_rot.cells, cam_mat_out->cells);
    Field_ProcessStep_022(anim_ik_encode_ptr(&euler_out), view_mat_out);

    g_FieldGpState_008 = -euler_out.y;
    g_FieldGpState_003 = euler_out.x;
    g_FieldGpState_009 = anim_ik_wrap_angle(-euler_out.z - ANIM_IK_PI_F);

    Core_Vu0Transform_010();
    return 1;
}

s32 Anim_UpdateHelper_016(void *obj_a, s32 val_b)
{
    MichAnimIkPoseMixer *mixer = obj_a;

    if (((u32)val_b & (~ANIM_IK_MIXER_FLAG_MASK)) != 0U) {
        return 0;
    }
    mixer->blend_flags |= (u32)(val_b & 0xFFFF);
    return 1;
}

s32 Anim_UpdateHelper_017(void *obj_a, s32 val_b)
{
    MichAnimIkPoseMixer *mixer = obj_a;

    if (((u32)val_b & (~ANIM_IK_MIXER_FLAG_MASK)) != 0U) {
        return 0;
    }
    mixer->blend_flags &= (u32)((~val_b) & 0xFFFF);
    return 1;
}

s32 Anim_GetOrSetField_011(void *obj_a)
{
    MichAnimGlifList *list = obj_a;

    list->state = 2;
    list->head = 0;
    list->tail = 0;
    return 1;
}

void Anim_ProcessStep_039(void *obj_a)
{
    MichAnimGlifList *list = obj_a;
    MichAnimGlifNodeReq *node = NULL;

    if (list->state == 2) {
        node = anim_ik_decode_ptr(list->head);
        while (node != NULL) {
            MichAnimGlifNodeReq *next = anim_ik_decode_ptr(node->next);
            Anim_ProcessStep_040(list, node);
            node = next;
        }
    } else if (list->state == 3) {
        node = anim_ik_decode_ptr(list->head);
        while (node != NULL) {
            Anim_ProcessStep_041(node);
            node = anim_ik_decode_ptr(node->next);
        }
        return;
    } else if (list->state != 0) {
        return;
    }

    node = anim_ik_decode_ptr(list->head);
    while (node != NULL) {
        Anim_ProcessStep_041(node);
        node = anim_ik_decode_ptr(node->next);
    }

    node = anim_ik_decode_ptr(list->head);
    while (node != NULL) {
        if (Anim_GetOrSetField_012(node) != 0) {
            break;
        }
        node = anim_ik_decode_ptr(node->next);
    }
    if (node == NULL) {
        list->state = 0;
    }
}

s32 Anim_GetOrSetField_012(void *obj_a)
{
    MichAnimGlifNodeReq *node = obj_a;

    return node->state;
}

s32 Anim_ProcessStep_040(void *obj_a, void *obj_b)
{
    MichAnimGlifList *list = obj_a;
    MichAnimGlifNodeReq *node = obj_b;
    MichAnimGlifNodeReq *prev = anim_ik_decode_ptr(node->prev);
    MichAnimGlifNodeReq *next = anim_ik_decode_ptr(node->next);

    if (prev != NULL) {
        prev->next = node->next;
    } else if (anim_ik_decode_ptr(list->head) == node) {
        list->head = node->next;
    }

    if (next != NULL) {
        next->prev = node->prev;
    } else if (anim_ik_decode_ptr(list->tail) == node) {
        list->tail = node->prev;
    }

    return 1;
}

s32 Anim_ProcessStep_041(void *obj_a)
{
    MichAnimGlifNodeReq *self = obj_a;

    switch (self->state) {
        case -3:
        case -2:
        case -1:
        case 0:
            return 1;

        case 1:
            if ((self->flags & 2U) != 0U) {
                self->state = 3;
                self->flags &= ~2U;
            }
            return 1;

        case 2: {
            s32 status = Anim_ProcessStep_043(self);
            if (status != 0) {
                self->state = (status == 1) ? 1 : status;
            }
            return 0;
        }

        case 3:
            if ((self->flags & 1U) == 0U) {
                self->state = 0;
                return 1;
            }
            Boot_ProcessStep_009(self->data);
            self->flags &= ~1U;
            self->data = 0;
            self->res_id = 0;
            self->file_idx = -1;
            self->req_id = -1;
            self->state = 0;
            return 1;

        case 4:
            if (self->load_substate == 0) {
                if (self->res_id == 0) {
                    self->state = -1;
                    return 0;
                }
                self->data = 0;
                self->req_id = Core_ProcessStep_063(
                    anim_ik_decode_ptr(self->res_id), self->file_idx, &self->data, 0);
                if (self->req_id >= 0) {
                    self->load_substate = 1;
                }
                return 0;
            }
            if (self->load_substate == 1) {
                if (Core_UpdateHelper_016(self->req_id) != 0) {
                    self->state = 2;
                    self->load_substate = 2;
                }
                return 0;
            }
            return 1;

        default:
            return 0;
    }
}

s32 Anim_ProcessStep_042(s32 val_a, void *obj_b)
{
    MichAnimGlifNode *node = obj_b;
    s32 base = anim_ik_encode_ptr(node);
    u16 i = 0;

    for (i = 0; i < node->child_count; i++) {
        s32 res = 0;

        node->child_offsets[i] = (u32)(base + (s32)node->child_offsets[i]);
        res = Anim_ProcessStep_042(val_a, anim_ik_decode_ptr((s32)node->child_offsets[i]));
        if (res <= 0) {
            return res;
        }
    }

    return 1;
}

s32 Anim_ProcessStep_043(void *obj_a)
{
    MichAnimGlifNodeReq *req = obj_a;
    MichAnimGlifHeader *hdr = anim_ik_decode_ptr(req->data);
    s32 base = anim_ik_encode_ptr(hdr);
    u16 i = 0;

    if (hdr->magic != ANIM_GLIF_MAGIC) {
        return -3;
    }
    if (hdr->flags != 0U) {
        return -2;
    }

    for (i = 0; i < hdr->root_count; i++) {
        s32 res = 0;

        hdr->root_offsets[i] = (u32)(base + (s32)hdr->root_offsets[i]);
        res = Anim_ProcessStep_042(
            anim_ik_encode_ptr(req), anim_ik_decode_ptr((s32)hdr->root_offsets[i]));
        if (res <= 0) {
            return res;
        }
    }

    return 1;
}

s32 Anim_UpdateHelper_018(s32 val_a, s32 val_b)
{
    MichAnimIkColorRig *rig = anim_ik_decode_ptr(val_a);

    if (val_b != 0 && val_b != 1) {
        return 0;
    }

    Anim_ProcessStep_044(&rig->vecs[0]);
    rig->state = val_b;
    return 1;
}

s32 Anim_UpdateHelper_019(void *obj_a, s32 val_b, void *obj_c)
{
    MichAnimIkColorRig *rig = obj_a;
    MichVec4 *src = obj_c;

    if (rig->state != 0 || val_b < 0 || val_b >= 3) {
        return 0;
    }

    rig->vecs[val_b] = *src;
    return 1;
}

s32 Anim_UpdateHelper_020(void *obj_a, s32 val_b, void *obj_c)
{
    MichAnimIkColorRig *rig = obj_a;
    MichVec4 *src = obj_c;

    if (rig->state != 0 || val_b < 0 || val_b >= 3) {
        return 0;
    }

    rig->vecs[val_b + 3] = *src;
    return 1;
}

s32 Anim_UpdateHelper_021(void *obj_a, void *obj_b)
{
    MichAnimIkColorRig *rig = obj_a;
    MichVec4 *src = obj_b;

    if (rig->state != 0) {
        return 0;
    }

    rig->vecs[6] = *src;
    return 1;
}

void Anim_ProcessStep_044(void *obj_a)
{
    MichVec4 *vecs = obj_a;

    vecs[0].x = 1.0f; vecs[0].y = 0.0f; vecs[0].z = 0.0f; vecs[0].w = 1.0f;
    vecs[1].x = 0.0f; vecs[1].y = 1.0f; vecs[1].z = 0.0f; vecs[1].w = 1.0f;
    vecs[2].x = 0.0f; vecs[2].y = 0.0f; vecs[2].z = 1.0f; vecs[2].w = 1.0f;
    vecs[3].x = 0.0f; vecs[3].y = 0.0f; vecs[3].z = 0.0f; vecs[3].w = 1.0f;
    vecs[4].x = 0.0f; vecs[4].y = 0.0f; vecs[4].z = 0.0f; vecs[4].w = 1.0f;
    vecs[5].x = 0.0f; vecs[5].y = 0.0f; vecs[5].z = 0.0f; vecs[5].w = 1.0f;
    vecs[6].x = 1.0f; vecs[6].y = 1.0f; vecs[6].z = 1.0f; vecs[6].w = 1.0f;
}

s32 Anim_ProcessStep_045(s32 val_a)
{
    if (val_a == 1 || val_a == 2 || val_a == 9 || val_a == 10) {
        g_RenderGpState_005 = 0.1f;
        g_RenderGpState_006 = -0.2f;
    } else if (val_a == 0 || val_a == 8) {
        g_RenderGpState_005 = 0.0f;
        g_RenderGpState_006 = 0.0f;
    }

    g_RenderGpState_004 = val_a;
    return 0;
}

f32 Anim_ProcessStep_046(void *obj_a, f32 scalar_a, f32 scalar_b)
{
    u8 *rgb = obj_a;
    f32 r = (f32)rgb[0];
    f32 g = (f32)rgb[1];
    f32 b = (f32)rgb[2];
    f32 y = (ANIM_YCBCR_WEIGHT_G * g) + (ANIM_YCBCR_WEIGHT_R * r) + (ANIM_YCBCR_WEIGHT_B * b);
    f32 cb = scalar_a * ANIM_RGB_MAX_F;
    f32 cr = scalar_b * ANIM_RGB_MAX_F;
    f32 r_out = 0.0f;
    f32 g_out = 0.0f;
    f32 b_out = 0.0f;

    if (y > ANIM_RGB_MAX_F) {
        y = ANIM_RGB_MAX_F;
    }

    r_out = anim_ik_clamp_rgb(y + (ANIM_YCBCR_CR_TO_R * cb));
    g_out = anim_ik_clamp_rgb(y - (ANIM_YCBCR_CB_TO_G * cr) - (ANIM_YCBCR_CR_TO_G * cb));
    b_out = anim_ik_clamp_rgb(y + (ANIM_YCBCR_CB_TO_B * cr));

    rgb[0] = (u8)((s32)r_out & 0xFF);
    rgb[1] = (u8)((s32)g_out & 0xFF);
    rgb[2] = (u8)((s32)b_out & 0xFF);
    return b_out;
}

f32 Anim_ProcessStep_047(
    void *obj_a, s32 val_b, s32 val_c, s32 val_d, f32 scalar_a, f32 scalar_b)
{
    f32 *rgb = obj_a;
    f32 y = (ANIM_YCBCR_WEIGHT_G * rgb[1]) + (ANIM_YCBCR_WEIGHT_R * rgb[0]) + (ANIM_YCBCR_WEIGHT_B * rgb[2]);
    f32 cb = scalar_a * ANIM_RGB_MAX_F;
    f32 cr = scalar_b * ANIM_RGB_MAX_F;

    (void)val_b;
    (void)val_c;
    (void)val_d;

    if (y > ANIM_RGB_MAX_F) {
        y = ANIM_RGB_MAX_F;
    }

    rgb[0] = anim_ik_clamp_rgb(y + (ANIM_YCBCR_CR_TO_R * cb));
    rgb[1] = anim_ik_clamp_rgb(y - (ANIM_YCBCR_CB_TO_G * cr) - (ANIM_YCBCR_CR_TO_G * cb));
    rgb[2] = anim_ik_clamp_rgb(y + (ANIM_YCBCR_CB_TO_B * cr));
    return rgb[2];
}

s32 Anim_UpdateHelper_022(s32 val_a, s32 val_b)
{
    Render_ProcessStep_011(val_b, val_a);
    return 0;
}

s32 Anim_ThreadSemaManage_001(s32 val_a)
{
    MichAnimWorldInit *world = anim_ik_decode_ptr(val_a);
    MichAnimSemaParam sema;
    MichAnimIkCallbackAddr cb;

    memset(&sema, 0, sizeof(sema));
    sema.init_count = 1;
    sema.max_count = 1;
    sema.option = 0;

    world->sema_id = CreateSema(&sema);
    world->active_04 = 1;
    world->pad_08 = 0;
    world->pad_14 = 0;
    world->pad_18 = 0;
    world->pad_34 = 0;
    world->pad_60 = 0;
    world->pad_7c = 0;
    world->pad_80 = 0;
    world->status_00 = -1;
    world->handle_1c = -1;
    world->flags_10 = 1U;
    world->far_70 = ANIM_WORLD_FAR_B;
    world->pad_64 = 0;
    world->near_68 = ANIM_WORLD_FAR_A;
    world->rgba_6c[0] = 0U;
    world->rgba_6c[2] = 0U;
    world->rgba_6c[1] = 0U;
    world->rgba_6c[3] = 0U;
    world->handle_74 = -1;
    world->active_flag_78 = 1;
    world->mem_size_24 = ANIM_WORLD_MEM_DEFAULT;

    Anim_ProcessStep_030(anim_ik_encode_ptr(&world->cam_follow_1170), 0);
    Anim_GetOrSetField_011(&world->glif_list);
    Anim_GetOrSetField_004(&world->asset_list_b);
    Anim_GetOrSetField_006(&world->asset_list_c);
    Anim_UpdateStateMachine_001(world, 0, 0, 0, 0, 0);

    cb.fn = Anim_UpdateHelper_022;
    Boot_ProcessStep_016(cb.raw_addr, val_a, 0);
    Core_GetOrSetField_035(ANIM_WORLD_CLIP_NEAR, ANIM_WORLD_CLIP_FAR);
    Core_GetOrSetField_036(ANIM_WORLD_CLIP_NEAR, ANIM_WORLD_CLIP_FAR);
    return 1;
}
