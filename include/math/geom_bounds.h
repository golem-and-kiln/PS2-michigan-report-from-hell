#ifndef MATH_GEOM_BOUNDS_H
#define MATH_GEOM_BOUNDS_H

#include <stdint.h>
#include <string.h>

#include "common.h"
#include "types/all_types.h"

typedef struct MichTexHandle {
    u8 reserved_00[0x08];
    u32 dims_word;
    u32 reserved_0c;
    u8 reserved_10[0x10];
    u64 gs_tex0;
} MichTexHandle;

typedef struct MichTexInfoHandle {
    u8 reserved_00[0x10];
    u64 gs_clut;
} MichTexInfoHandle;

typedef struct MichSpriteVertex {
    f32 s;
    f32 t;
    f32 q;
    f32 st_w;
    u32 r;
    u32 g;
    u32 b;
    u32 a;
    u16 x;
    u16 reserved_22;
    u16 y;
    u16 reserved_26;
    u32 z;
    u32 flags;
} MichSpriteVertex;

typedef struct MichSpriteDrawBuffer {
    u64 gif_tag_ad_lo;
    u64 gif_tag_ad_hi;
    u64 gif_tag_prim_lo;
    u64 gif_tag_prim_hi;
    u64 gs_tex0;
    u64 reserved_28;
    MichSpriteVertex verts[4];
} MichSpriteDrawBuffer;

typedef struct MichSpriteGsState {
    u64 gif_tag_lo;
    u64 gif_tag_hi;
    u64 tex0_val;
    u64 tex0_reg;
    u64 clamp_val;
    u64 clamp_reg;
    u64 test_val;
    u64 test_reg;
    u64 alpha_val;
    u64 alpha_reg;
    u64 fba_val;
    u64 fba_reg;
} MichSpriteGsState;

typedef struct MichSpriteQuadObj {
    f32 rot_x;
    f32 rot_y;
    f32 rot_z;
    s32 tex_handle;
    s32 tex_info_handle;
    u8 reserved_14[0x0C];
    MichSpriteDrawBuffer draw_bufs[2];
    u8 pkt_200[2][0x20];
    MichVec4 world_verts[4];
    MichVec4 local_verts[4];
    MichVec4 pos;
    MichVec4 xform_verts[4];
    MichSpriteGsState gs_states[2];
    u8 alpha_flag;
    u8 vert_rgb[4][3];
    u8 reserved_3dd[0x283];
    u32 anim_flags;
    u32 reserved_664;
    s32 alpha_val;
    s32 fade_timer;
    s32 fade_interval;
    s32 fade_min;
    s32 fade_max;
    s32 fade_step;
    s32 rot_timer;
    s32 rot_interval;
    f32 rot_angle;
    f32 rot_step;
    s32 scale_timer;
    s32 scale_interval;
    f32 scale_val;
    f32 scale_step;
} MichSpriteQuadObj;

STATIC_ASSERT(sizeof(MichSpriteVertex) == 0x30, "mich_sprite_vertex_size");
STATIC_ASSERT(sizeof(MichSpriteDrawBuffer) == 0xF0, "mich_sprite_draw_buf_size");
STATIC_ASSERT(sizeof(MichSpriteGsState) == 0x60, "mich_sprite_gs_state_size");
STATIC_ASSERT(sizeof(MichSpriteQuadObj) == 0x6A0, "mich_sprite_quad_obj_size");

typedef struct MichMathSession {
    s32 state;
    u8 config_data[0x110];
    s32 render_param;
    u8 reserved_118[0x20];
    s32 number_pad_widget;
    s32 render_menu_widget;
    s32 select_widget10;
    s32 render_obj;
    s32 sub_widget;
    u8 field_state[0x2C8];
    u8 extra_data[0x191E0];
    s32 option_flags_ptr;
    s32 exit_status;
} MichMathSession;

STATIC_ASSERT(sizeof(MichMathSession) == 0x195FC, "mich_math_session_size");

static inline void *math_unpack_obj(s32 addr_val) {
    void *ptr = NULL;
    uintptr_t raw = (uintptr_t)(u32)addr_val;
    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static inline s32 math_pack_obj(const void *ptr) {
    uintptr_t raw = 0;
    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)(u32)raw;
}

static inline MichTexHandle *math_unpack_tex(s32 addr_val) {
    return math_unpack_obj(addr_val);
}

static inline MichTexInfoHandle *math_unpack_tex_info(s32 addr_val) {
    return math_unpack_obj(addr_val);
}

#endif
