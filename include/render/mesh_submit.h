#ifndef RENDER_MESH_SUBMIT_H
#define RENDER_MESH_SUBMIT_H

#include "common.h"

#define MESH_EFFECT_POOL_COUNT 1000
#define MESH_PI 3.1415927f
#define MESH_TWO_PI 6.2831855f
#define MESH_DEG_TO_RAD 0.017453292f
#define MESH_FOG_MAX_FACTOR 255.0f
#define MESH_U32_SIGN_BIT 0x80000000U
#define MESH_Z_PRESERVE_MASK 0xF000000FU
#define MESH_Z_VALUE_MASK 0x00FFFFFFU
#define MESH_ADC_CLEAR_MASK 0xFFFF7FFFU
#define MESH_ADC_ENABLE_BIT 0x00008000U
#define MESH_FOG_VAL_MASK 0x00000FF0U
#define MESH_MAT_FLAG_ALPHA_SHIFT 14U
#define MESH_MAT_FLAG_BILLBOARD_SHIFT 17U
#define MESH_OWNER_FLAG_ATTACH_SHIFT 19U

#define MESH_GS_ALPHA_CLEAR_MASK 0x000000FF000000FFULL
#define MESH_GS_ALPHA_VAL_NORMAL 0x0000008000000044ULL
#define MESH_GS_ALPHA_VAL_ADDITIVE 0x0000008000000048ULL
#define MESH_GS_REG40_CLEAR_MASK 0x000000FF000080FFULL
#define MESH_GS_REG40_SET_VAL 0x0000008000008080ULL
#define MESH_GS_BIT_32 (1ULL << 32)
#define MESH_GS_BIT_16 (1ULL << 16)

#define MESH_VP_A90C_MODE1 0x0E00
#define MESH_VP_A910_MODE1 0x8000
#define MESH_VP_A914_MODE1 0x8700
#define MESH_VP_A918_MODE1 0x7900
#define MESH_VP_A91C_MODE1 0x05F0

#define MESH_VP_A90C_DEFAULT 0x1000
#define MESH_VP_A914_DEFAULT 0x8800
#define MESH_VP_A918_DEFAULT 0x7800
#define MESH_VP_A91C_DEFAULT 0x06F0

typedef struct MichMeshOwnerSub {
    u8 reserved_00[0x08];
    s16 max_active_frames;
    u16 reserved_0a;
    u32 reserved_0c;
    u32 flags;
} MichMeshOwnerSub;

typedef struct MichMeshOwner {
    u8 reserved_00[0x40];
    s32 sub_addr;
} MichMeshOwner;

typedef struct MichMeshMaterial {
    u32 flags;
} MichMeshMaterial;

typedef struct MichMeshColorKey {
    f32 r;
    f32 g;
    f32 b;
    f32 a;
    s16 duration;
    u16 reserved_12;
    s32 next_addr;
} MichMeshColorKey;

typedef struct MichMeshMotionKey {
    s16 duration;
    u16 reserved_02;
    f32 rot_x;
    f32 rot_y;
    f32 rot_z;
    f32 scale;
    f32 speed;
    s32 next_addr;
} MichMeshMotionKey;

typedef struct MichMeshEmitterConfig {
    s16 max_active;
    s16 end_phase;
    s16 start_phase;
    s16 spawn_count;
    s16 max_life;
    s16 pitch_base;
    s16 yaw_base;
    s16 rot_x_jitter;
    s16 rot_y_jitter;
    u16 reserved_12;
    f32 spawn_radius_x;
    f32 spawn_radius_y;
    f32 spawn_radius_z;
    f32 init_rot_x;
    f32 init_rot_y;
    u8 reserved_28[0x10];
    f32 uv_size_u;
    f32 uv_size_v;
    f32 uv_step_u;
    f32 uv_step_v;
    f32 speed_z_min;
    f32 speed_z_max;
    f32 speed_x_min;
    f32 speed_x_max;
    f32 speed_y_min;
    f32 speed_y_max;
    u32 reserved_60;
    s32 motion_key_addr;
    u32 reserved_68;
    s32 color_key_addr;
} MichMeshEmitterConfig;

typedef struct MichMeshEmitterObj {
    s32 owner_addr;
    s32 reserved_04;
    s32 config_addr;
    s32 active_head_addr;
    s32 active_tail_addr;
    s32 mat_addr;
    s32 prev_link_addr;
    s32 next_link_addr;
    s32 bone_mat_addr;
    f32 pos_x;
    f32 pos_y;
    f32 pos_z;
    f32 rot_x;
    f32 rot_y;
    f32 rot_z;
    s32 active_count;
    s32 task_state;
    s16 reserved_44;
    s16 particle_count;
    s16 phase_step;
    s16 reserved_4a;
} MichMeshEmitterObj;

typedef struct MichMeshEffectNode {
    f32 pos_x;
    f32 pos_y;
    f32 pos_z;
    f32 dir_x;
    f32 dir_y;
    f32 dir_z;
    f32 rot_x;
    f32 rot_y;
    f32 rot_z;
    f32 uv_size_u;
    f32 uv_size_v;
    f32 u_offset;
    f32 v_offset;
    f32 scale;
    f32 speed_xy;
    f32 speed_z;
    s16 age;
    s16 color_frame;
    s16 motion_frame;
    s16 reserved_46;
    s32 color_key_addr;
    s32 motion_key_addr;
    s32 prev_addr;
    s32 next_addr;
} MichMeshEffectNode;

typedef struct MichMeshBoneTransform {
    MichMat44 local_mat;
    MichMat44 world_mat;
} MichMeshBoneTransform;

typedef struct MichMeshVertex {
    f32 s;
    f32 t;
    f32 q;
    u32 reserved_0c;
    u32 r;
    u32 g;
    u32 b;
    u32 a;
    u16 x;
    u16 pad_22;
    u16 y;
    u16 pad_26;
    u32 z_packed;
    u32 fog_adc;
} MichMeshVertex;

typedef struct MichMeshQuadPacket {
    MichMeshVertex verts[4];
} MichMeshQuadPacket;

typedef struct MichMeshGsSetup {
    u8 reserved_00[0x20];
    u64 reg_alpha;
    u64 reserved_28;
    u64 reg_test;
    u64 reserved_38;
    u64 reg_clamp;
    u64 reserved_48;
    u64 reg_50;
} MichMeshGsSetup;

typedef struct MichMeshViewportCfg {
    u8 reserved_00[0xA90C];
    s32 param_a90c;
    s32 param_a910;
    s32 param_a914;
    s32 param_a918;
    s32 param_a91c;
    u8 mode_flag;
} MichMeshViewportCfg;

STATIC_ASSERT(offsetof(MichMeshOwnerSub, flags) == 0x10, "MichMeshOwnerSub flags mismatch");
STATIC_ASSERT(offsetof(MichMeshOwner, sub_addr) == 0x40, "MichMeshOwner sub_addr mismatch");
STATIC_ASSERT(sizeof(MichMeshColorKey) == 0x18, "MichMeshColorKey size mismatch");
STATIC_ASSERT(sizeof(MichMeshMotionKey) == 0x1C, "MichMeshMotionKey size mismatch");
STATIC_ASSERT(offsetof(MichMeshEmitterConfig, color_key_addr) == 0x6C, "MichMeshEmitterConfig color_key_addr mismatch");
STATIC_ASSERT(sizeof(MichMeshEmitterObj) == 0x4C, "MichMeshEmitterObj size mismatch");
STATIC_ASSERT(sizeof(MichMeshEffectNode) == 0x58, "MichMeshEffectNode size mismatch");
STATIC_ASSERT(sizeof(MichMeshVertex) == 0x30, "MichMeshVertex size mismatch");
STATIC_ASSERT(sizeof(MichMeshQuadPacket) == 0xC0, "MichMeshQuadPacket size mismatch");
STATIC_ASSERT(offsetof(MichMeshGsSetup, reg_50) == 0x50, "MichMeshGsSetup reg_50 mismatch");
STATIC_ASSERT(offsetof(MichMeshViewportCfg, mode_flag) == 0xA920, "MichMeshViewportCfg mode_flag mismatch");

#endif /* RENDER_MESH_SUBMIT_H */
