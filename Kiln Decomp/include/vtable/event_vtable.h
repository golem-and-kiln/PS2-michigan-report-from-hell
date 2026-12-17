#ifndef VTABLE_EVENT_VTABLE_H
#define VTABLE_EVENT_VTABLE_H

#include "common.h"

typedef struct MichEventAudioTarget MichEventAudioTarget;

typedef struct MichEventVtableWork {
    u8 reserved_0000[0x2524];
    s32 audio_handle;
} MichEventVtableWork;

STATIC_ASSERT(offsetof(MichEventVtableWork, audio_handle) == 0x2524,
              "MichEventVtableWork audio_handle offset mismatch");

#endif /* VTABLE_EVENT_VTABLE_H */
