#ifndef RENDER_GS_SETUP_D_H
#define RENDER_GS_SETUP_D_H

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

#define GS_SETUP_D_FLAG_BIT5_SHIFT 5U

typedef struct MichGsCounterObj {
    u8 reserved_00[0x108];
    s32 count_a;
    s32 count_b;
    s32 count_c;
    u8 reserved_114[0x14];
    u8 enabled;
} MichGsCounterObj;

typedef struct MichGsFlagObj {
    u8 reserved_00[0xBC];
    u32 flags_bc;
} MichGsFlagObj;

typedef struct MichGsHudTarget {
    u8 reserved_00[0x7D0];
    u8 cond_flag_7d0;
    u8 reserved_7d1[0x28C3];
    f32 alpha_3094;
    u8 reserved_3098[0x20];
    s32 state_30b8;
    u8 reserved_30bc[0x54];
    s32 menu_state_3110;
    u8 reserved_3114[0x40];
    s32 talk_mode_3154;
    u8 reserved_3158[0x192];
    u8 visible_flag_32ea;
} MichGsHudTarget;

typedef struct MichGsSceneBuffer {
    u8 reserved_00[0xA834];
    f32 float_a834;
    f32 float_a838;
    s32 state_a83c;
    s32 sub_state_a840;
    u8 reserved_a844[0x90];
    s32 render_lock_a8d4;
} MichGsSceneBuffer;

STATIC_ASSERT(offsetof(MichGsCounterObj, count_a) == 0x108, "MichGsCounterObj count_a mismatch");
STATIC_ASSERT(offsetof(MichGsCounterObj, count_b) == 0x10C, "MichGsCounterObj count_b mismatch");
STATIC_ASSERT(offsetof(MichGsCounterObj, count_c) == 0x110, "MichGsCounterObj count_c mismatch");
STATIC_ASSERT(offsetof(MichGsCounterObj, enabled) == 0x128, "MichGsCounterObj enabled mismatch");
STATIC_ASSERT(offsetof(MichGsFlagObj, flags_bc) == 0xBC, "MichGsFlagObj flags_bc mismatch");
STATIC_ASSERT(offsetof(MichGsHudTarget, cond_flag_7d0) == 0x7D0, "MichGsHudTarget cond_flag_7d0 mismatch");
STATIC_ASSERT(offsetof(MichGsHudTarget, alpha_3094) == 0x3094, "MichGsHudTarget alpha_3094 mismatch");
STATIC_ASSERT(offsetof(MichGsHudTarget, state_30b8) == 0x30B8, "MichGsHudTarget state_30b8 mismatch");
STATIC_ASSERT(offsetof(MichGsHudTarget, menu_state_3110) == 0x3110, "MichGsHudTarget menu_state_3110 mismatch");
STATIC_ASSERT(offsetof(MichGsHudTarget, talk_mode_3154) == 0x3154, "MichGsHudTarget talk_mode_3154 mismatch");
STATIC_ASSERT(offsetof(MichGsHudTarget, visible_flag_32ea) == 0x32EA, "MichGsHudTarget visible_flag_32ea mismatch");
STATIC_ASSERT(offsetof(MichGsSceneBuffer, float_a834) == 0xA834, "MichGsSceneBuffer float_a834 mismatch");
STATIC_ASSERT(offsetof(MichGsSceneBuffer, float_a838) == 0xA838, "MichGsSceneBuffer float_a838 mismatch");
STATIC_ASSERT(offsetof(MichGsSceneBuffer, state_a83c) == 0xA83C, "MichGsSceneBuffer state_a83c mismatch");
STATIC_ASSERT(offsetof(MichGsSceneBuffer, sub_state_a840) == 0xA840, "MichGsSceneBuffer sub_state_a840 mismatch");
STATIC_ASSERT(offsetof(MichGsSceneBuffer, render_lock_a8d4) == 0xA8D4, "MichGsSceneBuffer render_lock_a8d4 mismatch");

#endif /* RENDER_GS_SETUP_D_H */
