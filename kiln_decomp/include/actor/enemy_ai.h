#ifndef ACTOR_ENEMY_AI_H
#define ACTOR_ENEMY_AI_H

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

#define ACTOR_SENTINEL_POS_F32     10000000.0f
#define ACTOR_WORLD_TAG_AGOG       0x474F4741
#define ACTOR_FLAGS_D48_MASK       0xF807FFFFU
#define ACTOR_FLAGS_D48_INIT_BITS  0x00680000U
#define ACTOR_FLAGS_D48_CLEAR_TOP5 0x07FFFFFFU
#define ACTOR_FLAGS_D48_TOP5_SHIFT 27

typedef struct MichActorMeta {
    u8 reserved_00[0x0C];
    s32 type_id;
    s32 subtype_id;
    u8 reserved_14[0x24];
    s32 event_id;
} MichActorMeta;

typedef struct MichActorAnimPair {
    u32 anim_00;
    u32 anim_04;
} MichActorAnimPair;

typedef struct MichActorWorld {
    u8 reserved_00[0x251C];
    u32 sub_251c;
    u32 anim_pair_addr;
    u32 bitset_addr;
    u8 reserved_2528[0x58];
    s32 state_2580;
    s32 state_2584;
} MichActorWorld;

typedef struct MichActorAudioSlot {
    s32 bank_id;
    s32 voice_id;
    u8 reserved_08[0x0C];
} MichActorAudioSlot;

typedef struct MichActorRenderTail {
    u8 reserved_00[0x390];
    f32 hit_param_a_390;
    f32 hit_param_b_394;
} MichActorRenderTail;

typedef struct MichActorAnimObj {
    u8 reserved_00[0x3C4];
    s16 event_code_3c4;
    u8 reserved_3c6[0x9A2];
    s16 frame_d68;
    u8 reserved_d6a[0x2326];
    s32 anim_override_3090;
} MichActorAnimObj;

typedef struct MichActorHitHandle {
    u8 reserved_00[0x70];
    f32 hit_x;
    f32 hit_y;
    f32 hit_z;
} MichActorHitHandle;

typedef struct MichActor {
    u8 anim_prefix[0xD20];
    u8 anim_ctrl[0x28];
    u32 flags_d48;
    s16 anim_blend_d4c;
    u16 reserved_d4e;
    f32 scale_d50[3];
    u8 reserved_d5c[0x0C];
    s16 frame_d68;
    u8 reserved_d6a[0x26];
    f32 bounds_d90[3];
    u8 reserved_d9c[0x14];
    u32 meta_addr;
    u32 world_sub_db4;
    u32 cur_anim_addr;
    u32 world_sub_dbc;
    u32 model_addr;
    u32 reserved_dc4;
    u32 world_addr;
    u8 shadow_dcc[0x164];
    u8 render_f30[0x450];
    f32 pos[3];
    f32 prev_pos[3];
    f32 vel[3];
    u32 reserved_13a4;
    f32 ground_y;
    u8 reserved_13ac[0x28];
    f32 target_pos[3];
    u32 reserved_13e0;
    f32 yaw;
    f32 target_yaw;
    f32 move_speed;
    u8 reserved_13f0[0x0C];
    s32 ai_state;
    s32 sub_state;
    s32 slot_1404;
    s32 hit_flag;
    s32 timer;
    s32 slot_1410;
    s32 alerted_flag;
    s32 slot_1418;
    s32 anim_state;
    s32 slot_1420;
    s32 step_arg;
    s32 move_mode;
    u32 reserved_142c;
    MichActorAudioSlot audio_1430;
    u8 audio_1444[0x1C];
} MichActor;

typedef struct MichActorSpawnTable {
    s32 count;
    u32 entries_addr;
} MichActorSpawnTable;

typedef struct MichActorManager {
    u8 header_00[0x10];
    MichActor actors[6];
    s32 active_slots[7];
    u32 spawn_table_addr;
    u32 player_state_addr;
    u8 reserved_7a74[0x0C];
    s32 spawn_lock;
} MichActorManager;

STATIC_ASSERT(sizeof(MichActor) == 0x1460, "MichActor size mismatch");
STATIC_ASSERT(offsetof(MichActor, flags_d48) == 0xD48, "MichActor flags_d48 mismatch");
STATIC_ASSERT(offsetof(MichActor, meta_addr) == 0xDB0, "MichActor meta_addr mismatch");
STATIC_ASSERT(offsetof(MichActor, world_addr) == 0xDC8, "MichActor world_addr mismatch");
STATIC_ASSERT(offsetof(MichActor, render_f30) == 0xF30, "MichActor render_f30 mismatch");
STATIC_ASSERT(offsetof(MichActor, pos) == 0x1380, "MichActor pos mismatch");
STATIC_ASSERT(offsetof(MichActor, ground_y) == 0x13A8, "MichActor ground_y mismatch");
STATIC_ASSERT(offsetof(MichActor, target_pos) == 0x13D4, "MichActor target_pos mismatch");
STATIC_ASSERT(offsetof(MichActor, ai_state) == 0x13FC, "MichActor ai_state mismatch");
STATIC_ASSERT(offsetof(MichActor, audio_1430) == 0x1430, "MichActor audio_1430 mismatch");
STATIC_ASSERT(offsetof(MichActorManager, active_slots) == 0x7A50, "MichActorManager active_slots mismatch");
STATIC_ASSERT(offsetof(MichActorManager, spawn_table_addr) == 0x7A6C, "MichActorManager spawn_table_addr mismatch");
STATIC_ASSERT(offsetof(MichActorManager, spawn_lock) == 0x7A80, "MichActorManager spawn_lock mismatch");

#endif /* ACTOR_ENEMY_AI_H */
