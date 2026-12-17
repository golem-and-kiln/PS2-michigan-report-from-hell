#ifndef MICH_RENDER_GMF_MODELS_H
#define MICH_RENDER_GMF_MODELS_H

#include "common.h"
#include "types/math.h"

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

#define GMF_MASK_LOWER_14_HI32 0xFFFFC000FFFFFFFFULL
#define GMF_MASK_LOWER_14      0xFFFFFFFFFFFFC000ULL
#define GMF_MASK_GS_PRIM_BITS  0xFC007FFFFFFFFFFFULL
#define GMF_MASK_ALPHA_BITS    0xFFFFFFFFFFFFF00FULL
#define GMF_GS_PRIM_ALPHA      0x156ULL
#define GMF_GS_PRIM_OPAQUE     0x146ULL

#define GMF_MASK_BYTE0         0xFFFFFF00U
#define GMF_MASK_BYTE1         0xFFFF00FFU
#define GMF_MASK_BYTE2         0xFF00FFFFU
#define GMF_MASK_BYTE3         0x00FFFFFFU

#define GMF_MASK_NODE_MODE     0xFE3FFFFFU
#define GMF_MASK_INST_BIT1     0xFFFFFFFDU
#define GMF_MASK_INST_BIT0     0xFFFFFFFEU
#define GMF_MASK_INST_BIT22    0xFFBFFFFFU
#define GMF_MASK_INST_BIT21    0xFFDFFFFFU
#define GMF_MASK_INST_BIT7     0xFFFFFF7FU
#define GMF_MASK_INST_BIT3     0xFFFFFFF7U
#define GMF_MASK_INST_BIT8     0xFFFFFEFFU
#define GMF_MASK_INST_BIT4     0xFFFFFFEFU

#define GMF_VIF_NOP_TAG        0x11000000U
#define GMF_TEX_FMT_PSMCT32    0x00U
#define GMF_TEX_FMT_PSMCT24    0x01U
#define GMF_TEX_FMT_PSMT8      0x13U
#define GMF_TEX_FMT_PSMT4      0x14U
#define GMF_TEX_DIM_MASK       0xFFFU
#define GMF_NODE_CTX_SIZE      0x460U

#define GMF_TAG_CLEAR_10BIT    0xFFFFFC00U
#define GMF_TAG_CLEAR_BITS2_3  0xFFFFFFF3U
#define GMF_TAG_CLEAR_BITS4_6  0xFFFFFF8FU
#define GMF_TAG_CLEAR_BIT7     0xFFFFFF7FU
#define GMF_TAG_SET_CTX_A      0x30U
#define GMF_TAG_SET_CTX_B      0x20U

typedef struct MichGmfViewBuf {
    u8 reserved_00[0x830];
    u8 queue_830[0x20];
    u8 queue_850[0x20];
    u8 queue_870[0x20];
    u8 queue_890[0x20];
    u8 queue_8b0[0x20];
    u8 queue_8d0[0x20];
    u8 queue_8f0[0x20];
    u8 queue_910[0x20];
    u8 reserved_930[0x6D0];
} MichGmfViewBuf;

STATIC_ASSERT(sizeof(MichGmfViewBuf) == 0x1000, "MichGmfViewBuf size");
STATIC_ASSERT(offsetof(MichGmfViewBuf, queue_890) == 0x890, "MichGmfViewBuf queue_890");
STATIC_ASSERT(offsetof(MichGmfViewBuf, queue_910) == 0x910, "MichGmfViewBuf queue_910");

typedef struct MichGmfTexCtx {
    u8 reserved_00[0x20];
    u64 tag_20;
    u8 reserved_28[0x58];
    u64 tag_80;
    u8 reserved_88[0x08];
    u64 tag_90;
    u8 reserved_98[0x28];
    u32 rgba_c0;
    u8 reserved_c4[0xCC];
    u64 tag_190;
    u8 reserved_198[0x68];
    u64 tag_200;
    u8 reserved_208[0x08];
    u64 tag_210;
    u8 reserved_218[0x08];
    u32 rgba_220;
    u8 reserved_224[0xAC];
    u64 tag_2d0;
    u8 reserved_2d8[0x88];
} MichGmfTexCtx;

STATIC_ASSERT(sizeof(MichGmfTexCtx) == 0x360, "MichGmfTexCtx size");
STATIC_ASSERT(offsetof(MichGmfTexCtx, tag_20) == 0x20, "MichGmfTexCtx tag_20");
STATIC_ASSERT(offsetof(MichGmfTexCtx, tag_80) == 0x80, "MichGmfTexCtx tag_80");
STATIC_ASSERT(offsetof(MichGmfTexCtx, tag_90) == 0x90, "MichGmfTexCtx tag_90");
STATIC_ASSERT(offsetof(MichGmfTexCtx, rgba_c0) == 0xC0, "MichGmfTexCtx rgba_c0");
STATIC_ASSERT(offsetof(MichGmfTexCtx, tag_190) == 0x190, "MichGmfTexCtx tag_190");
STATIC_ASSERT(offsetof(MichGmfTexCtx, tag_200) == 0x200, "MichGmfTexCtx tag_200");
STATIC_ASSERT(offsetof(MichGmfTexCtx, tag_210) == 0x210, "MichGmfTexCtx tag_210");
STATIC_ASSERT(offsetof(MichGmfTexCtx, rgba_220) == 0x220, "MichGmfTexCtx rgba_220");
STATIC_ASSERT(offsetof(MichGmfTexCtx, tag_2d0) == 0x2D0, "MichGmfTexCtx tag_2d0");

typedef struct MichGmfCtx90 {
    u8 header[0x30];
    u8 body[0x30];
} MichGmfCtx90;

STATIC_ASSERT(sizeof(MichGmfCtx90) == 0x60, "MichGmfCtx90 size");

typedef struct MichGmfCtx8F0 {
    u8 data[0x60];
} MichGmfCtx8F0;

STATIC_ASSERT(sizeof(MichGmfCtx8F0) == 0x60, "MichGmfCtx8F0 size");

typedef struct MichGmfCtx9B0 {
    u8 header[0xD0];
    u8 body[0xD0];
} MichGmfCtx9B0;

STATIC_ASSERT(sizeof(MichGmfCtx9B0) == 0x1A0, "MichGmfCtx9B0 size");

typedef struct MichGmfCtxCF0 {
    u8 header[0xE0];
    u8 body[0xE0];
} MichGmfCtxCF0;

STATIC_ASSERT(sizeof(MichGmfCtxCF0) == 0x1C0, "MichGmfCtxCF0 size");

typedef struct MichGmfCtx1070 {
    u8 header[0x40];
    u8 body[0x40];
} MichGmfCtx1070;

STATIC_ASSERT(sizeof(MichGmfCtx1070) == 0x80, "MichGmfCtx1070 size");

typedef struct MichGmfGroupObj {
    s32 state_00;
    s32 state_04;
    s32 pad_08;
    s32 sema_0c;
    u32 flags_10;
    s32 child_head_14;
    s32 child_tail_18;
    u8 reserved_1c[0x08];
    s32 tex_tbp_24;
    u8 color_a[4];
    u8 color_b[4];
    u8 alpha_30;
    u8 reserved_31[0x03];
    s32 link_34;
    u8 reserved_38[0x18];
    u8 anim_ctx_50[0x10];
    s32 node_head_60;
    f32 fade_param_64;
    f32 fade_param_68;
    s8 param_a_6c;
    s8 param_c_6d;
    s8 param_b_6e;
    u8 reserved_6f[0x05];
    s32 active_slot_74;
    s32 reserved_78;
    s32 active_child_7c;
    u8 reserved_80[0x10];
    MichGmfCtx90 ctx_90[2];
    u8 reserved_150[0xE0];
    MichGmfTexCtx tex_ctx[2];
    MichGmfCtx8F0 ctx_8f0[2];
    MichGmfCtx9B0 ctx_9b0[2];
    MichGmfCtxCF0 ctx_cf0[2];
    MichGmfCtx1070 ctx_1070[2];
} MichGmfGroupObj;

STATIC_ASSERT(offsetof(MichGmfGroupObj, sema_0c) == 0x0C, "MichGmfGroupObj sema_0c");
STATIC_ASSERT(offsetof(MichGmfGroupObj, flags_10) == 0x10, "MichGmfGroupObj flags_10");
STATIC_ASSERT(offsetof(MichGmfGroupObj, child_head_14) == 0x14, "MichGmfGroupObj child_head_14");
STATIC_ASSERT(offsetof(MichGmfGroupObj, tex_tbp_24) == 0x24, "MichGmfGroupObj tex_tbp_24");
STATIC_ASSERT(offsetof(MichGmfGroupObj, alpha_30) == 0x30, "MichGmfGroupObj alpha_30");
STATIC_ASSERT(offsetof(MichGmfGroupObj, anim_ctx_50) == 0x50, "MichGmfGroupObj anim_ctx_50");
STATIC_ASSERT(offsetof(MichGmfGroupObj, node_head_60) == 0x60, "MichGmfGroupObj node_head_60");
STATIC_ASSERT(offsetof(MichGmfGroupObj, active_child_7c) == 0x7C, "MichGmfGroupObj active_child_7c");
STATIC_ASSERT(offsetof(MichGmfGroupObj, ctx_90) == 0x90, "MichGmfGroupObj ctx_90");
STATIC_ASSERT(offsetof(MichGmfGroupObj, tex_ctx) == 0x230, "MichGmfGroupObj tex_ctx");
STATIC_ASSERT(offsetof(MichGmfGroupObj, ctx_8f0) == 0x8F0, "MichGmfGroupObj ctx_8f0");
STATIC_ASSERT(offsetof(MichGmfGroupObj, ctx_9b0) == 0x9B0, "MichGmfGroupObj ctx_9b0");
STATIC_ASSERT(offsetof(MichGmfGroupObj, ctx_cf0) == 0xCF0, "MichGmfGroupObj ctx_cf0");
STATIC_ASSERT(offsetof(MichGmfGroupObj, ctx_1070) == 0x1070, "MichGmfGroupObj ctx_1070");

typedef struct MichGmfSubLinkObj {
    u8 reserved_00[0x10];
    s32 owner_10;
} MichGmfSubLinkObj;

STATIC_ASSERT(offsetof(MichGmfSubLinkObj, owner_10) == 0x10, "MichGmfSubLinkObj owner_10");

typedef struct MichGmfArchiveObj {
    u32 magic_00;
    u32 reserved_04;
    u16 mode_08;
    u16 count_0a;
    u32 reserved_0c;
    u32 flags_10;
    s32 base_14;
    u8 reserved_18[0x08];
    s32 base_20;
    u16 reserved_24;
    u16 count_26;
    s32 ref_items_28;
    s32 ready_flag_2c;
    s32 cam_30;
    u8 reserved_34[0x0C];
    s32 entries_40[1];
} MichGmfArchiveObj;

STATIC_ASSERT(offsetof(MichGmfArchiveObj, mode_08) == 0x08, "MichGmfArchiveObj mode_08");
STATIC_ASSERT(offsetof(MichGmfArchiveObj, count_0a) == 0x0A, "MichGmfArchiveObj count_0a");
STATIC_ASSERT(offsetof(MichGmfArchiveObj, flags_10) == 0x10, "MichGmfArchiveObj flags_10");
STATIC_ASSERT(offsetof(MichGmfArchiveObj, base_14) == 0x14, "MichGmfArchiveObj base_14");
STATIC_ASSERT(offsetof(MichGmfArchiveObj, base_20) == 0x20, "MichGmfArchiveObj base_20");
STATIC_ASSERT(offsetof(MichGmfArchiveObj, count_26) == 0x26, "MichGmfArchiveObj count_26");
STATIC_ASSERT(offsetof(MichGmfArchiveObj, ref_items_28) == 0x28, "MichGmfArchiveObj ref_items_28");
STATIC_ASSERT(offsetof(MichGmfArchiveObj, ready_flag_2c) == 0x2C, "MichGmfArchiveObj ready_flag_2c");
STATIC_ASSERT(offsetof(MichGmfArchiveObj, cam_30) == 0x30, "MichGmfArchiveObj cam_30");
STATIC_ASSERT(offsetof(MichGmfArchiveObj, entries_40) == 0x40, "MichGmfArchiveObj entries_40");

typedef struct MichGmfArchiveRefItem {
    s32 reserved_00;
    s32 reserved_04;
    s32 target_obj_08;
    s32 reserved_0c;
} MichGmfArchiveRefItem;

STATIC_ASSERT(sizeof(MichGmfArchiveRefItem) == 0x10, "MichGmfArchiveRefItem size");
STATIC_ASSERT(offsetof(MichGmfArchiveRefItem, target_obj_08) == 0x08, "MichGmfArchiveRefItem target_obj_08");

typedef struct MichGmfInstanceObj {
    s32 state_00;
    s32 sub_state_04;
    s32 alpha_scale_08;
    u32 flags_0c;
    s32 pad_10;
    s32 archive_src_14;
    s32 archive_id_18;
    s32 load_handle_1c;
    s32 arch_20;
    u8 reserved_24[0x4C];
    s32 draw_flags_70;
    s16 anim_slot_74;
    s16 anim_sub_76;
    f32 float_78;
    s32 pad_7c;
    MichVec4 vec_80;
    MichVec3 vec_90;
    MichVec3 scale_9c;
    s32 extra_id_a8;
    s32 extra_handle_ac;
    s32 aux_param_a_b0;
    s32 aux_param_b_b4;
    s16 aux_mode_b8;
    s16 reserved_ba;
    s32 tex_nodes_bc;
    s32 prev_c0;
    s32 next_c4;
    s32 owner_c8;
    s32 chain_tail_cc;
} MichGmfInstanceObj;

STATIC_ASSERT(sizeof(MichGmfInstanceObj) == 0xD0, "MichGmfInstanceObj size");
STATIC_ASSERT(offsetof(MichGmfInstanceObj, flags_0c) == 0x0C, "MichGmfInstanceObj flags_0c");
STATIC_ASSERT(offsetof(MichGmfInstanceObj, arch_20) == 0x20, "MichGmfInstanceObj arch_20");
STATIC_ASSERT(offsetof(MichGmfInstanceObj, float_78) == 0x78, "MichGmfInstanceObj float_78");
STATIC_ASSERT(offsetof(MichGmfInstanceObj, scale_9c) == 0x9C, "MichGmfInstanceObj scale_9c");
STATIC_ASSERT(offsetof(MichGmfInstanceObj, extra_id_a8) == 0xA8, "MichGmfInstanceObj extra_id_a8");
STATIC_ASSERT(offsetof(MichGmfInstanceObj, tex_nodes_bc) == 0xBC, "MichGmfInstanceObj tex_nodes_bc");
STATIC_ASSERT(offsetof(MichGmfInstanceObj, prev_c0) == 0xC0, "MichGmfInstanceObj prev_c0");
STATIC_ASSERT(offsetof(MichGmfInstanceObj, next_c4) == 0xC4, "MichGmfInstanceObj next_c4");
STATIC_ASSERT(offsetof(MichGmfInstanceObj, owner_c8) == 0xC8, "MichGmfInstanceObj owner_c8");

typedef struct MichGmfNodeCtx {
    u8 data[0x1C0];
} MichGmfNodeCtx;

STATIC_ASSERT(sizeof(MichGmfNodeCtx) == 0x1C0, "MichGmfNodeCtx size");

typedef struct MichGmfNodeObj {
    u8 reserved_00[0x0A];
    u16 child_count_0a;
    u32 flags_0c;
    MichVec3 vec_10;
    MichVec3 vec_1c;
    MichVec3 vec_28;
    MichVec3 vec_34;
    MichGmfNodeCtx ctx_40[2];
    s32 anim_state_3c0;
    s16 anim_sub_3c4;
    s16 anim_flag_3c6;
    s32 anim_ptr_3c8;
    s16 anim_idx_3cc;
    s16 anim_cnt_3ce;
    s16 pose_a_3d0;
    s16 pose_b_3d2;
    s16 pose_c_3d4;
    s16 pose_d_3d6;
    s32 draw_param_3d8;
    s32 draw_mask_3dc;
    s32 data_3e0;
    s32 inst_3e4;
    s16 depth_3e8;
    s16 slot_idx_3ea;
    s32 reserved_3ec;
    s32 cam_bind_rec_3f0;
    s16 mesh_group_id_3f4;
    s16 count_3f6;
    s32 extra_flags_3f8;
    s32 next_3fc;
    s32 parent_400;
    f32 float_404;
    s32 mesh_hdrs_408;
    u16 count_40c;
    u16 reserved_40e;
    MichVec3 vec_410;
    MichVec3 vec_41c;
    s32 bounds_pad_428;
    s32 bounds_pad_42c;
    s32 bounds_pad_430;
    s32 bounds_pad_434;
    s32 cam_slots_438;
    s16 scale_factors_43c[3];
    s16 node_mode_442;
    u8 reserved_444[0x0C];
    s32 children_450[4];
} MichGmfNodeObj;

STATIC_ASSERT(sizeof(MichGmfNodeObj) == 0x460, "MichGmfNodeObj size");
STATIC_ASSERT(offsetof(MichGmfNodeObj, child_count_0a) == 0x0A, "MichGmfNodeObj child_count_0a");
STATIC_ASSERT(offsetof(MichGmfNodeObj, flags_0c) == 0x0C, "MichGmfNodeObj flags_0c");
STATIC_ASSERT(offsetof(MichGmfNodeObj, ctx_40) == 0x40, "MichGmfNodeObj ctx_40");
STATIC_ASSERT(offsetof(MichGmfNodeObj, anim_state_3c0) == 0x3C0, "MichGmfNodeObj anim_state_3c0");
STATIC_ASSERT(offsetof(MichGmfNodeObj, data_3e0) == 0x3E0, "MichGmfNodeObj data_3e0");
STATIC_ASSERT(offsetof(MichGmfNodeObj, inst_3e4) == 0x3E4, "MichGmfNodeObj inst_3e4");
STATIC_ASSERT(offsetof(MichGmfNodeObj, cam_bind_rec_3f0) == 0x3F0, "MichGmfNodeObj cam_bind_rec_3f0");
STATIC_ASSERT(offsetof(MichGmfNodeObj, count_3f6) == 0x3F6, "MichGmfNodeObj count_3f6");
STATIC_ASSERT(offsetof(MichGmfNodeObj, next_3fc) == 0x3FC, "MichGmfNodeObj next_3fc");
STATIC_ASSERT(offsetof(MichGmfNodeObj, parent_400) == 0x400, "MichGmfNodeObj parent_400");
STATIC_ASSERT(offsetof(MichGmfNodeObj, float_404) == 0x404, "MichGmfNodeObj float_404");
STATIC_ASSERT(offsetof(MichGmfNodeObj, mesh_hdrs_408) == 0x408, "MichGmfNodeObj mesh_hdrs_408");
STATIC_ASSERT(offsetof(MichGmfNodeObj, count_40c) == 0x40C, "MichGmfNodeObj count_40c");
STATIC_ASSERT(offsetof(MichGmfNodeObj, cam_slots_438) == 0x438, "MichGmfNodeObj cam_slots_438");
STATIC_ASSERT(offsetof(MichGmfNodeObj, children_450) == 0x450, "MichGmfNodeObj children_450");

typedef struct MichGmfRelocBlock {
    u16 count_00;
    u16 reserved_02;
    s32 reserved_04;
    s32 reloc_entries_08;
    s32 reloc_sub_a_0c;
    s32 reloc_sub_b_10;
} MichGmfRelocBlock;

STATIC_ASSERT(sizeof(MichGmfRelocBlock) == 0x14, "MichGmfRelocBlock size");
STATIC_ASSERT(offsetof(MichGmfRelocBlock, reloc_entries_08) == 0x08, "MichGmfRelocBlock reloc_entries_08");
STATIC_ASSERT(offsetof(MichGmfRelocBlock, reloc_sub_b_10) == 0x10, "MichGmfRelocBlock reloc_sub_b_10");

typedef struct MichGmfRelocEntry {
    s32 reserved_00;
    s32 target_off_04;
    s32 data_off_08;
    s32 reserved_0c;
} MichGmfRelocEntry;

STATIC_ASSERT(sizeof(MichGmfRelocEntry) == 0x10, "MichGmfRelocEntry size");

typedef struct MichGmfMeshHdr {
    s32 sub_ptrs_00[2];
    s32 mesh_sub_08;
    s16 count_0c;
    s16 reserved_0e;
    u8 reserved_10[0x20];
} MichGmfMeshHdr;

STATIC_ASSERT(sizeof(MichGmfMeshHdr) == 0x30, "MichGmfMeshHdr size");
STATIC_ASSERT(offsetof(MichGmfMeshHdr, mesh_sub_08) == 0x08, "MichGmfMeshHdr mesh_sub_08");
STATIC_ASSERT(offsetof(MichGmfMeshHdr, count_0c) == 0x0C, "MichGmfMeshHdr count_0c");

typedef struct MichGmfMeshSubV3 {
    s32 offset_00;
    u8 reserved_04[0x10];
    s32 ctx_ptr_14;
    u8 reserved_18[0x10];
    u32 tag_28;
    u8 reserved_2c[0x48];
    s32 offset_74;
    u8 reserved_78[0x10];
    u32 tag_88;
    u8 reserved_8c[0x48];
    s32 offset_d4;
    u8 reserved_d8[0x18];
} MichGmfMeshSubV3;

STATIC_ASSERT(sizeof(MichGmfMeshSubV3) == 0xF0, "MichGmfMeshSubV3 size");
STATIC_ASSERT(offsetof(MichGmfMeshSubV3, ctx_ptr_14) == 0x14, "MichGmfMeshSubV3 ctx_ptr_14");
STATIC_ASSERT(offsetof(MichGmfMeshSubV3, tag_28) == 0x28, "MichGmfMeshSubV3 tag_28");
STATIC_ASSERT(offsetof(MichGmfMeshSubV3, offset_74) == 0x74, "MichGmfMeshSubV3 offset_74");
STATIC_ASSERT(offsetof(MichGmfMeshSubV3, tag_88) == 0x88, "MichGmfMeshSubV3 tag_88");
STATIC_ASSERT(offsetof(MichGmfMeshSubV3, offset_d4) == 0xD4, "MichGmfMeshSubV3 offset_d4");

typedef struct MichGmfMeshSubV0 {
    s32 offset_00;
    u8 reserved_04[0x10];
    s32 ctx_ptr_14;
    u8 reserved_18[0x0C];
    s32 offset_24;
    u8 reserved_28[0x18];
} MichGmfMeshSubV0;

STATIC_ASSERT(sizeof(MichGmfMeshSubV0) == 0x40, "MichGmfMeshSubV0 size");
STATIC_ASSERT(offsetof(MichGmfMeshSubV0, ctx_ptr_14) == 0x14, "MichGmfMeshSubV0 ctx_ptr_14");
STATIC_ASSERT(offsetof(MichGmfMeshSubV0, offset_24) == 0x24, "MichGmfMeshSubV0 offset_24");

typedef struct MichGmfCamSlot {
    s32 reserved_00;
    s32 f04;
    s32 f08;
    s32 f0c;
    MichGmfRelocBlock reloc_10;
    s32 node_24;
    u8 reserved_28[0x08];
} MichGmfCamSlot;

STATIC_ASSERT(sizeof(MichGmfCamSlot) == 0x30, "MichGmfCamSlot size");
STATIC_ASSERT(offsetof(MichGmfCamSlot, reloc_10) == 0x10, "MichGmfCamSlot reloc_10");
STATIC_ASSERT(offsetof(MichGmfCamSlot, node_24) == 0x24, "MichGmfCamSlot node_24");

typedef struct MichGmfCamBindRecord {
    MichGmfRelocBlock reloc_00;
    s32 node_14;
} MichGmfCamBindRecord;

STATIC_ASSERT(offsetof(MichGmfCamBindRecord, node_14) == 0x14, "MichGmfCamBindRecord node_14");

typedef struct MichGmfTexInfo {
    u8 reserved_00[0x0C];
    u32 flags_0c;
    u8 reserved_10[0x20];
    u64 dims_30;
} MichGmfTexInfo;

STATIC_ASSERT(offsetof(MichGmfTexInfo, flags_0c) == 0x0C, "MichGmfTexInfo flags_0c");
STATIC_ASSERT(offsetof(MichGmfTexInfo, dims_30) == 0x30, "MichGmfTexInfo dims_30");

typedef struct MichGmfClutBlock {
    u8 header[0x60];
    u32 entries[1];
} MichGmfClutBlock;

STATIC_ASSERT(offsetof(MichGmfClutBlock, entries) == 0x60, "MichGmfClutBlock entries");

#endif /* MICH_RENDER_GMF_MODELS_H */
