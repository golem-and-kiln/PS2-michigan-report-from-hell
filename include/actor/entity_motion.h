#ifndef ACTOR_ENTITY_MOTION_H
#define ACTOR_ENTITY_MOTION_H

#include "common.h"
#include "types/math.h"

#define ACTOR_EM_PI_F               3.1415927410125732f
#define ACTOR_EM_TWO_PI_F           6.2831854820251465f
#define ACTOR_EM_HALF_PI_F          1.5707963705062866f
#define ACTOR_EM_DEG_1_RAD_F64      0.017453292519943295

#define ACTOR_EM_HIT_BITS_SHIFT     27U
#define ACTOR_EM_HIT_BITS_MASK      0x1FU
#define ACTOR_EM_HIT_BITS_CLEAR     0x07FFFFFFU

#define ACTOR_EM_SE_BANK_MONSTER    0x75
#define ACTOR_EM_SE_BANK_HIT        0x44
#define ACTOR_EM_SE_HIT_ID          0x3D

#define ACTOR_EM_RAY_MASK_ALL       0x3FFF
#define ACTOR_EM_RAY_CENTER_DIST    215.0
#define ACTOR_EM_RAY_SIDE_DIST      500.0f

#define ACTOR_EM_NODE_TAG_SPC       0x00435053
/* Full 64-bit bone tag "LARMB" is 0x000000424D52414C; Camera_ProcessStep_005 takes s32. */
#define ACTOR_EM_NODE_TAG_LARMB_LO  0x4D52414C

typedef struct MichEntityMotionSceneCtx {
    u8 scene_prefix[0x2520];
    s32 actor_table_ptr;
    s32 flag_bitset_ptr;
} MichEntityMotionSceneCtx;

typedef struct MichEntityMotionFlagSlots {
    u8 header_bytes[0x5D0];
    s32 slot_values[16];
} MichEntityMotionFlagSlots;

typedef struct MichEntityMotionEffect {
    u8 effect_bytes[0x28];
} MichEntityMotionEffect;

typedef struct MichEntityMotionActor {
    u8 actor_prefix[0x20];
    MichResourceHandle anim_handle;
    u8 mid_bytes[0xD20 - 0x20 - sizeof(MichResourceHandle)];
    MichEntityMotionEffect effect_d20;
    u32 action_flags;
    u32 flags_pad;
    MichVec3 bounds_size;
    u8 pad_0d5c[0x5C];
    s32 target_actor;
    s32 world_col_ctx;
    s32 active_bone_node;
    s32 field_0dc4;
    s32 scene_ctx;
    u8 pad_0dcc[0x5B4];
    MichVec3 pos;
    u8 pad_138c[0x3C];
    MichVec3 target_pos;
    MichVec3 chase_pos;
    u8 pad_13e0[0x4];
    f32 yaw;
    f32 target_yaw;
    f32 move_speed;
    u8 pad_13f0[0xC];
    s32 ai_state;
    s32 sub_state;
    s32 hit_count;
    s32 state_flag_1408;
    s32 state_timer;
    s32 field_1410;
    s32 active_flag;
    s32 field_1418;
    s32 anim_id;
    u8 pad_1420[0x8];
    s32 move_mode;
    u8 blocked_flag;
    u8 actor_tail[0x3];
} MichEntityMotionActor;

STATIC_ASSERT(offsetof(MichEntityMotionSceneCtx, actor_table_ptr) == 0x2520, "actor_table_ptr mismatch");
STATIC_ASSERT(offsetof(MichEntityMotionSceneCtx, flag_bitset_ptr) == 0x2524, "flag_bitset_ptr mismatch");
STATIC_ASSERT(offsetof(MichEntityMotionFlagSlots, slot_values) == 0x5D0, "slot_values mismatch");
STATIC_ASSERT(offsetof(MichEntityMotionActor, anim_handle) == 0x0020, "anim_handle mismatch");
STATIC_ASSERT(offsetof(MichEntityMotionActor, effect_d20) == 0x0D20, "effect_d20 mismatch");
STATIC_ASSERT(offsetof(MichEntityMotionActor, action_flags) == 0x0D48, "action_flags mismatch");
STATIC_ASSERT(offsetof(MichEntityMotionActor, bounds_size) == 0x0D50, "bounds_size mismatch");
STATIC_ASSERT(offsetof(MichEntityMotionActor, target_actor) == 0x0DB8, "target_actor mismatch");
STATIC_ASSERT(offsetof(MichEntityMotionActor, world_col_ctx) == 0x0DBC, "world_col_ctx mismatch");
STATIC_ASSERT(offsetof(MichEntityMotionActor, active_bone_node) == 0x0DC0, "active_bone_node mismatch");
STATIC_ASSERT(offsetof(MichEntityMotionActor, scene_ctx) == 0x0DC8, "scene_ctx mismatch");
STATIC_ASSERT(offsetof(MichEntityMotionActor, pos) == 0x1380, "pos mismatch");
STATIC_ASSERT(offsetof(MichEntityMotionActor, target_pos) == 0x13C8, "target_pos mismatch");
STATIC_ASSERT(offsetof(MichEntityMotionActor, chase_pos) == 0x13D4, "chase_pos mismatch");
STATIC_ASSERT(offsetof(MichEntityMotionActor, yaw) == 0x13E4, "yaw mismatch");
STATIC_ASSERT(offsetof(MichEntityMotionActor, target_yaw) == 0x13E8, "target_yaw mismatch");
STATIC_ASSERT(offsetof(MichEntityMotionActor, move_speed) == 0x13EC, "move_speed mismatch");
STATIC_ASSERT(offsetof(MichEntityMotionActor, ai_state) == 0x13FC, "ai_state mismatch");
STATIC_ASSERT(offsetof(MichEntityMotionActor, sub_state) == 0x1400, "sub_state mismatch");
STATIC_ASSERT(offsetof(MichEntityMotionActor, hit_count) == 0x1404, "hit_count mismatch");
STATIC_ASSERT(offsetof(MichEntityMotionActor, state_flag_1408) == 0x1408, "state_flag_1408 mismatch");
STATIC_ASSERT(offsetof(MichEntityMotionActor, state_timer) == 0x140C, "state_timer mismatch");
STATIC_ASSERT(offsetof(MichEntityMotionActor, active_flag) == 0x1414, "active_flag mismatch");
STATIC_ASSERT(offsetof(MichEntityMotionActor, anim_id) == 0x141C, "anim_id mismatch");
STATIC_ASSERT(offsetof(MichEntityMotionActor, move_mode) == 0x1428, "move_mode mismatch");
STATIC_ASSERT(offsetof(MichEntityMotionActor, blocked_flag) == 0x142C, "blocked_flag mismatch");

#endif /* ACTOR_ENTITY_MOTION_H */
