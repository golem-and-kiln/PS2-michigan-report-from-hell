#ifndef RENDER_GS_SETUP_H
#define RENDER_GS_SETUP_H

#include "common.h"
#include "types/all_types.h"
#include "math/geom_bounds.h"

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

#define GS_SETUP_RGBA_R_MASK        0xFFFFFFFFFFFFFF00ULL
#define GS_SETUP_RGBA_G_MASK        0xFFFFFFFFFFFF00FFULL
#define GS_SETUP_RGBA_B_MASK        0xFFFFFFFFFF00FFFFULL
#define GS_SETUP_LOW14_CLEAR_MASK   0xFFFFFFFFFFFFC000ULL
#define GS_SETUP_DEFAULT_TBP        0x8C0ULL
#define GS_SETUP_PAD_CONFIRM_MASK   0x9000U
#define GS_SETUP_PAD_CANCEL_MASK    0x6000U
#define GS_SETUP_PAD_LEFT_BIT       0x8000U
#define GS_SETUP_PAD_RIGHT_BIT      0x2000U
#define GS_SETUP_PAD_CIRCLE_BIT     0x1000U

typedef struct MichGsPadButtons {
    u8 reserved_00[0x132];
    u16 buttons_trigger;
    u16 buttons_repeat;
    u8 reserved_136[0x0C];
    u16 stick_trigger;
    u16 stick_repeat;
} MichGsPadButtons;

typedef struct MichGsHostTargets {
    u8 reserved_00[0x10];
    s32 digit_values[4];
} MichGsHostTargets;

typedef struct MichGsKeypad4Widget {
    u8 done_flag;
    u8 slot_flags[4];
    u8 entered[8];
    u8 reserved_0d[0x03];
    s32 archive;
    s8 cursor_x;
    s8 digit_values_15[8];
    s8 slot_1d;
    u8 reserved_1e[0x02];
    s32 input_state_20;
    s32 input_sub_24;
    s32 hold_timer;
    s32 digits_cfg;
    f32 digit_pos[8];
    f32 cursor_pos_x;
    f32 cursor_pos_y;
    s32 sprite_array;
    u8 reserved_5c[0x04];
    u8 ui_block[0x60];
    s32 host_obj;
    u8 alpha_flag;
    u8 reserved_c5[0x03];
    MichRectConfig rects[2];
} MichGsKeypad4Widget;

typedef struct MichGsDialog2Widget {
    u8 active_flag;
    u8 reserved_01[0x03];
    s32 archive;
    s32 dialog_cfg_08;
    u8 reserved_0c[0x04];
    s32 hold_timer;
    s32 sprite_array;
    u8 reserved_18[0x08];
    u8 ui_block[0x60];
    s32 host_obj;
    u8 alpha_flag;
    u8 reserved_85[0x03];
    MichRectConfig rects[2];
} MichGsDialog2Widget;

typedef struct MichGsSelect2Widget {
    u8 flags[6];
    u8 reserved_06[0x02];
    s32 archive;
    u8 alpha_val;
    u8 reserved_0d[0x03];
    s32 select_cfg_10;
    u8 reserved_14[0x04];
    s32 hold_timer;
    s32 sel_a;
    s32 sel_b;
    s32 cursor;
    s32 state_28;
    f32 pos6_x;
    f32 pos6_y;
    f32 pos7_x;
    f32 pos7_y;
    s32 sprite_array;
    u8 ui_block[0x60];
    s32 host_obj;
    u8 alpha_flag;
    u8 reserved_a5[0x03];
    MichRectConfig rects[2];
} MichGsSelect2Widget;

typedef struct MichGsFadeCtx {
    u8 header_00[0x40];
    u64 color_40;
    u8 tail_48[0x28];
} MichGsFadeCtx;

typedef struct MichGsTexSlotCtx {
    u8 header_00[0x20];
    u64 tex0_20;
    u8 tail_28[0x338];
} MichGsTexSlotCtx;

typedef struct MichGsModelFadeObj {
    u8 reserved_00[0x10];
    u32 flags_10;
    u8 reserved_14[0x58];
    u8 color_6c;
    u8 color_6d;
    u8 color_6e;
    u8 reserved_6f[0xE1];
    MichGsFadeCtx fade_ctx[2];
    MichGsTexSlotCtx tex_ctx[2];
} MichGsModelFadeObj;

STATIC_ASSERT(offsetof(MichGsKeypad4Widget, archive) == 0x10, "MichGsKeypad4Widget archive mismatch");
STATIC_ASSERT(offsetof(MichGsKeypad4Widget, digit_values_15) == 0x15, "MichGsKeypad4Widget digit_values_15 mismatch");
STATIC_ASSERT(offsetof(MichGsKeypad4Widget, slot_1d) == 0x1D, "MichGsKeypad4Widget slot_1d mismatch");
STATIC_ASSERT(offsetof(MichGsKeypad4Widget, digit_pos) == 0x30, "MichGsKeypad4Widget digit_pos mismatch");
STATIC_ASSERT(offsetof(MichGsKeypad4Widget, cursor_pos_x) == 0x50, "MichGsKeypad4Widget cursor_pos_x mismatch");
STATIC_ASSERT(offsetof(MichGsKeypad4Widget, sprite_array) == 0x58, "MichGsKeypad4Widget sprite_array mismatch");
STATIC_ASSERT(offsetof(MichGsKeypad4Widget, ui_block) == 0x60, "MichGsKeypad4Widget ui_block mismatch");
STATIC_ASSERT(offsetof(MichGsKeypad4Widget, host_obj) == 0xC0, "MichGsKeypad4Widget host_obj mismatch");
STATIC_ASSERT(offsetof(MichGsKeypad4Widget, rects) == 0xC8, "MichGsKeypad4Widget rects mismatch");

STATIC_ASSERT(offsetof(MichGsDialog2Widget, ui_block) == 0x20, "MichGsDialog2Widget ui_block mismatch");
STATIC_ASSERT(offsetof(MichGsDialog2Widget, host_obj) == 0x80, "MichGsDialog2Widget host_obj mismatch");
STATIC_ASSERT(offsetof(MichGsDialog2Widget, rects) == 0x88, "MichGsDialog2Widget rects mismatch");

STATIC_ASSERT(offsetof(MichGsSelect2Widget, ui_block) == 0x40, "MichGsSelect2Widget ui_block mismatch");
STATIC_ASSERT(offsetof(MichGsSelect2Widget, host_obj) == 0xA0, "MichGsSelect2Widget host_obj mismatch");
STATIC_ASSERT(offsetof(MichGsSelect2Widget, rects) == 0xA8, "MichGsSelect2Widget rects mismatch");

STATIC_ASSERT(sizeof(MichGsFadeCtx) == 0x70, "MichGsFadeCtx size mismatch");
STATIC_ASSERT(sizeof(MichGsTexSlotCtx) == 0x360, "MichGsTexSlotCtx size mismatch");
STATIC_ASSERT(offsetof(MichGsModelFadeObj, fade_ctx) == 0x150, "MichGsModelFadeObj fade_ctx mismatch");
STATIC_ASSERT(offsetof(MichGsModelFadeObj, tex_ctx) == 0x230, "MichGsModelFadeObj tex_ctx mismatch");

#endif /* RENDER_GS_SETUP_H */
