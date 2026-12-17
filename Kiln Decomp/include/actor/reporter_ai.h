#ifndef ACTOR_REPORTER_AI_H
#define ACTOR_REPORTER_AI_H

#include "common.h"
#include "types/all_types.h"

#ifdef __clang__
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif

#define RAI_TWO_PI 6.2831855f
#define RAI_RAD_SCALE 0.9f
#define RAI_PROBE_EPS 0.1f
#define RAI_ANIM_ID_DEFAULT 0x23471120U
#define RAI_AUDIO_SFX_CLEAR 0x3B6
#define RAI_AUDIO_BG_PARAM 0xDA
#define RAI_AUDIO_VOL_MAX 0x2000
#define RAI_SPAWN_ROWS 8
#define RAI_SPAWN_COLS 10
#define RAI_MAX_SLOTS 6
#define RAI_PARTICLE_STRIDE_LARGE 0x200
#define RAI_PARTICLE_STRIDE_SMALL_A 0x100
#define RAI_PARTICLE_STRIDE_SMALL_B 0x110

/* Linked patrol waypoint node (20 bytes on PS2) */
typedef struct MichReporterWaypoint {
    u32 next_ptr;       /* 0x00 */
    u32 prev_ptr;       /* 0x04 */
    f32 x;              /* 0x08 */
    f32 y;              /* 0x0C */
    f32 z;              /* 0x10 */
} MichReporterWaypoint;
STATIC_ASSERT(sizeof(MichReporterWaypoint) == 0x14, "MichReporterWaypoint size");

/* 64-byte static spawn entry record */
typedef struct MichReporterSpawnEntry {
    u32 words[15];      /* 0x00..0x3B */
    u32 wp_ptr;         /* 0x3C */
} MichReporterSpawnEntry;
STATIC_ASSERT(sizeof(MichReporterSpawnEntry) == 0x40, "MichReporterSpawnEntry size");

/* 8-byte scene/stage spawn descriptor */
typedef struct MichReporterSceneSpawnList {
    s32 count;          /* 0x00 */
    u32 entries_ptr;    /* 0x04 */
} MichReporterSceneSpawnList;
STATIC_ASSERT(sizeof(MichReporterSceneSpawnList) == 0x08, "MichReporterSceneSpawnList size");

/* Small 32-byte element in Actor_GetOrSetField_013..015 / Actor_ProcessStep_015 */
typedef struct MichReporterTrailElem {
    u8 reserved_00[0x10];
    f32 scalar_10;      /* 0x10 */
    f32 scalar_14;      /* 0x14 */
    s32 blend_mode_18;    /* 0x18 */
    u8 reserved_1c[0x04];
} MichReporterTrailElem;
STATIC_ASSERT(sizeof(MichReporterTrailElem) == 0x20, "MichReporterTrailElem size");

/* Particle emitter / trail controller (Actor_ProcessStep_015..026) */
typedef struct MichReporterEmitter {
    u32 elem_buf_ptr;       /* 0x00 */
    u32 model_handle_ptr;   /* 0x04 */
    s32 elem_count;         /* 0x08 */
    s32 state_a_0c;         /* 0x0C */
    s32 task_a_10;          /* 0x10 */
    f32 zero_14;            /* 0x14 */
    u8 reserved_18[0x278];
    u32 buf_290_ptr;        /* 0x290 */
    s32 task_b_294;         /* 0x294 */
    s32 count_298;          /* 0x298 */
    s32 state_b_29c;        /* 0x29C */
    f32 vec_2a0[3];         /* 0x2A0..0x2A8 */
    u32 pad_2ac;            /* 0x2AC */
    f32 param_2b0;          /* 0x2B0 */
    f32 param_2b4;          /* 0x2B4 */
    s32 param_2b8;          /* 0x2B8 */
    u32 aux_2bc_ptr;        /* 0x2BC */
    u32 emit_b_timer_2c0;   /* 0x2C0 */
    u32 emit_b_mode_2c4;    /* 0x2C4 */
    f32 emit_b_alpha_2c8;   /* 0x2C8 */
    f32 emit_b_scale_2cc;   /* 0x2CC */
    u8 reserved_2d0[0x20];
    u32 buf_2f0_ptr;        /* 0x2F0 */
    s32 task_c_2f4;         /* 0x2F4 */
    s32 count_2f8;          /* 0x2F8 */
    s32 state_c_2fc;        /* 0x2FC */
    f32 vec_300[2][4];      /* 0x300..0x31F */
    u32 emit_a_timer_320;   /* 0x320 */
    u32 emit_a_mode_324;    /* 0x324 */
    f32 emit_a_scale_328;   /* 0x328 */
    u8 reserved_32c[0x08];
    u32 emit_a_sub_timer_334; /* 0x334 */
    u32 emit_a_sub_state_338; /* 0x338 */
    u32 emit_a_active_33c;  /* 0x33C */
    u8 reserved_340[0x08];
    u32 emit_b_active_348;  /* 0x348 */
    u32 sub_34c_ptr;        /* 0x34C */
    u32 big_350_ptr;        /* 0x350 */
    u8 reserved_354[0x14];
    u32 sub_368_ptr;        /* 0x368 */
    u32 big_36c_ptr;        /* 0x36C */
    u8 reserved_370[0x20];
    f32 color_390[3];       /* 0x390..0x398 */
    u8 reserved_39c[0x14];
    f32 color_3b0[3];       /* 0x3B0..0x3B8 */
    u8 reserved_3bc[0x14];
    f32 color_3d0[3];       /* 0x3D0..0x3D8 */
    u8 reserved_3dc[0x14];
    f32 color_3f0[3];       /* 0x3F0..0x3F8 */
} MichReporterEmitter;
STATIC_ASSERT(sizeof(MichReporterEmitter) == 0x3FC, "MichReporterEmitter size");

/* 256-byte particle entry for Actor_ProcessStep_021 */
typedef struct MichReporterSparkSlotA {
    MichVec4 vec0;          /* 0x00 */
    MichVec4 vec1;          /* 0x10 */
    MichVec4 col[4];        /* 0x20..0x5F */
    u8 quad_60[0x80];       /* 0x60..0xDF */
    f32 rand_0;             /* 0xE0 */
    f32 rand_1;             /* 0xE4 */
    f32 rand_2;             /* 0xE8 */
    f32 rand_3;             /* 0xEC */
    f32 rand_4;             /* 0xF0 */
    u32 pad_f4;             /* 0xF4 */
    s32 group_idx;          /* 0xF8 */
    s32 active_fc;          /* 0xFC */
} MichReporterSparkSlotA;
STATIC_ASSERT(sizeof(MichReporterSparkSlotA) == 0x100, "MichReporterSparkSlotA size");

/* 272-byte particle entry for Actor_ProcessStep_025 */
typedef struct MichReporterSparkSlotB {
    MichVec4 vec0;          /* 0x00 */
    MichVec4 vec1;          /* 0x10 */
    MichVec4 vec2;          /* 0x20 (x=0, y=ang, z=0, w=1) */
    MichVec4 col[4];        /* 0x30..0x6F */
    u8 quad_70[0x80];       /* 0x70..0xEF */
    f32 rand_0;             /* 0xF0 */
    f32 rand_1;             /* 0xF4 */
    f32 rand_2;             /* 0xF8 */
    f32 rand_3;             /* 0xFC */
    f32 angle_100;          /* 0x100 */
    s32 active_104;         /* 0x104 */
    u8 reserved_108[0x08];
} MichReporterSparkSlotB;
STATIC_ASSERT(sizeof(MichReporterSparkSlotB) == 0x110, "MichReporterSparkSlotB size");

/* Tree node traversed recursively by Actor_ProcessStep_017/018 */
typedef struct MichReporterModelNode {
    u8 reserved_00[0x0A];
    u16 child_count;        /* 0x0A */
    u8 reserved_0c[0x444];
    u32 children_ptr[1];    /* 0x450 */
} MichReporterModelNode;

/* Reporter sub-state (+0xD20 of actor slot body) */
typedef struct MichReporterSubState {
    u8 reserved_00[0x28];
    u32 flags_28;           /* 0x28 */
    u32 pad_2c;             /* 0x2C */
    f32 radius_30;          /* 0x30 */
    f32 height_34;          /* 0x34 */
    f32 depth_38;           /* 0x38 */
} MichReporterSubState;
STATIC_ASSERT(sizeof(MichReporterSubState) == 0x3C, "MichReporterSubState size");

/* Reporter aux-state (+0xDB0 of actor slot body) */
typedef struct MichReporterAuxState {
    u8 reserved_00[0x0C];
    s32 size_kind_0c;       /* 0x0C */
    u8 reserved_10[0x28];
    s32 active_flag_38;     /* 0x38 */
} MichReporterAuxState;
STATIC_ASSERT(sizeof(MichReporterAuxState) == 0x3C, "MichReporterAuxState size");

/* World context passed to Actor_ProcessStep_027 */
typedef struct MichReporterWorldCtx {
    u32 world_root_000;     /* 0x0000 */
    u8 reserved_004[0x2518];
    u32 world_sub_251c;     /* 0x251C */
    u32 player_pair_ptr;    /* 0x2520 */
    s32 audio_handle_2524;  /* 0x2524 */
    u8 reserved_2528[0x58];
    s32 state_2580;         /* 0x2580 */
    s32 state_2584;         /* 0x2584 */
} MichReporterWorldCtx;
STATIC_ASSERT(sizeof(MichReporterWorldCtx) == 0x2588, "MichReporterWorldCtx size");

/* 0x1460-byte reporter slot wrapper */
typedef struct MichReporterSlot {
    u8 body[0x1460];        /* 0x0000..0x145F */
} MichReporterSlot;
STATIC_ASSERT(sizeof(MichReporterSlot) == 0x1460, "MichReporterSlot size");

/* Top-level reporter AI manager (Actor_ProcessStep_027..032) */
typedef struct MichReporterManager {
    u32 world_sub_000;      /* 0x0000 */
    u8 reserved_004[0x0C];
    MichReporterSlot slots[RAI_MAX_SLOTS]; /* 0x0010..0x7A4F */
    s32 slot_active[RAI_MAX_SLOTS];        /* 0x7A50..0x7A67 */
    u32 world_root_7a68;    /* 0x7A68 */
    u32 spawn_list_ptr;     /* 0x7A6C */
    u32 world_ctx_ptr;      /* 0x7A70 */
    s32 param_7a74;         /* 0x7A74 */
    s32 param_7a78;         /* 0x7A78 */
    s32 param_7a7c;         /* 0x7A7C */
    s32 active_flag_7a80;   /* 0x7A80 */
    MichRectConfig rect_7a84; /* 0x7A84..0x7A97 */
    u32 player_pair_7a98;   /* 0x7A98 */
    u8 reserved_7a9c[0x08];
    u8 shared_7aa4[4];      /* 0x7AA4 */
} MichReporterManager;
STATIC_ASSERT(sizeof(MichReporterManager) == 0x7AA8, "MichReporterManager size");

#endif /* ACTOR_REPORTER_AI_H */
