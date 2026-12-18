#ifndef ACTOR_CHARACTER_CTRL_H
#define ACTOR_CHARACTER_CTRL_H

#include "common.h"
#include "types/core.h"
#include "types/math.h"

/* Camera tag constants passed to Camera_ProcessStep_005 */
#define CHAR_CTRL_CAM_TAG_SHOA  0x414F4853
#define CHAR_CTRL_CAM_TAG_KETUC 0x5554454B

/* Bitmasks and math constants for character controller movement */
#define CHAR_CTRL_FLAG_BIT31_MASK 0x7FFFFFFFU
#define CHAR_CTRL_D48_LOW27_MASK  0x07FFFFFFU
#define CHAR_CTRL_PI              3.1415927f
#define CHAR_CTRL_HALF_PI         1.5707964f
#define CHAR_CTRL_TWO_PI          6.2831855f
#define CHAR_CTRL_TURN_EPS_RAD    0.01745329238474369

typedef struct MichCharTask {
    u8 reserved_00[0x04];
    s32 actor_ptr_04;
    s32 target_ptr_08;
} MichCharTask;

STATIC_ASSERT(offsetof(MichCharTask, actor_ptr_04) == 0x04, "MichCharTask actor_ptr_04");
STATIC_ASSERT(offsetof(MichCharTask, target_ptr_08) == 0x08, "MichCharTask target_ptr_08");

typedef struct MichCharSpawnFx {
    u8 reserved_00[0x24];
    MichVec3 pos_24;
    u8 reserved_30[0x10];
    s32 state_40;
} MichCharSpawnFx;

STATIC_ASSERT(offsetof(MichCharSpawnFx, pos_24) == 0x24, "MichCharSpawnFx pos_24");
STATIC_ASSERT(offsetof(MichCharSpawnFx, state_40) == 0x40, "MichCharSpawnFx state_40");

typedef struct MichCharCamObj {
    u8 reserved_00[0x70];
    MichVec3 pos_70;
} MichCharCamObj;

STATIC_ASSERT(offsetof(MichCharCamObj, pos_70) == 0x70, "MichCharCamObj pos_70");

typedef struct MichCharActorTable {
    s32 target_00;
    s32 target_04;
} MichCharActorTable;

STATIC_ASSERT(offsetof(MichCharActorTable, target_04) == 0x04, "MichCharActorTable target_04");

typedef struct MichCharCtrlBlock {
    u8 reserved_00[0x2520];
    s32 actor_table_2520;
    s32 bitset_2524;
} MichCharCtrlBlock;

STATIC_ASSERT(offsetof(MichCharCtrlBlock, actor_table_2520) == 0x2520, "MichCharCtrlBlock actor_table_2520");
STATIC_ASSERT(offsetof(MichCharCtrlBlock, bitset_2524) == 0x2524, "MichCharCtrlBlock bitset_2524");

typedef struct MichCharActorInfo {
    u8 reserved_00[0x0C];
    s32 type_index_0c;
} MichCharActorInfo;

STATIC_ASSERT(offsetof(MichCharActorInfo, type_index_0c) == 0x0C, "MichCharActorInfo type_index_0c");

typedef struct MichCharWaypoint {
    u8 reserved_00[0x04];
    s32 next_or_pos_04;
    MichVec3 pos_08;
} MichCharWaypoint;

STATIC_ASSERT(offsetof(MichCharWaypoint, next_or_pos_04) == 0x04, "MichCharWaypoint next_or_pos_04");
STATIC_ASSERT(offsetof(MichCharWaypoint, pos_08) == 0x08, "MichCharWaypoint pos_08");

typedef struct MichCharActor {
    u8 reserved_00[0xBC];
    u32 flags_bc;
    u8 reserved_c0[0xC60];
    u8 anim_d20[0x28];
    u32 flags_d48;
    u8 reserved_d4c[0x64];
    s32 info_db0;
    s32 pad_db4;
    s32 target_db8;
    s32 sensor_dbc;
    s32 cam_dc0;
    s32 path_dc4;
    s32 ctrl_dc8;
    u8 reserved_dcc[0x164];
    u8 render_f30[0x450];
    MichVec3 pos_1380;
    u8 reserved_138c[0x0C];
    f32 vel_x_1398;
    f32 vel_y_139c;
    f32 vel_z_13a0;
    u8 reserved_13a4[0x40];
    f32 yaw_13e4;
    f32 pad_13e8;
    f32 speed_13ec;
    u8 reserved_13f0[0x0C];
    s32 state_13fc;
    s32 substate_1400;
    s32 path_substate_1404;
    s32 phase_mask_1408;
    s32 timer_140c;
    s32 pad_1410;
    s32 alert_flag_1414;
    s32 hit_count_1418;
    s32 anim_id_141c;
    u8 reserved_1420[0x10];
    MichRectConfig sound_1430;
    u8 reserved_1444[0x1CD8];
    s32 lock_flag_311c;
    u8 reserved_3120[0x20];
    s32 turn_mode_3140;
    f32 target_yaw_3144;
    f32 yaw_turn_frames_3148;
} MichCharActor;

STATIC_ASSERT(offsetof(MichCharActor, flags_bc) == 0xBC, "MichCharActor flags_bc");
STATIC_ASSERT(offsetof(MichCharActor, anim_d20) == 0xD20, "MichCharActor anim_d20");
STATIC_ASSERT(offsetof(MichCharActor, flags_d48) == 0xD48, "MichCharActor flags_d48");
STATIC_ASSERT(offsetof(MichCharActor, info_db0) == 0xDB0, "MichCharActor info_db0");
STATIC_ASSERT(offsetof(MichCharActor, target_db8) == 0xDB8, "MichCharActor target_db8");
STATIC_ASSERT(offsetof(MichCharActor, sensor_dbc) == 0xDBC, "MichCharActor sensor_dbc");
STATIC_ASSERT(offsetof(MichCharActor, cam_dc0) == 0xDC0, "MichCharActor cam_dc0");
STATIC_ASSERT(offsetof(MichCharActor, path_dc4) == 0xDC4, "MichCharActor path_dc4");
STATIC_ASSERT(offsetof(MichCharActor, ctrl_dc8) == 0xDC8, "MichCharActor ctrl_dc8");
STATIC_ASSERT(offsetof(MichCharActor, render_f30) == 0xF30, "MichCharActor render_f30");
STATIC_ASSERT(offsetof(MichCharActor, pos_1380) == 0x1380, "MichCharActor pos_1380");
STATIC_ASSERT(offsetof(MichCharActor, vel_x_1398) == 0x1398, "MichCharActor vel_x_1398");
STATIC_ASSERT(offsetof(MichCharActor, vel_z_13a0) == 0x13A0, "MichCharActor vel_z_13a0");
STATIC_ASSERT(offsetof(MichCharActor, yaw_13e4) == 0x13E4, "MichCharActor yaw_13e4");
STATIC_ASSERT(offsetof(MichCharActor, speed_13ec) == 0x13EC, "MichCharActor speed_13ec");
STATIC_ASSERT(offsetof(MichCharActor, state_13fc) == 0x13FC, "MichCharActor state_13fc");
STATIC_ASSERT(offsetof(MichCharActor, substate_1400) == 0x1400, "MichCharActor substate_1400");
STATIC_ASSERT(offsetof(MichCharActor, path_substate_1404) == 0x1404, "MichCharActor path_substate_1404");
STATIC_ASSERT(offsetof(MichCharActor, phase_mask_1408) == 0x1408, "MichCharActor phase_mask_1408");
STATIC_ASSERT(offsetof(MichCharActor, timer_140c) == 0x140C, "MichCharActor timer_140c");
STATIC_ASSERT(offsetof(MichCharActor, alert_flag_1414) == 0x1414, "MichCharActor alert_flag_1414");
STATIC_ASSERT(offsetof(MichCharActor, hit_count_1418) == 0x1418, "MichCharActor hit_count_1418");
STATIC_ASSERT(offsetof(MichCharActor, anim_id_141c) == 0x141C, "MichCharActor anim_id_141c");
STATIC_ASSERT(offsetof(MichCharActor, sound_1430) == 0x1430, "MichCharActor sound_1430");
STATIC_ASSERT(offsetof(MichCharActor, lock_flag_311c) == 0x311C, "MichCharActor lock_flag_311c");
STATIC_ASSERT(offsetof(MichCharActor, turn_mode_3140) == 0x3140, "MichCharActor turn_mode_3140");
STATIC_ASSERT(offsetof(MichCharActor, target_yaw_3144) == 0x3144, "MichCharActor target_yaw_3144");
STATIC_ASSERT(offsetof(MichCharActor, yaw_turn_frames_3148) == 0x3148, "MichCharActor yaw_turn_frames_3148");

#endif /* ACTOR_CHARACTER_CTRL_H */
