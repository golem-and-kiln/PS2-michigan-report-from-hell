#ifndef MATH_VEC_MATRIX_C_H
#define MATH_VEC_MATRIX_C_H

#include "common.h"
#include "types/all_types.h"
#include "math/geom_bounds.h"

typedef struct MichTitleMenuWidget {
    u8 done_flag;
    u8 reserved_001[0x03];
    s32 archive;
    u8 buf_008[0xFA];
    u8 reserved_102[0x02];
    s32 state_104;
    s32 confirm_hold;
    s32 reserved_10c;
    s32 state_110;
    s32 state_114;
    s32 idle_timer;
    s32 state_11c;
    s32 cursor_choice;
    f32 scale_vals[250];
    s32 sprite_array;
    MichRectConfig rects[2];
    u8 reserved_538[0x08];
    u8 ui_block_a[0x60];
    u8 ui_block_b[0x60];
} MichTitleMenuWidget;

STATIC_ASSERT(sizeof(MichTitleMenuWidget) == 0x600, "mich_title_menu_widget_size");

#endif
