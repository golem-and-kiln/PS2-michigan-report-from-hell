#ifndef TYPES_MATH_H
#define TYPES_MATH_H

#include "common.h"

typedef struct MichVec3 {
    f32 x;
    f32 y;
    f32 z;
} MichVec3;

typedef struct MichVec4 {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
} MichVec4;

typedef struct MichMat44 {
    f32 cells[4][4];
} MichMat44;

typedef struct MichSlotTable {
    u8 header_bytes[10];
    u16 slot_count;
    u8 table_metadata[52];
    u32 slot_values[1];
} MichSlotTable;

typedef struct MichResourceHandle {
    s32 load_status;
    u8 handle_reserved[28];
    MichSlotTable *slot_table;
} MichResourceHandle;

typedef struct MichFlagBitset {
    u8 scenario_header[0x15D6];
    u8 flag_bits[0x8CA];
} MichFlagBitset;

STATIC_ASSERT(sizeof(MichMat44) == 0x40, "MichMat44 size mismatch");
STATIC_ASSERT(offsetof(MichSlotTable, slot_count) == 0x0A, "MichSlotTable slot_count mismatch");
STATIC_ASSERT(offsetof(MichSlotTable, slot_values) == 0x40, "MichSlotTable slot_values mismatch");
STATIC_ASSERT(offsetof(MichFlagBitset, flag_bits) == 0x15D6, "MichFlagBitset flag_bits mismatch");
STATIC_ASSERT(sizeof(MichFlagBitset) == 0x1EA0, "MichFlagBitset size mismatch");

#endif /* TYPES_MATH_H */
