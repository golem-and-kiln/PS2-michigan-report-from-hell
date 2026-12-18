#ifndef TYPES_EVENT_H
#define TYPES_EVENT_H

#include "common.h"

typedef struct MichScenarioProgress {
    u8 progress_storage[0x311C];
    s32 current_phase;
} MichScenarioProgress;

typedef struct MichEventTrack {
    u8 track_prefix[0x3C4];
    s16 target_id;
    u16 track_flags;
    u8 track_middle[0x0C];
    s16 dirty_flag;
    u8 track_tail[2];
} MichEventTrack;

STATIC_ASSERT(offsetof(MichScenarioProgress, current_phase) == 0x311C, "MichScenarioProgress current_phase mismatch");
STATIC_ASSERT(sizeof(MichScenarioProgress) == 0x3120, "MichScenarioProgress size mismatch");
STATIC_ASSERT(offsetof(MichEventTrack, target_id) == 0x3C4, "MichEventTrack target_id mismatch");
STATIC_ASSERT(offsetof(MichEventTrack, track_flags) == 0x3C6, "MichEventTrack track_flags mismatch");
STATIC_ASSERT(offsetof(MichEventTrack, dirty_flag) == 0x3D4, "MichEventTrack dirty_flag mismatch");
STATIC_ASSERT(sizeof(MichEventTrack) == 0x3D8, "MichEventTrack size mismatch");

#endif /* TYPES_EVENT_H */
