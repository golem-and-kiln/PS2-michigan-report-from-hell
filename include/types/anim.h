#ifndef TYPES_ANIM_H
#define TYPES_ANIM_H

#include "common.h"

typedef struct MichAnimationRecord {
    u8 record_bytes[0x90];
} MichAnimationRecord;

typedef struct MichAnimationSet {
    u8 set_header[0x0C];
    u16 record_count;
    u8 set_metadata[0x12];
    MichAnimationRecord records[1];
} MichAnimationSet;

typedef struct MichAnimationBank {
    s32 load_status;
    u8 bank_reserved[0x14];
    MichAnimationSet *anim_set;
} MichAnimationBank;

STATIC_ASSERT(sizeof(MichAnimationRecord) == 0x90, "MichAnimationRecord size mismatch");
STATIC_ASSERT(offsetof(MichAnimationSet, record_count) == 0x0C, "MichAnimationSet record_count mismatch");
STATIC_ASSERT(offsetof(MichAnimationSet, records) == 0x20, "MichAnimationSet records mismatch");

#endif /* TYPES_ANIM_H */
