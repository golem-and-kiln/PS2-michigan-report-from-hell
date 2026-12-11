#ifndef ACTOR_COLLISION_STEP_C_H
#define ACTOR_COLLISION_STEP_C_H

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

#define ACTOR_GS_Q_ONE_BITS      0x3F800000U
#define ACTOR_GS_UV_COORD_MASK   0x3FFFU
#define ACTOR_GS_UV_CLEAR_U      0xFFFFFFFFFFFFC000ULL
#define ACTOR_GS_UV_CLEAR_V      0xFFFFFFFFC000FFFFULL
#define ACTOR_GS_PRIM_MODE_MAX   23U
#define ACTOR_GS_FLAG_AUTO_SIZE  0x00000001U

typedef struct MichGsVertXY {
    s32 x;
    s32 y;
} MichGsVertXY;

typedef struct MichGsVertUV {
    s32 u;
    s32 v;
} MichGsVertUV;

typedef struct MichGsPrimSubmit {
    u8 alt_pkt[2][0x20];
    u32 pkt_addr[2];
    u32 depth_z;
    s32 width;
    s32 height;
    s32 scale_pct;
    u32 flags;
    s32 center_x;
    s32 center_y;
    MichGsVertXY verts[4];
    MichGsVertUV uvs[4];
    u32 reserved_a4;
    s32 has_alt_pkt;
    s32 disp_slot;
    u8 colors[4][4];
    u32 prim_mode;
} MichGsPrimSubmit;

STATIC_ASSERT(sizeof(MichGsPrimSubmit) == 0xC4, "MichGsPrimSubmit size mismatch");
STATIC_ASSERT(offsetof(MichGsPrimSubmit, pkt_addr) == 0x40, "MichGsPrimSubmit pkt_addr mismatch");
STATIC_ASSERT(offsetof(MichGsPrimSubmit, depth_z) == 0x48, "MichGsPrimSubmit depth_z mismatch");
STATIC_ASSERT(offsetof(MichGsPrimSubmit, flags) == 0x58, "MichGsPrimSubmit flags mismatch");
STATIC_ASSERT(offsetof(MichGsPrimSubmit, verts) == 0x64, "MichGsPrimSubmit verts mismatch");
STATIC_ASSERT(offsetof(MichGsPrimSubmit, uvs) == 0x84, "MichGsPrimSubmit uvs mismatch");
STATIC_ASSERT(offsetof(MichGsPrimSubmit, has_alt_pkt) == 0xA8, "MichGsPrimSubmit has_alt_pkt mismatch");
STATIC_ASSERT(offsetof(MichGsPrimSubmit, colors) == 0xB0, "MichGsPrimSubmit colors mismatch");
STATIC_ASSERT(offsetof(MichGsPrimSubmit, prim_mode) == 0xC0, "MichGsPrimSubmit prim_mode mismatch");

#endif /* ACTOR_COLLISION_STEP_C_H */
