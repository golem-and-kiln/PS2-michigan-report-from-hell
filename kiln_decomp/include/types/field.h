#ifndef TYPES_FIELD_H
#define TYPES_FIELD_H

#include "common.h"

typedef struct MichZoneGateEntry {
    u8 entry_prefix[0x25];
    s8 is_locked;
    u8 entry_padding[0x0A];
} MichZoneGateEntry;

typedef struct MichZoneGateList {
    u8 list_prefix[0x1E4];
    u32 gate_count;
    u8 list_gap[0x10];
    MichZoneGateEntry *gates;
} MichZoneGateList;

typedef struct MichNavGridCell {
    u8 cell_flags[3];
    s8 cell_attribute;
} MichNavGridCell;

typedef struct MichNavGrid {
    u8 grid_header[0x38];
    s32 row_stride;
    s32 cursor_col;
    u8 grid_middle[0x09];
    u8 cursor_row;
    u8 grid_padding[0x0A];
    MichNavGridCell *cells;
} MichNavGrid;

STATIC_ASSERT(offsetof(MichZoneGateEntry, is_locked) == 0x25, "MichZoneGateEntry is_locked mismatch");
STATIC_ASSERT(sizeof(MichZoneGateEntry) == 0x30, "MichZoneGateEntry size mismatch");
STATIC_ASSERT(offsetof(MichNavGridCell, cell_attribute) == 3, "MichNavGridCell cell_attribute mismatch");
STATIC_ASSERT(sizeof(MichNavGridCell) == 4, "MichNavGridCell size mismatch");

#endif /* TYPES_FIELD_H */
