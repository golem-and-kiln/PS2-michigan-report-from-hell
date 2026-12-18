#ifndef RENDER_TEX_PALETTE_C_H
#define RENDER_TEX_PALETTE_C_H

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

#define TEX_C_PI                 3.1415927f
#define TEX_C_TWO_PI             6.2831855f
#define TEX_C_DEG_TO_RAD         0.017453292f
#define TEX_C_ANGLE_EPSILON      0.017453292519943295
#define TEX_C_PAD_MASK_A         0x5620U
#define TEX_C_PAD_MASK_B         0x060CU
#define TEX_C_STICK_BTN_MASK     0x0800U
#define TEX_C_RAY_FLAGS_MASK     0xF807FFFFU
#define TEX_C_RAY_FLAGS_SET      0x00180000U
#define TEX_C_PROBE_HIT_TYPE     0x0DU
#define TEX_C_EVENT_FLAG_A       0x01F0
#define TEX_C_EVENT_FLAG_B       0x01F2

typedef struct MichTexPadView {
    u8 reserved_00[0x130];
    u16 held_buttons;
    u16 trig_buttons;
    u8 reserved_134[0x1F];
    s8 btn_axis_a;
    u8 reserved_154[7];
    s8 btn_axis_b;
    u8 reserved_15c[7];
    s8 stick_axis_x;
    u8 reserved_164[7];
    s8 stick_axis_y;
    u8 reserved_16c[4];
} MichTexPadView;

typedef struct MichTexProbeHit {
    u8 reserved_00[0x28];
    u32 flags_28;
    u16 type_2c;
    u16 reserved_2e;
} MichTexProbeHit;

typedef struct MichTexTargetTable {
    s32 target_0;
    s32 target_1;
    s32 target_2;
    s32 target_3;
    s32 target_4;
} MichTexTargetTable;

typedef struct MichTexLinkContext {
    u8 reserved_00[0x251C];
    s32 helper_251c;
    s32 target_table_addr;
    s32 event_obj_2524;
    s32 sub_obj_2528;
} MichTexLinkContext;

typedef struct MichTexSubMonitor {
    u8 reserved_00[0x1EC0];
    s32 handle_1ec0;
    u8 reserved_1ec4[0xD4];
    f32 pos_y_1f98;
} MichTexSubMonitor;

typedef struct MichTexActorState {
    u8 reserved_00[0xD38];
    s32 scene_handle_d38;
    u8 reserved_d3c[0x2C];
    s16 cam_mode_d68;
    s16 reserved_d6a;
    s32 stamina_d6c;
    u8 reserved_d70[8];
    f32 move_speed;
    MichVec3 pos;
    f32 rot_x;
    f32 rot_y;
    f32 rot_z;
    MichVec3 prev_pos;
    u8 reserved_da0[0x10];
    MichVec4 target_pos;
    s32 nav_phase_dc0;
    u8 reserved_dc4[0x0C];
    MichTexSubMonitor sub_dd0;
    u8 reserved_2d6c[0x14];
    s16 cam_slot_2d80;
    s16 reserved_2d82;
    s16 cam_slot_2d84;
    s16 reserved_2d86;
    s16 action_state_2d88;
    s16 lock_flag_2d8a;
    s16 input_mode_2d8c;
    u8 reserved_2d8e[2];
    f32 vel_2d90;
    f32 vel_2d94;
    f32 vel_2d98;
    u8 reserved_2d9c[0x14];
    u8 anim_probe_a[0x28];
    u32 anim_flags_2dd8;
    s16 anim_tag_2ddc;
    u8 reserved_2dde[6];
    f32 eye_offset_2de4;
    u8 reserved_2de8[0x58];
    u8 anim_probe_b[0x34];
    f32 head_offset_2e74;
    u8 reserved_2e78[0x58];
    u8 anim_probe_c[0x120];
    s32 probe_hit_a_2ff0;
    s32 probe_hit_b_2ff4;
    u8 reserved_2ff8[0x40];
    s32 reset_flag_3038;
    u8 reserved_303c[0x10];
    MichVec3 saved_pos;
    u8 reserved_3058[0x2C];
    f32 fov_3084;
    u8 reserved_3088[0x24];
    f32 prev_dist_30ac;
    s32 stall_frames_30b0;
    u8 reserved_30b4[0x14];
    s32 target_lock_30c8;
    s32 timer_30cc;
    u8 reserved_30d0[0x48];
    s32 suppress_drop_3118;
    u8 reserved_311c[0x20];
    s32 talk_active_313c;
    s32 sub_mode_3140;
    f32 target_yaw_3144;
    f32 turn_timer_3148;
    u8 reserved_314c[8];
    s32 talk_style_3154;
    s32 look_target_id_3158;
    u8 reserved_315c[0x44];
    u32 pad_trig_31a0;
    u32 pad_held_31a4;
    s32 pad_axis_a_31a8;
    s32 pad_axis_b_31ac;
    s32 pad_stick_x_31b0;
    s32 pad_stick_y_31b4;
    s32 prev_stick_y_31b8;
    u8 reserved_31bc[0x125];
    u8 mirror_active_32e1;
    u8 reserved_32e2[0x0A];
    s32 link_ctx_addr_32ec;
} MichTexActorState;

typedef struct MichTexHudSlotView {
    u8 reserved_00[0xA8CC];
    s32 slot_a8cc;
} MichTexHudSlotView;

STATIC_ASSERT(offsetof(MichTexHudSlotView, slot_a8cc) == 0xA8CC, "MichTexHudSlotView slot_a8cc mismatch");
STATIC_ASSERT(sizeof(MichTexPadView) == 0x170, "MichTexPadView size mismatch");
STATIC_ASSERT(offsetof(MichTexActorState, sub_dd0) == 0xDD0, "sub_dd0 mismatch");
STATIC_ASSERT(offsetof(MichTexActorState, cam_slot_2d80) == 0x2D80, "cam_slot_2d80 mismatch");
STATIC_ASSERT(offsetof(MichTexActorState, anim_flags_2dd8) == 0x2DD8, "anim_flags_2dd8 mismatch");
STATIC_ASSERT(offsetof(MichTexActorState, probe_hit_a_2ff0) == 0x2FF0, "probe_hit_a_2ff0 mismatch");
STATIC_ASSERT(offsetof(MichTexActorState, saved_pos) == 0x304C, "saved_pos mismatch");
STATIC_ASSERT(offsetof(MichTexActorState, talk_active_313c) == 0x313C, "talk_active_313c mismatch");
STATIC_ASSERT(offsetof(MichTexActorState, pad_trig_31a0) == 0x31A0, "pad_trig_31a0 mismatch");
STATIC_ASSERT(offsetof(MichTexActorState, mirror_active_32e1) == 0x32E1, "mirror_active_32e1 mismatch");
STATIC_ASSERT(offsetof(MichTexActorState, link_ctx_addr_32ec) == 0x32EC, "link_ctx_addr_32ec mismatch");

#endif /* RENDER_TEX_PALETTE_C_H */
