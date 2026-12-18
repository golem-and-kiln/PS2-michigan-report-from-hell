#ifndef ACTOR_ACTOR_CORE_C_H
#define ACTOR_ACTOR_CORE_C_H

#include "common.h"
#include "types/all_types.h"

#define ACTOR_C_CAM_TAG_A    0x41
#define ACTOR_C_CAM_TAG_AGOG 0x474F4741
#define ACTOR_C_COL_MASK     0x07FFFFFFU

#define ACTOR_C_SFX_BANK_A   0x5B
#define ACTOR_C_SFX_BANK_B   0x73

typedef struct MichActorCoreCInfo {
    u8 prefix_00[0x0C];
    s32 idx_0c;
    s32 mode_10;
} MichActorCoreCInfo;

typedef struct MichActorCoreCTargetLink {
    u32 reserved_00;
    s32 target_04;
} MichActorCoreCTargetLink;

typedef struct MichActorCoreCCtrl {
    u8 prefix_00[0x2520];
    s32 target_link_2520;
    s32 event_host_2524;
    u8 mid_2528[0x08];
    s32 se_bank_id_2530;
    u8 mid_2534[0x4C];
    s32 stage_id_2580;
    s32 scene_id_2584;
} MichActorCoreCCtrl;

typedef struct MichActorCoreCSound {
    s32 id_00;
    s32 state_04;
    u8 payload_08[0x48];
} MichActorCoreCSound;

typedef struct MichActorCoreCUnit {
    u8 prefix_00[0xD20];
    u8 col_d20[0x28];
    u32 col_flags_d48;
    u8 mid_d4c[0x64];
    s32 info_db0;
    u8 mid_db4[0x04];
    s32 target_db8;
    s32 render_dbc;
    s32 cam_dc0;
    u32 reserved_dc4;
    s32 ctrl_dc8;
    u8 shadow_dcc[0x164];
    u8 pad_f30[0x450];
    f32 pos_1380[3];
    f32 alt_pos_138c[3];
    u8 mid_1398[0x18];
    f32 vel_13b0[3];
    u8 mid_13bc[0x28];
    f32 yaw_13e4;
    u32 reserved_13e8;
    f32 move_speed_13ec;
    f32 vel_y_13f0;
    u32 reserved_13f4;
    f32 dist_13f8;
    s32 state_13fc;
    s32 sub_state_1400;
    u32 reserved_1404[2];
    s32 timer_140c;
    u32 reserved_1410[2];
    s32 hit_count_1418;
    s32 anim_id_141c;
    s32 step_count_1420;
    u32 reserved_1424[3];
    MichActorCoreCSound sound_1430;
} MichActorCoreCUnit;

STATIC_ASSERT(offsetof(MichActorCoreCUnit, col_flags_d48) == 0xD48, "MichActorCoreCUnit col_flags_d48 mismatch");
STATIC_ASSERT(offsetof(MichActorCoreCUnit, pos_1380) == 0x1380, "MichActorCoreCUnit pos_1380 mismatch");
STATIC_ASSERT(offsetof(MichActorCoreCUnit, state_13fc) == 0x13FC, "MichActorCoreCUnit state_13fc mismatch");
STATIC_ASSERT(offsetof(MichActorCoreCUnit, sound_1430) == 0x1430, "MichActorCoreCUnit sound_1430 mismatch");

#endif /* ACTOR_ACTOR_CORE_C_H */
