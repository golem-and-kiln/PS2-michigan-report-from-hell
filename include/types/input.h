#ifndef TYPES_INPUT_H
#define TYPES_INPUT_H

#include "common.h"

typedef struct MichPadState {
    u8 pad_prefix[0x163];
    s8 stick_axis_x;
    u8 pad_gap[7];
    s8 stick_axis_y;
    u8 pad_tail[4];
} MichPadState;

STATIC_ASSERT(offsetof(MichPadState, stick_axis_x) == 0x163, "MichPadState stick_axis_x mismatch");
STATIC_ASSERT(offsetof(MichPadState, stick_axis_y) == 0x16B, "MichPadState stick_axis_y mismatch");
STATIC_ASSERT(sizeof(MichPadState) == 0x170, "MichPadState size mismatch");

#endif /* TYPES_INPUT_H */
