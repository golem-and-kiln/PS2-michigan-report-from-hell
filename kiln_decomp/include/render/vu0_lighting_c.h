#ifndef RENDER_VU0_LIGHTING_C_H
#define RENDER_VU0_LIGHTING_C_H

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

#define VU0_TAG_FACE           0x45434146
#define VU0_TRACK_FLAG_4000    0x40000000U
#define VU0_TRACK_MASK_BFFF    0xBFFFFFFFU
#define VU0_HANDLE_SCALE_ONE   1.0f

typedef struct MichVu0Handle {
    s32 load_status_00;
    u8 reserved_04[0x1C];
    s32 slot_table_ptr_20;
    u8 reserved_24[0x4C];
    s32 handle_state_70;
    u8 reserved_74[0x0C];
    MichVec3 pos_80;
    f32 pad_8c;
    MichVec3 interp_pos_90;
    f32 pad_9c;
} MichVu0Handle;

typedef struct MichVu0SlotTable {
    u8 reserved_00[0x0A];
    u16 slot_count_0a;
    u8 reserved_0c[0x34];
    s32 slot_ptrs_40[1];
} MichVu0SlotTable;

typedef struct MichVu0Track {
    u8 reserved_00[0x0C];
    u32 flags_0c;
} MichVu0Track;

typedef struct MichVu0AnimSlot24 {
    u8 bytes_00[0x24];
} MichVu0AnimSlot24;

typedef struct MichVu0SubObj54 {
    u8 reserved_00[0x54];
    s32 mode_54;
} MichVu0SubObj54;

typedef struct MichVu0Actor {
    u8 reserved_00[0x20];
    MichVu0Handle handle_20;
    u8 reserved_c0[0x30];
    s32 track_ptr_f0;
    u8 reserved_f4[0x04];
    MichVu0AnimSlot24 anim_slots_f8[80];
    u8 reserved_c38[0x08];
    u8 sub_c40[0x8C];
    u8 active_flag_ccc;
    u8 reserved_ccd[0x03];
    MichVec3 interp_pos_cd0;
    u8 reserved_cdc[0x14];
    MichVec3 interp_vel_cf0;
    f32 pad_cfc;
    s32 interp_steps_d00;
    u8 reserved_d04[0x04];
    s32 anim_timer_d08;
    s16 interp_flag_d0c;
    s16 mat_init_d0e;
    s16 face_active_d10;
    s16 pad_d12;
    s32 face_idx_d14;
} MichVu0Actor;

typedef struct MichVu0PosBlock10 {
    u8 reserved_00[0x10];
    MichVec3 pos_10;
} MichVu0PosBlock10;

typedef struct MichVu0PosBlock20 {
    u8 reserved_00[0x20];
    MichVec3 pos_20;
} MichVu0PosBlock20;

typedef struct MichVu0LightSlot {
    u8 reserved_00[0x40];
    s32 pos_block20_ptr_40;
    u8 reserved_44[0x08];
    s32 pos_block10_ptr_4c;
    u8 reserved_50[0x10];
} MichVu0LightSlot;

typedef struct MichVu0LightManager {
    s32 active_task_00;
    u8 reserved_04[0x0C];
    MichVu0LightSlot slots_10[50];
    s32 base_offset_12d0;
    u8 reserved_12d4[0x04];
    u8 target_a_12d8[4];
    u8 target_b_12dc[4];
} MichVu0LightManager;

typedef struct MichVu0LightNode {
    s32 owner_ptr_00;
    s32 slot_ptr_04;
    u8 reserved_08[0x04];
    s32 kind_0c;
    s32 node_param_a;
    s32 node_param_b;
} MichVu0LightNode;

STATIC_ASSERT(offsetof(MichVu0Handle, handle_state_70) == 0x70, "MichVu0Handle handle_state_70 mismatch");
STATIC_ASSERT(offsetof(MichVu0Handle, pos_80) == 0x80, "MichVu0Handle pos_80 mismatch");
STATIC_ASSERT(offsetof(MichVu0Handle, interp_pos_90) == 0x90, "MichVu0Handle interp_pos_90 mismatch");
STATIC_ASSERT(sizeof(MichVu0Handle) == 0xA0, "MichVu0Handle size mismatch");
STATIC_ASSERT(offsetof(MichVu0Actor, track_ptr_f0) == 0xF0, "MichVu0Actor track_ptr_f0 mismatch");
STATIC_ASSERT(offsetof(MichVu0Actor, anim_slots_f8) == 0xF8, "MichVu0Actor anim_slots_f8 mismatch");
STATIC_ASSERT(offsetof(MichVu0Actor, sub_c40) == 0xC40, "MichVu0Actor sub_c40 mismatch");
STATIC_ASSERT(offsetof(MichVu0Actor, active_flag_ccc) == 0xCCC, "MichVu0Actor active_flag_ccc mismatch");
STATIC_ASSERT(offsetof(MichVu0Actor, interp_pos_cd0) == 0xCD0, "MichVu0Actor interp_pos_cd0 mismatch");
STATIC_ASSERT(offsetof(MichVu0Actor, interp_vel_cf0) == 0xCF0, "MichVu0Actor interp_vel_cf0 mismatch");
STATIC_ASSERT(offsetof(MichVu0Actor, interp_steps_d00) == 0xD00, "MichVu0Actor interp_steps_d00 mismatch");
STATIC_ASSERT(offsetof(MichVu0Actor, anim_timer_d08) == 0xD08, "MichVu0Actor anim_timer_d08 mismatch");
STATIC_ASSERT(offsetof(MichVu0Actor, face_active_d10) == 0xD10, "MichVu0Actor face_active_d10 mismatch");
STATIC_ASSERT(offsetof(MichVu0Actor, face_idx_d14) == 0xD14, "MichVu0Actor face_idx_d14 mismatch");
STATIC_ASSERT(sizeof(MichVu0LightSlot) == 0x60, "MichVu0LightSlot size mismatch");
STATIC_ASSERT(offsetof(MichVu0LightManager, base_offset_12d0) == 0x12D0, "MichVu0LightManager base_offset_12d0 mismatch");
STATIC_ASSERT(offsetof(MichVu0LightManager, target_a_12d8) == 0x12D8, "MichVu0LightManager target_a_12d8 mismatch");
STATIC_ASSERT(offsetof(MichVu0LightManager, target_b_12dc) == 0x12DC, "MichVu0LightManager target_b_12dc mismatch");

#endif /* RENDER_VU0_LIGHTING_C_H */
