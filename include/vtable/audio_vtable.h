#ifndef VTABLE_AUDIO_VTABLE_H
#define VTABLE_AUDIO_VTABLE_H

#include "common.h"

typedef union MichAudioVtableAddr {
    uintptr_t raw_addr;
    void *raw_ptr;
} MichAudioVtableAddr;

typedef struct MichAudioVtableWork {
    u8 work_prefix[0x2524];
    s32 target_handle;
} MichAudioVtableWork;

STATIC_ASSERT(offsetof(MichAudioVtableWork, target_handle) == 0x2524,
              "MichAudioVtableWork target_handle mismatch");

#endif /* VTABLE_AUDIO_VTABLE_H */
