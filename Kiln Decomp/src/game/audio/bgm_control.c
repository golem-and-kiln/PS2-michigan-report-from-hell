/* BGM resource swap helpers and timecode/overlay quad builders. */

#include <string.h>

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
#include "audio/bgm_control.h"

static void *bgm_unpack_ptr(s32 raw) {
    u64 wide = (u64)(u32)raw;
    void *ptr = NULL;
    memcpy(&ptr, &wide, sizeof(ptr));
    return ptr;
}

static s32 bgm_pack_ptr(const void *ptr) {
    u32 raw = 0U;
    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)raw;
}

static u32 bgm_float_to_u32(f32 val) {
    if (val >= 4294967296.0f) {
        return 0xFFFFFFFFU;
    }
    if (val >= 2147483648.0f) {
        return (u32)(s32)(val - 2147483648.0f) | 0x80000000U;
    }
    return (u32)(s32)val;
}

static u16 bgm_float_to_u16(f32 val) {
    return (u16)(bgm_float_to_u32(val) & 0xFFFFU);
}

static void bgm_set_timecode_digit(s32 hud_addr, s32 glyph, s32 quad_offset) {
    u8 *base = bgm_unpack_ptr(hud_addr);
    s32 ctx_off = g_RenderViewContext * 0xE0;
    void *quad = base + ctx_off + quad_offset;
    Audio_ProcessStep_034(hud_addr, glyph, quad);
}

s32 Audio_ProcessStep_026(void *obj_a, s32 val_b) {
    BgmFadeGroup *group = obj_a;
    u8 *raw = obj_a;
    u8 weight_byte = (u8)(bgm_float_to_u32(group->weight) & 0xFFU);

    if (weight_byte == 0U) {
        return 0;
    }

    Audio_GetOrSetField_023(bgm_pack_ptr(raw), val_b);
    Audio_GetOrSetField_016(bgm_pack_ptr(raw + 0x100), val_b);
    Audio_GetOrSetField_018(bgm_pack_ptr(raw + 0x160), val_b);
    return Audio_GetOrSetField_014(bgm_pack_ptr(raw + 0x1C0), val_b);
}

void Audio_UpdateHelper_020(void *obj_a) {
    BgmSwapManager *self = obj_a;
    self->entries_addr = 0;
    self->state = 0;
    self->link_obj_addr = 0;
    self->use_slots = 0U;
    Render_ProcessStep_020(self->res_handle_data, 0, 0, 0, 0, 0, 0);
    Audio_GetOrSetField_027(self->res_handle_data, 1);
}

void Audio_GetOrSetField_027(void *obj_a, s32 val_b) {
    BgmResSubObj *self = obj_a;
    self->param_b4 = val_b;
}

void Audio_ProcessStep_027(void *obj_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e) {
    BgmSwapManager *self = obj_a;
    if (self->state == 0) {
        Audio_ProcessStep_030(obj_a);
        Audio_UpdateHelper_022(obj_a, val_b, val_d, val_e);
        Audio_UpdateHelper_021(obj_a, val_c);
    }
}

s32 Audio_UpdateHelper_021(void *obj_a, s32 val_b) {
    BgmSwapManager *self = obj_a;
    self->count_4 = val_b;
    self->entries_addr = Boot_ProcessStep_007(val_b * 0x50);
    return self->entries_addr;
}

void Audio_UpdateHelper_022(void *obj_a, s32 val_b, s32 val_c, s32 val_d) {
    BgmSwapManager *self = obj_a;
    self->count_0 = (u32)val_b;
    self->link_obj_addr = val_d;
    Render_ProcessStep_016(bgm_unpack_ptr(val_d), bgm_pack_ptr(self->res_handle_data));
    Render_UpdateHelper_009(self->res_handle_data, val_c);
    self->state = 4;
}

s32 Audio_ProcessStep_028(void *obj_a, s32 val_b) {
    BgmSwapManager *self = obj_a;
    void *res_ptr = self->res_handle_data;
    BgmSwapEntry *entry;
    u32 slot_idx = 0U;
    s32 entry_idx = 0;

    if (self->state != 6) {
        scePrintf("ObjSwap  OverFlow!! %d\n", self->overflow_id);
        return 0;
    }

    for (slot_idx = 0U; slot_idx < self->count_0; slot_idx++) {
        BgmSwapSlot *slot = bgm_unpack_ptr((s32)ResourceHandle_GetSlotValue(res_ptr, (s32)slot_idx));
        slot->flags &= ~(1U << 29);
    }

    slot_idx = 0U;
    entry = bgm_unpack_ptr(self->entries_addr);
    while (entry_idx < self->count_4) {
        if (self->use_slots != 0U || Camera_ProcessStep_028(val_b, bgm_pack_ptr(entry->cam_param_30)) != 0) {
            f32 combined_pos[3];
            BgmSwapSlot *slot;

            if (slot_idx >= self->count_0) {
                scePrintf("ObjSwap  OverFlow!! %d\n", self->overflow_id);
                return 0;
            }

            combined_pos[0] = entry->base_pos[0] + entry->offset_pos[0];
            combined_pos[1] = entry->base_pos[1] + entry->offset_pos[1];
            combined_pos[2] = entry->base_pos[2] + entry->offset_pos[2];
            slot = bgm_unpack_ptr((s32)ResourceHandle_GetSlotValue(res_ptr, (s32)slot_idx));
            Audio_GetOrSetField_028(slot, entry);
            Camera_ProcessStep_009(slot, combined_pos);
            Audio_UpdateHelper_023(slot, 1);
            slot_idx++;
        }
        entry_idx++;
        entry++;
    }
    return 0;
}

void Audio_UpdateHelper_023(void *obj_a, s32 val_b) {
    BgmSwapSlot *self = obj_a;
    self->flags = (self->flags & ~(1U << 29)) | (((u32)val_b & 1U) << 29);
}

f32 Audio_GetOrSetField_028(void *obj_a, void *obj_b) {
    BgmSwapSlot *self = obj_a;
    const f32 *src = obj_b;
    self->pos[0] = src[0];
    self->pos[1] = src[1];
    self->pos[2] = src[2];
    return src[2];
}

s32 Audio_ProcessStep_029(s32 val_a) {
    BgmSwapManager *self = bgm_unpack_ptr(val_a);
    s32 ready = 1;

    Render_ProcessStep_022(self->res_handle_data);
    if (Anim_GetOrSetField_013(self->res_handle_data) != 1) {
        ready = 0;
    }
    if (ready != 0) {
        self->state = 6;
        Render_ProcessStep_057(self->res_handle_data, 0);
        Render_UpdateHelper_014(self->res_handle_data);
        return Render_ProcessStep_079(self->res_handle_data, 1);
    }
    return 0;
}

void Audio_ProcessStep_030(void *obj_a) {
    BgmSwapManager *self = obj_a;
    if (self->state == 6) {
        if (self->link_obj_addr != 0) {
            Render_ProcessStep_017(bgm_unpack_ptr(self->link_obj_addr), bgm_pack_ptr(self->res_handle_data));
            self->link_obj_addr = 0;
        }
        self->state = 7;
    } else if (self->state == 7) {
        self->state = 8;
    } else {
        Audio_UpdateHelper_025(obj_a);
        Audio_UpdateHelper_024(obj_a);
        self->state = 0;
    }
}

void Audio_UpdateHelper_024(void *obj_a) {
    BgmSwapManager *self = obj_a;
    if (self->entries_addr != 0) {
        Boot_ProcessStep_009(self->entries_addr);
    }
    self->entries_addr = 0;
    self->count_4 = 0;
}

void Audio_UpdateHelper_025(void *obj_a) {
    BgmSwapManager *self = obj_a;
    if (self->link_obj_addr != 0) {
        Render_ProcessStep_017(bgm_unpack_ptr(self->link_obj_addr), bgm_pack_ptr(self->res_handle_data));
        self->link_obj_addr = 0;
    }
    Render_ProcessStep_021(self->res_handle_data, 0);
    Render_ProcessStep_022(self->res_handle_data);
    Render_ProcessStep_022(self->res_handle_data);
    self->count_0 = 0U;
}

s32 Audio_ProcessStep_031(s32 val_a, void *obj_b) {
    const BgmHudGlobalState *hud = bgm_unpack_ptr(val_a);
    BgmRectOverlay *overlay = obj_b;
    u8 *overlay_bytes = obj_b;
    void *ctx_ptr = overlay_bytes + g_RenderViewContext * 0xE0;
    BgmRectOverlayContext *ctx = ctx_ptr;
    u8 *disp_bytes;
    f32 y_offset = (f32)hud->view_y_offset;
    u32 i;
    f32 x_left;
    f32 x_right;
    f32 y_top;
    f32 y_bottom;
    u32 z_val = 0xFFFFFFFFU;

    for (i = 0U; i < 4U; i++) {
        ctx->verts[0].rgba[i] = bgm_float_to_u32(overlay->color[i]);
        ctx->verts[1].rgba[i] = bgm_float_to_u32(overlay->color[i]);
    }
    ctx->verts[3].rgba[0] = 0x5AU;
    ctx->verts[3].rgba[1] = 0x5AU;
    ctx->verts[3].rgba[2] = 0x46U;
    ctx->verts[3].rgba[3] = bgm_float_to_u32(overlay->color[3]);
    ctx->verts[2].rgba[0] = 0x5AU;
    ctx->verts[2].rgba[1] = 0x5AU;
    ctx->verts[2].rgba[2] = 0x46U;
    ctx->verts[2].rgba[3] = bgm_float_to_u32(overlay->color[3]);

    x_left = 32768.0f + overlay->pos_x;
    x_right = 32768.0f + (overlay->pos_x + overlay->half_w);
    y_top = y_offset + (overlay->pos_y - overlay->half_h);
    y_bottom = y_offset + (overlay->pos_y + overlay->half_h);

    ctx->verts[0].x = bgm_float_to_u16(x_left);
    ctx->verts[0].y = bgm_float_to_u16(y_top);
    ctx->verts[0].z = z_val;

    ctx->verts[1].x = bgm_float_to_u16(x_right);
    ctx->verts[1].y = bgm_float_to_u16(y_top);
    ctx->verts[1].z = z_val;

    ctx->verts[2].x = bgm_float_to_u16(x_left);
    ctx->verts[2].y = bgm_float_to_u16(y_bottom);
    ctx->verts[2].z = z_val;

    ctx->verts[3].x = bgm_float_to_u16(x_right);
    ctx->verts[3].y = bgm_float_to_u16(y_bottom);
    ctx->verts[3].z = z_val;

    disp_bytes = bgm_unpack_ptr(bgm_pack_ptr(g_DisplayBufferState));
    return Core_ProcessStep_076(
        bgm_pack_ptr(disp_bytes + (g_RenderViewContext << 12) + 0x130),
        bgm_pack_ptr(ctx),
        g_RenderViewContext
    );
}

static void bgm_set_frame_vert(BgmGsVertex *vert, f32 x, f32 y) {
    vert->x = bgm_float_to_u16(x);
    vert->y = bgm_float_to_u16(y);
    vert->z = 0xFFFFFFFFU;
}

s32 Audio_ProcessStep_032(s32 val_a, void *obj_b) {
    const BgmHudGlobalState *hud = bgm_unpack_ptr(val_a);
    BgmFrameOverlay *overlay = obj_b;
    u8 *overlay_bytes = obj_b;
    void *ctx_ptr = overlay_bytes + g_RenderViewContext * 0x320;
    BgmFrameQuadContext *ctx = ctx_ptr;
    u8 *disp_bytes;
    f32 y_off = (f32)hud->view_y_offset;
    f32 x_left = 32768.0f + (overlay->center_x - overlay->extent_x);
    f32 x_right = 32768.0f + (overlay->center_x + overlay->extent_x);
    f32 y_top = y_off + (overlay->center_y - overlay->extent_y);
    f32 y_bottom = y_off + (overlay->center_y + overlay->extent_y);
    f32 half_t = overlay->thickness * 0.5f;
    s32 q;
    u32 c;

    for (q = 0; q < 4; q++) {
        s32 base_v = q * 4;
        for (c = 0U; c < 4U; c++) {
            u32 rgba_val = bgm_float_to_u32(overlay->color[c]);
            ctx->verts[base_v + 0].rgba[c] = rgba_val;
            ctx->verts[base_v + 1].rgba[c] = rgba_val;
            ctx->verts[base_v + 3].rgba[c] = rgba_val;
            ctx->verts[base_v + 2].rgba[c] = rgba_val;
        }
    }

    bgm_set_frame_vert(&ctx->verts[0], x_left, y_bottom);
    bgm_set_frame_vert(&ctx->verts[1], x_left + overlay->thickness, y_bottom);
    bgm_set_frame_vert(&ctx->verts[2], x_left, y_top);
    bgm_set_frame_vert(&ctx->verts[3], x_left + overlay->thickness, y_top);

    bgm_set_frame_vert(&ctx->verts[4], x_right, y_bottom);
    bgm_set_frame_vert(&ctx->verts[5], x_right - overlay->thickness, y_bottom);
    bgm_set_frame_vert(&ctx->verts[6], x_right, y_top);
    bgm_set_frame_vert(&ctx->verts[7], x_right - overlay->thickness, y_top);

    bgm_set_frame_vert(&ctx->verts[8], x_left, y_top);
    bgm_set_frame_vert(&ctx->verts[9], x_left, y_top + half_t);
    bgm_set_frame_vert(&ctx->verts[10], x_right, y_top);
    bgm_set_frame_vert(&ctx->verts[11], x_right, y_top + half_t);

    bgm_set_frame_vert(&ctx->verts[12], x_left, y_bottom);
    bgm_set_frame_vert(&ctx->verts[13], x_left, y_bottom - half_t);
    bgm_set_frame_vert(&ctx->verts[14], x_right, y_bottom);
    bgm_set_frame_vert(&ctx->verts[15], x_right, y_bottom - half_t);

    disp_bytes = bgm_unpack_ptr(bgm_pack_ptr(g_DisplayBufferState));
    return Core_ProcessStep_076(
        bgm_pack_ptr(disp_bytes + (g_RenderViewContext << 12) + 0x130),
        bgm_pack_ptr(ctx),
        g_RenderViewContext
    );
}

s32 Audio_ProcessStep_033(s32 val_a, s32 val_b) {
    const BgmHudGlobalState *hud = bgm_unpack_ptr(val_a);
    s32 d0;
    s32 d1;
    s32 d2;
    s32 d3;
    s32 d4;
    s32 d5;

    if (val_b < 0) {
        bgm_set_timecode_digit(val_a, 0xC, 0x2530);
        bgm_set_timecode_digit(val_a, 0xC, 0x2740);
        bgm_set_timecode_digit(val_a, 0xA, 0x2950);
        bgm_set_timecode_digit(val_a, 0xC, 0x2B60);
        bgm_set_timecode_digit(val_a, 0xC, 0x2D70);
        bgm_set_timecode_digit(val_a, 0xA, 0x2F80);
        bgm_set_timecode_digit(val_a, 0xC, 0x3190);
        bgm_set_timecode_digit(val_a, 0xC, 0x33A0);
        return 0;
    }

    if (hud->is_ntsc != 0U) {
        s32 minutes = val_b / 3600;
        s32 rem_frames = val_b - (minutes * 3600);
        s32 seconds = rem_frames / 60;
        s32 frames = val_b - (minutes * 3600 + seconds * 60);
        d0 = minutes / 10;
        d1 = minutes % 10;
        d2 = seconds / 10;
        d3 = seconds % 10;
        d4 = frames / 10;
        d5 = frames % 10;
    } else {
        s32 minutes = val_b / 3000;
        s32 rem_frames = val_b - (minutes * 3000);
        s32 seconds = rem_frames / 50;
        s32 frames = val_b - (minutes * 3000 + seconds * 50);
        d0 = minutes / 10;
        d1 = minutes % 10;
        d2 = seconds / 10;
        d3 = seconds % 10;
        d4 = frames / 10;
        d5 = frames % 10;
    }

    bgm_set_timecode_digit(val_a, d0, 0x2530);
    bgm_set_timecode_digit(val_a, d1, 0x2740);
    bgm_set_timecode_digit(val_a, 0xA, 0x2950);
    bgm_set_timecode_digit(val_a, d2, 0x2B60);
    bgm_set_timecode_digit(val_a, d3, 0x2D70);
    bgm_set_timecode_digit(val_a, 0xA, 0x2F80);
    bgm_set_timecode_digit(val_a, d4, 0x3190);
    bgm_set_timecode_digit(val_a, d5, 0x33A0);
    return 0;
}

f32 Audio_ProcessStep_034(s32 val_a, s32 val_b, void *obj_c) {
    BgmTimecodeCharQuad *quad = obj_c;
    s32 row = (val_b >= 0) ? (val_b >> 3) : ((val_b + 7) >> 3);
    s32 col = val_b - (row << 3);
    f32 cell = 0.125f;
    f32 u0 = cell * (f32)col;
    f32 v0 = cell * (f32)row;
    f32 u1 = cell + u0;
    f32 v1 = cell + v0;

    (void)val_a;
    quad->verts[0].s = u0;
    quad->verts[0].t = v0;
    quad->verts[0].q = 1.0f;

    quad->verts[1].s = u1;
    quad->verts[1].t = v0;
    quad->verts[1].q = 1.0f;

    quad->verts[2].s = u0;
    quad->verts[2].t = v1;
    quad->verts[2].q = 1.0f;

    quad->verts[3].s = u1;
    quad->verts[3].t = v1;
    quad->verts[3].q = 1.0f;
    return v1;
}

f32 Audio_ProcessStep_035(s32 val_a, s32 val_b, void *obj_c) {
    BgmTimecodeCharQuad *quad = obj_c;
    (void)val_a;

    if (val_b == -1) {
        s32 i;
        for (i = 0; i < 4; i++) {
            quad->verts[i].s = 0.0f;
            quad->verts[i].t = 0.0f;
            quad->verts[i].q = 1.0f;
        }
        return 0.0f;
    } else {
        f32 cell = 0.125f;
        f32 u0 = cell * (f32)val_b;
        f32 u1 = cell + u0;

        quad->verts[0].s = u0;
        quad->verts[0].t = 0.0f;
        quad->verts[0].q = 1.0f;

        quad->verts[1].s = u1;
        quad->verts[1].t = 0.0f;
        quad->verts[1].q = 1.0f;

        quad->verts[2].s = u0;
        quad->verts[2].t = 1.0f;
        quad->verts[2].q = 1.0f;

        quad->verts[3].s = u1;
        quad->verts[3].t = 1.0f;
        quad->verts[3].q = 1.0f;
        return u1;
    }
}
