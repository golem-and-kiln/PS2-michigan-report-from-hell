#ifndef CAMERA_CAM_FOCUS_H
#define CAMERA_CAM_FOCUS_H

#include "common.h"
#include "types/all_types.h"

#ifdef __clang__
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif

typedef struct MichCamFocusDoorObj {
    u8 reserved_00[0x28];
    f32 pos_x;
    f32 pos_y;
    f32 pos_z;
    f32 rot_x;
    f32 rot_y;
    f32 rot_z;
} MichCamFocusDoorObj;

typedef struct MichCamFocusPlayer {
    u8 reserved_00[0x30B8];
    s32 state_30b8;
    u8 reserved_30bc[0x6C];
    s32 state_3128;
} MichCamFocusPlayer;

typedef struct MichCamFocusActor {
    u8 flag_00;
    u8 flag_01;
    u8 reserved_02[2];
    s32 state_04;
    void *ptr_08;
    void *ptr_0c;
    void *ptr_10;
    void *ptr_14;
    void *ptr_18;
    void *ptr_1c;
    void *door_obj;
    u32 reserved_24;
    s32 door_id;
    s32 door_dir;
    s32 field_30;
    s32 field_34;
    s32 sound_id;
    s32 door_type;
    s32 door_subtype;
    u8 flag_44;
    u8 reserved_45[0x0B];
    MichVec4 vec_50;
    MichVec4 vec_60;
    MichVec4 vec_70;
    MichVec4 vec_80;
    MichVec4 vec_90;
    MichVec4 vec_a0;
    MichVec4 vec_b0;
    MichVec4 vec_c0;
    MichVec4 vec_d0;
    MichVec4 vec_e0;
    MichVec4 vec_f0;
    MichVec4 vec_100;
    MichVec4 vec_110;
    MichVec4 vec_120;
    MichVec4 vec_130;
    MichVec4 vec_140;
    MichVec4 vec_150;
    MichVec4 vec_160;
    MichVec4 vec_170;
    MichVec4 vec_180;
    MichVec4 vec_190;
    MichVec4 vec_1a0;
    MichVec4 vec_1b0;
} MichCamFocusActor;

STATIC_ASSERT(offsetof(MichCamFocusDoorObj, pos_x) == 0x28, "MichCamFocusDoorObj pos_x mismatch");
STATIC_ASSERT(offsetof(MichCamFocusDoorObj, rot_x) == 0x34, "MichCamFocusDoorObj rot_x mismatch");
STATIC_ASSERT(sizeof(MichCamFocusDoorObj) == 0x40, "MichCamFocusDoorObj size mismatch");
STATIC_ASSERT(offsetof(MichCamFocusPlayer, state_30b8) == 0x30B8, "MichCamFocusPlayer state_30b8 mismatch");
STATIC_ASSERT(offsetof(MichCamFocusPlayer, state_3128) == 0x3128, "MichCamFocusPlayer state_3128 mismatch");

#endif /* CAMERA_CAM_FOCUS_H */
