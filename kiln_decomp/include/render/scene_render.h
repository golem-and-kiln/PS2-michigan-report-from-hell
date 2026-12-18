#ifndef RENDER_SCENE_RENDER_H
#define RENDER_SCENE_RENDER_H

#include "common.h"
#include "types/all_types.h"

#define SCENE_TEX0_TBP0_MASK      0x3FFFU
#define SCENE_TEX0_CBP_SHIFT      5U
#define SCENE_TEX0_CBP_HI_MASK    0x0007FFE0U
#define SCENE_LOD_PRIM_HDR_BYTES  0x48U
#define SCENE_LOD_BATCH_HDR_BYTES 0x14U
#define SCENE_LOD_BATCH_FTR_BYTES 0x44U
#define SCENE_LOD_MIN_REM_BYTES   0x15U
#define SCENE_LOD_VERTEX_STRIDE   0x40U

typedef struct MichSceneLodPrim {
    u8 reserved_00[0x30];
    u16 qwc_count;
    u8 reserved_32[0x0E];
} MichSceneLodPrim;

typedef struct MichSceneLodMesh {
    u32 reserved_00;
    u32 prim_count;
    u8 reserved_08[0x20];
    f32 lod_scale;
    f32 lod_bias;
    u8 reserved_30[0x80];
    MichSceneLodPrim prims[1];
} MichSceneLodMesh;

typedef struct MichSceneLodGroup {
    MichSceneLodMesh **view_meshes[2];
    u8 *dma_chain;
    s16 mesh_count;
    s16 reserved_0e;
} MichSceneLodGroup;

typedef struct MichSceneTexEntry {
    u32 reserved_00;
} MichSceneTexEntry;

typedef struct MichSceneTexTable {
    u32 *tex_ids;
} MichSceneTexTable;

typedef struct MichSceneModelData {
    u8 reserved_00[0x08];
    u16 kind;
    u16 child_count;
    u16 reserved_0c;
    u16 tex_count;
    u32 flags;
    u32 reserved_14;
    MichSceneLodGroup *lod_group;
    MichSceneTexTable *tex_table;
    u8 reserved_20[0x20];
    void *children[1];
} MichSceneModelData;

typedef struct MichSceneModelHandle {
    s32 load_status;
    u8 reserved_04[0x08];
    u32 flags;
    u8 reserved_10[0x10];
    MichSceneModelData *data;
    u8 reserved_24[0x52];
    s16 lod_index;
} MichSceneModelHandle;

typedef struct MichSceneAnimInfo {
    u8 reserved_00[0x10];
    u16 frame_count;
    u8 reserved_12[0x0E];
} MichSceneAnimInfo;

typedef struct MichSceneAnimHandle {
    s32 load_status;
    u8 reserved_04[0x14];
    MichSceneAnimInfo *info;
} MichSceneAnimHandle;

typedef struct MichSceneAnimSlot {
    MichSceneAnimHandle *handle;
    s16 frame;
    u16 flags;
} MichSceneAnimSlot;

typedef struct MichSceneAttachTarget {
    u8 reserved_00[0x0C];
    u32 flags;
} MichSceneAttachTarget;

typedef struct MichSceneNode {
    u64 id;
    u16 reserved_08;
    u16 child_count;
    u32 flags;
    f32 base_pos[3];
    f32 base_rot[3];
    f32 pos[3];
    f32 rot[3];
    u8 reserved_40[0x380];
    MichSceneAnimHandle *primary_model;
    s16 primary_frame;
    u16 state_flags_0;
    MichSceneAnimHandle *blend_model;
    s16 blend_frame;
    u16 state_flags_1;
    s16 interp_cur;
    s16 interp_max;
    u16 interp_mode;
    u16 interp_flags;
    s32 attach_handle;
    struct MichSceneNode *mirror_node;
    MichSceneLodGroup *lod_group;
    MichSceneAttachTarget *attach_target;
    s16 default_frame;
    s16 current_frame;
    u8 reserved_3ec[0x24];
    f32 aux_vec0[3];
    f32 aux_vec1[3];
    u8 reserved_428[0x28];
    struct MichSceneNode *children[1];
} MichSceneNode;

typedef struct MichSceneAnimNode {
    u64 id;
    u16 child_count;
    u16 vec_index;
    u32 flags;
    struct MichSceneAnimNode *children[1];
} MichSceneAnimNode;

typedef struct MichSceneAnimEval {
    u8 reserved_00[0x0C];
    s16 frame;
    u16 reserved_0e;
    f32 *vec0;
    f32 *vec1;
} MichSceneAnimEval;

typedef struct MichSceneTexHandleObj {
    u8 reserved_00[0x10];
    u64 tex0_val;
    u64 tex1_val;
    u64 clut_val;
} MichSceneTexHandleObj;

typedef struct MichSceneGateEntry {
    u8 reserved_00[0x20];
    u8 *channel_map;
    u8 reserved_24[0x0C];
} MichSceneGateEntry;

STATIC_ASSERT(offsetof(MichSceneLodPrim, qwc_count) == 0x30, "MichSceneLodPrim qwc_count mismatch");
STATIC_ASSERT(sizeof(MichSceneLodPrim) == 0x40, "MichSceneLodPrim size mismatch");
STATIC_ASSERT(offsetof(MichSceneLodMesh, prims) == 0xB0, "MichSceneLodMesh prims mismatch");
STATIC_ASSERT(offsetof(MichSceneModelData, tex_count) == 0x0E, "MichSceneModelData tex_count mismatch");
STATIC_ASSERT(offsetof(MichSceneModelHandle, flags) == 0x0C, "MichSceneModelHandle flags mismatch");
STATIC_ASSERT(offsetof(MichSceneNode, rot) == 0x34, "MichSceneNode rot mismatch");
STATIC_ASSERT(offsetof(MichSceneGateEntry, channel_map) == 0x20, "MichSceneGateEntry channel_map mismatch");

#endif /* RENDER_SCENE_RENDER_H */
