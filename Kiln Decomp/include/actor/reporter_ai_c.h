#ifndef ACTOR_REPORTER_AI_C_H
#define ACTOR_REPORTER_AI_C_H

#include "common.h"
#include "types/all_types.h"

#ifdef __clang__
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif

#define REPC_PI 3.1415927f
#define REPC_TWO_PI 6.2831855f
#define REPC_AUDIO_RANGE_NEAR 100.0f
#define REPC_AUDIO_RANGE_FAR 1000.0f
#define REPC_REACH_RADIUS 50.0f
#define REPC_STOP_HIGH_RAD 3000.0f
#define REPC_STOP_MID_RAD 2000.0f
#define REPC_STOP_LOW_RAD 300.0f

#define REPC_TAG_KETUC 0x5554454B
#define REPC_TAG_AGOG  0x474F4741

#define REPC_FLAGS_MASK_CLEAR_TOP5 0x07FFFFFFU
#define REPC_AUDIO_SFX_GROUP 0x69
#define REPC_AUDIO_EVT_DONE 0x13F6
#define REPC_FLAG_TRIGGER_A 0x1F
#define REPC_FLAG_SCRIPT_64 0x64
#define REPC_FLAG_SCRIPT_65 0x65
#define REPC_FLAG_SCRIPT_66 0x66
#define REPC_FLAG_SCRIPT_15F 0x15F

/* Doubly-linked patrol waypoint node (20 bytes on PS2) */
typedef struct MichReporterCWaypoint {
    u32 next_ptr;       /* 0x00 */
    u32 prev_ptr;       /* 0x04 */
    f32 x;              /* 0x08 */
    f32 y;              /* 0x0C */
    f32 z;              /* 0x10 */
} MichReporterCWaypoint;
STATIC_ASSERT(sizeof(MichReporterCWaypoint) == 0x14, "MichReporterCWaypoint size");

/* Player slot pair table (+0x2520 of world ctx / +0xDB4 of actor) */
typedef struct MichReporterCPlayerTable {
    u32 p0;             /* 0x00 */
    u32 p1;             /* 0x04 */
    u32 p2;             /* 0x08 */
    u32 p3;             /* 0x0C */
} MichReporterCPlayerTable;
STATIC_ASSERT(sizeof(MichReporterCPlayerTable) == 0x10, "MichReporterCPlayerTable size");

/* Aux state (+0xDB0) */
typedef struct MichReporterCAux {
    u8 reserved_00[0x0C];
    s32 size_kind_0c;   /* 0x0C */
} MichReporterCAux;
STATIC_ASSERT(sizeof(MichReporterCAux) == 0x10, "MichReporterCAux size");

/* Render node returned by Render_UpdateHelper_034 */
typedef struct MichReporterCRenderNode {
    u8 reserved_00[0x70];
    f32 x_70;           /* 0x70 */
    f32 y_74;           /* 0x74 */
    f32 z_78;           /* 0x78 */
} MichReporterCRenderNode;
STATIC_ASSERT(sizeof(MichReporterCRenderNode) == 0x7C, "MichReporterCRenderNode size");

/* World context referenced by +0xDC8 */
typedef struct MichReporterCWorld {
    u8 reserved_00[0x2520];
    u32 players_ptr;    /* 0x2520 */
    u32 bitset_ptr;     /* 0x2524 */
    u8 reserved_2528[0x58];
    s32 state_2580;     /* 0x2580 */
    s32 state_2584;     /* 0x2584 */
} MichReporterCWorld;
STATIC_ASSERT(sizeof(MichReporterCWorld) == 0x2588, "MichReporterCWorld size");

/* Reporter actor body for Actor_TrigCalc_014 and Actor_TrigCalc_015 */
typedef struct MichReporterCActor {
    u8 anim_000[0xD20];
    u8 anim_d20[0x28];  /* 0x0D20..0x0D47 */
    u32 flags_d48;      /* 0x0D48 */
    u8 reserved_d4c[0x64];
    u32 aux_db0_ptr;    /* 0x0DB0 */
    u32 plist_db4_ptr;  /* 0x0DB4 */
    u32 target_db8;     /* 0x0DB8 */
    u32 render_dbc;     /* 0x0DBC */
    s32 cam_dc0;        /* 0x0DC0 */
    u32 wp_dc4_ptr;     /* 0x0DC4 */
    u32 world_dc8_ptr;  /* 0x0DC8 */
    u8 core_dcc[0x164]; /* 0x0DCC..0x0F2F */
    u8 render_f30[0x450];/* 0x0F30..0x137F */
    f32 pos_x;          /* 0x1380 */
    f32 pos_y;          /* 0x1384 */
    f32 pos_z;          /* 0x1388 */
    u8 reserved_138c[0x30];
    f32 target_vec_x;   /* 0x13BC */
    f32 target_vec_y;   /* 0x13C0 */
    f32 target_vec_z;   /* 0x13C4 */
    u8 reserved_13c8[0x1C];
    f32 yaw_13e4;       /* 0x13E4 */
    u32 pad_13e8;       /* 0x13E8 */
    f32 move_speed_13ec;/* 0x13EC */
    u8 reserved_13f0[0x0C];
    s32 state_13fc;     /* 0x13FC */
    s32 sub_phase_1400; /* 0x1400 */
    s32 sub_state_1404; /* 0x1404 */
    u32 pad_1408;       /* 0x1408 */
    s32 timer_140c;     /* 0x140C */
    u32 pad_1410;       /* 0x1410 */
    s32 alert_flag_1414;/* 0x1414 */
    u32 pad_1418;       /* 0x1418 */
    s32 anim_id_141c;   /* 0x141C */
    u8 reserved_1420[0x10];
    s32 sound_1430;     /* 0x1430 */
    s32 sound_1434;     /* 0x1434 */
} MichReporterCActor;
STATIC_ASSERT(sizeof(MichReporterCActor) == 0x1438, "MichReporterCActor size");

#endif /* ACTOR_REPORTER_AI_C_H */
