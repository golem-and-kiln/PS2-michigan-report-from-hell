#ifndef RENDER_SCENE_RENDER_C_H
#define RENDER_SCENE_RENDER_C_H

#include "common.h"
#include "types/all_types.h"

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

#define SCENE_FLAG_0008        0x0008U
#define SCENE_TRACK_FLAG_4000  0x40000000U
#define SCENE_TRACK_MASK_BFFF  0xBFFFFFFFU

typedef struct MichSceneModelNode {
    u8 reserved_00[0x08];
    s32 next_ptr_08;
    u8 reserved_0c[0x04];
    s32 slot_id_10;
} MichSceneModelNode;

typedef struct MichSceneIntWrap {
    s32 value_00;
} MichSceneIntWrap;

typedef struct MichSceneItem60 {
    u8 bytes_00[0x60];
} MichSceneItem60;

typedef struct MichSceneTaskWork {
    s32 buffer_00;
    void *archive_path_04;
    s32 entry_idx_08;
    s32 read_handle_0c;
    s32 state_10;
} MichSceneTaskWork;

typedef struct MichSceneTask {
    u8 reserved_00[0x04];
    s32 work_ptr_04;
    u8 reserved_08[0x08];
    s32 active_10;
} MichSceneTask;

typedef struct MichSceneFieldCtx {
    u8 reserved_00[0x18];
    s16 state_18;
} MichSceneFieldCtx;

typedef struct MichSceneInitParams {
    s32 task_00;
    s32 world_04;
    s32 light_08;
    s32 slot_0c;
    s32 slot_10;
    s32 slot_14;
    s32 slot_18;
    s32 slot_1c;
    s32 anim_20;
    s32 slot_24;
} MichSceneInitParams;

typedef struct MichSceneAnimHeader {
    u8 reserved_00[0x10];
    u16 frame_count_10;
} MichSceneAnimHeader;

typedef struct MichSceneCAnimSlot {
    u8 reserved_00[0x20];
    s32 header_ptr_20;
    s32 active_ptr_24;
    s16 frame_28;
    u16 flags_2a;
    u16 hit_enabled_2c;
    u8 reserved_2e[0x36];
    u16 state_64;
} MichSceneCAnimSlot;

typedef struct MichSceneEntry24 {
    u8 bytes_00[0x24];
} MichSceneEntry24;

typedef struct MichSceneStageRes {
    u8 bytes_00[0x110];
} MichSceneStageRes;

typedef struct MichSceneActorSlot {
    u8 bytes_00[0xD0];
    MichSceneEntry24 anim_slots_d0[5];
    MichSceneEntry24 cam_items_184[24];
    u8 aux_4e4[0x04];
    s32 work_ptr_4e8;
    s32 work_ptr_4ec;
    s32 world_4f0;
    s32 light_4f4;
    s32 anim_4f8;
    s32 task_4fc;
    s32 timer_limit_500;
    s32 timer_param_504;
    s32 timer_count_508;
    s32 timer_active_50c;
    u8 aux_510[0x04];
    s32 slot_self_514;
    s32 slot_ptr_518;
    s32 slot_ptr_51c;
    s32 slot_ptr_520;
    s32 slot_ptr_524;
    s32 slot_ptr_528;
    u8 reserved_52c[0x04];
    s32 copy_world_530;
    u8 reserved_534[0x04];
    s32 slot_self_538;
    s32 slot_ptr_53c;
    s32 slot_ptr_540;
    s32 slot_ptr_544;
    u8 reserved_548[0x04];
    s32 copy_world_54c;
    u8 reserved_550[0x04];
    MichSceneStageRes stage_res_554[7];
    s16 active_flag_cc4;
    u8 reserved_cc6[0x06];
    f32 hit_dist_ccc;
    MichVec3 hit_normal_cd0;
} MichSceneActorSlot;

typedef struct MichSceneQueryHit {
    MichVec3 normal_00;
    f32 pad_0c;
    s64 target_10;
    f32 dist_18;
    f32 pad_1c;
} MichSceneQueryHit;

typedef struct MichSceneTrack {
    u8 reserved_00[0x0C];
    u32 flags_0c;
    MichVec3 pos_10;
    MichVec3 rot_1c;
} MichSceneTrack;

STATIC_ASSERT(offsetof(MichSceneModelNode, next_ptr_08) == 0x08, "MichSceneModelNode next_ptr_08 mismatch");
STATIC_ASSERT(offsetof(MichSceneModelNode, slot_id_10) == 0x10, "MichSceneModelNode slot_id_10 mismatch");
STATIC_ASSERT(offsetof(MichSceneTask, active_10) == 0x10, "MichSceneTask active_10 mismatch");
STATIC_ASSERT(offsetof(MichSceneCAnimSlot, state_64) == 0x64, "MichSceneAnimSlot state_64 mismatch");
STATIC_ASSERT(offsetof(MichSceneActorSlot, anim_slots_d0) == 0xD0, "MichSceneActorSlot anim_slots_d0 mismatch");
STATIC_ASSERT(offsetof(MichSceneActorSlot, cam_items_184) == 0x184, "MichSceneActorSlot cam_items_184 mismatch");
STATIC_ASSERT(offsetof(MichSceneActorSlot, world_4f0) == 0x4F0, "MichSceneActorSlot world_4f0 mismatch");
STATIC_ASSERT(offsetof(MichSceneActorSlot, timer_active_50c) == 0x50C, "MichSceneActorSlot timer_active_50c mismatch");
STATIC_ASSERT(offsetof(MichSceneActorSlot, stage_res_554) == 0x554, "MichSceneActorSlot stage_res_554 mismatch");
STATIC_ASSERT(offsetof(MichSceneActorSlot, active_flag_cc4) == 0xCC4, "MichSceneActorSlot active_flag_cc4 mismatch");
STATIC_ASSERT(offsetof(MichSceneActorSlot, hit_dist_ccc) == 0xCCC, "MichSceneActorSlot hit_dist_ccc mismatch");
STATIC_ASSERT(offsetof(MichSceneActorSlot, hit_normal_cd0) == 0xCD0, "MichSceneActorSlot hit_normal_cd0 mismatch");
STATIC_ASSERT(offsetof(MichSceneQueryHit, target_10) == 0x10, "MichSceneQueryHit target_10 mismatch");
STATIC_ASSERT(offsetof(MichSceneQueryHit, dist_18) == 0x18, "MichSceneQueryHit dist_18 mismatch");
STATIC_ASSERT(offsetof(MichSceneTrack, pos_10) == 0x10, "MichSceneTrack pos_10 mismatch");
STATIC_ASSERT(offsetof(MichSceneTrack, rot_1c) == 0x1C, "MichSceneTrack rot_1c mismatch");

#endif /* RENDER_SCENE_RENDER_C_H */
