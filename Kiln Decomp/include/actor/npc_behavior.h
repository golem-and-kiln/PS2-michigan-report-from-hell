#ifndef ACTOR_NPC_BEHAVIOR_H
#define ACTOR_NPC_BEHAVIOR_H

#include "common.h"
#include "types/math.h"

#define ACTOR_NPC_PI_F                  3.1415927410125732f
#define ACTOR_NPC_TWO_PI_F              6.2831854820251465f
#define ACTOR_NPC_DEG_40_RAD_F32        0.6981317400932312f
#define ACTOR_NPC_DEG_40_RAD_F64        0.6981316804885864

#define ACTOR_NPC_HIT_BITS_SHIFT        27U
#define ACTOR_NPC_HIT_BITS_MASK         0x1FU
#define ACTOR_NPC_HIT_BITS_CLEAR        0x07FFFFFFU
#define ACTOR_NPC_FLAG_BC_ACTIVE        0x40U
#define ACTOR_NPC_FLAG_BC_CLEAR         0xFFFFFFBFU

#define ACTOR_NPC_RAY_MASK_ALL          0x3FFF
#define ACTOR_NPC_SE_BANK_HIT           0x0E
#define ACTOR_NPC_SE_HIT_ID             0x3A
#define ACTOR_NPC_SE_BANK_CREATURE      0x5F
#define ACTOR_NPC_SE_BANK_SPECIAL       0x71

#define ACTOR_NPC_TAG_S                 0x00000053
#define ACTOR_NPC_TAG_I                 0x00000049
#define ACTOR_NPC_TAG_N                 0x0000004E
#define ACTOR_NPC_TAG_Z                 0x0000005A
/* Full 64-bit bone tag "NECKO" is 0x0000004F4B43454E; Camera_ProcessStep_005 takes s32. */
#define ACTOR_NPC_TAG_NECK_LO           0x4B43454E

typedef struct MichNpcWorld {
    u8 world_prefix[0x2520];
    s32 actor_table_ptr;
    s32 flag_bitset_ptr;
    s32 sub_mgr_ptr;
} MichNpcWorld;

typedef struct MichNpcTask {
    u8 task_prefix[0x04];
    s32 actor_ptr;
    s32 slot_index;
} MichNpcTask;

typedef struct MichNpcModelNode {
    u8 node_prefix[0x70];
    MichVec3 pos;
} MichNpcModelNode;

typedef struct MichNpcWaypoint {
    u8 wp_prefix[0x04];
    s32 next_wp_ptr;
    MichVec3 pos;
} MichNpcWaypoint;

typedef struct MichNpcWaypointHolder {
    u8 holder_prefix[0x04];
    s32 wp_ptr;
} MichNpcWaypointHolder;

typedef struct MichNpcActorConfig {
    u8 cfg_prefix[0x0C];
    s32 actor_type;
} MichNpcActorConfig;

typedef struct MichNpcPartnerView {
    u8 view_prefix[0x2D80];
    s16 state_2d80;
} MichNpcPartnerView;

typedef struct MichNpcGlobalFlags {
    u8 flag_prefix[0xBC];
    u32 flags_bc;
    s8 state_c0;
} MichNpcGlobalFlags;

typedef struct MichNpcVoiceParam {
    u8 voice_prefix[0x26F5C];
    s32 value_26f5c;
} MichNpcVoiceParam;

typedef struct MichNpcActor {
    u8 actor_prefix[0xD20];
    u8 effect_d20[0x28];
    u32 flags_d48;
    u8 pad_0d4c[0x64];
    s32 config_ptr;
    u8 pad_0db4[0x04];
    s32 target_actor;
    s32 world_sub_dbc;
    s32 model_node;
    s32 waypoint_ptr;
    s32 world_ptr;
    u8 pad_0dcc[0x164];
    u8 render_f30[0x450];
    MichVec3 pos;
    u8 pad_138c[0x58];
    f32 yaw;
    u8 pad_13e8[0x04];
    f32 move_speed;
    u8 pad_13f0[0x08];
    f32 target_dist;
    s32 ai_state;
    s32 sub_state;
    s32 step_phase;
    s32 phase_flags;
    s32 state_timer;
    u8 pad_1410[0x04];
    s32 active_flag;
    u8 pad_1418[0x04];
    s32 anim_id;
    s32 step_mask;
    u8 pad_1424[0x0C];
    MichRectConfig rect_1430;
} MichNpcActor;

STATIC_ASSERT(offsetof(MichNpcWorld, actor_table_ptr) == 0x2520, "actor_table_ptr mismatch");
STATIC_ASSERT(offsetof(MichNpcWorld, flag_bitset_ptr) == 0x2524, "flag_bitset_ptr mismatch");
STATIC_ASSERT(offsetof(MichNpcWorld, sub_mgr_ptr) == 0x2528, "sub_mgr_ptr mismatch");
STATIC_ASSERT(offsetof(MichNpcTask, actor_ptr) == 0x04, "actor_ptr mismatch");
STATIC_ASSERT(offsetof(MichNpcTask, slot_index) == 0x08, "slot_index mismatch");
STATIC_ASSERT(offsetof(MichNpcModelNode, pos) == 0x70, "pos mismatch");
STATIC_ASSERT(offsetof(MichNpcWaypoint, next_wp_ptr) == 0x04, "next_wp_ptr mismatch");
STATIC_ASSERT(offsetof(MichNpcWaypoint, pos) == 0x08, "pos mismatch");
STATIC_ASSERT(offsetof(MichNpcPartnerView, state_2d80) == 0x2D80, "state_2d80 mismatch");
STATIC_ASSERT(offsetof(MichNpcGlobalFlags, flags_bc) == 0xBC, "flags_bc mismatch");
STATIC_ASSERT(offsetof(MichNpcGlobalFlags, state_c0) == 0xC0, "state_c0 mismatch");
STATIC_ASSERT(offsetof(MichNpcVoiceParam, value_26f5c) == 0x26F5C, "value_26f5c mismatch");
STATIC_ASSERT(offsetof(MichNpcActor, effect_d20) == 0x0D20, "effect_d20 mismatch");
STATIC_ASSERT(offsetof(MichNpcActor, flags_d48) == 0x0D48, "flags_d48 mismatch");
STATIC_ASSERT(offsetof(MichNpcActor, config_ptr) == 0x0DB0, "config_ptr mismatch");
STATIC_ASSERT(offsetof(MichNpcActor, target_actor) == 0x0DB8, "target_actor mismatch");
STATIC_ASSERT(offsetof(MichNpcActor, world_sub_dbc) == 0x0DBC, "world_sub_dbc mismatch");
STATIC_ASSERT(offsetof(MichNpcActor, model_node) == 0x0DC0, "model_node mismatch");
STATIC_ASSERT(offsetof(MichNpcActor, waypoint_ptr) == 0x0DC4, "waypoint_ptr mismatch");
STATIC_ASSERT(offsetof(MichNpcActor, world_ptr) == 0x0DC8, "world_ptr mismatch");
STATIC_ASSERT(offsetof(MichNpcActor, render_f30) == 0x0F30, "render_f30 mismatch");
STATIC_ASSERT(offsetof(MichNpcActor, pos) == 0x1380, "pos mismatch");
STATIC_ASSERT(offsetof(MichNpcActor, yaw) == 0x13E4, "yaw mismatch");
STATIC_ASSERT(offsetof(MichNpcActor, move_speed) == 0x13EC, "move_speed mismatch");
STATIC_ASSERT(offsetof(MichNpcActor, target_dist) == 0x13F8, "target_dist mismatch");
STATIC_ASSERT(offsetof(MichNpcActor, ai_state) == 0x13FC, "ai_state mismatch");
STATIC_ASSERT(offsetof(MichNpcActor, sub_state) == 0x1400, "sub_state mismatch");
STATIC_ASSERT(offsetof(MichNpcActor, step_phase) == 0x1404, "step_phase mismatch");
STATIC_ASSERT(offsetof(MichNpcActor, phase_flags) == 0x1408, "phase_flags mismatch");
STATIC_ASSERT(offsetof(MichNpcActor, state_timer) == 0x140C, "state_timer mismatch");
STATIC_ASSERT(offsetof(MichNpcActor, active_flag) == 0x1414, "active_flag mismatch");
STATIC_ASSERT(offsetof(MichNpcActor, anim_id) == 0x141C, "anim_id mismatch");
STATIC_ASSERT(offsetof(MichNpcActor, step_mask) == 0x1420, "step_mask mismatch");
STATIC_ASSERT(offsetof(MichNpcActor, rect_1430) == 0x1430, "rect_1430 mismatch");

#endif /* ACTOR_NPC_BEHAVIOR_H */
