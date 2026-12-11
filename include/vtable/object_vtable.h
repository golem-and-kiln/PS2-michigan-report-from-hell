#ifndef VTABLE_OBJECT_VTABLE_H
#define VTABLE_OBJECT_VTABLE_H

#include "common.h"

typedef struct MichObjectAudioTarget MichObjectAudioTarget;

typedef struct MichObjectVtableWork {
    u8 reserved_0000[0x2524];
    s32 audio_handle;
} MichObjectVtableWork;

STATIC_ASSERT(offsetof(MichObjectVtableWork, audio_handle) == 0x2524,
              "MichObjectVtableWork audio_handle offset mismatch");

#endif /* VTABLE_OBJECT_VTABLE_H */
