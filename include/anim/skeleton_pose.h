#ifndef ANIM_SKELETON_POSE_H
#define ANIM_SKELETON_POSE_H

#include "common.h"
#include "types/all_types.h"

#define ANIM_MAGIC_GAIF 0x46494147U
#define ANIM_MAGIC_GCIF 0x46494347U

#define ANIM_DMA_ID_CNT 2U
#define ANIM_DMA_ID_REF 3U
#define ANIM_DMA_ID_END 7U

#define ANIM_VIF_UNPACK_RAY    0x6C020000U
#define ANIM_VIF_UNPACK_SPHERE 0x6C030000U
#define ANIM_VIF_UNPACK_MAT4   0x6C060000U
#define ANIM_VIF_MSCAL_0       0x14000000U
#define ANIM_VIF_MSCNT         0x17000000U

typedef struct MichAnimDmaTag {
    u16 qwc;
    u16 flags_id;
    u32 next_addr;
    u32 vif0;
    u32 vif1;
} MichAnimDmaTag;

typedef struct MichAnimDmaReq {
    u32 flags_00;
    u32 reserved_04[3];
    u32 buf_10;
    u32 reserved_14[3];
    u32 reserved_20[4];
    u32 addr_30;
    u32 reserved_34[3];
} MichAnimDmaReq;

typedef struct MichAnimAssetNode {
    s32 state_00;
    s32 load_substate_04;
    u32 flags_08;
    s32 res_id_0c;
    s32 file_idx_10;
    s32 req_id_14;
    s32 data_18;
    s32 prev_1c;
    s32 next_20;
} MichAnimAssetNode;

typedef struct MichAnimAssetList {
    s32 state_00;
    s32 head_04;
    s32 tail_08;
} MichAnimAssetList;

typedef struct MichAnimMotionList {
    s32 state_00;
    u32 reserved_04;
    s32 head_08;
    s32 tail_0c;
} MichAnimMotionList;

typedef struct MichAnimFigHeader {
    u32 magic_00;
    u32 flags_04;
    u32 reserved_08;
    u16 count_0c;
    u16 count_0e;
    u16 count_10;
    u16 reserved_12;
    u32 table_14;
    u32 table_18;
    u32 table_1c;
} MichAnimFigHeader;

typedef struct MichAnimGciaEntry {
    u32 next_00;
    u32 flags_04;
    s16 parent_idx_08;
    u16 reserved_0a;
    u8 reserved_0c[0x14];
    s64 tag_20;
    u8 reserved_28[0x68];
} MichAnimGciaEntry;

typedef struct MichAnimGciNode {
    u32 next_00;
    u32 reserved_04[3];
    MichVec4 center_10;
    MichVec4 extent_20;
    u32 flags_30_or_sibling;
    u8 reserved_34[0x0A];
    u16 parent_idx_3e;
    f32 mat_40[3][4];
    f32 local_extent_70[4];
} MichAnimGciNode;

typedef struct MichAnimGciCollisionNode {
    u32 next_00;
    u8 reserved_04[0x0C];
    u8 payload_10[0x04];
    u32 next_dma_14;
    u32 reserved_18;
    u32 vif_unpack_1c;
    u8 payload_20[0x08];
    u32 col_flags_28;
    u32 reserved_2c;
    MichVec4 row0_30;
    MichVec4 row1_40;
    MichVec4 row2_50;
    MichVec4 row3_60;
    MichVec4 local_70;
    u32 vif_exec_80;
    u32 tail_84;
    u32 tail_88;
    u32 tail_8c;
} MichAnimGciCollisionNode;

typedef struct MichAnimGciTreeNode {
    u32 next_00;
    u8 reserved_04[0x0C];
    MichVec4 center_10;
    MichVec4 extent_20;
    u32 sibling_30;
    u32 child_34;
    u32 entry_list_38;
    u16 reserved_3c;
    u16 parent_idx_3e;
    f32 mat_40[3][4];
    f32 half_ext_70[4];
} MichAnimGciTreeNode;

typedef struct MichAnimGciaHeader {
    u32 magic_00;
    u32 flags_04;
    u32 reserved_08;
    u16 count_0c;
    u16 count_0e;
    u32 nodes_10;
    u32 reserved_14[3];
} MichAnimGciaHeader;

typedef struct MichAnimVif0RayPacket {
    MichAnimDmaTag prog_tag_00;
    MichAnimDmaTag data_tag_10;
    u32 count_20;
    u32 pad_24;
    u32 pad_28;
    u32 pad_2c;
    MichVec3 dir_30;
    u32 pad_3c;
    u32 head_40;
    u32 tail_44;
    u32 count_48;
} MichAnimVif0RayPacket;

typedef struct MichAnimVif0SpherePacket {
    MichAnimDmaTag prog_tag_00;
    MichAnimDmaTag data_tag_10;
    u32 count_20;
    u32 pad_24;
    u32 pad_28;
    u32 pad_2c;
    MichVec3 dir_30;
    s16 radius_flags_3c;
    u16 pad_3e;
    u8 reserved_40[0x10];
    u32 vif_exec_50;
    u32 pad_54;
    u32 pad_58;
    u32 pad_5c;
    u32 head_60;
    u32 count_64;
} MichAnimVif0SpherePacket;

typedef struct MichAnimRayHit {
    MichVec4 pos_00;
    u64 norm_xy_10;
    f32 dist_18;
    s32 elem_idx_1c;
    u32 norm_z_20;
} MichAnimRayHit;

typedef struct MichAnimSimpleFlagObj {
    u8 reserved_00[0xA8];
    s32 active_a8;
} MichAnimSimpleFlagObj;

STATIC_ASSERT(sizeof(MichAnimDmaTag) == 0x10, "MichAnimDmaTag size mismatch");
STATIC_ASSERT(sizeof(MichAnimAssetNode) == 0x24, "MichAnimAssetNode size mismatch");
STATIC_ASSERT(sizeof(MichAnimGciaEntry) == 0x90, "MichAnimGciaEntry size mismatch");
STATIC_ASSERT(sizeof(MichAnimGciTreeNode) == 0x80, "MichAnimGciTreeNode size mismatch");
STATIC_ASSERT(sizeof(MichAnimVif0RayPacket) == 0x4C, "MichAnimVif0RayPacket size mismatch");
STATIC_ASSERT(sizeof(MichAnimVif0SpherePacket) == 0x68, "MichAnimVif0SpherePacket size mismatch");

#endif /* ANIM_SKELETON_POSE_H */
