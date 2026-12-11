#ifndef TYPES_RENDER_H
#define TYPES_RENDER_H

#include "common.h"

typedef struct MichModelSlotTable {
    u8 header_bytes[0x10];
    u32 table_flags;
} MichModelSlotTable;

typedef struct MichModelHandle {
    s32 load_status;
    u8 handle_reserved[0x1C];
    MichModelSlotTable *slot_table;
} MichModelHandle;

typedef struct MichTintChannel {
    u8 tint_prefix[0x28E];
    u8 color_red;
    u8 color_green;
    u8 color_blue;
    u8 tint_padding[3];
} MichTintChannel;

typedef struct MichViewportBuffer {
    u8 buffer_storage[0x104C0];
    u32 primary_value;
    u32 secondary_value;
} MichViewportBuffer;

typedef struct MichEffectNode {
    u8 effect_prefix[0x50];
    struct MichEffectNode *prev_node;
    struct MichEffectNode *next_node;
} MichEffectNode;

STATIC_ASSERT(offsetof(MichModelSlotTable, table_flags) == 0x10, "MichModelSlotTable table_flags mismatch");
STATIC_ASSERT(offsetof(MichTintChannel, color_red) == 0x28E, "MichTintChannel color_red mismatch");
STATIC_ASSERT(offsetof(MichTintChannel, color_green) == 0x28F, "MichTintChannel color_green mismatch");
STATIC_ASSERT(offsetof(MichTintChannel, color_blue) == 0x290, "MichTintChannel color_blue mismatch");
STATIC_ASSERT(sizeof(MichTintChannel) == 0x294, "MichTintChannel size mismatch");
STATIC_ASSERT(offsetof(MichViewportBuffer, primary_value) == 0x104C0, "MichViewportBuffer primary_value mismatch");
STATIC_ASSERT(offsetof(MichViewportBuffer, secondary_value) == 0x104C4, "MichViewportBuffer secondary_value mismatch");
STATIC_ASSERT(sizeof(MichViewportBuffer) == 0x104C8, "MichViewportBuffer size mismatch");

#endif /* TYPES_RENDER_H */
