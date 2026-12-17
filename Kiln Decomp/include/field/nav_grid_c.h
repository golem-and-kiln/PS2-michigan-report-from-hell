#ifndef FIELD_NAV_GRID_C_H
#define FIELD_NAV_GRID_C_H

#include "common.h"
#include "types/all_types.h"

#ifdef __clang__
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif

typedef enum MichNavCtrlMode {
    NAV_CTRL_MODE_IDLE = 0,
    NAV_CTRL_MODE_ACTIVE = 1,
    NAV_CTRL_MODE_CAM_SYNC = 2,
    NAV_CTRL_MODE_DOOR_CUT = 3,
    NAV_CTRL_MODE_CAM_CUT = 4,
    NAV_CTRL_MODE_EVENT_5 = 5,
    NAV_CTRL_MODE_EVENT_6 = 6,
    NAV_CTRL_MODE_EVENT_7 = 7,
    NAV_CTRL_MODE_NOP = 8,
    NAV_CTRL_MODE_PHASE_9 = 9,
    NAV_CTRL_MODE_PHASE_10 = 10,
    NAV_CTRL_MODE_PHASE_11 = 11
} MichNavCtrlMode;

typedef enum MichNavStepState {
    NAV_STEP_STATE_INIT = 0,
    NAV_STEP_STATE_PREPARE = 1,
    NAV_STEP_STATE_WAIT_EQUIP = 2,
    NAV_STEP_STATE_DELAY = 3,
    NAV_STEP_STATE_DONE = 4,
    NAV_STEP_STATE_READY = 10
} MichNavStepState;

typedef enum MichNavSubState {
    NAV_SUB_STATE_INIT = 0,
    NAV_SUB_STATE_EQUIP = 1,
    NAV_SUB_STATE_WAIT = 2,
    NAV_SUB_STATE_ACTIVE = 3,
    NAV_SUB_STATE_DONE = 4
} MichNavSubState;

typedef enum MichNavActorKind {
    NAV_ACTOR_KIND_DIRECT = 0,
    NAV_ACTOR_KIND_AUTO = 1,
    NAV_ACTOR_KIND_NONE = 2,
    NAV_ACTOR_KIND_NEAR_A = 3,
    NAV_ACTOR_KIND_NEAR_B = 4,
    NAV_ACTOR_KIND_PLAYER_STATE = 5,
    NAV_ACTOR_KIND_BUTTON = 6
} MichNavActorKind;

typedef struct MichNavStageLightSpec {
    f32 fade_down_rate;
    u8 reserved_04[0x14];
    f32 fade_up_rate;
    f32 base_fog_near;
    f32 base_fog_far;
    f32 target_r;
    f32 target_g;
    f32 target_b;
    u8 reserved_30[0x40];
} MichNavStageLightSpec;

typedef struct MichNavActorInfo {
    u8 reserved_00[0x28];
    u32 flags_28;
    u16 type_2c;
    u8 reserved_2e[0x42];
    f32 pos[3];
} MichNavActorInfo;

typedef struct MichNavFlagBlock {
    u8 prefix_00[0x68];
    u8 state_flag_68;
    u8 reserved_69[3];
    s32 active_slot_6c;
    s32 timer_70;
    u8 reserved_74[0x550];
    u8 can_skip_5c4;
    u8 reserved_5c5[7];
    s32 fade_mode_5cc;
    u8 reserved_5d0[0x1C];
    s32 script_arg_5ec;
} MichNavFlagBlock;

typedef struct MichNavActorState {
    u8 reserved_00[0x2D88];
    s16 state_2d88;
    u8 reserved_2d8a[0x282];
    s32 nav_mode_300c;
    u8 reserved_3010[0xA8];
    s32 cam_mode_30b8;
    u8 reserved_30bc[0x10];
    s32 cam_param_b_30cc;
    u8 reserved_30d0[0x6C];
    s32 interact_flag_313c;
} MichNavActorState;

typedef struct MichNavSub251C {
    u8 reserved_00[0x50C];
    s32 active_50c;
} MichNavSub251C;

typedef struct MichNavTrackHeader {
    u8 reserved_00[0x0C];
    u32 flags_0c;
} MichNavTrackHeader;

typedef struct MichNavWorkBlock {
    s32 sub_0000_ptr;
    u8 reserved_04[0x0C];
    u8 sub_0x10[0x1170];
    u8 anim_0x1180[0x10];
    f32 vec_1190[4];
    u8 reserved_11a0[0x137C];
    s32 sub_251c_ptr;
    s32 actor_slots_ptr;
    s32 flags_2524_ptr;
    s32 actor_mgr_ptr;
    u8 reserved_252c[0x54];
    s32 stage_id;
    s32 room_id;
    u8 reserved_2588[0x08];
    s32 scene_light_idx;
} MichNavWorkBlock;

typedef struct MichNavCtrlActorHeader {
    union {
        s32 actor_ptrs[5];
        struct {
            u8 pad_00[4];
            u8 slot_flag_04;
        } bytes;
    } head;
    u8 reserved_14[0x0C];
    u8 sub_0x20[0x150];
    u8 cam_sub_170;
    u8 byte_171;
    u8 reserved_172[0x6AE];
    u8 block_820[0x520];
    u8 sub_0xd40[0xD20];
    u8 sub_0x1a60[0xD20];
    u8 sub_0x2780[0x2C04];
    s32 work_ptr;
    u8 reserved_5388[0x54];
    s32 mode_53dc;
    u8 reserved_53e0[0x08];
    s32 step_state_53e8;
    s32 sub_state_53ec;
    s32 frame_timer_53f0;
    u8 reserved_53f4[0x08];
    s32 active_flag_53fc;
    u8 reserved_5400[0x20];
    s32 saved_val_5420;
    s32 saved_val_5424;
    u8 reserved_5428[0x08];
    s32 target_actor_5430;
    u8 reserved_5434[0x04];
    s32 flag_5438;
    u8 reserved_543c[0x10];
    s32 flag_544c;
    s32 arg_slot_5450;
    s32 arg_slot_5454;
    u8 reserved_5458[0x04];
    s32 param_545c;
    s32 arg_slot_5460;
    u8 reserved_5464[0x08];
    s32 rgb_r_546c;
    s32 rgb_g_5470;
    s32 rgb_b_5474;
    s32 rgb_base_r_5478;
    s32 rgb_base_g_547c;
    s32 rgb_base_b_5480;
    u8 reserved_5484[0x08];
    s32 flag_548c;
    u8 actor_mgr_5490[0x7C10];
    s32 progress_d0a0;
} MichNavCtrlActorHeader;

typedef struct MichNavCamSub170 {
    u8 reserved_00[0x34];
    s32 cam_active_34;
} MichNavCamSub170;

typedef struct MichNavStageOffsets {
    u8 reserved_00[0xA854];
    s32 view_mode_a854;
    u8 reserved_a858[0x48];
    s32 turn_dir_a8a0;
    u8 reserved_a8a4[0x24];
    s32 actor_buf_a8c8;
    u8 reserved_a8cc[0x0C];
    u8 stage_flag_a8d8;
} MichNavStageOffsets;

STATIC_ASSERT(sizeof(MichNavStageLightSpec) == 0x70, "MichNavStageLightSpec size mismatch");
STATIC_ASSERT(offsetof(MichNavFlagBlock, can_skip_5c4) == 0x5C4, "MichNavFlagBlock can_skip_5c4 mismatch");
STATIC_ASSERT(offsetof(MichNavFlagBlock, fade_mode_5cc) == 0x5CC, "MichNavFlagBlock fade_mode_5cc mismatch");
STATIC_ASSERT(offsetof(MichNavFlagBlock, script_arg_5ec) == 0x5EC, "MichNavFlagBlock script_arg_5ec mismatch");
STATIC_ASSERT(offsetof(MichNavActorState, state_2d88) == 0x2D88, "MichNavActorState state_2d88 mismatch");
STATIC_ASSERT(offsetof(MichNavActorState, nav_mode_300c) == 0x300C, "MichNavActorState nav_mode_300c mismatch");
STATIC_ASSERT(offsetof(MichNavActorState, cam_param_b_30cc) == 0x30CC, "MichNavActorState cam_param_b_30cc mismatch");
STATIC_ASSERT(offsetof(MichNavActorState, interact_flag_313c) == 0x313C, "MichNavActorState interact_flag_313c mismatch");
STATIC_ASSERT(offsetof(MichNavWorkBlock, vec_1190) == 0x1190, "MichNavWorkBlock vec_1190 mismatch");
STATIC_ASSERT(offsetof(MichNavWorkBlock, sub_251c_ptr) == 0x251C, "MichNavWorkBlock sub_251c_ptr mismatch");
STATIC_ASSERT(offsetof(MichNavWorkBlock, actor_slots_ptr) == 0x2520, "MichNavWorkBlock actor_slots_ptr mismatch");
STATIC_ASSERT(offsetof(MichNavWorkBlock, flags_2524_ptr) == 0x2524, "MichNavWorkBlock flags_2524_ptr mismatch");
STATIC_ASSERT(offsetof(MichNavWorkBlock, scene_light_idx) == 0x2590, "MichNavWorkBlock scene_light_idx mismatch");
STATIC_ASSERT(offsetof(MichNavCtrlActorHeader, block_820) == 0x820, "MichNavCtrlActorHeader block_820 mismatch");
STATIC_ASSERT(offsetof(MichNavCtrlActorHeader, work_ptr) == 0x5384, "MichNavCtrlActorHeader work_ptr mismatch");
STATIC_ASSERT(offsetof(MichNavCtrlActorHeader, mode_53dc) == 0x53DC, "MichNavCtrlActorHeader mode_53dc mismatch");
STATIC_ASSERT(offsetof(MichNavCtrlActorHeader, step_state_53e8) == 0x53E8, "MichNavCtrlActorHeader step_state_53e8 mismatch");
STATIC_ASSERT(offsetof(MichNavCtrlActorHeader, sub_state_53ec) == 0x53EC, "MichNavCtrlActorHeader sub_state_53ec mismatch");
STATIC_ASSERT(offsetof(MichNavCtrlActorHeader, actor_mgr_5490) == 0x5490, "MichNavCtrlActorHeader actor_mgr_5490 mismatch");
STATIC_ASSERT(offsetof(MichNavCtrlActorHeader, progress_d0a0) == 0xD0A0, "MichNavCtrlActorHeader progress_d0a0 mismatch");
STATIC_ASSERT(offsetof(MichNavStageOffsets, view_mode_a854) == 0xA854, "MichNavStageOffsets view_mode_a854 mismatch");
STATIC_ASSERT(offsetof(MichNavStageOffsets, turn_dir_a8a0) == 0xA8A0, "MichNavStageOffsets turn_dir_a8a0 mismatch");
STATIC_ASSERT(offsetof(MichNavStageOffsets, actor_buf_a8c8) == 0xA8C8, "MichNavStageOffsets actor_buf_a8c8 mismatch");
STATIC_ASSERT(offsetof(MichNavStageOffsets, stage_flag_a8d8) == 0xA8D8, "MichNavStageOffsets stage_flag_a8d8 mismatch");

#endif /* FIELD_NAV_GRID_C_H */
