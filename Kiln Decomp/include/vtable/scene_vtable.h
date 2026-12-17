#ifndef VTABLE_SCENE_VTABLE_H
#define VTABLE_SCENE_VTABLE_H

#include "common.h"

typedef struct MichSceneAudioTarget MichSceneAudioTarget;

typedef struct MichSceneVtableWork {
    u8 reserved_0000[0x2524];
    s32 audio_handle;
} MichSceneVtableWork;

STATIC_ASSERT(offsetof(MichSceneVtableWork, audio_handle) == 0x2524,
              "MichSceneVtableWork audio_handle offset mismatch");

#endif /* VTABLE_SCENE_VTABLE_H */
