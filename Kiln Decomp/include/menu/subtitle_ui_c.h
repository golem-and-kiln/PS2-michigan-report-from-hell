#ifndef MENU_SUBTITLE_UI_C_H
#define MENU_SUBTITLE_UI_C_H

#include "common.h"

#define MENU_SUI_PI             3.1415927410125732f
#define MENU_SUI_TWO_PI         6.2831854820251465f
#define MENU_SUI_TURN_SNAP_RAD  0.0872664600610733
#define MENU_SUI_TURN_TRIG_RAD  0.7853981852531433
#define MENU_SUI_FLAG_BIT10     0x00000400U
#define MENU_SUI_FLAG_BIT12     0x00001000U
#define MENU_SUI_FLAG_BIT13     0x00002000U
#define MENU_SUI_FLAG_BIT14     0x00004000U
#define MENU_SUI_FLAG_BIT16     0x00010000U
#define MENU_SUI_FLAG_BIT17     0x00020000U
#define MENU_SUI_FLAG_LOOP_RUN  0x80000000U

typedef struct MenuShortHead {
    s16 val_00;
} MenuShortHead;

typedef struct MenuSuiStageRef {
    u8 reserved_00[0x251C];
    s32 scene_251c;
    u8 reserved_2520[0x04];
    s32 event_2524;
    u8 reserved_2528[0x58];
    u32 group_id;
    u32 area_id;
} MenuSuiStageRef;

typedef struct MenuSuiActorCfg {
    u8 reserved_00[0x34];
    f32 height_34;
} MenuSuiActorCfg;

typedef struct MenuSuiActorObj {
    s32 stage_addr;
    s32 actor_addr;
    u8 reserved_08[0x08];
    f32 vec_10[4];
    f32 vec_20[4];
    s32 actor_kind_30;
    u8 reserved_34[0x18];
    s32 dialog_entries_4c;
    u8 reserved_50[0x10];
    f32 move_speed;
    u8 reserved_64[0x09];
    s8 anim_state;
    u8 reserved_6e[0x02];
    s8 stored_anim_state;
    u8 reserved_71[0x1F];
    f32 pos_90[4];
    f32 knockback_power_a0;
    f32 knockback_vel_a4;
    f32 knockback_drag_a8;
    f32 yaw_ac;
    f32 launch_speed_b0;
    u16 timer_b4;
    u8 sub_mode_b6;
    u8 state_b7;
    s8 saved_anim_b8;
    u8 reserved_b9[0x03];
    u32 flags_bc;
} MenuSuiActorObj;

typedef struct MenuSuiZoneEmitter {
    f32 pos_x;
    f32 pos_y;
    f32 pos_z;
    f32 radius;
    u16 sound_id;
    u8 is_playing;
    u8 reserved_13;
    s16 target_vol_l;
    s16 target_vol_r;
    s16 cur_vol_l;
    s16 cur_vol_r;
    u8 reserved_1c[4];
} MenuSuiZoneEmitter;

typedef struct MenuSuiAudioZone {
    f32 center_x;
    f32 center_z;
    f32 size_z;
    f32 size_x;
    s32 emitter_ptr;
    s32 emitter_count;
} MenuSuiAudioZone;

typedef struct MenuSuiZoneDesc {
    f32 center_x;
    f32 center_z;
    f32 size_z;
    f32 size_x;
    s32 emitter_start;
    s32 emitter_count;
} MenuSuiZoneDesc;

typedef struct MenuSuiAudioTaskState {
    u8 reserved_00[0x110];
    u32 flags_110;
    s32 game_ctx_ptr;
    u8 reserved_118[0x08];
    s32 zone_list_ptr;
    s32 zone_count;
    u16 bank_id_a;
    s16 track_id_a;
} MenuSuiAudioTaskState;

#endif /* MENU_SUBTITLE_UI_C_H */
