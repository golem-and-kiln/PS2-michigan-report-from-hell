#ifndef RENDER_TEX_PALETTE_H
#define RENDER_TEX_PALETTE_H

#include "common.h"
#include "types/all_types.h"

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

#define TEX_PAL_ADC_CLEAR_MASK 0xFFFF7FFFU
#define TEX_PAL_ADC_ENABLE_BIT 0x00008000U
#define TEX_PAL_VOICE_SLOT_CNT 20
#define TEX_PAL_VOICE_READY    3
#define TEX_PAL_GRID_DIM       5
#define TEX_PAL_GRID_CELLS     25
#define TEX_PAL_DEFAULT_BUDGET 10000
#define TEX_PAL_DEFAULT_LIMIT  100000

typedef struct MichHudVertex {
    f32 s;
    f32 t;
    f32 q;
    u32 pad_0c;
    u32 r;
    u32 g;
    u32 b;
    u32 a;
    u16 x;
    u16 pad_22;
    u16 y;
    u16 pad_26;
    u32 z_packed;
    u32 fog_adc;
} MichHudVertex;

typedef struct MichHudQuadBank {
    u8 header[0x20];
    MichHudVertex verts[4];
} MichHudQuadBank;

typedef struct MichHudTriBank {
    u8 header[0x20];
    MichHudVertex verts[3];
} MichHudTriBank;

typedef struct MichHudNineBank {
    u8 header[0x20];
    MichHudVertex verts[16];
} MichHudNineBank;

typedef struct MichHudTransformBlock {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
    f32 width;
    f32 height;
    f32 depth;
    f32 pad_1c;
    f32 color_r;
    f32 color_g;
    f32 color_b;
    f32 color_a;
    f32 aux_0;
    f32 aux_1;
    f32 aux_2;
    f32 aux_3;
} MichHudTransformBlock;

typedef struct MichUiQuadPairWidget {
    MichHudQuadBank banks[2];
    MichHudTransformBlock xf;
    u8 tail_pad[0x10];
} MichUiQuadPairWidget;

typedef struct MichUiTriPairWidget {
    MichHudTriBank banks[2];
    MichHudTransformBlock xf;
    u8 tail_pad[0x10];
} MichUiTriPairWidget;

typedef struct MichUiNineSliceWidget {
    MichHudNineBank banks[2];
    MichHudTransformBlock xf;
    f32 corner_size;
    u8 tail_pad[0x0C];
} MichUiNineSliceWidget;

typedef struct MichHudGridBank {
    u8 header[0x20];
    MichHudVertex cells[TEX_PAL_GRID_CELLS][4];
} MichHudGridBank;

typedef struct MichHudVoiceSlot {
    s32 voice_handle;
    u8 reserved_04[0x0C];
    u8 sub_a[0x30];
    u8 sub_b[0x40];
} MichHudVoiceSlot;

typedef struct MichTexHudState {
    s32 owner_handle;
    u8 reserved_04[0x0C];
    MichUiNineSliceWidget bg_frame;
    MichUiNineSliceWidget main_panel;
    MichUiTriPairWidget tri_left;
    MichUiTriPairWidget tri_right;
    MichUiQuadPairWidget quad_a;
    MichUiQuadPairWidget quad_b;
    MichUiQuadPairWidget quad_c;
    MichUiQuadPairWidget quad_d;
    MichUiQuadPairWidget quad_e;
    MichUiQuadPairWidget group_5a[5];
    MichUiQuadPairWidget group_8a[8];
    MichUiQuadPairWidget quad_f;
    MichUiQuadPairWidget group_6[6];
    MichUiQuadPairWidget group_8b[8];
    MichUiQuadPairWidget quad_g;
    MichUiQuadPairWidget quad_h;
    MichUiQuadPairWidget group_2[2];
    MichUiQuadPairWidget quad_i;
    MichUiQuadPairWidget group_4[4];
    MichUiQuadPairWidget quad_j;
    MichUiQuadPairWidget quad_k;
    MichUiQuadPairWidget quad_l;
    MichUiQuadPairWidget quad_m;
    MichUiQuadPairWidget quad_n;
    MichUiQuadPairWidget quad_o;
    MichUiQuadPairWidget quad_p;
    MichUiQuadPairWidget quad_q;
    MichHudGridBank grid_banks[2];
    MichHudVoiceSlot voice_slots[TEX_PAL_VOICE_SLOT_CNT];
    u8 extra_slot_a[0x30];
    u8 extra_slot_b[0x30];
    u8 extra_slot_c[0x30];
    u8 extra_slot_d[0x30];
    s32 reserved_a830;
    s32 state_a834;
    s32 state_a838;
    s32 state_a83c;
    s32 state_a840;
    f32 scale_a844;
    f32 scale_a848;
    f32 scale_a84c;
    s32 mode_flag_a850;
    s32 timer_a854;
    s32 active_flag_a858;
    s32 counter_a85c;
    s32 counter_a860;
    s32 reserved_a864;
    s32 phase_a868;
    s32 step_a86c;
    s32 sub_step_a870;
    s32 toggle_a874;
    s32 toggle_a878;
    s32 sub_flag_a87c;
    s32 sub_flag_a880;
    s32 sub_flag_a884;
    s32 budget_a888;
    s32 budget_state_a88c;
    s32 quota_a890;
    s32 quota_state_a894;
    s32 limit_a898;
    s32 zero_fields_a89c[13];
    s32 count_a8d0;
    u8 reserved_a8d4[6];
    s16 grid_pattern[TEX_PAL_GRID_CELLS];
    s32 cell_step_a90c;
    s32 reserved_a910;
    s32 reserved_a914;
    s32 grid_base_y_a918;
    s32 screen_h_a91c;
    s32 reserved_a920;
    MichRectConfig viewport_rect;
} MichTexHudState;

STATIC_ASSERT(sizeof(MichHudVertex) == 0x30, "MichHudVertex size mismatch");
STATIC_ASSERT(sizeof(MichHudQuadBank) == 0xE0, "MichHudQuadBank size mismatch");
STATIC_ASSERT(sizeof(MichHudTriBank) == 0xB0, "MichHudTriBank size mismatch");
STATIC_ASSERT(sizeof(MichHudNineBank) == 0x320, "MichHudNineBank size mismatch");
STATIC_ASSERT(sizeof(MichHudTransformBlock) == 0x40, "MichHudTransformBlock size mismatch");
STATIC_ASSERT(sizeof(MichUiQuadPairWidget) == 0x210, "MichUiQuadPairWidget size mismatch");
STATIC_ASSERT(sizeof(MichUiTriPairWidget) == 0x1B0, "MichUiTriPairWidget size mismatch");
STATIC_ASSERT(sizeof(MichUiNineSliceWidget) == 0x690, "MichUiNineSliceWidget size mismatch");
STATIC_ASSERT(sizeof(MichHudGridBank) == 0x12E0, "MichHudGridBank size mismatch");
STATIC_ASSERT(sizeof(MichHudVoiceSlot) == 0x80, "MichHudVoiceSlot size mismatch");
STATIC_ASSERT(offsetof(MichTexHudState, main_panel) == 0x6A0, "main_panel offset mismatch");
STATIC_ASSERT(offsetof(MichTexHudState, tri_left) == 0xD30, "tri_left offset mismatch");
STATIC_ASSERT(offsetof(MichTexHudState, quad_a) == 0x1090, "quad_a offset mismatch");
STATIC_ASSERT(offsetof(MichTexHudState, grid_banks) == 0x77B0, "grid_banks offset mismatch");
STATIC_ASSERT(offsetof(MichTexHudState, voice_slots) == 0x9D70, "voice_slots offset mismatch");
STATIC_ASSERT(offsetof(MichTexHudState, state_a834) == 0xA834, "state_a834 offset mismatch");
STATIC_ASSERT(offsetof(MichTexHudState, grid_pattern) == 0xA8DA, "grid_pattern offset mismatch");
STATIC_ASSERT(offsetof(MichTexHudState, screen_h_a91c) == 0xA91C, "screen_h_a91c offset mismatch");
STATIC_ASSERT(offsetof(MichTexHudState, viewport_rect) == 0xA924, "viewport_rect offset mismatch");

typedef struct MichHudVoicePreset {
    s32 slot_index;
    s32 sound_id;
} MichHudVoicePreset;

#endif /* RENDER_TEX_PALETTE_H */
