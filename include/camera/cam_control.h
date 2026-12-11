#ifndef CAMERA_CAM_CONTROL_H
#define CAMERA_CAM_CONTROL_H

#include "common.h"
#include "types/all_types.h"

#ifdef __clang__
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif

typedef struct MichCamMotionNode {
    u64 tag;
    u16 child_count;
    u8 reserved_0a[6];
    struct MichCamMotionNode *children[1];
} MichCamMotionNode;

typedef struct MichCamMotionData {
    u8 header_00[0x0A];
    u16 node_count;
    u8 reserved_0c[4];
    u16 frame_count;
    u16 stride_u32;
    u32 *keyframe_words;
    u32 *mask_words;
    u32 reserved_1c;
    MichCamMotionNode *nodes[1];
} MichCamMotionData;

typedef struct MichCamMotionHandle {
    s32 load_state;
    u8 reserved_04[0x14];
    MichCamMotionData *data;
} MichCamMotionHandle;

typedef struct MichCamMaskObj {
    u8 reserved_00[0x78];
    u32 active_mask;
} MichCamMaskObj;

typedef struct MichCamGridItem {
    u8 reserved_00[0x10];
    u16 col;
    u16 row;
    u32 reserved_14;
    struct MichCamGridItem *next;
    struct MichCamGridItem *prev;
    u8 reserved_20[0x10];
} MichCamGridItem;

typedef struct MichCamCell16 {
    u32 header_00;
    MichCamGridItem *head;
    u8 reserved_08[8];
} MichCamCell16;

typedef struct MichCamCellGrid16 {
    u16 cols;
    u16 rows;
    MichCamCell16 *cells;
    f32 min_x;
    f32 max_x;
    f32 min_z;
    f32 max_z;
} MichCamCellGrid16;

typedef struct MichCamGrid64Item {
    u16 col;
    u16 row;
    u32 reserved_04;
    struct MichCamGrid64Item *next;
    struct MichCamGrid64Item *prev;
} MichCamGrid64Item;

typedef struct MichCamCell64 {
    u8 reserved_00[8];
    MichCamGrid64Item *head;
    u8 reserved_0c[0x34];
} MichCamCell64;

typedef struct MichCamCellGrid64 {
    s16 cols;
    s16 rows;
    MichCamCell64 *cells;
} MichCamCellGrid64;

typedef struct MichCamContextSub20 {
    u8 reserved_00[0x2C];
    MichCamCellGrid16 *grid;
} MichCamContextSub20;

typedef struct MichCamContext {
    u8 reserved_00[0x0C];
    u32 flags_0c;
    u8 reserved_10[0x10];
    MichCamContextSub20 *scene_node;
    u8 reserved_24[0x6C];
    f32 grid_z;
    f32 grid_y;
    f32 grid_x;
    u8 reserved_9c[0x2C];
    MichCamMaskObj *mask_obj;
    MichCamCell16 *cell_cc;
} MichCamContext;

typedef struct MichCamActorNode {
    u64 tag;
    u16 reserved_08;
    u16 child_count;
    u32 node_flags;
    u8 reserved_10[0x10];
    MichCamContextSub20 *scene_node;
    u8 reserved_24[0x10];
    f32 rot[3];
    u8 reserved_40[0x30];
    f32 world_z;
    f32 world_y;
    f32 world_x;
    u8 reserved_7c[0x344];
    MichCamMotionHandle *primary_motion;
    s16 primary_frame;
    u16 primary_flags;
    MichCamMotionHandle *blend_motion;
    s16 blend_frame;
    u16 blend_flags;
    u16 blend_step;
    u16 blend_duration;
    u16 anim_state;
    u16 anim_flags;
    struct MichCamActorNode *link_prev;
    struct MichCamActorNode *link_next;
    u32 reserved_3e0;
    MichCamContext *ctx;
    s16 bone_mode;
    s16 target_id;
    u8 reserved_3ec[0x0A];
    s16 item_count;
    u8 reserved_3f8[0x10];
    MichCamGridItem *grid_items;
    u8 reserved_40c[0x30];
    u16 frame_timer;
    u16 frame_interval;
    u16 frame_accum;
    u8 reserved_442[0x0E];
    struct MichCamActorNode *children[1];
} MichCamActorNode;

typedef struct MichCamEvalFrameInfo {
    MichCamMotionData *motion_data;
    u16 frame_timer;
    u16 frame_interval;
    u16 frame_accum;
    u16 pad_0a;
    s16 bone_mode;
    s16 primary_frame;
    u32 *keyframe_a;
    u32 *keyframe_b;
} MichCamEvalFrameInfo;

typedef struct MichCamStreamNode {
    s32 state;
    s32 sub_state;
    u32 flags;
    void *archive;
    s32 entry_index;
    s32 read_req_id;
    void *data_buf;
    struct MichCamStreamNode *prev;
    struct MichCamStreamNode *next;
} MichCamStreamNode;

typedef struct MichCamStreamList {
    s32 list_state;
    s32 reserved_04;
    MichCamStreamNode *head;
    MichCamStreamNode *tail;
    void *owner;
} MichCamStreamList;

typedef struct MichCamArchiveHeader {
    u32 magic;
    u32 relocated;
    u16 child_count;
    u16 node_count;
    u32 reserved_0c;
    u32 child_offsets[1];
} MichCamArchiveHeader;

typedef struct MichCamArchiveRoot {
    u32 magic;
    u32 relocated;
    u16 reserved_08;
    u16 node_count;
    u32 reserved_0c;
    u32 reserved_10;
    u32 offset_14;
    u32 offset_18;
    u32 reserved_1c;
    u32 node_offsets[1];
} MichCamArchiveRoot;

STATIC_ASSERT(offsetof(MichCamMotionData, frame_count) == 0x10, "MichCamMotionData frame_count mismatch");
STATIC_ASSERT(offsetof(MichCamMotionData, stride_u32) == 0x12, "MichCamMotionData stride_u32 mismatch");
STATIC_ASSERT(offsetof(MichCamContext, flags_0c) == 0x0C, "MichCamContext flags_0c mismatch");
STATIC_ASSERT(offsetof(MichCamActorNode, child_count) == 0x0A, "MichCamActorNode child_count mismatch");
STATIC_ASSERT(offsetof(MichCamActorNode, node_flags) == 0x0C, "MichCamActorNode node_flags mismatch");
STATIC_ASSERT(offsetof(MichCamStreamNode, state) == 0x00, "MichCamStreamNode state mismatch");
STATIC_ASSERT(offsetof(MichCamStreamNode, flags) == 0x08, "MichCamStreamNode flags mismatch");
STATIC_ASSERT(offsetof(MichCamArchiveRoot, node_offsets) == 0x20, "MichCamArchiveRoot node_offsets mismatch");

#endif /* CAMERA_CAM_CONTROL_H */
