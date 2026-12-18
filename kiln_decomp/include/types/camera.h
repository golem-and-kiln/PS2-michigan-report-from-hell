#ifndef TYPES_CAMERA_H
#define TYPES_CAMERA_H

#include "common.h"

typedef struct MichCameraUnit {
    u8 camera_storage[0x328];
    u32 status_flags;
} MichCameraUnit;

STATIC_ASSERT(offsetof(MichCameraUnit, status_flags) == 0x328, "MichCameraUnit status_flags mismatch");
STATIC_ASSERT(sizeof(MichCameraUnit) == 0x32C, "MichCameraUnit size mismatch");

#endif /* TYPES_CAMERA_H */
