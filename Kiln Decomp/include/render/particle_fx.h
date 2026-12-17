#ifndef RENDER_PARTICLE_FX_H
#define RENDER_PARTICLE_FX_H

#include "common.h"
#include "types/all_types.h"

#define PFX_BAR_MAX_WIDTH     4384
#define PFX_BAR_MAX_WIDTH_F   4384.0f
#define PFX_BAR_SCALE_NUM_F   2880.0f
#define PFX_BAR_SCALE_DEN_F   100.0f
#define PFX_BAR_HALF_OFFSET_F 1440.0f
#define PFX_TRIG_OFFSET_F     4736.0f
#define PFX_BLINK_PERIOD      0x3CU
#define PFX_BLINK_HALF        0x1EU
#define PFX_PULSE_HALF        10
#define PFX_PULSE_FULL        20
#define PFX_SFX_BANK          0x1A
#define PFX_SFX_CLICK_A       0x55
#define PFX_SFX_CLICK_B       0x56
#define PFX_DESC_CMD_TYPE     0x13

typedef struct MichPfxWidget {
    u8 reserved_00[0x1C0];
    f32 val_1c0;
    u8 reserved_1c4[0x0C];
    f32 val_1d0;
    f32 val_1d4;
    u8 reserved_1d8[0x08];
    f32 color_r;
    f32 color_g;
    f32 color_b;
    f32 color_a;
    u8 reserved_1f0[0x20];
} MichPfxWidget;

typedef struct MichPfxHudObj {
    u8 reserved_00[0x10];
    u8 blk_10[0x690];
    u8 blk_6a0[0x690];
    u8 blk_d30[0x160];
    f32 bar_val_e90;
    u8 reserved_e94[0x4C];
    u8 blk_ee0[0x160];
    f32 trig_offset_1040;
    u8 reserved_1044[0x4C];
    MichPfxWidget widgets[50];
    u8 reserved_77b0[0x26C0];
    u8 desc_9e70[0x80];
    u8 desc_9ef0[0x80];
    u8 desc_9f70[0x80];
    u8 desc_9ff0[0x80];
    u8 desc_a070[0x80];
    u8 desc_a0f0[0x80];
    u8 desc_a170[0x80];
    u8 desc_a1f0[0x80];
    u8 desc_a270[0x80];
    u8 reserved_a2f0[0x80];
    u8 desc_a370[0x80];
    u8 desc_a3f0[0x80];
    u8 desc_a470[0x80];
    u8 desc_a4f0[0x80];
    u8 desc_a570[0x80];
    u8 desc_a5f0[0x80];
    u8 desc_a670[0x80];
    u8 desc_a6f0[0x80];
    u8 reserved_a770[0xC4];
    f32 bar_pct_a834;
    u32 reserved_a838;
    s32 mode_a83c;
    u8 reserved_a840[0x10];
    s32 active_flag;
    u8 reserved_a854[0x08];
    s32 anim_mode;
    s32 flicker_phase;
    s32 flicker_timer;
    u32 reserved_a868;
    s32 mode_a86c;
    u32 reserved_a870;
    s32 hud_visible_a874;
    s32 hud_active_a878;
    s32 pad_a87c;
    u8 reserved_a880[0x08];
    s32 gauge_a_max_a888;
    s32 gauge_a_val_a88c;
    s32 gauge_b_max_a890;
    s32 gauge_b_val_a894;
    s32 bar_max_a898;
    s32 bar_cur_a89c;
    s32 side_a8a0;
    s32 counter_0;
    s32 counter_1;
    s32 counter_2;
    s32 prev_gauge_a_a8b0;
    s32 prev_gauge_b_a8b4;
    u32 reserved_a8b8;
    s32 pulse_active_0;
    s32 pulse_active_2;
    s32 pulse_active_1;
    s32 overlay_active_a8c8;
    s32 audio_param_a8cc;
    s32 count_a8d0;
    s32 flash_flag_a8d4;
    u8 sub_icon_visible_a8d8;
    u8 reserved_a8d9[0x03];
} MichPfxHudObj;

STATIC_ASSERT(sizeof(MichPfxWidget) == 0x210, "MichPfxWidget size mismatch");
STATIC_ASSERT(offsetof(MichPfxWidget, color_a) == 0x1EC, "MichPfxWidget color_a mismatch");
STATIC_ASSERT(offsetof(MichPfxHudObj, widgets) == 0x1090, "MichPfxHudObj widgets mismatch");
STATIC_ASSERT(offsetof(MichPfxHudObj, desc_9e70) == 0x9E70, "MichPfxHudObj desc_9e70 mismatch");
STATIC_ASSERT(offsetof(MichPfxHudObj, active_flag) == 0xA850, "MichPfxHudObj active_flag mismatch");
STATIC_ASSERT(offsetof(MichPfxHudObj, sub_icon_visible_a8d8) == 0xA8D8, "MichPfxHudObj sub_icon_visible_a8d8 mismatch");

#endif /* RENDER_PARTICLE_FX_H */
