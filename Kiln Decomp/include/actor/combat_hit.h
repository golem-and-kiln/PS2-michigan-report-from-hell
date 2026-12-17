#ifndef ACTOR_COMBAT_HIT_H
#define ACTOR_COMBAT_HIT_H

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

#define ACTOR_HIT_PI                  3.1415927f
#define ACTOR_HIT_TWO_PI              6.2831855f
#define ACTOR_HIT_RAD_80_DEG          1.3962634015954636
#define ACTOR_HIT_RAD_20_DEG          0.3490658503988659
#define ACTOR_HIT_RAD_10_DEG          0.17453292519943295
#define ACTOR_HIT_RAD_1_DEG           0.017453292519943295

#define ACTOR_HIT_TAG_AGOG            0x474F4741LL
#define ACTOR_HIT_TAG_SHOA            0x414F4853LL
#define ACTOR_HIT_TAG_SEC             0x00434553LL
#define ACTOR_HIT_TAG_HITOC           0x000000434F544948LL
#define ACTOR_HIT_TAG_NECKM           0x0000004D4B43454ELL
#define ACTOR_HIT_TAG_RLEGB           0x0000004247454C52LL

#define ACTOR_HIT_FLAGS_D48_CLR_TOP5  0x07FFFFFFU
#define ACTOR_HIT_FLAGS_D48_TOP5_SH   27

typedef struct MichHitTaskCtx {
    u32 reserved_00;
    s32 actor_addr;
    s32 countdown;
} MichHitTaskCtx;

typedef struct MichHitMeta {
    u8 reserved_00[0x0C];
    s32 type_id;
} MichHitMeta;

typedef struct MichHitWorld {
    u8 reserved_00[0x2520];
    u32 anim_pair_addr;
    u32 bitset_addr;
    s32 slot_2528;
} MichHitWorld;

typedef struct MichHitModel {
    u8 reserved_00[0x70];
    f32 pos[3];
} MichHitModel;

typedef struct MichHitCurAnim {
    u8 reserved_00[0x2D8C];
    s16 input_mode_2d8c;
} MichHitCurAnim;

typedef struct MichHitVtableObj {
    u8 reserved_00[0x38];
    s32 now_pos_38;
} MichHitVtableObj;

typedef struct MichHitActor {
    u8 anim_prefix[0xD20];
    u8 anim_ctrl[0x28];
    u32 flags_d48;
    u8 reserved_d4c[0x64];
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
    u8 reserved_138c[0x58];
    f32 yaw;
    u32 reserved_13e8;
    f32 move_speed;
    u8 reserved_13f0[0x08];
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
    u8 reserved_1420[0x10];
    MichRectConfig audio_req;
    u8 reserved_1444[0x1C];
} MichHitActor;

STATIC_ASSERT(sizeof(MichHitActor) == 0x1460, "MichHitActor size mismatch");
STATIC_ASSERT(offsetof(MichHitActor, flags_d48) == 0xD48, "MichHitActor flags_d48 mismatch");
STATIC_ASSERT(offsetof(MichHitActor, meta_addr) == 0xDB0, "MichHitActor meta_addr mismatch");
STATIC_ASSERT(offsetof(MichHitActor, world_addr) == 0xDC8, "MichHitActor world_addr mismatch");
STATIC_ASSERT(offsetof(MichHitActor, pos) == 0x1380, "MichHitActor pos mismatch");
STATIC_ASSERT(offsetof(MichHitActor, target_dist) == 0x13F8, "MichHitActor target_dist mismatch");
STATIC_ASSERT(offsetof(MichHitActor, ai_state) == 0x13FC, "MichHitActor ai_state mismatch");
STATIC_ASSERT(offsetof(MichHitActor, audio_req) == 0x1430, "MichHitActor audio_req mismatch");

#endif /* ACTOR_COMBAT_HIT_H */
