#ifndef AUDIO_SFX_MIXER_H
#define AUDIO_SFX_MIXER_H

#include "common.h"

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

typedef struct MichSfxVec3 {
    f32 x;
    f32 y;
    f32 z;
} MichSfxVec3;

typedef struct MichSfxInputPad {
    u8 header_bytes[0xA];
    u16 button_mask;
} MichSfxInputPad;

typedef struct MichSfxTargetObj {
    u8 prefix_bytes[0x28];
    u32 flags_28;
    u16 type_2c;
} MichSfxTargetObj;

typedef struct MichSfxColHit {
    u8 prefix_bytes[0x34];
    f32 hit_y;
    u8 mid_bytes[0x3C];
    f32 hit_y_offset;
} MichSfxColHit;

typedef struct MichSfxSceneCtx {
    u8 prefix_bytes[0x2524];
    s32 event_mgr_addr;
    u8 mid_bytes[0x58];
    s32 state_a;
    s32 state_b;
} MichSfxSceneCtx;

typedef struct MichSfxActor {
    u8 pad_0000[0xD20];
    s32 input_pad_addr;
    u8 pad_0d24[0x14];
    s32 world_col_addr;
    u8 pad_0d3c[0x30];
    s32 stamina_d6c;
    u8 pad_0d70[0x8];
    f32 move_speed;
    MichSfxVec3 pos;
    MichSfxVec3 rot;
    MichSfxVec3 prev_pos;
    MichSfxVec3 prev_rot;
    u8 pad_0dac[0x1FD4];
    s16 anim_state;
    s16 prev_anim_state;
    s16 pad_2d84;
    s16 step_counter;
    s16 mode_2d88;
    s16 pose_state_2d8a;
    s16 sub_mode_2d8c;
    s16 pad_2d8e;
    f32 stick_x;
    f32 turn_x;
    f32 stick_y;
    f32 extra_y;
    u8 pad_2da0[0x4];
    s16 idle_step_2da4;
    u8 pad_2da6[0xA];
    u8 col_result_2db0[0x34];
    f32 height_offset;
    u8 pad_2de8[0x208];
    s32 hit_2ff0;
    s32 hit_2ff4;
    s32 target_2ff8;
    s32 hit_2ffc;
    u8 pad_3000[0x84];
    f32 turn_scale;
    u8 pad_3088[0x8];
    s32 speed_mode;
    f32 pad_3094;
    u8 pad_3098[0x20];
    s32 mode_30b8;
    s32 walk_lock_30bc;
    u8 pad_30c0[0x54];
    s32 sprint_override_3114;
    s32 ground_hit_3118;
    s32 pad_311c;
    s32 airborne_flag_3120;
    u8 pad_3124[0xC];
    s32 step_event_3130;
    u8 pad_3134[0x70];
    s32 input_flags;
    s32 raw_turn_x;
    s32 raw_extra_y;
    s32 raw_stick_x;
    s32 raw_stick_y;
    u8 pad_31b8[0x130];
    u8 slow_move_32e8;
    u8 pad_32e9;
    u8 visible_flag_32ea;
    u8 pad_32eb;
    s32 scene_ctx_addr;
} MichSfxActor;

STATIC_ASSERT(offsetof(MichSfxActor, pos) == 0xD7C, "MichSfxActor pos mismatch");
STATIC_ASSERT(offsetof(MichSfxActor, prev_rot) == 0xDA0, "MichSfxActor prev_rot mismatch");
STATIC_ASSERT(offsetof(MichSfxActor, anim_state) == 0x2D80, "MichSfxActor anim_state mismatch");
STATIC_ASSERT(offsetof(MichSfxActor, col_result_2db0) == 0x2DB0, "MichSfxActor col_result_2db0 mismatch");
STATIC_ASSERT(offsetof(MichSfxActor, hit_2ff0) == 0x2FF0, "MichSfxActor hit_2ff0 mismatch");
STATIC_ASSERT(offsetof(MichSfxActor, mode_30b8) == 0x30B8, "MichSfxActor mode_30b8 mismatch");
STATIC_ASSERT(offsetof(MichSfxActor, raw_stick_y) == 0x31B4, "MichSfxActor raw_stick_y mismatch");
STATIC_ASSERT(offsetof(MichSfxActor, scene_ctx_addr) == 0x32EC, "MichSfxActor scene_ctx_addr mismatch");

#endif /* AUDIO_SFX_MIXER_H */
