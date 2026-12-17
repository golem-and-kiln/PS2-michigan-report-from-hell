#ifndef RENDER_VU0_LIGHTING_H
#define RENDER_VU0_LIGHTING_H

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

#define VU0_GMDF_MAGIC           0x46444D47U
#define VU0_VIF_FLUSH            0x11000000U
#define VU0_DMA_ID_NEXT          2U
#define VU0_DMA_ID_REF           3U
#define VU0_DMA_FLAGS_REF        0x3000U
#define VU0_DMA_FLAGS_NEXT       0x2000U
#define VU0_DMA_ID_SHIFT         12U
#define VU0_DMA_ID_MASK          0x7000U
#define VU0_LIGHT_FLOAT_ONE      1.0f

typedef void (*MichVu0ObjCallback)(void *node);
typedef void (*MichVu0SubmitCallback)(void *node, s32 dmatag_addr);

typedef struct MichVu0DmaTag {
    u16 qwc;
    u16 flags;
    u32 addr;
    u32 vif0;
    u32 vif1;
} MichVu0DmaTag;

typedef struct MichVu0RenderView {
    u8 reserved_00[0x10];
    MichMat44 mat_10;
    MichMat44 mat_50;
    MichMat44 mat_90;
    u8 reserved_d0[0x3C];
    f32 f_cc;
    u8 reserved_e0[0x3C];
    f32 f_14c;
    u8 reserved_160[0x18];
    f32 f_148_pad;
    u8 reserved_17c[0x04];
    MichVu0DmaTag dmatag_160;
    u8 reserved_170_pad[0x10];
} MichVu0RenderView;

/* Exact 0x1C0-byte view block inside MichVu0Node::views_40[2]. */
typedef struct MichVu0NodeView {
    u8 reserved_00[0x50];
    MichMat44 mat_50;
    MichMat44 mat_90;
    MichMat44 mat_d0;
    MichMat44 mat_110;
    MichMat44 mat_150;
    u8 reserved_190[0x30];
} MichVu0NodeView;

typedef struct MichVu0Mat110View {
    u8 reserved_00[0xCC];
    f32 f_cc;
    u8 reserved_d0[0x4C];
    f32 col3_11c;
    u8 reserved_120[0x0C];
    f32 col3_12c;
    u8 reserved_130[0x0C];
    f32 col3_13c;
    u8 reserved_140[0x0C];
    f32 f_14c;
    u8 reserved_150[0x10];
    MichVu0DmaTag dmatag_160;
    u8 reserved_170[0x18];
    f32 f_188;
    u8 reserved_18c[0x34];
} MichVu0Mat110View;

typedef struct MichVu0TexEntry {
    u8 reserved_00[0x08];
    s32 name_offset_08;
    u32 pad_0c;
} MichVu0TexEntry;

typedef struct MichVu0GridTable {
    s16 w_00;
    s16 h_02;
    s32 entries_addr_04;
} MichVu0GridTable;

typedef struct MichVu0GridSlot40 {
    u8 reserved_00[0x04];
    u32 slot_state_04;
    u32 slot_param_08;
    u32 slot_index_0c;
    u8 data_10[0x14];
    u32 slot_flags_24;
    u8 reserved_28[0x08];
    u32 flags_30;
    u32 slot_tag_34;
    u8 reserved_38[0x08];
} MichVu0GridSlot40;

typedef struct MichVu0PatchEntry40 {
    u8 reserved_00[0x04];
    s32 view_addr_a_04;
    u8 reserved_08[0x0C];
    s32 view_addr_b_14;
    u8 reserved_18[0x0C];
    s32 view_addr_c_24;
    u8 reserved_28[0x0C];
    s32 grp_addr_34;
    u8 reserved_38[0x08];
} MichVu0PatchEntry40;

typedef struct MichVu0PatchList {
    s32 list_base_00;
    u32 count_04;
    u8 reserved_08[0xA8];
    MichVu0PatchEntry40 entries_b0[1];
} MichVu0PatchList;

typedef struct MichVu0Group18 {
    s32 offsets_00[2];
    s32 offset_08;
    s16 count_0c;
    s16 pad_0e;
    MichVu0DmaTag tags_10[2];
} MichVu0Group18;

typedef struct MichVu0Group1C {
    s32 offsets_00[2];
    s32 offset_08;
    u16 count_0c;
    u16 pad_0e;
} MichVu0Group1C;

typedef struct MichVu0MeshGroup {
    s32 views_00[2];
    s32 pkt_08;
    s16 count_0c;
    s16 pad_0e;
    u32 flags_10;
    u32 flags_14;
    u8 reserved_18[0x18];
} MichVu0MeshGroup;

typedef struct MichVu0TexMeta {
    u8 reserved_00[0x0C];
    u32 flags_0c;
    u8 reserved_10[0x20];
    u64 tex0_30;
} MichVu0TexMeta;

typedef struct MichVu0LightRig {
    u32 enabled_00;
    u8 reserved_04[0x0C];
    MichVec4 dir_10;
    MichVec4 dir_20;
    MichVec4 dir_30;
    MichVec4 col_40;
    MichVec4 col_50;
    MichVec4 col_60;
    MichVec4 amb_70;
} MichVu0LightRig;

typedef struct MichVu0SlotHeader {
    u32 magic_00;
    u32 version_04;
    u16 kind_08;
    u16 child_count_0a;
    s16 render_slot_0c;
    u16 tex_count_0e;
    u32 flags_10;
    s32 offset_14;
    s32 offset_18;
    s32 offset_1c;
    s32 offset_20;
    s16 init_tag_24;
    u16 count_26;
    s32 offset_28;
    s32 offset_2c;
    s32 offset_30;
    s32 offset_34;
    u8 reserved_38[0x08];
    s32 child_ptrs_40[1];
} MichVu0SlotHeader;

typedef struct MichVu0Node {
    u32 type_00;
    u32 reserved_04;
    s16 s16_08;
    u16 child_count_0a;
    u32 flags_0c;
    u8 reserved_10[0x10];
    s32 slot_header_20;
    u32 reserved_24;
    MichVec3 pos_28;
    MichVec3 rot_34;
    MichVu0DmaTag dmatags_30[2]; /* 0x40..0x5F overlaps views_40? Wait: tags are at +0x30 in GMDF init */
} MichVu0NodeDmaOverlay;

typedef struct MichVu0ModelNode {
    u32 type_00;
    u32 reserved_04;
    s16 s16_08;
    u16 child_count_0a;
    u32 flags_0c;
    u8 reserved_10[0x10];
    s32 slot_header_20;
    u32 reserved_24;
    MichVec3 pos_28;
    MichVec3 rot_34;
    u8 views_40[0x380];
    u8 reserved_3c0[0x10];
    u16 u16_3d0;
    u16 u16_3d2;
    u16 reserved_3d4;
    u16 u16_3d6;
    s32 parent_3d8;
    u32 reserved_3dc;
    s32 primary_group_3e0;
    s32 aux_3e4;
    u32 reserved_3e8;
    f32 radius_3ec;
    u32 reserved_3f0;
    s16 lod_mesh_idx_3f4;
    s16 extra_count_3f6;
    f32 f_3f8;
    f32 f_3fc;
    u32 reserved_400;
    f32 f_404;
    s32 extra_groups_408;
    u32 reserved_40c;
    MichVec3 alt_pos_410;
    MichVec3 alt_rot_41c;
    s32 cb_428;
    u32 reserved_42c;
    s32 cb_430;
    u8 reserved_434[0x1C];
    s32 children_450[1];
} MichVu0ModelNode;

typedef struct MichVu0RootNode {
    u32 type_00;
    u32 reserved_04;
    s16 s16_08;
    u16 child_count_0a;
    u32 flags_0c;
    u8 reserved_10[0x10];
    s32 slot_header_20;
    u32 reserved_24;
    MichVec3 pos_28;
    MichVec3 rot_34;
    MichVu0DmaTag dmatags_40[2]; /* unused placeholder */
    u8 reserved_60[0x10];
    s32 light_70;
    s16 type_74;
    s16 lod_mesh_idx_76;
    f32 f_78;
    u32 reserved_7c;
    MichVec3 rot_80;
    u32 reserved_8c;
    MichVec3 pos_90;
    MichVec3 scale_9c;
    u8 reserved_a8[0x10];
    s16 mode_b8;
    s16 pad_ba;
    s32 buf_bc;
} MichVu0RootNode;

typedef struct MichVu0BBoxNode {
    u8 reserved_00[0x28];
    MichVec3 pos_28;
    u8 reserved_34[0x3C];
    MichVec3 cached_70;
    u8 reserved_7c[0x384];
    u32 vis_flag_400;
} MichVu0BBoxNode;

typedef struct MichVu0PosState {
    u8 reserved_00[0x30];
    MichVec3 pos_30;
} MichVu0PosState;

typedef struct MichVu0MeshLightEntry {
    u8 reserved_00[0x70];
    MichMat44 light_col_70;
} MichVu0MeshLightEntry;

STATIC_ASSERT(sizeof(MichVu0DmaTag) == 0x10, "MichVu0DmaTag size mismatch");
STATIC_ASSERT(sizeof(MichVu0NodeView) == 0x1C0, "MichVu0NodeView size mismatch");
STATIC_ASSERT(sizeof(MichVu0Mat110View) == 0x1C0, "MichVu0Mat110View size mismatch");
STATIC_ASSERT(sizeof(MichVu0MeshGroup) == 0x30, "MichVu0MeshGroup size mismatch");
STATIC_ASSERT(sizeof(MichVu0GridSlot40) == 0x40, "MichVu0GridSlot40 size mismatch");
STATIC_ASSERT(sizeof(MichVu0PatchEntry40) == 0x40, "MichVu0PatchEntry40 size mismatch");
STATIC_ASSERT(offsetof(MichVu0ModelNode, pos_28) == 0x28, "MichVu0ModelNode pos_28 mismatch");
STATIC_ASSERT(offsetof(MichVu0ModelNode, rot_34) == 0x34, "MichVu0ModelNode rot_34 mismatch");
STATIC_ASSERT(offsetof(MichVu0ModelNode, parent_3d8) == 0x3D8, "MichVu0ModelNode parent_3d8 mismatch");
STATIC_ASSERT(offsetof(MichVu0ModelNode, primary_group_3e0) == 0x3E0, "MichVu0ModelNode primary_group_3e0 mismatch");
STATIC_ASSERT(offsetof(MichVu0ModelNode, extra_count_3f6) == 0x3F6, "MichVu0ModelNode extra_count_3f6 mismatch");
STATIC_ASSERT(offsetof(MichVu0ModelNode, extra_groups_408) == 0x408, "MichVu0ModelNode extra_groups_408 mismatch");
STATIC_ASSERT(offsetof(MichVu0ModelNode, cb_428) == 0x428, "MichVu0ModelNode cb_428 mismatch");
STATIC_ASSERT(offsetof(MichVu0ModelNode, cb_430) == 0x430, "MichVu0ModelNode cb_430 mismatch");
STATIC_ASSERT(offsetof(MichVu0ModelNode, children_450) == 0x450, "MichVu0ModelNode children_450 mismatch");
STATIC_ASSERT(offsetof(MichVu0RootNode, light_70) == 0x70, "MichVu0RootNode light_70 mismatch");
STATIC_ASSERT(offsetof(MichVu0RootNode, type_74) == 0x74, "MichVu0RootNode type_74 mismatch");
STATIC_ASSERT(offsetof(MichVu0RootNode, lod_mesh_idx_76) == 0x76, "MichVu0RootNode lod_mesh_idx_76 mismatch");
STATIC_ASSERT(offsetof(MichVu0RootNode, pos_90) == 0x90, "MichVu0RootNode pos_90 mismatch");
STATIC_ASSERT(offsetof(MichVu0RootNode, scale_9c) == 0x9C, "MichVu0RootNode scale_9c mismatch");
STATIC_ASSERT(offsetof(MichVu0RootNode, mode_b8) == 0xB8, "MichVu0RootNode mode_b8 mismatch");
STATIC_ASSERT(offsetof(MichVu0RootNode, buf_bc) == 0xBC, "MichVu0RootNode buf_bc mismatch");

#endif /* RENDER_VU0_LIGHTING_H */
