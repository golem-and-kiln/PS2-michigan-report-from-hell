#ifndef ACTOR_COLLISION_STEP_H
#define ACTOR_COLLISION_STEP_H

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

#define ACTOR_COL_PI                  3.1415927f
#define ACTOR_COL_TWO_PI              6.2831855f
#define ACTOR_COL_MIN_MOVE_DIST       0.022222223f

#define ACTOR_COL_TAG_AGOG            0x474F4741LL
#define ACTOR_COL_TAG_MIKEOYA         0x0041594F454B494DLL
#define ACTOR_COL_TAG_AGOUF           0x00000046554F4741LL
#define ACTOR_COL_TAG_AGOUB           0x00000042554F4741LL
#define ACTOR_COL_TAG_ARMD            0x00000000444D5241LL
#define ACTOR_COL_TAG_LLEGC           0x0000004347454C4CLL
#define ACTOR_COL_TAG_RLEGF           0x0000004647454C52LL

#define ACTOR_COL_FLAGS_D48_CLR_TOP5  0x07FFFFFFU
#define ACTOR_COL_FLAGS_D48_TOP5_SH   27
#define ACTOR_COL_HIT_SURF_SHIFT      3
#define ACTOR_COL_HIT_SURF_MASK       0xFFFFU
#define ACTOR_COL_HIT_SURF_WATER      0x84U
#define ACTOR_COL_VTABLE_MASK         0xFFFFFE7FU
#define ACTOR_COL_VTABLE_FLAG_BIT8    0x00000100U

typedef struct MichColTaskCtx {
    u32 reserved_00;
    s32 actor_addr;
} MichColTaskCtx;

typedef struct MichColMeta {
    u8 reserved_00[0x0C];
    s32 type_id;
} MichColMeta;

typedef struct MichColWorld {
    u8 reserved_00[0x2520];
    u32 anim_pair_addr;
    u32 bitset_addr;
} MichColWorld;

typedef struct MichColModel {
    u8 reserved_00[0x70];
    f32 pos[3];
} MichColModel;

typedef struct MichColHitInfo {
    u8 reserved_00[0x28];
    u32 flags_28;
    u16 tag_2c;
    u16 pad_2e;
} MichColHitInfo;

typedef struct MichColVtableObj {
    u8 reserved_00[0xBC];
    u32 flags_bc;
} MichColVtableObj;

typedef struct MichColTargetObj {
    u8 reserved_00[0x313C];
    s32 interact_flag_313c;
} MichColTargetObj;

typedef struct MichColActor {
    u8 anim_prefix[0xD20];
    u8 anim_ctrl[0x28];
    u32 flags_d48;
    s16 anim_blend_d4c;
    u16 pad_d4e;
    f32 scale_d50[3];
    u8 reserved_d5c[0x54];
    u32 meta_addr;
    u32 target_slots_addr;
    u32 cur_anim_addr;
    u32 world_sub_dbc;
    u32 model_addr;
    s32 pad_dc4;
    u32 world_addr;
    u8 shadow_dcc[0x164];
    u8 render_f30[0x450];
    f32 pos[3];
    f32 prev_pos[3];
    f32 vel[3];
    u32 reserved_13a4;
    f32 base_y;
    u8 reserved_13ac[0x1C];
    f32 goal_pos[3];
    u8 reserved_13d4[0x10];
    f32 yaw;
    u32 reserved_13e8;
    f32 move_speed;
    f32 turn_rate;
    u32 reserved_13f4;
    f32 target_dist;
    s32 ai_state;
    s32 sub_state;
    s32 slot_1404;
    s32 slot_1408;
    s32 timer;
    u32 reserved_1410;
    s32 alerted_flag;
    s32 slot_1418;
    s32 anim_state;
    s32 slot_1420;
    u8 reserved_1424[0x08];
    u8 col_hit_142c;
    u8 reserved_142d[0x03];
    MichRectConfig audio_req;
    MichRectConfig audio_req2;
    u8 reserved_1458[0x08];
} MichColActor;

STATIC_ASSERT(sizeof(MichColActor) == 0x1460, "MichColActor size mismatch");
STATIC_ASSERT(offsetof(MichColActor, flags_d48) == 0xD48, "MichColActor flags_d48 mismatch");
STATIC_ASSERT(offsetof(MichColActor, anim_blend_d4c) == 0xD4C, "MichColActor anim_blend_d4c mismatch");
STATIC_ASSERT(offsetof(MichColActor, scale_d50) == 0xD50, "MichColActor scale_d50 mismatch");
STATIC_ASSERT(offsetof(MichColActor, meta_addr) == 0xDB0, "MichColActor meta_addr mismatch");
STATIC_ASSERT(offsetof(MichColActor, world_addr) == 0xDC8, "MichColActor world_addr mismatch");
STATIC_ASSERT(offsetof(MichColActor, pos) == 0x1380, "MichColActor pos mismatch");
STATIC_ASSERT(offsetof(MichColActor, vel) == 0x1398, "MichColActor vel mismatch");
STATIC_ASSERT(offsetof(MichColActor, base_y) == 0x13A8, "MichColActor base_y mismatch");
STATIC_ASSERT(offsetof(MichColActor, goal_pos) == 0x13C8, "MichColActor goal_pos mismatch");
STATIC_ASSERT(offsetof(MichColActor, turn_rate) == 0x13F0, "MichColActor turn_rate mismatch");
STATIC_ASSERT(offsetof(MichColActor, ai_state) == 0x13FC, "MichColActor ai_state mismatch");
STATIC_ASSERT(offsetof(MichColActor, col_hit_142c) == 0x142C, "MichColActor col_hit_142c mismatch");
STATIC_ASSERT(offsetof(MichColActor, audio_req) == 0x1430, "MichColActor audio_req mismatch");
STATIC_ASSERT(offsetof(MichColActor, audio_req2) == 0x1444, "MichColActor audio_req2 mismatch");

#endif /* ACTOR_COLLISION_STEP_H */
