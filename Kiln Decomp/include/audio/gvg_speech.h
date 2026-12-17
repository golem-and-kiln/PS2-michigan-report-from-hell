#ifndef AUDIO_GVG_SPEECH_H
#define AUDIO_GVG_SPEECH_H

#include "common.h"

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

typedef struct MichGvgVec3 {
    f32 x;
    f32 y;
    f32 z;
} MichGvgVec3;

typedef struct MichGvgPadData {
    u8 prefix_bytes[0x130];
    u16 held_buttons;
    u16 edge_buttons;
} MichGvgPadData;

typedef struct MichGvgNodePos {
    u8 prefix_bytes[0x70];
    f32 x;
    f32 y;
    f32 z;
} MichGvgNodePos;

typedef struct MichGvgTargetObj {
    u8 prefix_bytes[0x28];
    u32 flags_28;
    u16 type_2c;
} MichGvgTargetObj;

typedef struct MichGvgSceneCtx {
    u8 prefix_bytes[0x2520];
    s32 ptr_table_addr;
    s32 event_mgr_addr;
    s32 handle_2528;
    s32 render_obj_addr;
} MichGvgSceneCtx;

typedef struct MichGvgSemaParam {
    s32 status;
    s32 max_count;
    s32 init_count;
    s32 num_wait_threads;
    u32 attr;
    u32 option;
} MichGvgSemaParam;

/* Clean layout for MichGvgState */
typedef struct MichGvgState {
    u8 pad_0000[0x4];
    s32 owner_actor_0004;
    s32 render_arg_0008;
    u8 pad_000c[0x598];
    s32 night_vision_05a4;
    u8 pad_05a8[0x18];
    s32 skipping_05c0;
    u8 pad_05c4[0x4];
    s16 current_event_id_05c8;
    u8 pad_05ca[0x2E];
    u8 is_pal_05f8;
    u8 pad_05f9[0x6D7];
    s32 init_0cd0;
    s32 init_0cd4;
    s32 init_0cd8;
    s32 init_0cdc;
    s32 render_ctx_0ce0;
    s32 ptr_array_0ce4;
    u8 pad_0ce8[0x8];
    s32 init_param_0cf0;
    s32 init_param_0cf4;
    s32 hud_target_0cf8;
    s32 slot_hdr_0cfc;
    s32 pad_0d00;
    s32 stage_param_0d04;
    s32 sema_id;
    u8 bitset_0d0c[0x8CA];
    u8 bitset_15d6[0x8CA];
    u8 pad_1ea0_minus[0x1EA0 - (0x15D6 + 0x8CA)];
    u8 bitset_backup_1ea0[0x8CA];
    u8 pad_276a_minus[0x276A - (0x1EA0 + 0x8CA)];
    u8 bitset_backup_276a[0x8CA];
    u8 pad_3034[0x3034 - (0x276A + 0x8CA)];
    MichGvgVec3 saved_pos[3];
    u8 pad_3058[0x18];
    MichGvgVec3 saved_rot[5];
    s32 now_pos_30ac;
    s32 slot_toggle_30b0;
    s32 pad_30b4;
    s32 mode_30b8;
    u8 pad_30bc[0xC];
    u8 sfx_30c8[0x14];
    u8 sfx_30dc[0x14];
    u8 pad_30f0[0x18];
    s32 prev_scene_id_3108;
    u8 no_clear_flags_310c;
    u8 pad_310d[0x3];
    s32 menu_state_3110;
    s32 track_slots[3];
    s32 track_count;
    s32 clear_state_3120;
    u8 pad_3124[0x2C];
    s32 talk_mode_3154;
    u8 pad_3158[0x68];
    u8 anim_31c0[0x90];
    u8 anim_3250[0x9C];
    s32 scene_ctx_addr;
} MichGvgState;

typedef struct MichGvgTrackObj {
    u8 pad_0000[0xD38];
    s32 world_col_addr;
    s32 sfx_id_0d3c;
    s32 sfx_sub_0d40;
    u8 sfx_0d44[0x24];
    s16 state_0d68;
    u8 pad_0d6a[0x12];
    MichGvgVec3 pos;
    MichGvgVec3 rot;
    u8 pad_0d94[0x1C];
    MichGvgVec3 reset_pos;
    u8 pad_0dbc[0x4];
    s32 reset_flag_0dc0;
    u8 pad_0dc4[0x19A8];
    s32 sub_276c;
    s32 sub_2770;
    u8 pad_2774[0x5F8];
    s32 sub_2d6c;
    s32 sub_2d70;
    u8 pad_2d74[0x14];
    s16 mode_2d88;
    u8 pad_2d8a[0x172];
    s16 cam_tag_2efc;
    u8 pad_2efe[0x62];
    u8 col_result_2f60[0x30];
    s32 col_2f90;
    s32 col_2f94;
    s32 col_2f98;
    u8 pad_2f9c[0x34];
    s32 col_2fd0;
    s32 col_2fd4;
    s32 col_2fd8;
    u8 pad_2fdc[0x1C];
    s32 target_2ff8;
    u8 pad_2ffc[0x88];
    f32 turn_scale;
    s32 pad_state_3088;
    u32 pad_combo_308c;
    u8 pad_3090[0x28];
    s32 mode_30b8;
    u8 pad_30bc[0x98];
    s32 talk_mode_3154;
    u8 pad_3158[0x194];
    s32 scene_ctx_addr;
} MichGvgTrackObj;

typedef struct MichGvgOffsetSub {
    u8 pad_0000[0x1F9C];
    s32 val_1f9c;
    s32 val_1fa0;
} MichGvgOffsetSub;

typedef struct MichGvgSlotHeader {
    u8 pad_0000[0x548C];
    s32 toggle_flag_548c;
} MichGvgSlotHeader;

STATIC_ASSERT(offsetof(MichGvgState, sema_id) == 0xD08, "MichGvgState sema_id mismatch");
STATIC_ASSERT(offsetof(MichGvgState, bitset_0d0c) == 0xD0C, "MichGvgState bitset_0d0c mismatch");
STATIC_ASSERT(offsetof(MichGvgState, bitset_15d6) == 0x15D6, "MichGvgState bitset_15d6 mismatch");
STATIC_ASSERT(offsetof(MichGvgState, bitset_backup_1ea0) == 0x1EA0, "MichGvgState bitset_backup_1ea0 mismatch");
STATIC_ASSERT(offsetof(MichGvgState, bitset_backup_276a) == 0x276A, "MichGvgState bitset_backup_276a mismatch");
STATIC_ASSERT(offsetof(MichGvgState, saved_pos) == 0x3034, "MichGvgState saved_pos mismatch");
STATIC_ASSERT(offsetof(MichGvgState, saved_rot) == 0x3070, "MichGvgState saved_rot mismatch");
STATIC_ASSERT(offsetof(MichGvgState, now_pos_30ac) == 0x30AC, "MichGvgState now_pos_30ac mismatch");
STATIC_ASSERT(offsetof(MichGvgState, track_slots) == 0x3114, "MichGvgState track_slots mismatch");
STATIC_ASSERT(offsetof(MichGvgState, scene_ctx_addr) == 0x32EC, "MichGvgState scene_ctx_addr mismatch");
STATIC_ASSERT(offsetof(MichGvgTrackObj, world_col_addr) == 0xD38, "MichGvgTrackObj world_col_addr mismatch");
STATIC_ASSERT(offsetof(MichGvgTrackObj, cam_tag_2efc) == 0x2EFC, "MichGvgTrackObj cam_tag_2efc mismatch");
STATIC_ASSERT(offsetof(MichGvgTrackObj, col_result_2f60) == 0x2F60, "MichGvgTrackObj col_result_2f60 mismatch");
STATIC_ASSERT(offsetof(MichGvgTrackObj, turn_scale) == 0x3084, "MichGvgTrackObj turn_scale mismatch");
STATIC_ASSERT(offsetof(MichGvgTrackObj, scene_ctx_addr) == 0x32EC, "MichGvgTrackObj scene_ctx_addr mismatch");

#endif /* AUDIO_GVG_SPEECH_H */
