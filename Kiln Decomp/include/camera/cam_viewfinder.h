#ifndef CAMERA_CAM_VIEWFINDER_H
#define CAMERA_CAM_VIEWFINDER_H

#include "common.h"
#include "types/all_types.h"

#ifdef __clang__
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif

typedef struct MichVfMotionData {
    u8 header_00[0x18];
    u32 *mask_words;
} MichVfMotionData;

typedef struct MichVfMotionHandle {
    s32 load_state;
    u8 reserved_04[0x14];
    MichVfMotionData *data;
} MichVfMotionHandle;

typedef struct MichVfTreeNode {
    u64 tag;
    u16 child_count;
    u8 reserved_0a[6];
    struct MichVfTreeNode *children[1];
} MichVfTreeNode;

typedef struct MichVfFrustum {
    MichVec4 local_planes[6];
    MichVec4 world_planes[6];
    MichVec4 corners[8];
} MichVfFrustum;

typedef struct MichVfBoxBounds {
    f32 min_x;
    f32 min_y;
    f32 min_z;
    f32 pad_0c;
    f32 max_x;
    f32 max_y;
    f32 max_z;
    f32 pad_1c;
} MichVfBoxBounds;

typedef struct MichVfRngState {
    u32 mt[624];
    s32 mti;
} MichVfRngState;

typedef struct MichVfFlagObj {
    u8 reserved_00[0x10];
    u32 flags_10;
    u8 reserved_14[0x9C];
    s32 vf_mode_b0;
    u8 reserved_b4[0x12C];
    s32 vf_state_1e0;
    u8 reserved_1e4[0x24];
    s32 scene_node_208;
    u8 reserved_20c[0xBAE];
    u16 flags_dba;
} MichVfFlagObj;

typedef struct MichVfDoorActor {
    u8 active_00;
    u8 ready_01;
    u8 reserved_02[2];
    s32 state_04;
    void *pad_08;
    void *pad_0c;
    void *sub_obj_10;
    void *player_model_14;
    void *door_model_18;
    void *anim_handle_1c;
    void *door_obj;
    u32 reserved_24;
    s32 door_id;
    s32 door_dir;
    s32 pad_30;
    s32 cam_active_34;
    s32 sound_id;
    s32 door_type;
    s32 door_subtype;
    u8 pad_44;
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
} MichVfDoorActor;

STATIC_ASSERT(offsetof(MichVfFrustum, world_planes) == 0x60, "MichVfFrustum world_planes mismatch");
STATIC_ASSERT(offsetof(MichVfFrustum, corners) == 0xC0, "MichVfFrustum corners mismatch");
STATIC_ASSERT(sizeof(MichVfFrustum) == 0x140, "MichVfFrustum size mismatch");
STATIC_ASSERT(sizeof(MichVfBoxBounds) == 0x20, "MichVfBoxBounds size mismatch");
STATIC_ASSERT(offsetof(MichVfRngState, mti) == 0x9C0, "MichVfRngState mti mismatch");
STATIC_ASSERT(sizeof(MichVfRngState) == 0x9C4, "MichVfRngState size mismatch");
STATIC_ASSERT(offsetof(MichVfFlagObj, vf_mode_b0) == 0xB0, "MichVfFlagObj vf_mode_b0 mismatch");
STATIC_ASSERT(offsetof(MichVfFlagObj, vf_state_1e0) == 0x1E0, "MichVfFlagObj vf_state_1e0 mismatch");
STATIC_ASSERT(offsetof(MichVfFlagObj, scene_node_208) == 0x208, "MichVfFlagObj scene_node_208 mismatch");
STATIC_ASSERT(offsetof(MichVfFlagObj, flags_dba) == 0xDBA, "MichVfFlagObj flags_dba mismatch");

#endif /* CAMERA_CAM_VIEWFINDER_H */
