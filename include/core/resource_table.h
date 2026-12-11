#ifndef CORE_RESOURCE_TABLE_H
#define CORE_RESOURCE_TABLE_H

#include "common.h"

#define CORE_CAM_FOV_MIN_RAD   0.17453292f
#define CORE_CAM_FOV_MAX_RAD   2.7925267f
#define CORE_CAM_ASPECT_RATIO  1.333f
#define CORE_CAM_PI_RAD        3.1415927f
#define CORE_CAM_TWO_PI_RAD    6.2831855f

typedef struct CoreMatrixStack {
    u16 header_pad;
    s16 depth;
    u8 stack_pad[0x0C];
    f32 entries[16][16];
} CoreMatrixStack;

STATIC_ASSERT(offsetof(CoreMatrixStack, depth) == 0x02, "CoreMatrixStack depth mismatch");
STATIC_ASSERT(offsetof(CoreMatrixStack, entries) == 0x10, "CoreMatrixStack entries mismatch");

#endif /* CORE_RESOURCE_TABLE_H */
