#ifndef AUDIO_BGM_CONTROL_H
#define AUDIO_BGM_CONTROL_H

#include "common.h"

typedef struct BgmFadeGroup {
    u8 reserved_00[0x288];
    f32 weight;
} BgmFadeGroup;

typedef struct BgmSwapSlot {
    u8 reserved_00[0x0C];
    u32 flags;
    u8 reserved_10[0x18];
    f32 pos[3];
} BgmSwapSlot;

typedef struct BgmSwapEntry {
    u8 reserved_00[0x10];
    f32 base_pos[3];
    u8 reserved_1c[0x04];
    f32 offset_pos[3];
    u8 reserved_2c[0x04];
    u8 cam_param_30[0x20];
} BgmSwapEntry;

typedef struct BgmSwapManager {
    u32 count_0;
    s32 count_4;
    u8 reserved_08[0x08];
    u8 res_handle_data[0xD0];
    s32 entries_addr;
    s32 state;
    s32 overflow_id;
    s32 link_obj_addr;
    u8 use_slots;
    u8 reserved_f1[0x03];
} BgmSwapManager;

typedef struct BgmResSubObj {
    u8 reserved_00[0xB4];
    s32 param_b4;
} BgmResSubObj;

typedef struct BgmGsVertex {
    f32 s;
    f32 t;
    f32 q;
    u8 pad_0c[0x04];
    u32 rgba[4];
    u16 x;
    u16 y;
    u8 pad_24[0x04];
    u32 z;
    u8 pad_2c[0x04];
} BgmGsVertex;

typedef struct BgmRectOverlayContext {
    u8 header_00[0x20];
    BgmGsVertex verts[4];
} BgmRectOverlayContext;

typedef struct BgmRectOverlay {
    u8 reserved_00[0x1C0];
    f32 pos_x;
    f32 pos_y;
    u8 reserved_1c8[0x08];
    f32 half_w;
    f32 half_h;
    u8 reserved_1d8[0x08];
    f32 color[4];
} BgmRectOverlay;

typedef struct BgmFrameQuadContext {
    u8 header_00[0x20];
    BgmGsVertex verts[16];
} BgmFrameQuadContext;

typedef struct BgmFrameOverlay {
    u8 reserved_00[0x640];
    f32 center_x;
    f32 center_y;
    u8 reserved_648[0x08];
    f32 extent_x;
    f32 extent_y;
    u8 reserved_658[0x08];
    f32 color[4];
    u8 reserved_670[0x10];
    f32 thickness;
} BgmFrameOverlay;

typedef struct BgmTimecodeCharQuad {
    BgmGsVertex verts[4];
} BgmTimecodeCharQuad;

typedef struct BgmHudGlobalState {
    u8 reserved_0000[0xA910];
    s32 view_y_offset;
    u8 reserved_a914[0x0C];
    u8 is_ntsc;
} BgmHudGlobalState;

#endif /* AUDIO_BGM_CONTROL_H */
