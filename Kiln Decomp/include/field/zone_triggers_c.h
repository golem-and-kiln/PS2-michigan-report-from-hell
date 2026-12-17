#ifndef FIELD_ZONE_TRIGGERS_C_H
#define FIELD_ZONE_TRIGGERS_C_H

#include <stdint.h>
#include <string.h>

#include "common.h"
#include "types/all_types.h"

typedef struct FieldZoneMoveEntry {
    s16 map_id;
    s16 sub_mode;
    s16 effect_id;
    s16 entry_pad_06;
    f32 vec_08[3];
    f32 vec_14[3];
    u16 target_flags;
    u16 entry_pad_22;
} FieldZoneMoveEntry;

typedef struct FieldZoneFogPreset {
    s32 fog_near;
    s32 fog_far;
    s32 fog_r;
    s32 fog_g;
    s32 fog_b;
    s32 audio_mode;
} FieldZoneFogPreset;

typedef struct FieldZoneDoorCtrl {
    s32 map_id;
    s32 area_id;
    u8 door_pad_08[0xD34];
    u8 audio_slot_d3c[0x14];
    u8 audio_slot_d50[0x10];
} FieldZoneDoorCtrl;

typedef struct FieldZoneExtData {
    u8 ext_pad_0000[0x418];
    s32 map_index_plus1;
    s32 area_index;
    u8 ext_pad_0420[0xD60];
    u8 anim_bank_1180[0xF58];
    u8 anim_bank_20d8[0x110];
    u8 anim_bank_21e8[0x334];
    s32 handle_251c;
    s32 ptr_slot_2520;
} FieldZoneExtData;

typedef struct FieldZoneExtPair {
    u8 pair_pad_0000[0x2FFC];
    s32 clear_flag_2ffc;
    s32 active_flag_3000;
} FieldZoneExtPair;

typedef struct FieldZoneCamPair {
    u8 cam_bytes[0x24];
} FieldZoneCamPair;

typedef struct FieldZoneSubContext {
    u8 sub_pad_0000[0x04];
    u8 init_flag_0004;
    u8 sub_pad_0005[0x0B];
    u8 event_ctx_0010[0x160];
    u8 cam_ctx_0170[0x200];
    u8 core_ctx_0370[0x4B0];
    u8 render_ctx_0820[0xF90];
    u8 actor_ctx_17B0[0x2D00];
    u8 actor_ctx_44B0[0xED4];
    s32 ext_data_5384;
    s16 map_id_5388;
    s16 area_id_538a;
    u8 render_slot_538c[4];
    FieldZoneCamPair cam_pairs_5390[2];
    u8 sub_pad_53d8[0x04];
    s32 state_53dc;
    s32 state_53e0;
    s32 state_53e4;
    s32 state_53e8;
    s32 state_53ec;
    s32 state_53f0;
    u8 sub_pad_53f4[0x08];
    s32 state_53fc;
    s32 state_5400;
    u8 sub_pad_5404[0x04];
    s32 pending_move_5408;
    u8 sub_pad_540c[0x1C];
    s32 state_5428;
    s32 state_542c;
    s32 state_5430;
    s32 state_5434;
    s32 state_5438;
    u8 sub_pad_543c[0x0C];
    s32 state_5448;
    s32 state_544c;
    s32 state_5450;
    s32 state_5454;
    s32 state_5458;
    u8 sub_pad_545c[0x0C];
    s32 state_5468;
    s32 state_546c;
    s32 state_5470;
    s32 state_5474;
    u8 sub_pad_5478[0x10];
    s32 state_5488;
    s32 state_548c;
    u8 actor_list_5490[0x7C10];
    s32 reset_flag_d0a0;
} FieldZoneSubContext;

typedef struct FieldZoneTrackOverlay {
    u8 track_pad_00[0x0C];
    u32 track_flags_0c;
} FieldZoneTrackOverlay;

typedef struct FieldZoneManager {
    u8 mgr_pad_0000[0x10];
    FieldZoneSubContext sub_ctx;
    u8 mgr_pad_d0b4[0x0C];
    u8 door_ctrl_d0c0[0x170];
    s32 stream_slot_d230;
    u8 mgr_pad_d234[0x117C];
    u8 anim_e3b0[0xE40];
    u8 render_items_f1f0[0x558];
    s32 ext_data_f748;
    u8 mgr_pad_f74c[0x24];
    f32 pos_buf_f770[4];
    f32 rot_buf_f780[4];
    u8 mgr_pad_f790[0x20];
    s32 room_group_id;
    s32 current_area_id;
    s32 prev_area_id;
    s32 next_area_id;
    u8 mgr_pad_f7c0[0x10];
    u8 audio_ctrl_f7d0[0xCF0];
    s32 slot_104c0;
    s32 slot_104c4;
    s32 slot_104c8;
    s32 slot_104cc;
    s32 slot_104d0;
    u8 mgr_pad_104d4[0x135DC];
    u8 audio_bank_23ab0[0x3140];
    u8 markers_26bf0[0x340];
    s32 render_item_count_26f30;
    s32 mode_state_26f34;
    s32 active_flag_26f38;
    u8 mgr_pad_26f3c[0x08];
    s32 deferred_move_26f44;
    s32 active_move_id;
    s32 pending_event_a;
    u8 mgr_pad_26f50[0x04];
    s32 audio_mute_flag;
    u8 mgr_pad_26f58[0x04];
    s32 pending_event_b;
    s32 pending_event_c;
    s32 transition_mode;
    u8 mgr_pad_26f68[0x04];
    s32 cutscene_lock_flag;
} FieldZoneManager;

STATIC_ASSERT(sizeof(FieldZoneMoveEntry) == 0x24, "FieldZoneMoveEntry size mismatch");
STATIC_ASSERT(offsetof(FieldZoneMoveEntry, vec_08) == 0x08, "FieldZoneMoveEntry vec_08 mismatch");
STATIC_ASSERT(offsetof(FieldZoneMoveEntry, vec_14) == 0x14, "FieldZoneMoveEntry vec_14 mismatch");
STATIC_ASSERT(offsetof(FieldZoneDoorCtrl, audio_slot_d3c) == 0xD3C, "FieldZoneDoorCtrl audio_slot_d3c mismatch");
STATIC_ASSERT(offsetof(FieldZoneDoorCtrl, audio_slot_d50) == 0xD50, "FieldZoneDoorCtrl audio_slot_d50 mismatch");
STATIC_ASSERT(offsetof(FieldZoneExtData, map_index_plus1) == 0x418, "FieldZoneExtData map_index_plus1 mismatch");
STATIC_ASSERT(offsetof(FieldZoneExtData, anim_bank_1180) == 0x1180, "FieldZoneExtData anim_bank_1180 mismatch");
STATIC_ASSERT(offsetof(FieldZoneExtData, anim_bank_20d8) == 0x20D8, "FieldZoneExtData anim_bank_20d8 mismatch");
STATIC_ASSERT(offsetof(FieldZoneExtData, anim_bank_21e8) == 0x21E8, "FieldZoneExtData anim_bank_21e8 mismatch");
STATIC_ASSERT(offsetof(FieldZoneExtData, handle_251c) == 0x251C, "FieldZoneExtData handle_251c mismatch");
STATIC_ASSERT(offsetof(FieldZoneExtData, ptr_slot_2520) == 0x2520, "FieldZoneExtData ptr_slot_2520 mismatch");
STATIC_ASSERT(offsetof(FieldZoneExtPair, clear_flag_2ffc) == 0x2FFC, "FieldZoneExtPair clear_flag_2ffc mismatch");
STATIC_ASSERT(offsetof(FieldZoneExtPair, active_flag_3000) == 0x3000, "FieldZoneExtPair active_flag_3000 mismatch");
STATIC_ASSERT(offsetof(FieldZoneSubContext, ext_data_5384) == 0x5384, "FieldZoneSubContext ext_data_5384 mismatch");
STATIC_ASSERT(offsetof(FieldZoneSubContext, pending_move_5408) == 0x5408, "FieldZoneSubContext pending_move_5408 mismatch");
STATIC_ASSERT(offsetof(FieldZoneSubContext, actor_list_5490) == 0x5490, "FieldZoneSubContext actor_list_5490 mismatch");
STATIC_ASSERT(offsetof(FieldZoneSubContext, reset_flag_d0a0) == 0xD0A0, "FieldZoneSubContext reset_flag_d0a0 mismatch");
STATIC_ASSERT(offsetof(FieldZoneManager, door_ctrl_d0c0) == 0xD0C0, "FieldZoneManager door_ctrl_d0c0 mismatch");
STATIC_ASSERT(offsetof(FieldZoneManager, stream_slot_d230) == 0xD230, "FieldZoneManager stream_slot_d230 mismatch");
STATIC_ASSERT(offsetof(FieldZoneManager, anim_e3b0) == 0xE3B0, "FieldZoneManager anim_e3b0 mismatch");
STATIC_ASSERT(offsetof(FieldZoneManager, ext_data_f748) == 0xF748, "FieldZoneManager ext_data_f748 mismatch");
STATIC_ASSERT(offsetof(FieldZoneManager, pos_buf_f770) == 0xF770, "FieldZoneManager pos_buf_f770 mismatch");
STATIC_ASSERT(offsetof(FieldZoneManager, rot_buf_f780) == 0xF780, "FieldZoneManager rot_buf_f780 mismatch");
STATIC_ASSERT(offsetof(FieldZoneManager, room_group_id) == 0xF7B0, "FieldZoneManager room_group_id mismatch");
STATIC_ASSERT(offsetof(FieldZoneManager, current_area_id) == 0xF7B4, "FieldZoneManager current_area_id mismatch");
STATIC_ASSERT(offsetof(FieldZoneManager, next_area_id) == 0xF7BC, "FieldZoneManager next_area_id mismatch");
STATIC_ASSERT(offsetof(FieldZoneManager, audio_ctrl_f7d0) == 0xF7D0, "FieldZoneManager audio_ctrl_f7d0 mismatch");
STATIC_ASSERT(offsetof(FieldZoneManager, slot_104c0) == 0x104C0, "FieldZoneManager slot_104c0 mismatch");
STATIC_ASSERT(offsetof(FieldZoneManager, slot_104d0) == 0x104D0, "FieldZoneManager slot_104d0 mismatch");
STATIC_ASSERT(offsetof(FieldZoneManager, audio_bank_23ab0) == 0x23AB0, "FieldZoneManager audio_bank_23ab0 mismatch");
STATIC_ASSERT(offsetof(FieldZoneManager, markers_26bf0) == 0x26BF0, "FieldZoneManager markers_26bf0 mismatch");
STATIC_ASSERT(offsetof(FieldZoneManager, render_item_count_26f30) == 0x26F30, "FieldZoneManager render_item_count_26f30 mismatch");
STATIC_ASSERT(offsetof(FieldZoneManager, active_flag_26f38) == 0x26F38, "FieldZoneManager active_flag_26f38 mismatch");
STATIC_ASSERT(offsetof(FieldZoneManager, pending_event_b) == 0x26F5C, "FieldZoneManager pending_event_b mismatch");
STATIC_ASSERT(offsetof(FieldZoneManager, transition_mode) == 0x26F64, "FieldZoneManager transition_mode mismatch");
STATIC_ASSERT(offsetof(FieldZoneManager, cutscene_lock_flag) == 0x26F6C, "FieldZoneManager cutscene_lock_flag mismatch");

static inline void *field_zt_unpack_ptr(s32 addr_val) {
    void *ptr = NULL;
    uintptr_t raw = (uintptr_t)(u32)addr_val;
    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static inline s32 field_zt_pack_ptr(const void *ptr) {
    uintptr_t raw = 0;
    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)(u32)raw;
}

static inline s32 field_zt_pack_fn(s32 (*fn)(s32)) {
    uintptr_t raw = 0;
    memcpy(&raw, &fn, sizeof(raw));
    return (s32)(u32)raw;
}

#define FIELD_CUTSCENE_SPECIAL_ID 0x8000001CU

#endif /* FIELD_ZONE_TRIGGERS_C_H */
