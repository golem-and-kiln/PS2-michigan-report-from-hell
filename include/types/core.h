#ifndef TYPES_CORE_H
#define TYPES_CORE_H

#include "common.h"

typedef struct MichRectConfig {
    s32 origin_x;
    s32 origin_y;
    s32 width;
    s32 height;
    s32 flags;
} MichRectConfig;

typedef struct MichArchiveEntry {
    u32 entry_offset;
    u32 entry_size;
} MichArchiveEntry;

typedef struct MichArchiveHeader {
    u32 entry_count;
    MichArchiveEntry entries[1];
} MichArchiveHeader;

typedef struct MichRegistrySlot {
    u32 entry_id;
    u8 slot_payload[0x68];
} MichRegistrySlot;

typedef struct MichTaskNode {
    u8 node_prefix[0x18];
    struct MichTaskNode *prev_node;
    struct MichTaskNode *next_node;
    u8 node_payload[0x20];
    volatile s32 task_state;
} MichTaskNode;

typedef struct MichQueueLinkNode {
    struct MichQueueLinkNode *prev_node;
    struct MichQueueLinkNode *next_node;
} MichQueueLinkNode;

typedef struct MichSceneChannel {
    u8 channel_prefix[0x0C];
    u8 state_primary;
    u8 state_secondary;
    u8 channel_middle[7];
    u8 is_enabled;
    u8 channel_tail[0x0A];
} MichSceneChannel;

typedef struct MichSceneGroup {
    MichSceneChannel channels[4];
} MichSceneGroup;

typedef struct MichSceneGrid {
    u8 grid_header[0x620];
    MichSceneGroup groups[1];
} MichSceneGrid;

typedef struct MichFrameRange {
    u32 target_id;
    s32 start_frame;
    s32 end_frame;
    s16 active_flag;
    u16 range_padding;
} MichFrameRange;

typedef struct MichEquipSlots {
    u8 equip_prefix[0x9F5];
    s8 primary_slot;
    u8 equip_middle[0x33];
    s8 secondary_slot;
    u8 equip_tail[2];
} MichEquipSlots;

STATIC_ASSERT(sizeof(MichRectConfig) == 0x14, "MichRectConfig size mismatch");
STATIC_ASSERT(offsetof(MichRectConfig, origin_y) == 0x04, "MichRectConfig origin_y mismatch");
STATIC_ASSERT(offsetof(MichRectConfig, width) == 0x08, "MichRectConfig width mismatch");
STATIC_ASSERT(offsetof(MichRectConfig, height) == 0x0C, "MichRectConfig height mismatch");
STATIC_ASSERT(offsetof(MichRectConfig, flags) == 0x10, "MichRectConfig flags mismatch");
STATIC_ASSERT(sizeof(MichArchiveEntry) == 8, "MichArchiveEntry size mismatch");
STATIC_ASSERT(offsetof(MichArchiveHeader, entries) == 4, "MichArchiveHeader entries mismatch");
STATIC_ASSERT(sizeof(MichRegistrySlot) == 0x6C, "MichRegistrySlot size mismatch");
STATIC_ASSERT(offsetof(MichSceneChannel, state_primary) == 0x0C, "MichSceneChannel state_primary mismatch");
STATIC_ASSERT(offsetof(MichSceneChannel, state_secondary) == 0x0D, "MichSceneChannel state_secondary mismatch");
STATIC_ASSERT(offsetof(MichSceneChannel, is_enabled) == 0x15, "MichSceneChannel is_enabled mismatch");
STATIC_ASSERT(sizeof(MichSceneChannel) == 0x20, "MichSceneChannel size mismatch");
STATIC_ASSERT(sizeof(MichSceneGroup) == 0x80, "MichSceneGroup size mismatch");
STATIC_ASSERT(offsetof(MichSceneGrid, groups) == 0x620, "MichSceneGrid groups mismatch");
STATIC_ASSERT(offsetof(MichFrameRange, start_frame) == 0x04, "MichFrameRange start_frame mismatch");
STATIC_ASSERT(offsetof(MichFrameRange, end_frame) == 0x08, "MichFrameRange end_frame mismatch");
STATIC_ASSERT(offsetof(MichFrameRange, active_flag) == 0x0C, "MichFrameRange active_flag mismatch");
STATIC_ASSERT(sizeof(MichFrameRange) == 0x10, "MichFrameRange size mismatch");
STATIC_ASSERT(offsetof(MichEquipSlots, primary_slot) == 0x9F5, "MichEquipSlots primary_slot mismatch");
STATIC_ASSERT(offsetof(MichEquipSlots, secondary_slot) == 0xA29, "MichEquipSlots secondary_slot mismatch");
STATIC_ASSERT(sizeof(MichEquipSlots) == 0xA2C, "MichEquipSlots size mismatch");

#endif /* TYPES_CORE_H */
