#ifndef ACTOR_ENEMY_AI_C_H
#define ACTOR_ENEMY_AI_C_H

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

#define ACTOR_AI_PI                  3.1415927f
#define ACTOR_AI_TWO_PI              6.2831855f
#define ACTOR_AI_INIT_DIST_SENTINEL  100000000.0f
#define ACTOR_AI_WORLD_TAG_AGOG      0x474F4741
#define ACTOR_AI_WORLD_TAG_SPA       0x415F5053
#define ACTOR_AI_FLAGS_D48_CLR_TOP5  0x07FFFFFFU
#define ACTOR_AI_FLAGS_D48_TOP5_SH   27

typedef struct MichEnemyMeta {
    f32 spawn_pos[3];
    s32 type_id;
    s32 subtype_id;
    f32 fov_angle;
    f32 fov_dist_or_y;
    f32 yaw_angle_1c;
    u8 reserved_20[0x0C];
    f32 spawn_yaw;
    u8 reserved_30[0x0C];
    s32 waypoint_ptr_3c;
} MichEnemyMeta;

typedef struct MichEnemyTargetSlots {
    u32 target_00;
    u32 target_04;
    u32 reserved_08;
    u32 target_0c;
} MichEnemyTargetSlots;

typedef struct MichEnemyWorld {
    u8 reserved_00[0x251C];
    u32 sub_251c;
    u32 anim_pair_addr;
    u32 bitset_addr;
    u8 reserved_2528[0x58];
    s32 state_2580;
    s32 state_2584;
} MichEnemyWorld;

typedef struct MichEnemyModel {
    u8 reserved_00[0x70];
    f32 pos[3];
} MichEnemyModel;

typedef struct MichEnemyProbe {
    u8 reserved_00[0x10];
    s64 tag_10;
    f32 scalar_18;
    s32 hit_slot_a_1c;
    s32 hit_slot_b_20;
} MichEnemyProbe;

typedef struct MichEnemyActor {
    u8 anim_prefix[0xD20];
    u8 anim_ctrl[0x28];
    u32 flags_d48;
    u32 reserved_d4c;
    f32 scale_d50[3];
    u8 reserved_d5c[0x54];
    u32 meta_addr;
    u32 target_slots_addr;
    u32 cur_anim_addr;
    u32 world_sub_dbc;
    u32 model_addr;
    s32 waypoint_ptr_dc4;
    u32 world_addr;
    u8 shadow_dcc[0x164];
    u8 render_f30[0x450];
    f32 pos[3];
    f32 prev_pos[3];
    u8 reserved_1398[0x18];
    f32 delta_13b0[3];
    f32 patrol_pos[3];
    u8 reserved_13c8[0x1C];
    f32 yaw;
    u32 reserved_13e8;
    f32 move_speed;
    f32 turn_rate_13f0;
    u32 reserved_13f4;
    f32 target_dist;
    s32 ai_state;
    s32 sub_state;
    s32 slot_1404;
    s32 slot_1408;
    s32 timer;
    u32 reserved_1410;
    s32 alerted_flag;
    u32 reserved_1418;
    s32 anim_state;
    s32 slot_1420;
    s32 step_arg;
    s32 move_mode;
    u8 col_hit_142c;
    u8 reserved_142d[0x33];
} MichEnemyActor;

STATIC_ASSERT(sizeof(MichEnemyActor) == 0x1460, "MichEnemyActor size mismatch");
STATIC_ASSERT(offsetof(MichEnemyActor, flags_d48) == 0xD48, "MichEnemyActor flags_d48 mismatch");
STATIC_ASSERT(offsetof(MichEnemyActor, scale_d50) == 0xD50, "MichEnemyActor scale_d50 mismatch");
STATIC_ASSERT(offsetof(MichEnemyActor, meta_addr) == 0xDB0, "MichEnemyActor meta_addr mismatch");
STATIC_ASSERT(offsetof(MichEnemyActor, world_addr) == 0xDC8, "MichEnemyActor world_addr mismatch");
STATIC_ASSERT(offsetof(MichEnemyActor, pos) == 0x1380, "MichEnemyActor pos mismatch");
STATIC_ASSERT(offsetof(MichEnemyActor, delta_13b0) == 0x13B0, "MichEnemyActor delta_13b0 mismatch");
STATIC_ASSERT(offsetof(MichEnemyActor, patrol_pos) == 0x13BC, "MichEnemyActor patrol_pos mismatch");
STATIC_ASSERT(offsetof(MichEnemyActor, target_dist) == 0x13F8, "MichEnemyActor target_dist mismatch");
STATIC_ASSERT(offsetof(MichEnemyActor, ai_state) == 0x13FC, "MichEnemyActor ai_state mismatch");
STATIC_ASSERT(offsetof(MichEnemyActor, col_hit_142c) == 0x142C, "MichEnemyActor col_hit_142c mismatch");
STATIC_ASSERT(offsetof(MichEnemyProbe, hit_slot_b_20) == 0x20, "MichEnemyProbe hit_slot_b_20 mismatch");

#endif /* ACTOR_ENEMY_AI_C_H */
