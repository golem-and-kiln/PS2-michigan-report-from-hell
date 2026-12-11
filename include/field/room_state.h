#ifndef FIELD_ROOM_STATE_H
#define FIELD_ROOM_STATE_H

#include <stdint.h>
#include <string.h>

#include "common.h"
#include "types/all_types.h"

typedef struct FieldRoomPadOverlay {
    u8 pad_prefix[0x132];
    u16 trigger_flags;
    u8 pad_tail[0x3C];
} FieldRoomPadOverlay;

typedef struct FieldRoomMoveEntry {
    s16 map_id;
    s16 sub_mode;
    s16 effect_id;
    u8 entry_mid[0x1A];
    u16 target_flags;
    u16 entry_tail;
} FieldRoomMoveEntry;

typedef struct FieldRoomUnitFlags {
    u8 prefix_00[0x54];
    s32 ready_flag;
    u8 mid_58[0x64];
    u32 bit_flags;
} FieldRoomUnitFlags;

typedef struct FieldRoomDoorCtrl {
    u8 prefix_00[0x108];
    s32 target_a;
    s32 target_b;
    s32 target_c;
    s32 current_a;
    s32 current_b;
    s32 current_c;
    u8 mid_120[0x08];
    s8 active_byte;
    u8 tail_129[0x47];
} FieldRoomDoorCtrl;

typedef struct FieldRoomSubCtx {
    u8 prefix_00[0x5408];
    s32 pending_move;
} FieldRoomSubCtx;

typedef struct FieldRoomEntityOverlay {
    u8 prefix_00[0xA87C];
    s32 cur_a;
    s32 cur_b;
    s32 cur_c;
    s32 range_a;
    s32 start_a;
    s32 range_b;
    s32 start_b;
    s32 range_c;
    s32 start_c;
} FieldRoomEntityOverlay;

typedef struct FieldRoomMarker {
    u8 prefix_00[0x90];
    f32 pos_x;
    f32 pos_y;
    f32 pos_z;
    u8 tail_9c[0x34];
} FieldRoomMarker;

typedef struct FieldRoomGlowSlot {
    u32 palette_words[16];
    s32 anim_obj_ptr;
    s32 timer;
    s32 alpha;
    s32 alpha_step;
    u32 state_flags;
} FieldRoomGlowSlot;

typedef struct FieldRoomAnimObj {
    u8 prefix_00[0x60];
    u32 color_words[16];
} FieldRoomAnimObj;

typedef struct FieldRoomEventHeader {
    u8 prefix_00[0x28];
    u32 packed_event;
    u16 kind_id;
    u16 reserved_2e;
} FieldRoomEventHeader;

typedef struct FieldRoomManager {
    u8 mgr_prefix_00[0x10];
    u8 sub_context_10[0xD0B0];
    u8 door_ctrl_d0c0[0x170];
    s32 stream_slot_d230;
    u8 mgr_pad_d234[0x1FC4];
    u8 render_items_f1f8[0x5B8];
    s32 room_group_id;
    s32 current_area_id;
    s32 prev_area_id;
    s32 next_area_id;
    s32 selected_move_id;
    s32 move_variant_idx;
    u8 mgr_pad_f7c8[0x08];
    u8 audio_ctrl_f7d0[0xCF0];
    s32 slot_104c0;
    s32 slot_104c4;
    u8 mgr_pad_104c8[0x135E8];
    u8 audio_bank_23ab0[0x3140];
    FieldRoomMarker markers[4];
    s32 render_item_count_26f30;
    u8 mgr_pad_26f34[0x04];
    s32 active_flag_26f38;
    u8 mgr_pad_26f3c[0x04];
    s32 deferred_state_26f40;
    s32 deferred_move_26f44;
    s32 active_move_id;
    u8 mgr_pad_26f4c[0x04];
    s32 pending_move_id;
    s32 reserved_26f54;
    s32 pad_override_state;
    u8 mgr_pad_26f5c[0x1C];
    u32 phase_bitmask;
    u8 mgr_pad_26f7c[0x0A];
    u8 door_flag_6;
    u8 mgr_pad_26f87[0x01];
    s32 queued_move_id;
} FieldRoomManager;

STATIC_ASSERT(offsetof(FieldRoomPadOverlay, trigger_flags) == 0x132, "FieldRoomPadOverlay trigger_flags mismatch");
STATIC_ASSERT(sizeof(FieldRoomMoveEntry) == 0x24, "FieldRoomMoveEntry size mismatch");
STATIC_ASSERT(offsetof(FieldRoomMoveEntry, effect_id) == 0x04, "FieldRoomMoveEntry effect_id mismatch");
STATIC_ASSERT(offsetof(FieldRoomMoveEntry, target_flags) == 0x20, "FieldRoomMoveEntry target_flags mismatch");
STATIC_ASSERT(offsetof(FieldRoomUnitFlags, ready_flag) == 0x54, "FieldRoomUnitFlags ready_flag mismatch");
STATIC_ASSERT(offsetof(FieldRoomUnitFlags, bit_flags) == 0xBC, "FieldRoomUnitFlags bit_flags mismatch");
STATIC_ASSERT(offsetof(FieldRoomDoorCtrl, target_a) == 0x108, "FieldRoomDoorCtrl target_a mismatch");
STATIC_ASSERT(offsetof(FieldRoomDoorCtrl, current_c) == 0x11C, "FieldRoomDoorCtrl current_c mismatch");
STATIC_ASSERT(offsetof(FieldRoomDoorCtrl, active_byte) == 0x128, "FieldRoomDoorCtrl active_byte mismatch");
STATIC_ASSERT(offsetof(FieldRoomSubCtx, pending_move) == 0x5408, "FieldRoomSubCtx pending_move mismatch");
STATIC_ASSERT(offsetof(FieldRoomEntityOverlay, cur_a) == 0xA87C, "FieldRoomEntityOverlay cur_a mismatch");
STATIC_ASSERT(offsetof(FieldRoomEntityOverlay, start_c) == 0xA89C, "FieldRoomEntityOverlay start_c mismatch");
STATIC_ASSERT(sizeof(FieldRoomMarker) == 0xD0, "FieldRoomMarker size mismatch");
STATIC_ASSERT(offsetof(FieldRoomMarker, pos_x) == 0x90, "FieldRoomMarker pos_x mismatch");
STATIC_ASSERT(sizeof(FieldRoomGlowSlot) == 0x54, "FieldRoomGlowSlot size mismatch");
STATIC_ASSERT(offsetof(FieldRoomGlowSlot, state_flags) == 0x50, "FieldRoomGlowSlot state_flags mismatch");
STATIC_ASSERT(offsetof(FieldRoomAnimObj, color_words) == 0x60, "FieldRoomAnimObj color_words mismatch");
STATIC_ASSERT(offsetof(FieldRoomEventHeader, packed_event) == 0x28, "FieldRoomEventHeader packed_event mismatch");
STATIC_ASSERT(offsetof(FieldRoomEventHeader, kind_id) == 0x2C, "FieldRoomEventHeader kind_id mismatch");
STATIC_ASSERT(offsetof(FieldRoomManager, door_ctrl_d0c0) == 0xD0C0, "FieldRoomManager door_ctrl_d0c0 mismatch");
STATIC_ASSERT(offsetof(FieldRoomManager, stream_slot_d230) == 0xD230, "FieldRoomManager stream_slot_d230 mismatch");
STATIC_ASSERT(offsetof(FieldRoomManager, render_items_f1f8) == 0xF1F8, "FieldRoomManager render_items_f1f8 mismatch");
STATIC_ASSERT(offsetof(FieldRoomManager, room_group_id) == 0xF7B0, "FieldRoomManager room_group_id mismatch");
STATIC_ASSERT(offsetof(FieldRoomManager, current_area_id) == 0xF7B4, "FieldRoomManager current_area_id mismatch");
STATIC_ASSERT(offsetof(FieldRoomManager, slot_104c0) == 0x104C0, "FieldRoomManager slot_104c0 mismatch");
STATIC_ASSERT(offsetof(FieldRoomManager, audio_bank_23ab0) == 0x23AB0, "FieldRoomManager audio_bank_23ab0 mismatch");
STATIC_ASSERT(offsetof(FieldRoomManager, markers) == 0x26BF0, "FieldRoomManager markers mismatch");
STATIC_ASSERT(offsetof(FieldRoomManager, render_item_count_26f30) == 0x26F30, "FieldRoomManager render_item_count_26f30 mismatch");
STATIC_ASSERT(offsetof(FieldRoomManager, active_flag_26f38) == 0x26F38, "FieldRoomManager active_flag_26f38 mismatch");
STATIC_ASSERT(offsetof(FieldRoomManager, deferred_state_26f40) == 0x26F40, "FieldRoomManager deferred_state_26f40 mismatch");
STATIC_ASSERT(offsetof(FieldRoomManager, pending_move_id) == 0x26F50, "FieldRoomManager pending_move_id mismatch");
STATIC_ASSERT(offsetof(FieldRoomManager, phase_bitmask) == 0x26F78, "FieldRoomManager phase_bitmask mismatch");
STATIC_ASSERT(offsetof(FieldRoomManager, door_flag_6) == 0x26F86, "FieldRoomManager door_flag_6 mismatch");
STATIC_ASSERT(offsetof(FieldRoomManager, queued_move_id) == 0x26F88, "FieldRoomManager queued_move_id mismatch");

static inline void *field_room_unpack_ptr(s32 addr_val) {
    void *ptr = NULL;
    uintptr_t raw = (uintptr_t)(u32)addr_val;
    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static inline s32 field_room_pack_ptr(const void *ptr) {
    uintptr_t raw = 0;
    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)(u32)raw;
}

#endif /* FIELD_ROOM_STATE_H */
