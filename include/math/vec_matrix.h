#ifndef MATH_VEC_MATRIX_H
#define MATH_VEC_MATRIX_H

#include "common.h"
#include "types/all_types.h"
#include "math/geom_bounds.h"

typedef struct MichKeypadSlot {
    u8 active;
    u8 reserved_01[0x07];
    f32 pos_x;
    f32 pos_y;
} MichKeypadSlot;

typedef struct MichKeypadWidget {
    s32 archive;
    u8 reserved_04[0x08];
    s32 hold_timer;
    s32 sprite_array;
    u8 reserved_14[0x0C];
    u8 ui_block[0x60];
    s32 archive_cfg;
    u8 alpha_flag;
    u8 reserved_85[0x03];
    MichKeypadSlot slots[4];
    s32 extra_cfg;
    MichRectConfig rects[2];
    u8 reserved_f4[0x0C];
} MichKeypadWidget;

typedef struct MichNumberPadWidget {
    u8 digit_active[4];
    s32 archive;
    s8 digit_values[4];
    s8 target_digits[4];
    u8 reserved_10[0x04];
    s8 cursor_x;
    s8 cursor_y;
    u8 reserved_16[0x02];
    s32 target_code;
    s32 state_1c;
    s32 hold_timer;
    s32 extra_arg_a;
    s32 extra_arg_b;
    f32 digit_x[4];
    f32 digit_y[4];
    f32 cursor_x_px;
    f32 cursor_y_px;
    s32 sprite_array;
    u8 reserved_58[0x08];
    u8 ui_block[0x60];
    s32 archive_cfg;
    u8 alpha_flag;
    u8 reserved_c5[0x03];
    MichRectConfig rects[2];
} MichNumberPadWidget;

typedef struct MichSelectWidget10 {
    s32 archive;
    s32 initial_flag;
    u8 reserved_08[0x04];
    s32 hold_timer;
    s32 sprite_array;
    u8 reserved_14[0x0C];
    u8 ui_block[0x60];
    s32 archive_cfg;
    u8 alpha_flag;
    u8 reserved_85[0x03];
    MichRectConfig rects[2];
} MichSelectWidget10;

typedef struct MichPlayTimeWidget {
    s32 archive;
    s32 state_04;
    s32 choice;
    s32 hold_timer;
    s32 sprite_array;
    s32 host_obj;
    MichRectConfig rects[2];
} MichPlayTimeWidget;

typedef struct MichPlayTimeHostObj {
    u8 reserved_00[0x10];
    s32 play_time_ms;
} MichPlayTimeHostObj;

STATIC_ASSERT(sizeof(MichKeypadSlot) == 0x10, "mich_keypad_slot_size");
STATIC_ASSERT(sizeof(MichKeypadWidget) == 0x100, "mich_keypad_widget_size");
STATIC_ASSERT(sizeof(MichNumberPadWidget) == 0xF0, "mich_number_pad_widget_size");
STATIC_ASSERT(sizeof(MichSelectWidget10) == 0xB0, "mich_select_widget10_size");
STATIC_ASSERT(sizeof(MichPlayTimeWidget) == 0x40, "mich_play_time_widget_size");

#endif
