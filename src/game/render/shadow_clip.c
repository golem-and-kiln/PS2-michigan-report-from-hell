/* Viewfinder framing bracket animation, quad vertex update, and display-list submission. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif
#include "game_protos.h"
#include "render/shadow_clip.h"

static void *shadow_unpack_ptr(s32 addr) {
    uintptr_t raw = (uintptr_t)(u32)addr;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static s32 shadow_pack_ptr(const void *ptr) {
    uintptr_t raw = 0;

    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)(u32)raw;
}

static u32 shadow_float_to_u32(f32 val) {
    if (val >= 2147483648.0f) {
        return (u32)(s32)(val - 2147483648.0f) | SHADOW_CLIP_U32_SIGN_BIT;
    }
    return (u32)(s32)val;
}

static void shadow_set_vertex_xy(MichHudVertex *vtx, f32 x, f32 y) {
    vtx->x = (u16)(shadow_float_to_u32(SHADOW_CLIP_SCREEN_CX + x) & 0xFFFFU);
    vtx->y = (u16)(shadow_float_to_u32(y) & 0xFFFFU);
    vtx->z_packed = SHADOW_CLIP_DEFAULT_Z;
}

static void shadow_update_scale_bounds(MichTexHudState *hud) {
    if (hud->state_a83c == 1) {
        if (hud->scale_a844 <= 512.0f) {
            hud->scale_a844 += 64.0f;
        }
        if (hud->scale_a848 <= 256.0f) {
            hud->scale_a848 += 64.0f;
        }
        if (hud->scale_a84c >= 0.0f) {
            hud->scale_a84c -= 64.0f;
        }
        if (hud->scale_a844 >= 512.0f) {
            hud->scale_a844 = 512.0f;
        }
        if (hud->scale_a848 >= 256.0f) {
            hud->scale_a848 = 256.0f;
        }
        if (hud->scale_a84c <= 0.0f) {
            hud->scale_a84c = 0.0f;
        }
    } else {
        if (hud->scale_a844 >= 448.0f) {
            hud->scale_a844 -= 64.0f;
        }
        if (hud->scale_a848 >= 96.0f) {
            hud->scale_a848 -= 64.0f;
        }
        if (hud->scale_a84c <= 64.0f) {
            hud->scale_a84c += 64.0f;
        }
        if (hud->scale_a844 <= 448.0f) {
            hud->scale_a844 = 448.0f;
        }
        if (hud->scale_a848 <= 96.0f) {
            hud->scale_a848 = 96.0f;
        }
        if (hud->scale_a84c >= 64.0f) {
            hud->scale_a84c = 64.0f;
        }
    }
}

static void shadow_write_corner_brackets(MichTexHudState *hud, f32 sign_x, f32 sign_y, s32 quad_base) {
    f32 sx = hud->scale_a844;
    f32 sy = hud->scale_a848;
    f32 pad = hud->scale_a84c;
    f32 cy = (f32)hud->reserved_a910;
    f32 x_outer = sign_x * sx;
    f32 x_horiz_inner = sign_x * (sx - SHADOW_CLIP_HORIZ_LEN);
    f32 x_vert_inner = sign_x * (sx - SHADOW_CLIP_BAR_W);
    f32 y_outer = sign_y * sy;
    f32 y_step = (f32)(((f64)sign_y * (f64)sy) - ((f64)sign_y * SHADOW_CLIP_BAR_HALF_H));
    f32 y_vert_end = sign_y * (sy - SHADOW_CLIP_VERT_LEN);
    f32 y_pad = sign_y * pad;
    MichHudVertex *h_verts = hud->group_8b[quad_base + 0].banks[g_RenderViewContext].verts;
    MichHudVertex *v_verts = hud->group_8b[quad_base + 1].banks[g_RenderViewContext].verts;

    shadow_set_vertex_xy(&h_verts[0], x_outer, cy + y_outer);
    shadow_set_vertex_xy(&h_verts[1], x_horiz_inner, cy + (y_outer + y_pad));
    shadow_set_vertex_xy(&h_verts[2], x_outer, cy + y_step);
    shadow_set_vertex_xy(&h_verts[3], x_horiz_inner, cy + (f32)(((f64)y_step) + (f64)y_pad));

    shadow_set_vertex_xy(&v_verts[0], x_outer, cy + y_step);
    shadow_set_vertex_xy(&v_verts[1], x_vert_inner, cy + y_outer);
    shadow_set_vertex_xy(&v_verts[2], x_outer, cy + y_vert_end);
    shadow_set_vertex_xy(&v_verts[3], x_vert_inner, cy + y_vert_end);
}

static void shadow_update_bracket_colors(MichTexHudState *hud) {
    u32 rgb_r;
    u32 rgb_gb;
    u32 alpha;
    s32 i;

    if (hud->step_a86c != 0) {
        if (g_RenderGpState_003 <= 32.0f) {
            g_RenderGpState_003 = 32.0f;
        } else {
            g_RenderGpState_003 -= 4.0f;
        }
    } else {
        if (g_RenderGpState_003 < 128.0f) {
            g_RenderGpState_003 += 4.0f;
        } else {
            g_RenderGpState_003 = 128.0f;
        }
    }

    alpha = shadow_float_to_u32(g_RenderGpState_003);
    if (hud->state_a83c == 1) {
        rgb_r = 0xFFU;
        rgb_gb = 0U;
    } else {
        rgb_r = 0x80U;
        rgb_gb = 0x80U;
    }

    for (i = 0; i < SHADOW_CLIP_BRACKET_CNT; i++) {
        MichHudVertex *verts = hud->group_8b[i].banks[g_RenderViewContext].verts;
        s32 v;

        for (v = 0; v < 4; v++) {
            verts[v].r = rgb_r;
            verts[v].g = rgb_gb;
            verts[v].b = rgb_gb;
            verts[v].a = alpha;
        }
    }
}

s32 Render_UpdateStateMachine_002(s32 val_a) {
    MichTexHudState *hud = shadow_unpack_ptr(val_a);
    void *disp_raw = g_DisplayBufferState;
    MichShadowDisplayList *disp_list = disp_raw;
    s32 queue_addr = shadow_pack_ptr(disp_list->entries[g_RenderViewContext].queue_130);
    s32 i;

    if (hud->state_a83c >= 2) {
        return 0;
    }

    shadow_update_scale_bounds(hud);
    shadow_write_corner_brackets(hud, -1.0f, -1.0f, 0);
    shadow_write_corner_brackets(hud, 1.0f, -1.0f, 2);
    shadow_write_corner_brackets(hud, -1.0f, 1.0f, 4);
    shadow_write_corner_brackets(hud, 1.0f, 1.0f, 6);
    shadow_update_bracket_colors(hud);

    for (i = 0; i < SHADOW_CLIP_BRACKET_CNT; i++) {
        Core_ProcessStep_076(
            queue_addr,
            shadow_pack_ptr(&hud->group_8b[i].banks[g_RenderViewContext]),
            0
        );
    }
    return 0;
}
