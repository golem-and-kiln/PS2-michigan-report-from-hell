#ifndef RENDER_GS_SETUP_C_H
#define RENDER_GS_SETUP_C_H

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

#define GS_SETUP_C_GIF_PRIM_MASK      0xFC007FFFFFFFFFFFULL
#define GS_SETUP_C_GIF_PRIM_SHIFT     47U
#define GS_SETUP_C_PRIM_MODE_DEFAULT  0x25CULL
#define GS_SETUP_C_PRIM_MODE_SCAN     0x21CULL
#define GS_SETUP_C_PRIM_MODE_ALERT    0x24CULL
#define GS_SETUP_C_COORD_CENTER       32768.0f
#define GS_SETUP_C_F32_SIGN_BOUND     2147483648.0f
#define GS_SETUP_C_F32_U32_MAX_BOUND  4294967296.0f
#define GS_SETUP_C_U32_MSB_BIT        0x80000000U
#define GS_SETUP_C_GS_MAX_Z           0xFFFFFFFFU
#define GS_SETUP_C_DEG_TO_RAD         0.017453292f
#define GS_SETUP_C_TWO_PI_OVER_3      2.0943952f
#define GS_SETUP_C_FOUR_PI_OVER_3     4.1887903f
#define GS_SETUP_C_TILE_COUNT         25

typedef struct MichGsDisplayEntry {
    u8 prefix[0x130];
    u8 queue_130[0xED0];
} MichGsDisplayEntry;

typedef struct MichGsDisplayBufferList {
    MichGsDisplayEntry entries[2];
} MichGsDisplayBufferList;

typedef struct MichGsRingVertex {
    f32 s;
    f32 t;
    f32 q;
    u32 pad_0c;
    u32 rgba[4];
    u8 xyz_20[0x10];
} MichGsRingVertex;

typedef struct MichGsRingTile {
    MichGsRingVertex verts[4];
} MichGsRingTile;

typedef struct MichGsRingContext {
    u8 header_00[0x10];
    u64 giftag_10;
    u8 header_18[0x08];
    MichGsRingTile tiles[25];
} MichGsRingContext;

typedef struct MichGsHudSceneState {
    u8 reserved_00[0x77B0];
    MichGsRingContext ring_ctx[2];
    u8 sub_9d70[0x80];
    u8 sub_9df0[0xA48];
    f32 radius_a838;
    u8 reserved_a83c[0x18];
    s32 mode_a854;
    u8 reserved_a858[0x10];
    u32 alpha_a868;
    u8 reserved_a86c[0x6E];
    s16 dir_a8da;
    u8 reserved_a8dc[0x34];
    s32 viewport_y_a910;
} MichGsHudSceneState;

typedef struct MichGsTriContext {
    u8 header_00[0x30];
    u32 v0_rgba[4];
    u16 v0_x;
    u16 v0_pad_42;
    u16 v0_y;
    u16 v0_pad_46;
    u32 v0_z;
    u8 pad_4c[0x14];
    u32 v1_rgba[4];
    u16 v1_x;
    u16 v1_pad_72;
    u16 v1_y;
    u16 v1_pad_76;
    u32 v1_z;
    u8 pad_7c[0x14];
    u32 v2_rgba[4];
    u16 v2_x;
    u16 v2_pad_a2;
    u16 v2_y;
    u16 v2_pad_a6;
    u32 v2_z;
    u8 tail_ac[0x04];
} MichGsTriContext;

typedef struct MichGsTriSprite {
    MichGsTriContext contexts[2];
    f32 center_x;
    f32 center_y;
    u8 pad_168[0x08];
    f32 radius_x;
    f32 radius_y;
    u8 pad_178[0x08];
    f32 color[4];
} MichGsTriSprite;

STATIC_ASSERT(sizeof(MichGsDisplayEntry) == 0x1000, "MichGsDisplayEntry size mismatch");
STATIC_ASSERT(sizeof(MichGsRingVertex) == 0x30, "MichGsRingVertex size mismatch");
STATIC_ASSERT(sizeof(MichGsRingTile) == 0xC0, "MichGsRingTile size mismatch");
STATIC_ASSERT(sizeof(MichGsRingContext) == 0x12E0, "MichGsRingContext size mismatch");
STATIC_ASSERT(offsetof(MichGsHudSceneState, ring_ctx) == 0x77B0, "MichGsHudSceneState ring_ctx mismatch");
STATIC_ASSERT(offsetof(MichGsHudSceneState, sub_9d70) == 0x9D70, "MichGsHudSceneState sub_9d70 mismatch");
STATIC_ASSERT(offsetof(MichGsHudSceneState, sub_9df0) == 0x9DF0, "MichGsHudSceneState sub_9df0 mismatch");
STATIC_ASSERT(offsetof(MichGsHudSceneState, radius_a838) == 0xA838, "MichGsHudSceneState radius_a838 mismatch");
STATIC_ASSERT(offsetof(MichGsHudSceneState, mode_a854) == 0xA854, "MichGsHudSceneState mode_a854 mismatch");
STATIC_ASSERT(offsetof(MichGsHudSceneState, alpha_a868) == 0xA868, "MichGsHudSceneState alpha_a868 mismatch");
STATIC_ASSERT(offsetof(MichGsHudSceneState, dir_a8da) == 0xA8DA, "MichGsHudSceneState dir_a8da mismatch");
STATIC_ASSERT(offsetof(MichGsHudSceneState, viewport_y_a910) == 0xA910, "MichGsHudSceneState viewport_y_a910 mismatch");
STATIC_ASSERT(sizeof(MichGsTriContext) == 0xB0, "MichGsTriContext size mismatch");
STATIC_ASSERT(offsetof(MichGsTriSprite, center_x) == 0x160, "MichGsTriSprite center_x mismatch");
STATIC_ASSERT(offsetof(MichGsTriSprite, radius_x) == 0x170, "MichGsTriSprite radius_x mismatch");
STATIC_ASSERT(offsetof(MichGsTriSprite, color) == 0x180, "MichGsTriSprite color mismatch");

#endif /* RENDER_GS_SETUP_C_H */
