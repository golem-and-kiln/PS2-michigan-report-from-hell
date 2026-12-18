#ifndef RENDER_SHADOW_CLIP_C_H
#define RENDER_SHADOW_CLIP_C_H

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

#define SHAD_PI                     3.1415927f
#define SHAD_TWO_PI                 6.2831855f
#define SHAD_HALF_PI                1.5707964f
#define SHAD_FOV_MIN                0.2617994f
#define SHAD_FOV_DEFAULT            0.87266463f
#define SHAD_FOV_STEP               0.08726646f
#define SHAD_FOV_SCALE_BASE         0.17453292f
#define SHAD_PITCH_LIMIT            1.3089969f
#define SHAD_STICK_SCALE_RAD        0.05235988f
#define SHAD_MODE11_PITCH_STEP      0.017453292f
#define SHAD_MODE11_YAW_STEP        0.02094395f
#define SHAD_TURN_SPEED_STEP        0.017453292519943295
#define SHAD_EPSILON_SMALL          9.999999747378752e-05
#define SHAD_EPSILON_AIM_DOT        0.001745329238474369
#define SHAD_EPSILON_HALF_DEG       0.008726646192371845
#define SHAD_CLIP_CLEAR_DIST        200.0f
#define SHAD_FOCUS_MAX_DIST         2000.0f
#define SHAD_PROBE_RAY_LEN          1500.0f
#define SHAD_CLIP_PROBE_LEN         500.0f
#define SHAD_STICK_DEADZONE         128.0f

#define SHAD_PAD_MASK_SQUARE        0x0001U
#define SHAD_PAD_MASK_CROSS         0x0010U
#define SHAD_PAD_MASK_L1            0x0200U
#define SHAD_PAD_MASK_L2            0x0400U
#define SHAD_PAD_MASK_R1            0x1000U
#define SHAD_PAD_MASK_R2            0x4000U

#define SHAD_HIT_TYPE_DOOR_A        0x0DU
#define SHAD_HIT_TYPE_DOOR_B        0x0FU
#define SHAD_HIT_TYPE_MAX_CASE      9U
#define SHAD_HIT_TAG_SHIFT          19
#define SHAD_HIT_TAG_MASK           0xFFU
#define SHAD_HIT_OBJ_SHIFT          3
#define SHAD_HIT_OBJ_MASK           0xFFFFU
#define SHAD_PROBE_MASK_CLEAR       0xF807FFFFU
#define SHAD_PROBE_MASK_SET         0x00180000U

#define SHAD_FLAG_TEST_BIT_114      0x72
#define SHAD_SE_BANK_CAMERA         0x4E
#define SHAD_EVENT_AUDIO_3B7        0x3B7
#define SHAD_EVENT_AUDIO_3B8        0x3B8
#define SHAD_EVENT_AUDIO_3BC        0x3BC
#define SHAD_EVENT_AUDIO_3BD        0x3BD
#define SHAD_EVENT_AUDIO_3BF        0x3BF
#define SHAD_ACTION_LOCKED          7

typedef struct MichShadowSubState {
    u8 reserved_00[0x1170];
    s32 sub_1170;
    u8 reserved_1174[0x0C];
    f32 effective_fov_1180;
} MichShadowSubState;

typedef struct MichShadowScenarioPair {
    s32 slot_00;
    s32 progress_addr_04;
    s32 slot_08;
    s32 slot_0c;
} MichShadowScenarioPair;

typedef struct MichShadowLinkContext {
    u8 reserved_00[0x2520];
    s32 scenario_pair_addr_2520;
    s32 event_obj_2524;
    s32 npc_mgr_2528;
    s32 counter_obj_252c;
    u8 reserved_2530[0x50];
    s32 stage_id_2580;
    s32 phase_id_2584;
} MichShadowLinkContext;

typedef struct MichShadowProbeHit {
    u8 reserved_00[0x28];
    u32 flags_28;
    u16 type_2c;
    u16 reserved_2e;
    u8 reserved_30[0x40];
    MichVec3 hit_pos;
    u32 reserved_7c;
} MichShadowProbeHit;

typedef struct MichShadowActorState {
    u8 reserved_00[0xD28];
    s32 sub_d28;
    u8 reserved_d2c[0x0C];
    s32 scene_handle_d38;
    MichRectConfig rect_d3c;
    MichRectConfig rect_d50;
    u8 reserved_d64[0x18];
    MichVec3 pos;
    f32 rot_x;
    f32 rot_y;
    f32 rot_z;
    u8 reserved_d94[0x1FF4];
    s16 action_state_2d88;
    s16 pad_2d8a;
    s16 input_mode_2d8c;
    s16 pad_2d8e;
    f32 move_x_2d90;
    s32 pad_2d94;
    f32 move_y_2d98;
    s32 pad_2d9c;
    s32 step_accum_2da0;
    u8 reserved_2da4[0x1BC];
    u8 probe_buf_2f60[0x30];
    MichVec4 probe_size_2f90;
    u8 reserved_2fa0[0x30];
    MichVec4 probe_ext_2fd0;
    u8 reserved_2fe0[0x18];
    s32 probe_hit_b_2ff8;
    s32 pad_2ffc;
    s32 pad_3000;
    s32 active_hit_3004;
    s32 hold_target_hit_3008;
    s32 hold_target_frames_300c;
    u8 reserved_3010[0x10];
    f32 cam_saved_rot_y_3020;
    f32 cam_saved_pitch_3024;
    s32 pad_3028;
    s32 cam_head_pitch_302c;
    f32 cam_yaw_3030;
    s32 cam_yaw_target_3034;
    f32 cam_yaw_delta_3038;
    f32 cam_pitch_303c;
    f32 cam_roll_3040;
    u8 reserved_3044[0x08];
    MichVec3 saved_pos_304c;
    MichVec3 focus_pos_3058;
    s32 pad_3064;
    f32 cam_view_roll_3068;
    s32 pad_306c;
    s32 pad_3070;
    MichVec3 aim_pos_3074;
    s32 pad_3080;
    f32 cam_fov_3084;
    u8 reserved_3088[0x08];
    s32 zoom_idx_3090;
    f32 pad_3094;
    f32 cam_fov_offset_3098;
    f32 cam_fov_vel_309c;
    s32 flash_seq_30a0;
    s32 flash_active_30a4;
    s32 focus_hold_frames_30a8;
    s32 fx_slot_30ac;
    s32 fx_handle_30b0;
    s32 fx_param_30b4;
    s32 cam_mode_30b8;
    u8 reserved_30bc[0x24];
    MichVec3 prev_focus_30e0;
    s32 pad_30ec;
    MichVec3 step_pos_30f0;
    s32 pad_30fc;
    MichVec3 target_pos_3100;
    s32 pad_310c;
    s32 focus_state_3110;
    s32 pad_3114[4];
    s32 focused_hit_type_3124;
    s32 pad_3128;
    s32 clip_active_312c;
    s32 pad_3130;
    s32 reticle_obj_id_3134;
    s32 idle_hint_timer_3138;
    u8 reserved_313c[0x10];
    f32 flash_charge_314c;
    s32 flash_phase_3150;
    s32 flash_level_3154;
    u8 reserved_3158[0x08];
    u8 anim_3160[0x40];
    u32 pad_state_31a0;
    u32 pad_state_31a4;
    u32 pad_state_31a8;
    s32 pad_stick_x_31ac;
    s32 pad_stick_lx_31b0;
    s32 pad_stick_y_31b4;
    u8 reserved_31b8[0x128];
    u8 fade_mode_32e0;
    u8 reserved_32e1[3];
    s32 reticle_clear_32e4;
    s32 pad_32e8;
    s32 link_ctx_32ec;
} MichShadowActorState;

typedef char shad_chk_sub_1180[(offsetof(MichShadowSubState, effective_fov_1180) == 0x1180) ? 1 : -1];
typedef char shad_chk_link_2584[(offsetof(MichShadowLinkContext, phase_id_2584) == 0x2584) ? 1 : -1];
typedef char shad_chk_hit_70[(offsetof(MichShadowProbeHit, hit_pos) == 0x70) ? 1 : -1];
typedef char shad_chk_act_rot[(offsetof(MichShadowActorState, rot_y) == 0xD8C) ? 1 : -1];
typedef char shad_chk_act_2d88[(offsetof(MichShadowActorState, action_state_2d88) == 0x2D88) ? 1 : -1];
typedef char shad_chk_act_2f90[(offsetof(MichShadowActorState, probe_size_2f90) == 0x2F90) ? 1 : -1];
typedef char shad_chk_act_30b8[(offsetof(MichShadowActorState, cam_mode_30b8) == 0x30B8) ? 1 : -1];
typedef char shad_chk_act_314c[(offsetof(MichShadowActorState, flash_charge_314c) == 0x314C) ? 1 : -1];
typedef char shad_chk_act_31a0[(offsetof(MichShadowActorState, pad_state_31a0) == 0x31A0) ? 1 : -1];
typedef char shad_chk_act_32ec[(offsetof(MichShadowActorState, link_ctx_32ec) == 0x32EC) ? 1 : -1];

#endif
