/* Motion blending, BVH ray/sphere queries, and camera follow pose mixer. */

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
#include "anim/motion_blend.h"

static void *anim_blend_decode_ptr(s32 raw)
{
    uintptr_t addr = (uintptr_t)(u32)raw;
    void *ptr = NULL;

    memcpy(&ptr, &addr, sizeof(ptr));
    return ptr;
}

static s32 anim_blend_encode_ptr(void *ptr)
{
    uintptr_t addr = 0;

    memcpy(&addr, &ptr, sizeof(addr));
    return (s32)addr;
}

static void anim_blend_submit_vif0_prog(u32 *prog_words)
{
    MichAnimVif0FlushPkt pkt;

    memset(&pkt, 0, sizeof(pkt));
    prog_words[0] = (prog_words[0] & ANIM_VIF0_DMA_TAG_CLEAR_MASK) | ANIM_VIF0_DMA_END_MASK;
    pkt.prog_ptr = (u32)anim_blend_encode_ptr(prog_words);
    pkt.zero_20 = 0U;
    pkt.flags = ANIM_VIF0_PKT_FLAGS_MASK;
    FlushCache(0);
    /* TODO: game_protos.h omits Core_GetOrSetField_017(0, &pkt, 1) arguments */
    Core_ProcessStep_060(Core_GetOrSetField_017());
}

static s32 anim_blend_run_box_query(
    MichAnimBlendTreeNode *node,
    MichAnimBlendRayBox *ray_box,
    MichVec4 *ray_dir,
    void *hit_out,
    s32 check_all_mask)
{
    static u32 s_vif0_box_prog[8] = {
        0x70000040U, 0U, 0U, ANIM_VIF0_BOX_TAG_HI,
        ANIM_VIF0_BOX_CODE_0, ANIM_VIF0_BOX_CODE_1,
        ANIM_VIF0_BOX_CODE_2, ANIM_VIF0_BOX_CODE_3
    };
    MichAnimBlendHitPkt hit_pkt;
    MichAnimBlendTreeNode *child = NULL;
    MichAnimBlendEntry *entry = NULL;
    s32 result = 0;
    s32 hit_count = 0;
    s32 vu_hit = 0;

    (void)ray_box;
    (void)g_AnimBuffer_001;

    anim_blend_submit_vif0_prog(s_vif0_box_prog);

    /* TODO: VU0 microprogram vcallms 0x0 reads node->center/extent, ray_box->mat/extent, ray_dir, g_AnimBuffer_001 -> $vi2 */
    if (vu_hit == 0) {
        return 0;
    }

    child = anim_blend_decode_ptr((s32)(uintptr_t)node->child);
    if (node->child != NULL) {
        child = node->child;
    }
    while (child != NULL) {
        if (check_all_mask != 0) {
            result |= Anim_ProcessStep_022(
                anim_blend_encode_ptr(child),
                anim_blend_encode_ptr(ray_box),
                anim_blend_encode_ptr(ray_dir),
                anim_blend_encode_ptr(hit_out),
                0, 0, 0, 0);
        } else {
            result |= Anim_ProcessStep_023(
                anim_blend_encode_ptr(child),
                anim_blend_encode_ptr(ray_box),
                anim_blend_encode_ptr(ray_dir),
                anim_blend_encode_ptr(hit_out),
                0, 0, 0, 0);
        }
        child = child->sibling;
    }

    if (node->entry_list != NULL) {
        memset(&hit_pkt, 0, sizeof(hit_pkt));
        Anim_ProcessStep_014(&hit_pkt);
        Anim_UpdateHelper_004(&hit_pkt, 0, 0);
        Anim_UpdateHelper_005(&hit_pkt, ray_box, 0, 0, 0, 0, 0);

        entry = node->entry_list;
        while (entry != NULL) {
            if (check_all_mask != 0) {
                if ((entry->col_flags & 5U) == 5U) {
                    Anim_ProcessStep_015(&hit_pkt, entry, 0, 0);
                    hit_count++;
                }
            } else {
                if ((entry->col_flags & 1U) != 0U) {
                    Anim_ProcessStep_015(&hit_pkt, entry, 0, 0);
                }
            }
            entry = entry->next;
        }

        if (check_all_mask == 0 || hit_count != 0) {
            hit_pkt.vec_30 = *ray_dir;
            result |= Anim_ProcessStep_016(
                &hit_pkt, anim_blend_encode_ptr(hit_out), 0, 0, 0, 0);
        }
    }

    return result;
}

static s32 anim_blend_run_sphere_query(
    MichAnimBlendTreeNode *node,
    MichVec4 *sphere,
    MichVec4 *ray_dir,
    void *hit_out,
    s32 check_all_mask)
{
    static u32 s_vif0_sphere_prog[8] = {
        ANIM_VIF0_SPHERE_TAG_LO, 0U, 0U, ANIM_VIF0_SPHERE_TAG_HI,
        ANIM_VIF0_BOX_CODE_0, ANIM_VIF0_BOX_CODE_1,
        ANIM_VIF0_BOX_CODE_2, ANIM_VIF0_BOX_CODE_3
    };
    MichAnimBlendHitPkt hit_pkt;
    MichAnimBlendTreeNode *child = NULL;
    MichAnimBlendEntry *entry = NULL;
    s32 result = 0;
    s32 hit_count = 0;
    s32 vu_hit = 0;

    (void)sphere;
    (void)g_AnimBuffer_001;

    anim_blend_submit_vif0_prog(s_vif0_sphere_prog);

    /* TODO: VU0 microprogram vcallms 0x0 reads node->center/extent, *sphere, *ray_dir, g_AnimBuffer_001 -> $vi2 */
    if (vu_hit == 0) {
        return 0;
    }

    child = node->child;
    while (child != NULL) {
        if (check_all_mask != 0) {
            result |= Anim_ProcessStep_026(
                anim_blend_encode_ptr(child),
                anim_blend_encode_ptr(sphere),
                anim_blend_encode_ptr(ray_dir),
                anim_blend_encode_ptr(hit_out),
                0, 0, 0, 0);
        } else {
            result |= Anim_ProcessStep_027(
                anim_blend_encode_ptr(child),
                anim_blend_encode_ptr(sphere),
                anim_blend_encode_ptr(ray_dir),
                anim_blend_encode_ptr(hit_out),
                0, 0, 0, 0);
        }
        child = child->sibling;
    }

    if (node->entry_list != NULL) {
        memset(&hit_pkt, 0, sizeof(hit_pkt));
        Anim_ProcessStep_017(&hit_pkt);
        Anim_UpdateHelper_006(&hit_pkt, 0, 0);

        entry = node->entry_list;
        while (entry != NULL) {
            if (check_all_mask != 0) {
                if ((entry->col_flags & 3U) == 3U) {
                    Anim_ProcessStep_018(&hit_pkt, entry, 0, 0);
                    hit_count++;
                }
            } else {
                if ((entry->col_flags & 1U) != 0U) {
                    Anim_ProcessStep_018(&hit_pkt, entry, 0, 0);
                }
            }
            entry = entry->next;
        }

        if (check_all_mask == 0 || hit_count != 0) {
            hit_pkt.vec_30 = *ray_dir;
            hit_pkt.vec_40 = *sphere;
            result |= Anim_ProcessStep_019(
                &hit_pkt, anim_blend_encode_ptr(hit_out), 0, 0, 0, 0);
        }
    }

    return result;
}

static f32 anim_blend_wrap_angle(f32 angle)
{
    while (angle < -ANIM_PI_F) {
        angle += ANIM_TWO_PI_F;
    }
    while (angle >= ANIM_PI_F) {
        angle -= ANIM_TWO_PI_F;
    }
    return angle;
}

static s32 anim_blend_mixer_step(MichAnimPoseMixer *mixer)
{
    u16 state = mixer->blend_state;

    if (state == ANIM_MIXER_STATE_IDLE) {
        return 1;
    }

    if (state == ANIM_MIXER_STATE_STEP) {
        if (mixer->slot0.data == NULL) {
            return 0;
        }
        if ((mixer->slot0.flags & ANIM_POSE_FLAG_ACTIVE) == 0U) {
            mixer->slot0.flags |= ANIM_POSE_FLAG_ACTIVE;
            Anim_ProcessStep_037(mixer);
        }
        return 1;
    }

    if (state == ANIM_MIXER_STATE_PLAY ||
        state == ANIM_MIXER_STATE_DONE ||
        state == ANIM_MIXER_STATE_BLEND_END) {
        if ((mixer->slot0.flags & ANIM_POSE_FLAG_DIRTY) != 0U) {
            Anim_ProcessStep_037(mixer);
            mixer->slot0.flags &= (u16)(~ANIM_POSE_FLAG_DIRTY);
        }

        mixer->slot0.flags &= (u16)(~ANIM_POSE_FLAG_ACTIVE);
        mixer->slot1.flags &= (u16)(~ANIM_POSE_FLAG_ACTIVE);

        if (mixer->slot1.data != NULL && mixer->slot0.data == NULL) {
            mixer->slot0.frame = 0;
            mixer->slot0.flags = 0U;
            mixer->blend_state = ANIM_MIXER_STATE_IDLE;
            mixer->rate_acc = mixer->rate_den;
            return 1;
        }

        Anim_ProcessStep_038(mixer);
        Anim_ProcessStep_037(mixer);
    }

    return 1;
}

static s32 anim_blend_start_cam_clip(
    MichAnimCamFollowState *cam_follow,
    void *cam_data,
    s32 clip_idx,
    s32 blend_flag,
    s32 blend_frames)
{
    s32 resolved_idx = clip_idx;

    if (cam_data == NULL) {
        return 0;
    }

    if (clip_idx == -1) {
        resolved_idx = Camera_UpdateHelper_006(cam_data, 0);
        if (resolved_idx == 0) {
            return 0;
        }
    } else {
        resolved_idx = Camera_ProcessStep_025(cam_data, clip_idx);
        if (resolved_idx == 0) {
            return 0;
        }
    }

    cam_follow->mode = 2;
    return Anim_ProcessStep_034(
        anim_blend_encode_ptr(&cam_follow->mixer),
        anim_blend_encode_ptr(cam_data),
        resolved_idx,
        blend_flag,
        blend_frames);
}

void Anim_ProcessStep_020(s32 val_a, s32 val_b, s32 val_c, s32 val_d)
{
    if (val_d != 0) {
        Actor_GetOrSetField_060(anim_blend_decode_ptr(val_d));
    }
    Anim_ProcessStep_022(val_a, val_b, val_c, val_d, 0, 0, 0, 0);
}

void Anim_ProcessStep_021(s32 val_a, s32 val_b, s32 val_c, s32 val_d)
{
    if (val_d != 0) {
        Actor_GetOrSetField_060(anim_blend_decode_ptr(val_d));
    }
    Anim_ProcessStep_023(val_a, val_b, val_c, val_d, 0, 0, 0, 0);
}

s32 Anim_ProcessStep_022(
    s32 val_a, s32 val_b, s32 val_c, s32 val_d,
    s32 val_e, s32 val_f, s32 val_g, s32 val_h)
{
    MichAnimBlendTreeNode *node = anim_blend_decode_ptr(val_a);
    MichAnimBlendRayBox *ray_box = anim_blend_decode_ptr(val_b);
    MichVec4 *ray_dir = anim_blend_decode_ptr(val_c);
    void *hit_out = anim_blend_decode_ptr(val_d);

    (void)val_e;
    (void)val_f;
    (void)val_g;
    (void)val_h;
    return anim_blend_run_box_query(node, ray_box, ray_dir, hit_out, 1);
}

s32 Anim_ProcessStep_023(
    s32 val_a, s32 val_b, s32 val_c, s32 val_d,
    s32 val_e, s32 val_f, s32 val_g, s32 val_h)
{
    MichAnimBlendTreeNode *node = anim_blend_decode_ptr(val_a);
    MichAnimBlendRayBox *ray_box = anim_blend_decode_ptr(val_b);
    MichVec4 *ray_dir = anim_blend_decode_ptr(val_c);
    void *hit_out = anim_blend_decode_ptr(val_d);

    (void)val_e;
    (void)val_f;
    (void)val_g;
    (void)val_h;
    return anim_blend_run_box_query(node, ray_box, ray_dir, hit_out, 0);
}

s32 Anim_ProcessStep_024(s32 val_a, s32 val_b, s32 val_c, s32 val_d)
{
    if (val_d != 0) {
        Actor_GetOrSetField_060(anim_blend_decode_ptr(val_d));
    }
    return Anim_ProcessStep_026(val_a, val_b, val_c, val_d, 0, 0, 0, 0);
}

void Anim_ProcessStep_025(s32 val_a, s32 val_b, s32 val_c, s32 val_d)
{
    if (val_d != 0) {
        Actor_GetOrSetField_060(anim_blend_decode_ptr(val_d));
    }
    Anim_ProcessStep_027(val_a, val_b, val_c, val_d, 0, 0, 0, 0);
}

s32 Anim_ProcessStep_026(
    s32 val_a, s32 val_b, s32 val_c, s32 val_d,
    s32 val_e, s32 val_f, s32 val_g, s32 val_h)
{
    MichAnimBlendTreeNode *node = anim_blend_decode_ptr(val_a);
    MichVec4 *sphere = anim_blend_decode_ptr(val_b);
    MichVec4 *ray_dir = anim_blend_decode_ptr(val_c);
    void *hit_out = anim_blend_decode_ptr(val_d);

    (void)val_e;
    (void)val_f;
    (void)val_g;
    (void)val_h;
    return anim_blend_run_sphere_query(node, sphere, ray_dir, hit_out, 1);
}

s32 Anim_ProcessStep_027(
    s32 val_a, s32 val_b, s32 val_c, s32 val_d,
    s32 val_e, s32 val_f, s32 val_g, s32 val_h)
{
    MichAnimBlendTreeNode *node = anim_blend_decode_ptr(val_a);
    MichVec4 *sphere = anim_blend_decode_ptr(val_b);
    MichVec4 *ray_dir = anim_blend_decode_ptr(val_c);
    void *hit_out = anim_blend_decode_ptr(val_d);

    (void)val_e;
    (void)val_f;
    (void)val_g;
    (void)val_h;
    return anim_blend_run_sphere_query(node, sphere, ray_dir, hit_out, 0);
}

s32 Anim_ProcessStep_028(void *obj_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e)
{
    MichAnimGciColNode *node = obj_a;

    (void)val_c;
    (void)val_d;
    (void)val_e;

    node->tag = (s64)val_b;
    node->col_flags = 7U | 1U;
    node->next = NULL;
    node->pad_04 = 0U;
    node->pad_08 = 0U;
    node->pad_0c = 0U;
    node->pad_0a = 0U;
    node->pad_2c = 0U;
    node->pad_2e = 0U;
    MichMat44_SetIdentity(&node->mat);

    node->center.x = 0.0f;
    node->center.y = 0.0f;
    node->center.z = 0.0f;
    node->center.w = 1.0f;

    node->dma_qwc = ANIM_GCI_DMA_QWC_BOX;
    memset(node->dma_flags, 0, sizeof(node->dma_flags));
    node->dma_flags[1] = 0x20U;
    node->vif_nop_18 = 0U;
    node->vif_unpack = ANIM_GCI_VIF_UNPACK_V3_6;
    node->vif_exec = ANIM_GCI_VIF_MSCAL_0;
    node->pad_8c = 0U;
    node->pad_88 = 0U;
    node->pad_84 = 0U;
    return 0;
}

s32 Anim_ProcessStep_029(s32 val_a, s32 val_b, s32 val_c, s32 val_d)
{
    MichVec4 *p_min = anim_blend_decode_ptr(val_b);
    MichVec4 *p_max = anim_blend_decode_ptr(val_c);

    (void)val_a;
    Core_UpdateHelper_047();
    if ((val_d & 0xFF) == 1) {
        MichMat44_SetIdentity(anim_blend_decode_ptr(g_RenderMatrixDepth));
    }
    Core_Vu0Transform_012(p_min->x, p_min->y, p_min->z);
    Core_UpdateHelper_049(p_max->x, p_max->y, p_max->z);
    /* TODO: game_protos.h omits Core_GetOrSetField_029(val_a + 0x40) argument */
    Core_GetOrSetField_029();
    Core_UpdateHelper_048();
    return 0;
}

s32 Anim_UpdateHelper_007(void *obj_a)
{
    MichVec4 *vecs = obj_a;

    vecs[0].x = 0.0f;
    vecs[0].y = 0.0f;
    vecs[0].z = 0.0f;
    vecs[0].w = 1.0f;

    vecs[1].x = 0.0f;
    vecs[1].y = 0.0f;
    vecs[1].z = 0.0f;
    vecs[1].w = 1.0f;
    return 0;
}

s32 Anim_UpdateHelper_008(void *obj_a)
{
    MichVec4 *vecs = obj_a;

    vecs[0].x = 0.0f;
    vecs[0].y = 0.0f;
    vecs[0].z = 0.0f;
    vecs[0].w = 1.0f;

    vecs[1].x = 1.0f;
    vecs[1].y = 1.0f;
    vecs[1].z = 1.0f;
    vecs[1].w = 1.0f;
    return 0;
}

s32 Anim_ProcessStep_030(s32 val_a, s32 val_b)
{
    MichAnimCamFollowState *self = anim_blend_decode_ptr(val_a);

    if (val_b == 0) {
        Anim_UpdateHelper_007(&self->vec_pos);
    } else if (val_b == 1) {
        Anim_UpdateHelper_008(&self->vec_pos);
    } else {
        self->mode = -1;
        return 0;
    }

    self->mode = val_b;
    self->fov_params.x = ANIM_CAM_DEFAULT_FOV;
    self->fov_params.y = 1.0f;
    self->fov_params.z = 1.0f;
    self->fov_params.w = ANIM_CAM_DEFAULT_FAR;

    Core_UpdateHelper_003(
        anim_blend_encode_ptr(&g_RenderBuffer_007[0]),
        self->fov_params.x,
        self->fov_params.y,
        self->fov_params.z,
        self->fov_params.w);
    return 1;
}

s32 Anim_UpdateHelper_009(void *obj_a, void *obj_b)
{
    MichAnimCamFollowState *self = obj_a;
    MichVec4 *src = obj_b;

    if (self->mode != 0 && self->mode != 1 && self->mode != 2) {
        return 0;
    }

    self->vec_pos = *src;
    return 1;
}

s32 Anim_UpdateHelper_010(void *obj_a, f32 scalar_a, f32 scalar_b, f32 scalar_c)
{
    MichAnimCamFollowState *self = obj_a;

    if (self->mode != 0 && self->mode != 1 && self->mode != 2) {
        return 0;
    }

    self->vec_pos.x = scalar_a;
    self->vec_pos.y = scalar_b;
    self->vec_pos.z = scalar_c;
    return 1;
}

s32 Anim_ProcessStep_031(void *obj_a, void *obj_b, void *obj_c, void *obj_d)
{
    MichAnimCamFollowState *self = obj_a;
    f32 *out_x = obj_b;
    f32 *out_y = obj_c;
    f32 *out_z = obj_d;

    if (self->mode != 0 && self->mode != 1 && self->mode != 2) {
        return 0;
    }

    *out_x = self->vec_pos.x;
    *out_y = self->vec_pos.y;
    *out_z = self->vec_pos.z;
    return 1;
}

s32 Anim_UpdateHelper_011(void *obj_a, void *obj_b)
{
    MichAnimCamFollowState *self = obj_a;
    MichVec4 *src = obj_b;

    if (self->mode != 0 && self->mode != 2) {
        return 0;
    }

    self->vec_rot = *src;
    return 1;
}

s32 Anim_UpdateHelper_012(void *obj_a, f32 scalar_a, f32 scalar_b, f32 scalar_c)
{
    MichAnimCamFollowState *self = obj_a;

    if (self->mode != 0 && self->mode != 2) {
        return 0;
    }

    self->vec_rot.x = scalar_a;
    self->vec_rot.y = scalar_b;
    self->vec_rot.z = scalar_c;
    return 1;
}

s32 Anim_UpdateHelper_013(void *obj_a, void *obj_b, void *obj_c, void *obj_d)
{
    MichAnimCamFollowState *self = obj_a;
    f32 *out_x = obj_b;
    f32 *out_y = obj_c;
    f32 *out_z = obj_d;

    if (self->mode != 0 && self->mode != 2) {
        return 0;
    }

    *out_x = self->vec_rot.x;
    *out_y = self->vec_rot.y;
    *out_z = self->vec_rot.z;
    return 1;
}

s32 Anim_Vu0Transform_002(void *obj_a)
{
    MichAnimCamFollowState *self = obj_a;
    MichVec4 pos;
    MichVec4 rot;
    MichMat44 mat_a;
    MichMat44 mat_b;
    MichMat44 mat_c;
    f32 pos_arr[4];
    f32 rot_arr[4];
    f32 *tmp_ptr = NULL;

    Core_TrigCalc_001(
        self->fov_params.x,
        self->fov_params.y,
        self->fov_params.z,
        self->fov_params.w);

    if (self->mode == 0) {
        pos_arr[0] = self->vec_pos.x;
        pos_arr[1] = self->vec_pos.y;
        pos_arr[2] = self->vec_pos.z;
        pos_arr[3] = self->vec_pos.w;
        rot_arr[0] = self->vec_rot.x;
        rot_arr[1] = self->vec_rot.y;
        rot_arr[2] = self->vec_rot.z;
        rot_arr[3] = self->vec_rot.w;
        sceVu0CopyVector(&self->out_pos.x, pos_arr);
        sceVu0CopyVector(&self->out_rot.x, rot_arr);
        /* TODO: game_protos.h omits last 3 f32 args (rot.y, rot.z, 0.0f) */
        Core_ProcessStep_094(
            self->vec_pos.x, self->vec_pos.y, self->vec_pos.z, self->vec_rot.x);
    } else if (self->mode == 1) {
        pos_arr[0] = self->vec_pos.x;
        pos_arr[1] = self->vec_pos.y;
        pos_arr[2] = self->vec_pos.z;
        pos_arr[3] = self->vec_pos.w;
        rot_arr[0] = self->vec_rot.x;
        rot_arr[1] = self->vec_rot.y;
        rot_arr[2] = self->vec_rot.z;
        rot_arr[3] = self->vec_rot.w;
        sceVu0CopyVector(&self->out_pos.x, pos_arr);
        sceVu0CopyVector(&self->out_rot.x, rot_arr);
        Core_Vu0Transform_011(
            self->vec_pos.x, self->vec_pos.y, self->vec_pos.z,
            self->vec_rot.x, self->vec_rot.y, self->vec_rot.z);
    } else if (self->mode == 2) {
        /* TODO: game_protos.h omits 3rd arg (&self->vec_rot) on Anim_Vu0Transform_003 */
        if ((Anim_Vu0Transform_003(&self->mixer, anim_blend_encode_ptr(&self->vec_pos)) & 0xFF) == 0) {
            pos = self->mixer.slot0.pos;
            rot = self->mixer.slot0.rot;

            if ((self->mixer.blend_flags & 0x20U) != 0U) {
                rot.x = anim_blend_wrap_angle(rot.x + self->vec_rot.x);
                Camera_GetOrSetField_005(&mat_a, pos.x, pos.y, pos.z);
                sceVu0UnitMatrix(mat_c.cells);
                sceVu0RotMatrixX(mat_b.cells, mat_c.cells, self->vec_rot.x);
                Camera_Vu0Transform_005(
                    anim_blend_encode_ptr(&pos),
                    anim_blend_encode_ptr(&mat_a),
                    anim_blend_encode_ptr(&mat_b));
            }

            if ((self->mixer.blend_flags & 0x10U) != 0U) {
                rot.y = anim_blend_wrap_angle(rot.y + self->vec_rot.y);
                Camera_GetOrSetField_005(&mat_a, pos.x, pos.y, pos.z);
                sceVu0UnitMatrix(mat_c.cells);
                sceVu0RotMatrixY(mat_b.cells, mat_c.cells, self->vec_rot.y);
                Camera_Vu0Transform_005(
                    anim_blend_encode_ptr(&pos),
                    anim_blend_encode_ptr(&mat_a),
                    anim_blend_encode_ptr(&mat_b));
            }

            if ((self->mixer.blend_flags & 0x02U) != 0U) {
                pos.x += self->vec_pos.x;
            }
            if ((self->mixer.blend_flags & 0x04U) != 0U) {
                pos.y += self->vec_pos.y;
            }
            if ((self->mixer.blend_flags & 0x08U) != 0U) {
                pos.z += self->vec_pos.z;
            }

            tmp_ptr = &pos.x;
            sceVu0CopyVector(&self->out_pos.x, tmp_ptr);
            tmp_ptr = &rot.x;
            sceVu0CopyVector(&self->out_rot.x, tmp_ptr);
            Core_Vu0Transform_011(pos.x, pos.y, pos.z, rot.x, rot.y, rot.z);
        }
    }

    return 0;
}

s32 Anim_UpdateHelper_014(void *obj_a, s32 val_b)
{
    MichAnimCamFollowState *self = obj_a;

    if (self->mode == val_b) {
        return 1;
    }

    if (val_b != 0 && val_b != 1 && val_b != 2) {
        return 0;
    }

    self->mode = val_b;
    return 1;
}

s32 Anim_ProcessStep_032(s32 val_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e)
{
    MichAnimCamFollowState *self = anim_blend_decode_ptr(val_a);

    (void)val_b;
    (void)val_c;
    (void)val_d;
    (void)val_e;
    return anim_blend_mixer_step(&self->mixer);
}

s32 Anim_GetOrSetField_010(s32 val_a, s32 val_b, s32 val_c, s32 val_d)
{
    MichAnimCamFollowState *self = anim_blend_decode_ptr(val_a);

    return anim_blend_start_cam_clip(self, anim_blend_decode_ptr(val_b), -1, val_c, val_d);
}

s32 Anim_ProcessStep_033(void *obj_a)
{
    MichAnimPoseMixer *mixer = obj_a;

    mixer->rate_num = 1U;
    mixer->rate_den = 1U;
    mixer->rate_acc = 1U;
    mixer->blend_cur = 0;
    mixer->blend_total = 0;
    mixer->blend_state = ANIM_MIXER_STATE_IDLE;
    mixer->blend_flags = 0U;

    Anim_UpdateHelper_007(&mixer->slot0.pos);
    mixer->slot0.data = NULL;
    mixer->slot0.cam = NULL;
    mixer->slot0.frame = 0;
    mixer->slot0.flags = 0U;

    Anim_UpdateHelper_007(&mixer->slot1.pos);
    mixer->slot1.data = NULL;
    mixer->slot1.cam = NULL;
    mixer->slot1.frame = 0;
    mixer->slot1.flags = 0U;
    return 1;
}

s32 Anim_ProcessStep_034(s32 val_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e)
{
    MichAnimPoseMixer *mixer = anim_blend_decode_ptr(val_a);
    void *data_ptr = anim_blend_decode_ptr(val_b);
    void *cam_ptr = anim_blend_decode_ptr(val_c);

    if (data_ptr != NULL) {
        Anim_UpdateHelper_015(&mixer->slot1, &mixer->slot0);
        mixer->slot0.data = data_ptr;
        mixer->slot0.cam = cam_ptr;
        mixer->slot0.frame = 0;
        mixer->slot0.flags &= (u16)(~(ANIM_POSE_FLAG_LOOP | ANIM_POSE_FLAG_CLAMP));

        if ((val_d & 0xFF) == 1 && val_e != 0 &&
            (mixer->slot1.data != data_ptr || mixer->slot1.cam != cam_ptr)) {
            mixer->blend_flags |= 1U;
            mixer->blend_cur = 0;
            mixer->blend_total = (s16)val_e;
            mixer->blend_state = ANIM_MIXER_STATE_PLAY;
            return 1;
        }

        mixer->slot1.data = NULL;
        mixer->slot1.cam = NULL;
        mixer->slot1.frame = 0;
        mixer->slot1.flags &= (u16)(~(ANIM_POSE_FLAG_LOOP | ANIM_POSE_FLAG_CLAMP));
        mixer->blend_flags &= (u16)(~1U);
        mixer->blend_cur = 0;
        mixer->blend_total = 0;
        mixer->blend_state = ANIM_MIXER_STATE_PLAY;
        return 1;
    }

    mixer->slot0.data = NULL;
    mixer->slot0.cam = NULL;
    mixer->slot0.frame = 0;
    mixer->slot0.flags &= (u16)(~(ANIM_POSE_FLAG_LOOP | ANIM_POSE_FLAG_CLAMP));

    mixer->slot1.data = NULL;
    mixer->slot1.cam = NULL;
    mixer->slot1.frame = 0;
    mixer->slot1.flags &= (u16)(~(ANIM_POSE_FLAG_LOOP | ANIM_POSE_FLAG_CLAMP));

    mixer->blend_flags &= (u16)(~1U);
    mixer->blend_cur = 0;
    mixer->blend_total = 0;
    mixer->blend_state = ANIM_MIXER_STATE_IDLE;
    return 1;
}

s32 Anim_UpdateHelper_015(void *obj_a, void *obj_b)
{
    MichAnimPoseSlot *dst = obj_a;
    MichAnimPoseSlot *src = obj_b;

    *dst = *src;
    return anim_blend_encode_ptr(dst);
}

s32 Anim_ProcessStep_035(void *obj_a, s32 val_b)
{
    MichAnimPoseMixer *mixer = obj_a;

    mixer->slot0.frame = (s16)val_b;
    mixer->blend_state = ANIM_MIXER_STATE_STEP;
    return 1;
}

s32 Anim_ProcessStep_036(s32 val_a, void *obj_b)
{
    MichAnimPoseSlot *slot = obj_b;
    MichAnimBlendCamTrack *cam = slot->cam;
    MichAnimBlendClipData *data = slot->data;
    MichAnimBlendTrack *track = NULL;
    f32 *samples = NULL;
    s32 frame_off = 0;

    (void)val_a;
    if (cam == NULL || data == NULL || data->track == NULL) {
        return 0;
    }

    track = data->track;
    samples = track->samples;
    frame_off = (s32)cam->offset + ((s32)track->stride * (s32)slot->frame);
    samples += frame_off;

    if ((cam->flags & 1U) != 0U) {
        slot->pos.x = samples[0];
        slot->pos.y = samples[1];
        slot->pos.z = samples[2];
        samples += 3;
    }

    if ((cam->flags & 2U) != 0U) {
        slot->rot.x = samples[0];
        slot->rot.y = samples[1];
        slot->rot.z = samples[2];
    }

    return 0;
}

s32 Anim_ProcessStep_037(void *obj_a)
{
    MichAnimPoseMixer *mixer = obj_a;
    MichAnimBlendClipData *data = mixer->slot0.data;
    MichAnimBlendClipData *blend_data = NULL;
    MichAnimBlendTrack *track = NULL;
    s32 last_frame = 0;

    if (data == NULL || data->ready != 1U) {
        return 0;
    }

    if (mixer->rate_num < mixer->rate_den) {
        mixer->slot1.data = data;
        mixer->slot1.cam = mixer->slot0.cam;
        track = data->track;
        last_frame = (s32)track->frame_count - 1;
        if ((s32)mixer->slot0.frame < last_frame) {
            mixer->slot1.frame = (s16)(mixer->slot0.frame + 1);
        } else if ((mixer->slot0.flags & ANIM_POSE_FLAG_LOOP) != 0U) {
            mixer->slot1.frame = 0;
        } else if ((mixer->slot0.flags & ANIM_POSE_FLAG_CLAMP) != 0U) {
            mixer->slot1.frame = 0;
        } else {
            mixer->slot1.frame = (s16)last_frame;
        }
    }

    if ((mixer->blend_flags & 1U) != 0U) {
        mixer->blend_cur++;
        if ((s16)mixer->blend_cur >= (s16)mixer->blend_total) {
            mixer->blend_flags &= (u16)(~1U);
            mixer->blend_cur = mixer->blend_total;
        }
    }

    blend_data = mixer->slot1.data;
    if (blend_data != NULL && blend_data->ready != 1U) {
        return 0;
    }

    Anim_ProcessStep_036(anim_blend_encode_ptr(mixer), &mixer->slot0);
    Anim_ProcessStep_036(anim_blend_encode_ptr(mixer), &mixer->slot1);
    return 0;
}

s32 Anim_ProcessStep_038(void *obj_a)
{
    MichAnimPoseMixer *mixer = obj_a;
    MichAnimBlendClipData *data = NULL;
    MichAnimBlendTrack *track = NULL;
    s32 frame_count = 0;

    if (mixer->rate_num < mixer->rate_den) {
        if (mixer->rate_acc <= mixer->rate_num) {
            mixer->slot0.frame++;
            mixer->rate_acc = (u16)(mixer->rate_acc + (u16)(mixer->rate_den - mixer->rate_num));
            data = mixer->slot0.data;
            track = data->track;
            frame_count = (s32)track->frame_count;
            if ((s32)mixer->slot0.frame >= frame_count) {
                if ((mixer->slot0.flags & ANIM_POSE_FLAG_LOOP) != 0U) {
                    mixer->slot0.frame = 0;
                } else if ((mixer->slot0.flags & ANIM_POSE_FLAG_CLAMP) != 0U) {
                    mixer->slot0.frame = 0;
                    mixer->blend_state = ANIM_MIXER_STATE_DONE;
                    mixer->rate_acc = mixer->rate_den;
                } else {
                    mixer->slot0.frame = (s16)(frame_count - 1);
                    mixer->blend_state = ANIM_MIXER_STATE_DONE;
                    mixer->rate_acc = mixer->rate_den;
                }
            }
        } else {
            mixer->rate_acc = (u16)(mixer->rate_acc - mixer->rate_num);
        }
    }

    if (mixer->blend_state == ANIM_MIXER_STATE_STEP ||
        mixer->blend_state == ANIM_MIXER_STATE_PLAY ||
        mixer->blend_state == ANIM_MIXER_STATE_BLEND_END) {
        if (mixer->rate_num < mixer->rate_den) {
            mixer->blend_total = (s16)mixer->rate_den;
            if (mixer->rate_acc >= mixer->rate_den) {
                mixer->blend_cur = 0;
                mixer->blend_flags &= (u16)(~1U);
            } else {
                mixer->blend_cur = (s16)mixer->rate_acc;
                mixer->blend_flags |= 1U;
            }
        }
    }

    return 1;
}
