#ifndef FIELD_ZONE_TRIGGERS_H
#define FIELD_ZONE_TRIGGERS_H

#include "common.h"
#include "types/core.h"
#include "field/door_interact.h"

typedef struct MichMinimapUiSlot {
    u8 reserved_00[0x0C];
    u32 entry_offset;
    s32 entry_handle;
    u8 reserved_14[0x68C];
} MichMinimapUiSlot;

typedef struct MichMinimapFlagState {
    u8 reserved_00[0x04];
    s32 stage_id;
    u8 reserved_08[0x0C];
    u8 room_flags[27];
    u8 reserved_2f[0x05];
    f32 world_x;
    f32 world_z;
    u8 reserved_3c[0x08];
    f32 yaw_deg;
} MichMinimapFlagState;

typedef struct MichMinimapCtrl {
    MichArchiveHeader *archive;
    s32 frame_counter;
    s32 map_stage_id;
    f32 player_map_x;
    f32 player_map_y;
    f32 player_yaw_deg;
    s32 ui_slots_addr;
    MichRectConfig sound_rects[2];
    s32 flag_state_addr;
} MichMinimapCtrl;

typedef struct MichFieldStageContext {
    u8 reserved_00[0xD20];
    s32 max_hp_ptr_addr;
} MichFieldStageContext;

typedef struct MichFieldOverlayCtrl {
    s32 mode;
    u8 work_04[0x110];
    s32 archive_handle;
    u8 reserved_118[0x04];
    s32 movie_ctx_addr;
    s32 cdvd_ctx_addr;
    u8 reserved_124[0x04];
    s32 prompt_panel_addr;
    s32 minimap_ctrl_addr;
    u8 reserved_130[0x04];
    s32 render_ctx_addr;
    u8 reserved_138[0x14];
    u8 inv_menu[0x2C8];
    u8 result_414;
    u8 reserved_415[0x2F];
    s32 cur_hp;
    f32 pos_x;
    f32 pos_y;
    f32 target_x;
    f32 target_y;
    u8 reserved_458[0x191A0];
    s32 sub_result_195f8;
    s32 inv_result_195fc;
    u8 block_19600[0x20];
    s32 stage_ctx_addr;
    u8 reserved_19624[0x04];
    s32 movie_result_19628;
} MichFieldOverlayCtrl;

typedef struct MichFieldPromptResult {
    u8 reserved_00[0x11C];
    s32 cursor_choice;
} MichFieldPromptResult;

typedef struct MichTriggerEulerOut {
    f32 pitch;
    f32 yaw;
    f32 roll;
} MichTriggerEulerOut;

typedef struct MichTriggerMatrixIn {
    f32 m00;
    f32 reserved_04;
    f32 m02;
    f32 reserved_0c;
    f32 m10;
    f32 m11;
    f32 m12;
    f32 reserved_1c;
    f32 m20;
    f32 reserved_24;
    f32 m22;
} MichTriggerMatrixIn;

typedef struct MichFieldRunnerHeader {
    s32 ctx_ptr;
    s32 boot_ctx_04;
    s32 step_state_08;
    s32 sub_state_0c;
    s32 frame_count_10;
    s32 result_code_14;
    s16 is_active_18;
    s16 reserved_1a;
} MichFieldRunnerHeader;

static const MichFieldPtmf k_ZoneTriggerRunnerHandlers[26] = {
    { 0, -1, 0x001A87C0 },
    { 0, -1, 0x001A8840 },
    { 0, -1, 0x001A8850 },
    { 0, -1, 0x001A8A20 },
    { 0, -1, 0x001A8B80 },
    { 0, -1, 0x001A8C60 },
    { 0, -1, 0x001A8FC0 },
    { 0, -1, 0x001AA130 },
    { 0, -1, 0x001A8E50 },
    { 0, -1, 0x001A8EC0 },
    { 0, -1, 0x001A8F60 },
    { 0, -1, 0x001A8CB0 },
    { 0, -1, 0x001A8DF0 },
    { 0, -1, 0x001AA5F0 },
    { 0, -1, 0x001AA9C0 },
    { 0, -1, 0x001AAAE0 },
    { 0, -1, 0x001AAB90 },
    { 0, -1, 0x001AAC50 },
    { 0, -1, 0x001AACB0 },
    { 0, -1, 0x001AAD90 },
    { 0, -1, 0x001AA370 },
    { 0, -1, 0x001AA2F0 },
    { 0, -1, 0x001AA3F0 },
    { 0, -1, 0x001AA560 },
    { 0, -1, 0x001AA4D0 },
    { 0, -1, 0x001AA270 }
};

#endif /* FIELD_ZONE_TRIGGERS_H */
