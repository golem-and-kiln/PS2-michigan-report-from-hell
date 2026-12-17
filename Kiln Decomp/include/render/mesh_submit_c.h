#ifndef RENDER_MESH_SUBMIT_C_H
#define RENDER_MESH_SUBMIT_C_H

#include "common.h"
#include "types/all_types.h"

#define MESH_BONE_TAG_MIKEOYA  0x0041594F454B494DULL
#define MESH_BONE_TAG_L_HAND_A 0x415F444E41485F4CULL

#define MESH_COLOR_TAG_FFF0    0xFFF0U
#define MESH_COLOR_TAG_FF00    0xFF00U
#define MESH_COLOR_TAG_EFF1    0xEFF1U
#define MESH_COLOR_TAG_EFF0    0xEFF0U

typedef struct MichMeshPresetEntry {
    u32 duration;
    s16 mode;
    s16 width;
    s16 height;
    s16 flag;
} MichMeshPresetEntry;

typedef struct MichMeshRigSlot {
    u8 reserved_00[0x70];
    s32 target_handle;
    u8 reserved_74[0xBAC];
    u8 target_block[0x100];
} MichMeshRigSlot;

typedef struct MichMeshAuxSlot {
    u8 reserved_00[0xD0];
} MichMeshAuxSlot;

typedef struct MichMeshAnimChannelBlock {
    u8 anim_state[0x2C];
    u16 channel_id;
    u16 reserved_2e;
    f32 vec_a[4];
    u8 reserved_40[0x30];
    f32 vec_b[4];
    u8 reserved_80[0x10];
} MichMeshAnimChannelBlock;

typedef struct MichMeshTransformMat {
    u8 reserved_00[0x10];
    f32 row0[4];
    f32 row1[4];
    f32 row2_xyz[3];
    u16 mat_flags;
    u16 reserved_3e;
} MichMeshTransformMat;

typedef struct MichMeshSlotUnit {
    u8 reserved_00[0xD20];
    const MichMeshPresetEntry *preset_entry;
    u32 slot_val_0;
    void *param_ptr_10;
    void *param_ptr_1fb0;
    void *param_ptr_1fc8;
    void *param_ptr_20d8;
    u32 param_251c;
    MichRectConfig rect_d3c;
    MichRectConfig rect_d50;
    u32 slot_flags_d64;
    s16 active_preset_id;
    s16 reserved_d6a;
    s32 stamina_d6c;
    s32 preset_w;
    s32 preset_h;
    f32 height_offset_d78;
    f32 pos_d7c[3];
    f32 rot_d88[3];
    u8 reserved_d94[0x3C];
    u8 aux_buf_dd0[0x30];
    u8 reserved_e00[0x1F80];
    s16 state_2d80;
    s16 state_2d82;
    s16 state_2d84;
    s16 state_2d86;
    s16 mode_2d88;
    s16 pose_state_2d8a;
    s16 input_mode_2d8c;
    s16 reserved_2d8e;
    u32 move_x_2d90;
    u32 pad_2d94;
    u32 move_y_2d98;
    u32 pad_2d9c;
    u32 step_accum_2da0;
    s16 idle_step_2da4;
    u8 reserved_2da6[0x0A];
    MichMeshAnimChannelBlock anim_blocks[4];
    u32 hit_slot_2ff0;
    u8 reserved_2ff4[0x2C];
    u32 cam_saved_yaw_3020;
    u8 reserved_3024[0x20];
    u32 cam_param_3044;
    u8 reserved_3048[0x3C];
    f32 fov_angle;
    u8 reserved_3088[0x08];
    u32 zoom_idx_3090;
    u8 reserved_3094[0x24];
    u32 cam_mode_30b8;
    u32 reserved_30bc;
    u32 cam_state_a_30c0;
    u32 cam_state_b_30c4;
    s32 cam_param_a_30c8;
    u32 cam_param_b_30cc;
    u8 reserved_30d0[0x10];
    u32 cam_aux_30e0;
    u32 cam_lock_30e4;
    u32 cam_aux_30e8;
    u32 reserved_30ec;
    u32 cam_range_a_30f0;
    f32 cam_dist_30f4;
    u32 cam_range_b_30f8;
    u8 reserved_30fc[0x20];
    u32 lock_flag_311c;
    u32 airborne_flag_3120;
    u32 reserved_3124;
    u32 player_state_3128;
    u32 clip_active_312c;
    u32 step_event_3130;
    u32 reserved_3134;
    s32 unit_ready_3138;
    s32 interact_flag_313c;
    s32 turn_mode_3140;
    u8 reserved_3144[0x1C];
    MichMeshTransformMat transform_mat;
    u8 reserved_31a0[0x20];
    MichMeshAnimChannelBlock extra_blocks[2];
    u8 fade_mode_32e0;
    u8 fade_param_32e1;
    u8 reserved_32e2[0x06];
    u8 slow_move_32e8;
    u8 reserved_32e9[0x03];
    void *owner_b;
} MichMeshSlotUnit;

typedef struct MichMeshRigManager {
    u32 reserved_00;
    s32 bone_handle_04;
    s32 bone_handle_08;
    s32 bone_handle_0c;
    s32 bone_handle_10;
    u8 reserved_14[0x0C];
    MichMeshRigSlot slots[4];
    MichMeshAuxSlot aux_slots[3];
    u32 aux_active_flag;
    u8 reserved_3714[0x32FC];
    MichMeshSlotUnit units[4];
    s32 reserved_135d0;
    s32 reserved_135d4;
    s16 active_unit_count;
    s16 reserved_135da;
    u32 slot_bound[4];
} MichMeshRigManager;

typedef struct MichMeshSourceData {
    u32 slot_val_0;
    u8 reserved_04[0x0C];
    u8 block_10[0x1FA0];
    u8 block_1fb0[0x18];
    u8 block_1fc8[0x110];
    u8 block_20d8[0x110];
    u8 block_21e8[0x334];
    u32 param_251c;
} MichMeshSourceData;

STATIC_ASSERT(sizeof(MichMeshPresetEntry) == 0x0C, "MichMeshPresetEntry size mismatch");
STATIC_ASSERT(sizeof(MichMeshRigSlot) == 0xD20, "MichMeshRigSlot size mismatch");
STATIC_ASSERT(sizeof(MichMeshAuxSlot) == 0xD0, "MichMeshAuxSlot size mismatch");
STATIC_ASSERT(sizeof(MichMeshAnimChannelBlock) == 0x90, "MichMeshAnimChannelBlock size mismatch");
STATIC_ASSERT(sizeof(MichMeshTransformMat) == 0x40, "MichMeshTransformMat size mismatch");
STATIC_ASSERT(offsetof(MichMeshSourceData, param_251c) == 0x251C, "MichMeshSourceData param_251c mismatch");

#endif /* RENDER_MESH_SUBMIT_C_H */
