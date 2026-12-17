#ifndef FIELD_DOOR_INTERACT_C_H
#define FIELD_DOOR_INTERACT_C_H

#include "common.h"
#include "types/all_types.h"

#ifdef __clang__
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif

typedef enum MichDoorInteractState {
    DOOR_CUT_STATE_INIT = 0,
    DOOR_CUT_STATE_WAIT = 1,
    DOOR_CUT_STATE_DONE = 2
} MichDoorInteractState;

typedef struct MichDoorFlagState {
    u8 prefix_00[0x68];
    u8 state_flag_68;
    u8 reserved_69[3];
    s32 active_slot_6c;
    s32 timer_70;
} MichDoorFlagState;

typedef struct MichFieldActorSlots {
    s32 actor_ptrs[5];
    u8 reserved_14[0x116C];
    u8 anim_0x1180[0xD90];
    u8 anim_0x1f10[0x610];
} MichFieldActorSlots;

typedef struct MichFieldDoorWork {
    s32 sub_0000_ptr;
    u8 reserved_04[0x117C];
    u8 anim_0x1180[0xD90];
    u8 anim_0x1f10[0x608];
    s32 sub_2518_ptr;
    s32 sub_251c_ptr;
    s32 actor_slots_ptr;
    s32 door_flags_ptr;
    s32 actor_mgr_ptr;
    s32 nav_state_ptr;
    s32 stage_ptr;
    u8 reserved_2534[0x4C];
    s32 stage_id;
    s32 room_id;
} MichFieldDoorWork;

typedef struct MichFieldDoorCamParam {
    u8 reserved_00[0x08];
    s32 actor_slot2_08;
    u8 reserved_0c[0x08];
    s32 actor_slot0_14;
    s32 actor_slot1_18;
    s32 anim_state_1c;
    u8 reserved_20[0x04];
    s32 work_ptr_24;
    u8 reserved_28[0x0C];
    s32 pad_34;
} MichFieldDoorCamParam;

typedef struct MichDoorAnimSlot {
    u8 bytes[0x24];
} MichDoorAnimSlot;

typedef struct MichFieldDoorCtrl {
    u8 reserved_00[0x170];
    MichFieldDoorCamParam cam_sub_170;
    u8 reserved_1a8[0x51DC];
    s32 work_ptr;
    u8 reserved_5388[0x08];
    MichDoorAnimSlot anim_slots_5390[2];
    u8 reserved_53d8[0x04];
    s32 mode_53dc;
    u8 reserved_53e0[0x04];
    s32 door_state_53e4;
    s32 step_state_53e8;
    s32 sub_state_53ec;
    s32 frame_timer_53f0;
    u8 reserved_53f4[0x08];
    s32 active_flag_53fc;
    u8 reserved_5400[0x90];
    u8 actor_mgr_5490[0x7A84];
} MichFieldDoorCtrl;

typedef struct MichDoorActorMgrTail {
    u8 reserved_00[0x7A80];
    s32 state_7a80;
} MichDoorActorMgrTail;

STATIC_ASSERT(offsetof(MichDoorFlagState, state_flag_68) == 0x68, "MichDoorFlagState state_flag_68 mismatch");
STATIC_ASSERT(offsetof(MichDoorFlagState, active_slot_6c) == 0x6C, "MichDoorFlagState active_slot_6c mismatch");
STATIC_ASSERT(offsetof(MichDoorFlagState, timer_70) == 0x70, "MichDoorFlagState timer_70 mismatch");
STATIC_ASSERT(offsetof(MichFieldDoorWork, anim_0x1180) == 0x1180, "MichFieldDoorWork anim_0x1180 mismatch");
STATIC_ASSERT(offsetof(MichFieldDoorWork, anim_0x1f10) == 0x1F10, "MichFieldDoorWork anim_0x1f10 mismatch");
STATIC_ASSERT(offsetof(MichFieldDoorWork, actor_slots_ptr) == 0x2520, "MichFieldDoorWork actor_slots_ptr mismatch");
STATIC_ASSERT(offsetof(MichFieldDoorWork, door_flags_ptr) == 0x2524, "MichFieldDoorWork door_flags_ptr mismatch");
STATIC_ASSERT(offsetof(MichFieldDoorWork, stage_id) == 0x2580, "MichFieldDoorWork stage_id mismatch");
STATIC_ASSERT(offsetof(MichFieldDoorWork, room_id) == 0x2584, "MichFieldDoorWork room_id mismatch");
STATIC_ASSERT(offsetof(MichFieldDoorCamParam, actor_slot2_08) == 0x08, "MichFieldDoorCamParam actor_slot2_08 mismatch");
STATIC_ASSERT(offsetof(MichFieldDoorCamParam, actor_slot0_14) == 0x14, "MichFieldDoorCamParam actor_slot0_14 mismatch");
STATIC_ASSERT(offsetof(MichFieldDoorCamParam, actor_slot1_18) == 0x18, "MichFieldDoorCamParam actor_slot1_18 mismatch");
STATIC_ASSERT(offsetof(MichFieldDoorCamParam, anim_state_1c) == 0x1C, "MichFieldDoorCamParam anim_state_1c mismatch");
STATIC_ASSERT(offsetof(MichFieldDoorCamParam, work_ptr_24) == 0x24, "MichFieldDoorCamParam work_ptr_24 mismatch");
STATIC_ASSERT(offsetof(MichFieldDoorCtrl, cam_sub_170) == 0x170, "MichFieldDoorCtrl cam_sub_170 mismatch");
STATIC_ASSERT(offsetof(MichFieldDoorCtrl, work_ptr) == 0x5384, "MichFieldDoorCtrl work_ptr mismatch");
STATIC_ASSERT(offsetof(MichFieldDoorCtrl, anim_slots_5390) == 0x5390, "MichFieldDoorCtrl anim_slots_5390 mismatch");
STATIC_ASSERT(offsetof(MichFieldDoorCtrl, mode_53dc) == 0x53DC, "MichFieldDoorCtrl mode_53dc mismatch");
STATIC_ASSERT(offsetof(MichFieldDoorCtrl, door_state_53e4) == 0x53E4, "MichFieldDoorCtrl door_state_53e4 mismatch");
STATIC_ASSERT(offsetof(MichFieldDoorCtrl, frame_timer_53f0) == 0x53F0, "MichFieldDoorCtrl frame_timer_53f0 mismatch");
STATIC_ASSERT(offsetof(MichFieldDoorCtrl, active_flag_53fc) == 0x53FC, "MichFieldDoorCtrl active_flag_53fc mismatch");
STATIC_ASSERT(offsetof(MichFieldDoorCtrl, actor_mgr_5490) == 0x5490, "MichFieldDoorCtrl actor_mgr_5490 mismatch");

#endif /* FIELD_DOOR_INTERACT_C_H */
