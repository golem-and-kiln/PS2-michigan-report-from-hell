#ifndef MENU_RESULTS_HUD_H
#define MENU_RESULTS_HUD_H

#include <string.h>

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

#define MENU_HUD_BONE_MZL           0x4C5A4D
#define MENU_HUD_FLAG_ACTIVE        0x00000001U
#define MENU_HUD_FLAG_BIT1          0x00000002U
#define MENU_HUD_FLAG_BIT3          0x00000008U
#define MENU_HUD_FLAG_BIT5          0x00000020U
#define MENU_HUD_FLAG_BIT6          0x00000040U
#define MENU_HUD_FLAG_BIT10         0x00000400U
#define MENU_HUD_FLAG_BIT11         0x00000800U
#define MENU_HUD_FLAG_BIT12         0x00001000U
#define MENU_HUD_FLAG_BIT13         0x00002000U
#define MENU_HUD_FLAG_BIT14         0x00004000U
#define MENU_HUD_FLAG_BIT15         0x00008000U
#define MENU_HUD_FLAG_EXIT_REQ      0x80000000U
#define MENU_HUD_SUB30_ACTIVE_BIT   0x08000000U
#define MENU_HUD_SUB30_ACTIVE_MASK  0x07FFFFFFU

typedef struct MichResultsGridEntry {
    s16 active;
    s8 tag;
    s8 pad;
} MichResultsGridEntry;

typedef struct MichResultsSub30 {
    u8 prefix[0x28];
    u32 flags_28;
} MichResultsSub30;

typedef struct MichResultsPoseData {
    u8 prefix[0x70];
    f32 pos_x;
    f32 pos_y;
    f32 pos_z;
} MichResultsPoseData;

typedef struct MichResultsActorObj {
    u8 prefix_00[0x04];
    s32 sub_obj_addr;
    u8 gap_08[0x28];
    s32 sub_30_addr;
    u8 gap_34[0x14];
    u8 grid_cols;
    u8 grid_rows;
    u8 gap_4a[0x0A];
    s32 grid_entries_addr;
    u8 gap_58[0x17];
    s8 anim_tag;
    s8 height_grade;
    u8 gap_71[0x05];
    s16 timer_76;
    s16 state_val_78;
    u8 gap_7a[0x42];
    u32 flags_bc;
    u32 gap_c0;
    s32 counter_c4;
} MichResultsActorObj;

typedef struct MichResultsSceneState {
    u8 prefix[0x2520];
    s32 obj_bank_addr;
    u8 gap_2524[0x5C];
    s32 action_flag_2580;
    s32 action_kind_2584;
} MichResultsSceneState;

typedef struct MichResultsVec3 {
    f32 x;
    f32 y;
    f32 z;
} MichResultsVec3;

STATIC_ASSERT(sizeof(MichResultsGridEntry) == 0x04, "MichResultsGridEntry size mismatch");
STATIC_ASSERT(offsetof(MichResultsSub30, flags_28) == 0x28, "MichResultsSub30 flags_28 mismatch");
STATIC_ASSERT(offsetof(MichResultsPoseData, pos_x) == 0x70, "MichResultsPoseData pos_x mismatch");
STATIC_ASSERT(offsetof(MichResultsPoseData, pos_z) == 0x78, "MichResultsPoseData pos_z mismatch");
STATIC_ASSERT(offsetof(MichResultsActorObj, sub_obj_addr) == 0x04, "MichResultsActorObj sub_obj_addr mismatch");
STATIC_ASSERT(offsetof(MichResultsActorObj, sub_30_addr) == 0x30, "MichResultsActorObj sub_30_addr mismatch");
STATIC_ASSERT(offsetof(MichResultsActorObj, grid_cols) == 0x48, "MichResultsActorObj grid_cols mismatch");
STATIC_ASSERT(offsetof(MichResultsActorObj, grid_entries_addr) == 0x54, "MichResultsActorObj grid_entries_addr mismatch");
STATIC_ASSERT(offsetof(MichResultsActorObj, anim_tag) == 0x6F, "MichResultsActorObj anim_tag mismatch");
STATIC_ASSERT(offsetof(MichResultsActorObj, timer_76) == 0x76, "MichResultsActorObj timer_76 mismatch");
STATIC_ASSERT(offsetof(MichResultsActorObj, state_val_78) == 0x78, "MichResultsActorObj state_val_78 mismatch");
STATIC_ASSERT(offsetof(MichResultsActorObj, flags_bc) == 0xBC, "MichResultsActorObj flags_bc mismatch");
STATIC_ASSERT(offsetof(MichResultsActorObj, counter_c4) == 0xC4, "MichResultsActorObj counter_c4 mismatch");
STATIC_ASSERT(offsetof(MichResultsSceneState, obj_bank_addr) == 0x2520, "MichResultsSceneState obj_bank_addr mismatch");
STATIC_ASSERT(offsetof(MichResultsSceneState, action_flag_2580) == 0x2580, "MichResultsSceneState action_flag_2580 mismatch");
STATIC_ASSERT(offsetof(MichResultsSceneState, action_kind_2584) == 0x2584, "MichResultsSceneState action_kind_2584 mismatch");

static inline void *results_unpack_addr(s32 addr_val) {
    void *ptr = NULL;
    uintptr_t raw = (uintptr_t)(u32)addr_val;
    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static inline s32 results_pack_addr(const void *ptr) {
    uintptr_t raw = 0;
    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)(u32)raw;
}

static inline void results_flush_cache(s32 mode) {
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
    FlushCache(mode);
#ifdef __clang__
#pragma clang diagnostic pop
#endif
}

#endif /* MENU_RESULTS_HUD_H */
