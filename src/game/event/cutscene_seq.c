/* Cutscene camera sequence local offsets and world transform updates. */
#include <math.h>

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "game_protos.h"
#include "event/cutscene_seq.h"

#define CUTSCENE_PI_F 3.1415927f

s32 Event_ProcessStep_016(void *obj_a) {
    MichCutsceneSeq *self = obj_a;

    switch (self->seq_mode) {
    case 0:
        Camera_GetOrSetField_005(self->local_off_0, 0.0f, 0.0f, 45.0f);
        Camera_GetOrSetField_005(self->local_off_1, 0.0f, 0.0f, 0.0f);
        Camera_GetOrSetField_005(self->local_off_2, 85.0f, 44.0f, 74.0f);
        Camera_GetOrSetField_005(self->local_off_3, -0.34906584f, 0.34906584f, 0.0f);
        Camera_GetOrSetField_005(self->local_off_4, 85.0f, 27.0f, -80.0f);
        Camera_GetOrSetField_005(self->local_off_5, 0.0f, 3.106686f, 0.0f);
        break;
    case 1:
        Camera_GetOrSetField_005(self->local_off_0, 0.0f, 0.0f, 45.0f);
        Camera_GetOrSetField_005(self->local_off_1, 0.0f, 0.0f, 0.0f);
        Camera_GetOrSetField_005(self->local_off_2, 80.0f, 0.0f, 90.0f);
        Camera_GetOrSetField_005(self->local_off_3, -0.34906584f, 0.34906584f, 0.0f);
        Camera_GetOrSetField_005(self->local_off_4, 0.0f, 70.0f, -40.0f);
        Camera_GetOrSetField_005(self->local_off_5, 0.0f, 3.106686f, 0.0f);
        break;
    case 2:
        Camera_GetOrSetField_005(self->local_off_0, 0.0f, 0.0f, 45.0f);
        Camera_GetOrSetField_005(self->local_off_1, 0.0f, 0.0f, 0.0f);
        Camera_GetOrSetField_005(self->local_off_2, 0.0f, 80.0f, 256.0f);
        Camera_GetOrSetField_005(self->local_off_3, 0.0f, 0.0f, 0.0f);
        Camera_GetOrSetField_005(self->local_off_4, 0.0f, 90.0f, 256.0f);
        Camera_GetOrSetField_005(self->local_off_5, 0.34906584f, 0.0f, 0.0f);
        break;
    default:
        break;
    }

    return 0;
}

f32 Event_ProcessStep_017(s32 val_a) {
    MichCutsceneSeq *self = cutscene_unpack_ptr(val_a);
    f32 rotated[4];

    Camera_Vu0Transform_006(
        cutscene_pack_ptr(rotated),
        cutscene_pack_ptr(self->local_off_0),
        cutscene_pack_ptr(self->rot_a));

    self->world_pt_0[0] = self->base_pos[0] + rotated[0];
    self->world_pt_0[1] = self->base_pos[1] + rotated[1];
    self->world_pt_0[2] = self->base_pos[2] + rotated[2];
    self->world_pt_0[3] = 1.0f;
    return 0.0f;
}

f32 Event_ProcessStep_018(void *obj_a) {
    MichCutsceneSeq *self = obj_a;

    self->world_pt_1[0] = self->rot_b[0] + self->local_off_1[0];
    self->world_pt_1[1] = self->rot_b[1] + self->local_off_1[1];
    self->world_pt_1[2] = self->rot_b[2] + self->local_off_1[2];
    self->world_pt_1[3] = 1.0f;

    Camera_ProcessStep_033(&self->world_pt_1[0]);
    Camera_ProcessStep_033(&self->world_pt_1[1]);
    Camera_ProcessStep_033(&self->world_pt_1[2]);
    return 0.0f;
}

f32 Event_ProcessStep_019(s32 val_a) {
    MichCutsceneSeq *self = cutscene_unpack_ptr(val_a);
    f32 rotated[4];

    Camera_Vu0Transform_006(
        cutscene_pack_ptr(rotated),
        cutscene_pack_ptr(self->local_off_2),
        cutscene_pack_ptr(self->rot_a));

    self->world_pt_2[0] = self->base_pos[0] + rotated[0];
    self->world_pt_2[1] = self->base_pos[1] + rotated[1];
    self->world_pt_2[2] = self->base_pos[2] + rotated[2];
    self->world_pt_2[3] = 1.0f;

    Camera_Vu0Transform_006(
        cutscene_pack_ptr(rotated),
        cutscene_pack_ptr(self->local_off_4),
        cutscene_pack_ptr(self->rot_a));

    self->world_pt_4[0] = self->base_pos[0] + rotated[0];
    self->world_pt_4[1] = self->base_pos[1] + rotated[1];
    self->world_pt_4[2] = self->base_pos[2] + rotated[2];
    self->world_pt_4[3] = 1.0f;
    return 0.0f;
}

f32 Event_ProcessStep_020(void *obj_a) {
    MichCutsceneSeq *self = obj_a;

    self->world_pt_3[0] = self->rot_b[0] + self->local_off_3[0];
    self->world_pt_3[1] = self->rot_b[1] + self->local_off_3[1];
    self->world_pt_3[2] = self->rot_b[2] + self->local_off_3[2];
    self->world_pt_3[3] = 1.0f;

    Camera_ProcessStep_033(&self->world_pt_3[0]);
    Camera_ProcessStep_033(&self->world_pt_3[1]);
    Camera_ProcessStep_033(&self->world_pt_3[2]);

    self->world_pt_5[0] = self->rot_b[0] + self->local_off_5[0];
    self->world_pt_5[1] = self->rot_b[1] + self->local_off_5[1];
    self->world_pt_5[2] = self->rot_b[2] + self->local_off_5[2];
    self->world_pt_5[3] = 1.0f;

    Camera_ProcessStep_033(&self->world_pt_5[0]);
    Camera_ProcessStep_033(&self->world_pt_5[1]);
    Camera_ProcessStep_033(&self->world_pt_5[2]);
    return 0.0f;
}

s32 Event_ProcessStep_021(void *obj_a) {
    MichCutsceneSeq *self = obj_a;
    MichCutsceneCameraCfg *cam_cfg;
    void *anim;
    f32 mtx_a[4];
    f32 mtx_b[4];
    f32 vec_scratch[4];
    f32 yaw_angle;

    if (self->owner_handle == 0 || self->anim_handle == 0 || self->camera_cfg == 0) {
        return 0;
    }

    anim = cutscene_unpack_ptr(self->anim_handle);
    cam_cfg = cutscene_unpack_ptr(self->camera_cfg);

    Event_ProcessStep_015(self);

    Render_UpdateHelper_028(cutscene_pack_ptr(mtx_a), self->owner_handle);
    Actor_GetOrSetField_022(vec_scratch, mtx_a);
    Camera_GetOrSetField_005(self->pos_a, vec_scratch[0], vec_scratch[1], vec_scratch[2]);

    Render_UpdateHelper_030(cutscene_pack_ptr(mtx_b), self->owner_handle);
    Actor_GetOrSetField_022(vec_scratch, mtx_b);
    Camera_GetOrSetField_005(self->pos_b, vec_scratch[0], vec_scratch[1], vec_scratch[2]);

    Anim_GetOrSetField_017(anim, &vec_scratch[0], &vec_scratch[1], &vec_scratch[2]);
    Camera_GetOrSetField_005(self->pos_c, vec_scratch[0], vec_scratch[1], vec_scratch[2]);

    Anim_GetOrSetField_015(anim, &vec_scratch[0], &vec_scratch[1], &vec_scratch[2]);
    Camera_GetOrSetField_005(self->pos_d, vec_scratch[0], vec_scratch[1], vec_scratch[2]);

    Camera_UpdateHelper_011(self->base_pos, cam_cfg->base_pos);

    yaw_angle = tanf(cam_cfg->tan_angle_rad);
    if (cam_cfg->flip_sign < 0.0f) {
        yaw_angle = -yaw_angle;
    }

    Camera_GetOrSetField_005(self->rot_a, 0.0f, yaw_angle, 0.0f);
    Camera_GetOrSetField_005(self->rot_b, 0.0f, CUTSCENE_PI_F + yaw_angle, 0.0f);
    Camera_ProcessStep_033(&self->rot_a[1]);
    Camera_ProcessStep_033(&self->rot_b[1]);

    Event_ProcessStep_016(self);
    Event_ProcessStep_017(cutscene_pack_ptr(self));
    Event_ProcessStep_018(self);
    Event_ProcessStep_019(cutscene_pack_ptr(self));
    Event_ProcessStep_020(self);

    Camera_GetOrSetField_005(self->zero_vec, 0.0f, 0.0f, 0.0f);
    Camera_UpdateHelper_011(self->pos_c, self->world_pt_2);
    Camera_UpdateHelper_011(self->pos_d, self->world_pt_3);
    Anim_UpdateHelper_009(anim, self->world_pt_2);
    Anim_UpdateHelper_011(anim, self->world_pt_3);

    self->active_flag = 1;
    Audio_UpdateHelper_019(g_ActorEventPool, 0x80, 0, 0xF);
    return 0;
}
