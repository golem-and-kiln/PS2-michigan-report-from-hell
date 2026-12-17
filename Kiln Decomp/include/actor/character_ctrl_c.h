#ifndef ACTOR_CHARACTER_CTRL_C_H
#define ACTOR_CHARACTER_CTRL_C_H

#include "common.h"
#include "types/math.h"

#define CHAR_CTRL_C_PI            3.1415927f
#define CHAR_CTRL_C_HALF_PI       1.5707964f
#define CHAR_CTRL_C_TWO_PI        6.2831855f
#define CHAR_CTRL_C_TURN_EPS_RAD  0.01745329238474369
#define CHAR_CTRL_C_PITCH_SCALE   0.34906584f
#define CHAR_CTRL_C_YAW_SCALE     0.52359879f

typedef struct MichCharCPadOverlay {
    u8 reserved_00[0x132];
    u16 edge_132;
} MichCharCPadOverlay;

STATIC_ASSERT(offsetof(MichCharCPadOverlay, edge_132) == 0x132, "MichCharCPadOverlay edge_132");

typedef struct MichCharCSprite {
    u8 reserved_00[0x48];
    s32 tag_48;
    u8 reserved_4c[0x08];
    s32 draw_priority_54;
    u32 flags_58;
    s32 x_5c;
    s32 y_60;
    u8 reserved_64[0x20];
    s32 uv_pair_84[8];
    u8 reserved_a4[0x08];
    s32 alpha_ac;
    u8 color_bytes_b0[16];
} MichCharCSprite;

STATIC_ASSERT(offsetof(MichCharCSprite, tag_48) == 0x48, "MichCharCSprite tag_48");
STATIC_ASSERT(offsetof(MichCharCSprite, draw_priority_54) == 0x54, "MichCharCSprite draw_priority_54");
STATIC_ASSERT(offsetof(MichCharCSprite, flags_58) == 0x58, "MichCharCSprite flags_58");
STATIC_ASSERT(offsetof(MichCharCSprite, x_5c) == 0x5C, "MichCharCSprite x_5c");
STATIC_ASSERT(offsetof(MichCharCSprite, y_60) == 0x60, "MichCharCSprite y_60");
STATIC_ASSERT(offsetof(MichCharCSprite, uv_pair_84) == 0x84, "MichCharCSprite uv_pair_84");
STATIC_ASSERT(offsetof(MichCharCSprite, alpha_ac) == 0xAC, "MichCharCSprite alpha_ac");
STATIC_ASSERT(offsetof(MichCharCSprite, color_bytes_b0) == 0xB0, "MichCharCSprite color_bytes_b0");

typedef struct MichCharCActorFlagObj {
    u8 reserved_00[0xBC];
    u32 flags_bc;
} MichCharCActorFlagObj;

STATIC_ASSERT(offsetof(MichCharCActorFlagObj, flags_bc) == 0xBC, "MichCharCActorFlagObj flags_bc");

typedef struct MichCharCActorTable {
    s32 target_00;
    s32 target_04;
} MichCharCActorTable;

STATIC_ASSERT(offsetof(MichCharCActorTable, target_04) == 0x04, "MichCharCActorTable target_04");

typedef struct MichCharCCtrlBlock {
    u8 reserved_00[0x2520];
    s32 actor_table_2520;
    s32 bitset_2524;
    u8 reserved_2528[0x58];
    s32 stage_id_2580;
    s32 scene_id_2584;
} MichCharCCtrlBlock;

STATIC_ASSERT(offsetof(MichCharCCtrlBlock, actor_table_2520) == 0x2520, "MichCharCCtrlBlock actor_table_2520");
STATIC_ASSERT(offsetof(MichCharCCtrlBlock, bitset_2524) == 0x2524, "MichCharCCtrlBlock bitset_2524");
STATIC_ASSERT(offsetof(MichCharCCtrlBlock, stage_id_2580) == 0x2580, "MichCharCCtrlBlock stage_id_2580");
STATIC_ASSERT(offsetof(MichCharCCtrlBlock, scene_id_2584) == 0x2584, "MichCharCCtrlBlock scene_id_2584");

typedef struct MichCharCPlayerOwner {
    u8 reserved_00[0xD50];
    u8 sound_d50[0x38];
    s32 aim_pitch_d88;
    f32 yaw_d8c;
    u8 reserved_d90[0x2290];
    f32 yaw_3020;
    s32 cam_saved_pitch_3024;
    u8 reserved_3028[0x0C];
    s32 cam_state_3034;
    s32 cam_yaw_delta_3038;
    s32 cam_pitch_303c;
    f32 cam_roll_3040;
    u8 reserved_3044[0x74];
    s32 state_30b8;
    u8 reserved_30bc[0x28];
    s32 cam_lock_30e4;
    u8 reserved_30e8[0x204];
    s32 ctrl_32ec;
} MichCharCPlayerOwner;

STATIC_ASSERT(offsetof(MichCharCPlayerOwner, sound_d50) == 0xD50, "MichCharCPlayerOwner sound_d50");
STATIC_ASSERT(offsetof(MichCharCPlayerOwner, aim_pitch_d88) == 0xD88, "MichCharCPlayerOwner aim_pitch_d88");
STATIC_ASSERT(offsetof(MichCharCPlayerOwner, yaw_d8c) == 0xD8C, "MichCharCPlayerOwner yaw_d8c");
STATIC_ASSERT(offsetof(MichCharCPlayerOwner, yaw_3020) == 0x3020, "MichCharCPlayerOwner yaw_3020");
STATIC_ASSERT(offsetof(MichCharCPlayerOwner, cam_saved_pitch_3024) == 0x3024, "MichCharCPlayerOwner cam_saved_pitch_3024");
STATIC_ASSERT(offsetof(MichCharCPlayerOwner, cam_state_3034) == 0x3034, "MichCharCPlayerOwner cam_state_3034");
STATIC_ASSERT(offsetof(MichCharCPlayerOwner, cam_yaw_delta_3038) == 0x3038, "MichCharCPlayerOwner cam_yaw_delta_3038");
STATIC_ASSERT(offsetof(MichCharCPlayerOwner, cam_pitch_303c) == 0x303C, "MichCharCPlayerOwner cam_pitch_303c");
STATIC_ASSERT(offsetof(MichCharCPlayerOwner, cam_roll_3040) == 0x3040, "MichCharCPlayerOwner cam_roll_3040");
STATIC_ASSERT(offsetof(MichCharCPlayerOwner, state_30b8) == 0x30B8, "MichCharCPlayerOwner state_30b8");
STATIC_ASSERT(offsetof(MichCharCPlayerOwner, cam_lock_30e4) == 0x30E4, "MichCharCPlayerOwner cam_lock_30e4");
STATIC_ASSERT(offsetof(MichCharCPlayerOwner, ctrl_32ec) == 0x32EC, "MichCharCPlayerOwner ctrl_32ec");

typedef struct MichCharCDrone {
    u8 active_00;
    u8 attack_trigger_01;
    u8 pad_02[2];
    s32 state_04;
    s32 pad_08;
    s32 player_ptr_0c;
    s32 sub_ptr_10;
    s32 pad_14;
    s32 model_ptr_18;
    s32 cam_ptr_1c;
    s32 pad_20;
    s32 ctrl_ptr_24;
    s32 mode_28;
    s32 sound_variant_2c;
    s32 timer_30;
    s32 ready_flag_34;
    s32 voice_id_38;
    u8 reserved_3c[0x08];
    u8 phase_44;
    u8 pad_45[11];
    MichVec3 pos_50;
    u8 reserved_5c[0x14];
    MichVec3 cam_pos_70;
    u8 reserved_7c[0x14];
    MichVec3 rot_90;
    u8 reserved_9c[0x54];
    MichVec3 anchor_f0;
    u8 reserved_fc[0x54];
    MichVec3 offset_a_150;
    u8 pad_15c[4];
    MichVec3 offset_b_160;
    u8 pad_16c[4];
    MichVec3 offset_c_170;
    u8 pad_17c[4];
    MichVec3 offset_d_180;
    u8 pad_18c[4];
    MichVec3 offset_e_190;
    u8 pad_19c[4];
    MichVec3 offset_f_1a0;
    u8 pad_1ac[4];
    MichVec3 eye_offset_1b0;
} MichCharCDrone;

STATIC_ASSERT(offsetof(MichCharCDrone, state_04) == 0x04, "MichCharCDrone state_04");
STATIC_ASSERT(offsetof(MichCharCDrone, player_ptr_0c) == 0x0C, "MichCharCDrone player_ptr_0c");
STATIC_ASSERT(offsetof(MichCharCDrone, sub_ptr_10) == 0x10, "MichCharCDrone sub_ptr_10");
STATIC_ASSERT(offsetof(MichCharCDrone, model_ptr_18) == 0x18, "MichCharCDrone model_ptr_18");
STATIC_ASSERT(offsetof(MichCharCDrone, cam_ptr_1c) == 0x1C, "MichCharCDrone cam_ptr_1c");
STATIC_ASSERT(offsetof(MichCharCDrone, ctrl_ptr_24) == 0x24, "MichCharCDrone ctrl_ptr_24");
STATIC_ASSERT(offsetof(MichCharCDrone, mode_28) == 0x28, "MichCharCDrone mode_28");
STATIC_ASSERT(offsetof(MichCharCDrone, sound_variant_2c) == 0x2C, "MichCharCDrone sound_variant_2c");
STATIC_ASSERT(offsetof(MichCharCDrone, timer_30) == 0x30, "MichCharCDrone timer_30");
STATIC_ASSERT(offsetof(MichCharCDrone, ready_flag_34) == 0x34, "MichCharCDrone ready_flag_34");
STATIC_ASSERT(offsetof(MichCharCDrone, voice_id_38) == 0x38, "MichCharCDrone voice_id_38");
STATIC_ASSERT(offsetof(MichCharCDrone, phase_44) == 0x44, "MichCharCDrone phase_44");
STATIC_ASSERT(offsetof(MichCharCDrone, pos_50) == 0x50, "MichCharCDrone pos_50");
STATIC_ASSERT(offsetof(MichCharCDrone, cam_pos_70) == 0x70, "MichCharCDrone cam_pos_70");
STATIC_ASSERT(offsetof(MichCharCDrone, rot_90) == 0x90, "MichCharCDrone rot_90");
STATIC_ASSERT(offsetof(MichCharCDrone, anchor_f0) == 0xF0, "MichCharCDrone anchor_f0");
STATIC_ASSERT(offsetof(MichCharCDrone, offset_a_150) == 0x150, "MichCharCDrone offset_a_150");
STATIC_ASSERT(offsetof(MichCharCDrone, offset_b_160) == 0x160, "MichCharCDrone offset_b_160");
STATIC_ASSERT(offsetof(MichCharCDrone, offset_c_170) == 0x170, "MichCharCDrone offset_c_170");
STATIC_ASSERT(offsetof(MichCharCDrone, offset_d_180) == 0x180, "MichCharCDrone offset_d_180");
STATIC_ASSERT(offsetof(MichCharCDrone, offset_e_190) == 0x190, "MichCharCDrone offset_e_190");
STATIC_ASSERT(offsetof(MichCharCDrone, offset_f_1a0) == 0x1A0, "MichCharCDrone offset_f_1a0");
STATIC_ASSERT(offsetof(MichCharCDrone, eye_offset_1b0) == 0x1B0, "MichCharCDrone eye_offset_1b0");

typedef struct MichCharCDelayObj {
    u8 reserved_00[0x9C0];
    s32 count_9c0;
} MichCharCDelayObj;

STATIC_ASSERT(offsetof(MichCharCDelayObj, count_9c0) == 0x9C0, "MichCharCDelayObj count_9c0");

typedef struct MichCharCEffect {
    MichVec3 vec_00;
    u8 pad_0c[4];
    MichVec3 vec_10;
    u8 reserved_1c[0xA4];
    u8 sub_c0[0x60];
    u8 sub_120[0x60];
    u8 sub_180[0x60];
    MichVec3 vec_1e0;
    u8 pad_1ec[4];
    MichVec3 vec_1f0;
    u8 pad_1fc[4];
    s32 buf_200;
    s32 eff_slot_b_aux_buf_204;
    s32 eff_slot_b_param_208;
    s32 eff_slot_b_param_20c;
    s32 eff_slot_b_param_210;
    s32 eff_slot_b_param_214;
    u8 delay_218[0x28];
    u8 sub_240[0x50];
    u8 sub_290[0x60];
    s32 handle_2f0;
    s32 task_2f4;
    u8 pad_2f8[8];
    u8 sub_300[0x20];
    s32 eff_slot_a_state_320;
    u8 reserved_324[0x8C];
    MichVec3 vec_3b0;
    u8 pad_3bc[4];
    MichVec3 vec_3c0;
    u8 reserved_3cc[0x1C4];
    MichVec3 vec_590;
    u8 pad_59c[4];
    s32 eff_slot_a_timer_5a0;
    u8 reserved_5a4[0x14];
    s32 buf_5b8;
    s32 eff_slot_a_aux_buf_5bc;
    u8 reserved_5c0[0x620];
    u8 sub_be0[0x20];
    s32 eff_slot_b_state_c00;
    u8 reserved_c04[0x8C];
    u8 sub_c90[0xC0];
    u8 sub_d50[0x60];
    u8 sub_db0[0x60];
    u8 sub_e10[0x50];
    u8 sub_e60[0x60];
    s32 buf_ec0;
    u8 reserved_ec4[0xC0];
    s32 state_f84;
    s32 mode_f88;
} MichCharCEffect;

STATIC_ASSERT(offsetof(MichCharCEffect, vec_10) == 0x10, "MichCharCEffect vec_10");
STATIC_ASSERT(offsetof(MichCharCEffect, sub_c0) == 0xC0, "MichCharCEffect sub_c0");
STATIC_ASSERT(offsetof(MichCharCEffect, sub_120) == 0x120, "MichCharCEffect sub_120");
STATIC_ASSERT(offsetof(MichCharCEffect, sub_180) == 0x180, "MichCharCEffect sub_180");
STATIC_ASSERT(offsetof(MichCharCEffect, vec_1e0) == 0x1E0, "MichCharCEffect vec_1e0");
STATIC_ASSERT(offsetof(MichCharCEffect, vec_1f0) == 0x1F0, "MichCharCEffect vec_1f0");
STATIC_ASSERT(offsetof(MichCharCEffect, buf_200) == 0x200, "MichCharCEffect buf_200");
STATIC_ASSERT(offsetof(MichCharCEffect, delay_218) == 0x218, "MichCharCEffect delay_218");
STATIC_ASSERT(offsetof(MichCharCEffect, sub_240) == 0x240, "MichCharCEffect sub_240");
STATIC_ASSERT(offsetof(MichCharCEffect, sub_290) == 0x290, "MichCharCEffect sub_290");
STATIC_ASSERT(offsetof(MichCharCEffect, handle_2f0) == 0x2F0, "MichCharCEffect handle_2f0");
STATIC_ASSERT(offsetof(MichCharCEffect, task_2f4) == 0x2F4, "MichCharCEffect task_2f4");
STATIC_ASSERT(offsetof(MichCharCEffect, sub_300) == 0x300, "MichCharCEffect sub_300");
STATIC_ASSERT(offsetof(MichCharCEffect, eff_slot_a_state_320) == 0x320, "MichCharCEffect eff_slot_a_state_320");
STATIC_ASSERT(offsetof(MichCharCEffect, vec_3b0) == 0x3B0, "MichCharCEffect vec_3b0");
STATIC_ASSERT(offsetof(MichCharCEffect, vec_3c0) == 0x3C0, "MichCharCEffect vec_3c0");
STATIC_ASSERT(offsetof(MichCharCEffect, vec_590) == 0x590, "MichCharCEffect vec_590");
STATIC_ASSERT(offsetof(MichCharCEffect, eff_slot_a_timer_5a0) == 0x5A0, "MichCharCEffect eff_slot_a_timer_5a0");
STATIC_ASSERT(offsetof(MichCharCEffect, buf_5b8) == 0x5B8, "MichCharCEffect buf_5b8");
STATIC_ASSERT(offsetof(MichCharCEffect, sub_be0) == 0xBE0, "MichCharCEffect sub_be0");
STATIC_ASSERT(offsetof(MichCharCEffect, eff_slot_b_state_c00) == 0xC00, "MichCharCEffect eff_slot_b_state_c00");
STATIC_ASSERT(offsetof(MichCharCEffect, sub_c90) == 0xC90, "MichCharCEffect sub_c90");
STATIC_ASSERT(offsetof(MichCharCEffect, sub_d50) == 0xD50, "MichCharCEffect sub_d50");
STATIC_ASSERT(offsetof(MichCharCEffect, sub_db0) == 0xDB0, "MichCharCEffect sub_db0");
STATIC_ASSERT(offsetof(MichCharCEffect, sub_e10) == 0xE10, "MichCharCEffect sub_e10");
STATIC_ASSERT(offsetof(MichCharCEffect, sub_e60) == 0xE60, "MichCharCEffect sub_e60");
STATIC_ASSERT(offsetof(MichCharCEffect, buf_ec0) == 0xEC0, "MichCharCEffect buf_ec0");
STATIC_ASSERT(offsetof(MichCharCEffect, state_f84) == 0xF84, "MichCharCEffect state_f84");
STATIC_ASSERT(offsetof(MichCharCEffect, mode_f88) == 0xF88, "MichCharCEffect mode_f88");

#endif /* ACTOR_CHARACTER_CTRL_C_H */
