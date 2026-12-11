#ifndef FIELD_STAGE_LOADER_C_H
#define FIELD_STAGE_LOADER_C_H

#include <stdint.h>
#include <string.h>

#include "common.h"
#include "types/all_types.h"

typedef struct FieldStagePadOverlay {
    u8 pad_prefix[0x130];
    u16 button_flags;
    u8 pad_tail[0x3E];
} FieldStagePadOverlay;

typedef struct FieldStageMoveEntry {
    s16 map_id;
    s16 sub_mode;
    u8 entry_mid[0x1C];
    u16 target_flags;
    u16 entry_tail;
} FieldStageMoveEntry;

typedef struct FieldStageTimingCell {
    s32 duration_ntsc;
    u32 cell_flags;
} FieldStageTimingCell;

typedef struct FieldStageTimingRow {
    FieldStageTimingCell cols[10];
} FieldStageTimingRow;

typedef struct FieldStageEntityState {
    u8 entity_prefix[0xA8D0];
    s32 stage_phase;
} FieldStageEntityState;

typedef struct FieldStageUnitSlot {
    u8 slot_prefix_00[0xD68];
    s16 active_handle;
    u8 slot_mid_0d6a[0x201E];
    s16 anim_state;
    u8 slot_mid_2d8a[0x33E];
    s32 clear_flag_a;
    s32 clear_flag_b;
    u8 slot_mid_30d0[0x4C];
    s32 lock_flag_311c;
    u8 slot_mid_3120[0x20];
    s32 reset_flag_3140;
    u8 slot_mid_3144[0x14];
    s32 target_3158;
    u8 slot_mid_315c[0x18D];
    u8 action_flag;
} FieldStageUnitSlot;

typedef struct FieldStageManager {
    s32 timing_duration;
    u8 mgr_pad_0004[0xC];
    u8 sub_context_10[0xD0B0];
    u8 door_ctrl_d0c0[0x170];
    s32 stream_slot_d230;
    u8 mgr_pad_d234[0x2580];
    s32 current_area_id;
    s32 prev_area_id;
    s32 next_area_id;
    s32 selected_move_id;
    s32 move_variant_idx;
    u8 mgr_pad_f7c8[0x8];
    u8 audio_ctrl_f7d0[0xCF0];
    u8 render_ctrl_104c0[4];
    s32 unit_slot_104c4;
    s32 unit_slot_104c8;
    s32 unit_slot_104cc;
    s32 unit_slot_104d0;
    u8 mgr_pad_104d4[0x135DC];
    u8 audio_bank_23ab0[0x3498];
    s32 active_move_id;
    s32 pending_event_a;
    s32 pending_move_id;
    s32 reserved_26f54;
    s32 pad_override_state;
    s32 pending_event_b;
    s32 pending_event_c;
    u8 mgr_pad_26f64[0x14];
    u32 phase_bitmask;
    s32 sub_step_state;
    u8 door_flags[8];
    s32 queued_move_id;
    u8 mgr_pad_26f8c[0x18];
    s32 transition_state;
} FieldStageManager;

STATIC_ASSERT(offsetof(FieldStagePadOverlay, button_flags) == 0x130, "FieldStagePadOverlay button_flags mismatch");
STATIC_ASSERT(sizeof(FieldStageMoveEntry) == 0x24, "FieldStageMoveEntry size mismatch");
STATIC_ASSERT(offsetof(FieldStageMoveEntry, target_flags) == 0x20, "FieldStageMoveEntry target_flags mismatch");
STATIC_ASSERT(sizeof(FieldStageTimingRow) == 0x50, "FieldStageTimingRow size mismatch");
STATIC_ASSERT(offsetof(FieldStageEntityState, stage_phase) == 0xA8D0, "FieldStageEntityState stage_phase mismatch");
STATIC_ASSERT(offsetof(FieldStageUnitSlot, active_handle) == 0xD68, "FieldStageUnitSlot active_handle mismatch");
STATIC_ASSERT(offsetof(FieldStageUnitSlot, anim_state) == 0x2D88, "FieldStageUnitSlot anim_state mismatch");
STATIC_ASSERT(offsetof(FieldStageUnitSlot, clear_flag_a) == 0x30C8, "FieldStageUnitSlot clear_flag_a mismatch");
STATIC_ASSERT(offsetof(FieldStageUnitSlot, clear_flag_b) == 0x30CC, "FieldStageUnitSlot clear_flag_b mismatch");
STATIC_ASSERT(offsetof(FieldStageUnitSlot, lock_flag_311c) == 0x311C, "FieldStageUnitSlot lock_flag_311c mismatch");
STATIC_ASSERT(offsetof(FieldStageUnitSlot, reset_flag_3140) == 0x3140, "FieldStageUnitSlot reset_flag_3140 mismatch");
STATIC_ASSERT(offsetof(FieldStageUnitSlot, target_3158) == 0x3158, "FieldStageUnitSlot target_3158 mismatch");
STATIC_ASSERT(offsetof(FieldStageUnitSlot, action_flag) == 0x32E9, "FieldStageUnitSlot action_flag mismatch");
STATIC_ASSERT(offsetof(FieldStageManager, stream_slot_d230) == 0xD230, "FieldStageManager stream_slot_d230 mismatch");
STATIC_ASSERT(offsetof(FieldStageManager, current_area_id) == 0xF7B4, "FieldStageManager current_area_id mismatch");
STATIC_ASSERT(offsetof(FieldStageManager, move_variant_idx) == 0xF7C4, "FieldStageManager move_variant_idx mismatch");
STATIC_ASSERT(offsetof(FieldStageManager, unit_slot_104d0) == 0x104D0, "FieldStageManager unit_slot_104d0 mismatch");
STATIC_ASSERT(offsetof(FieldStageManager, active_move_id) == 0x26F48, "FieldStageManager active_move_id mismatch");
STATIC_ASSERT(offsetof(FieldStageManager, pending_event_a) == 0x26F4C, "FieldStageManager pending_event_a mismatch");
STATIC_ASSERT(offsetof(FieldStageManager, pending_move_id) == 0x26F50, "FieldStageManager pending_move_id mismatch");
STATIC_ASSERT(offsetof(FieldStageManager, pad_override_state) == 0x26F58, "FieldStageManager pad_override_state mismatch");
STATIC_ASSERT(offsetof(FieldStageManager, pending_event_b) == 0x26F5C, "FieldStageManager pending_event_b mismatch");
STATIC_ASSERT(offsetof(FieldStageManager, pending_event_c) == 0x26F60, "FieldStageManager pending_event_c mismatch");
STATIC_ASSERT(offsetof(FieldStageManager, phase_bitmask) == 0x26F78, "FieldStageManager phase_bitmask mismatch");
STATIC_ASSERT(offsetof(FieldStageManager, sub_step_state) == 0x26F7C, "FieldStageManager sub_step_state mismatch");
STATIC_ASSERT(offsetof(FieldStageManager, door_flags) == 0x26F80, "FieldStageManager door_flags mismatch");
STATIC_ASSERT(offsetof(FieldStageManager, queued_move_id) == 0x26F88, "FieldStageManager queued_move_id mismatch");
STATIC_ASSERT(offsetof(FieldStageManager, transition_state) == 0x26FA4, "FieldStageManager transition_state mismatch");

static inline void *field_stage_unpack_ptr(s32 addr_val) {
    void *ptr = NULL;
    uintptr_t raw = (uintptr_t)(u32)addr_val;
    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static inline s32 field_stage_pack_ptr(const void *ptr) {
    uintptr_t raw = 0;
    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)(u32)raw;
}

#endif /* FIELD_STAGE_LOADER_C_H */
