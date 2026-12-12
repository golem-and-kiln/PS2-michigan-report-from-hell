/* GS primitive packet builder and display-list submission for 2D/3D actor overlays. */
#include <string.h>

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "sdk/ee_sdk.h"
#include "game_protos.h"
#include "actor/collision_step_c.h"

static void *actor_colc_decode_ptr(s32 addr) {
    u64 wide = (u64)(u32)addr;
    void *ptr = NULL;
    memcpy(&ptr, &wide, sizeof(ptr));
    return ptr;
}

static s32 actor_colc_encode_ptr(const void *ptr) {
    u32 raw = 0;
    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)raw;
}

static void actor_colc_write_rgbaq(u8 *pkt, u32 off, const u8 rgba[4]) {
    u32 packed_rgba = ((u32)rgba[0]) |
                      (((u32)rgba[1]) << 8) |
                      (((u32)rgba[2]) << 16) |
                      (((u32)rgba[3]) << 24);
    u32 q_bits = ACTOR_GS_Q_ONE_BITS;
    memcpy(pkt + off, &packed_rgba, sizeof(packed_rgba));
    memcpy(pkt + off + 4U, &q_bits, sizeof(q_bits));
}

static void actor_colc_write_xyz2(u8 *pkt, u32 off, s32 x, s32 y, u32 z) {
    u64 xyz = ((u64)(u16)x) | (((u64)(u16)y) << 16) | (((u64)z) << 32);
    memcpy(pkt + off, &xyz, sizeof(xyz));
}

static void actor_colc_write_uv(u8 *pkt, u32 off, s32 u, s32 v) {
    u64 val = 0;
    u64 u_bits = (u64)(((u32)u << 4) & ACTOR_GS_UV_COORD_MASK);
    u64 v_bits = (u64)(((u32)v << 4) & ACTOR_GS_UV_COORD_MASK);
    memcpy(&val, pkt + off, sizeof(val));
    val = (val & ACTOR_GS_UV_CLEAR_U) | u_bits;
    val = (val & ACTOR_GS_UV_CLEAR_V) | (v_bits << 16);
    memcpy(pkt + off, &val, sizeof(val));
}

static void actor_colc_compute_scaled_bounds(MichGsPrimSubmit *self) {
    s32 half_w = (((self->width >> 1) << 4) * self->scale_pct) / 100;
    s32 half_h = (((self->height >> 2) << 4) * self->scale_pct) / 100;

    self->verts[0].x = self->center_x - half_w;
    self->verts[1].x = self->center_x + half_w;
    self->verts[0].y = self->center_y - half_h;
    self->verts[2].y = self->center_y + half_h;

    self->verts[2].x = self->verts[0].x;
    self->verts[3].x = self->verts[1].x;
    self->verts[1].y = self->verts[0].y;
    self->verts[3].y = self->verts[2].y;
}

static void actor_colc_emit_flat_compact(MichGsPrimSubmit *self, u8 *pkt, s32 count, s32 use_v3) {
    s32 i;
    actor_colc_write_rgbaq(pkt, 0x28U, self->colors[0]);
    if (use_v3) {
        actor_colc_write_xyz2(pkt, 0x30U, self->verts[0].x, self->verts[0].y, self->depth_z);
        actor_colc_write_xyz2(pkt, 0x38U, self->verts[3].x, self->verts[3].y, self->depth_z);
    } else {
        for (i = 0; i < count; i++) {
            actor_colc_write_xyz2(pkt, 0x30U + (u32)i * 8U,
                                  self->verts[i].x, self->verts[i].y, self->depth_z);
        }
    }
}

static void actor_colc_emit_gouraud_compact(MichGsPrimSubmit *self, u8 *pkt, s32 count) {
    s32 i;
    for (i = 0; i < count; i++) {
        actor_colc_write_rgbaq(pkt, 0x28U + (u32)i * 0x10U, self->colors[i]);
    }
    for (i = 0; i < count; i++) {
        actor_colc_write_xyz2(pkt, 0x30U + (u32)i * 0x10U,
                              self->verts[i].x, self->verts[i].y, self->depth_z);
    }
}

static void actor_colc_emit_flat_strided(MichGsPrimSubmit *self, u8 *pkt, s32 count) {
    u32 rgba_off = 0x38U + (u32)(count - 1) * 0x18U;
    s32 i;
    actor_colc_write_rgbaq(pkt, rgba_off, self->colors[0]);
    for (i = 0; i < count; i++) {
        actor_colc_write_xyz2(pkt, 0x40U + (u32)i * 0x18U,
                              self->verts[i].x, self->verts[i].y, self->depth_z);
    }
}

static void actor_colc_emit_gouraud_strided(MichGsPrimSubmit *self, u8 *pkt, s32 count) {
    s32 i;
    for (i = 0; i < count; i++) {
        actor_colc_write_rgbaq(pkt, 0x38U + (u32)i * 0x18U, self->colors[i]);
    }
    for (i = 0; i < count; i++) {
        actor_colc_write_xyz2(pkt, 0x40U + (u32)i * 0x18U,
                              self->verts[i].x, self->verts[i].y, self->depth_z);
    }
}

static void actor_colc_emit_textured_flat(MichGsPrimSubmit *self, u8 *pkt, s32 count) {
    s32 i;
    actor_colc_write_rgbaq(pkt, 0xB0U, self->colors[0]);
    if (count == 4) {
        actor_colc_write_rgbaq(pkt, 0xC8U, self->colors[0]);
    }
    for (i = 0; i < count; i++) {
        actor_colc_write_xyz2(pkt, 0x88U + (u32)i * 0x18U,
                              self->verts[i].x, self->verts[i].y, self->depth_z);
    }
    for (i = 0; i < count; i++) {
        actor_colc_write_uv(pkt, 0x78U + (u32)i * 0x18U,
                            self->uvs[i].u, self->uvs[i].v);
    }
}

static void actor_colc_emit_textured_gouraud(MichGsPrimSubmit *self, u8 *pkt, s32 count) {
    s32 i;
    for (i = 0; i < count; i++) {
        actor_colc_write_rgbaq(pkt, 0x78U + (u32)i * 0x18U, self->colors[i]);
    }
    for (i = 0; i < count; i++) {
        actor_colc_write_xyz2(pkt, 0x88U + (u32)i * 0x18U,
                              self->verts[i].x, self->verts[i].y, self->depth_z);
    }
    for (i = 0; i < count; i++) {
        actor_colc_write_uv(pkt, 0x80U + (u32)i * 0x18U,
                            self->uvs[i].u, self->uvs[i].v);
    }
}

static void actor_colc_emit_textured_sprite(MichGsPrimSubmit *self, u8 *pkt) {
    actor_colc_write_rgbaq(pkt, 0x78U, self->colors[0]);
    actor_colc_write_xyz2(pkt, 0x88U, self->verts[0].x, self->verts[0].y, self->depth_z);
    actor_colc_write_xyz2(pkt, 0x98U, self->verts[3].x, self->verts[3].y, self->depth_z);
    actor_colc_write_uv(pkt, 0x80U, self->uvs[0].u, self->uvs[0].v);
    actor_colc_write_uv(pkt, 0x90U, self->uvs[3].u, self->uvs[3].v);
}

s32 Actor_UpdateStateMachine_002(void *obj_a) {
    MichGsPrimSubmit *self = obj_a;
    s32 ctx_idx;
    u8 *pkt;
    void *disp_raw = g_DisplayBufferState;
    u8 *disp_bytes = disp_raw;
    s32 disp_addr;

    if ((self->flags & ACTOR_GS_FLAG_AUTO_SIZE) != 0U) {
        actor_colc_compute_scaled_bounds(self);
    }

    ctx_idx = g_RenderViewContext;
    if (self->prim_mode < ACTOR_GS_PRIM_MODE_MAX) {
        pkt = actor_colc_decode_ptr((s32)self->pkt_addr[ctx_idx]);
        switch (self->prim_mode) {
        case 0:
            actor_colc_emit_flat_compact(self, pkt, 1, 0);
            break;
        case 1:
            actor_colc_emit_flat_compact(self, pkt, 2, 0);
            break;
        case 2:
        case 7:
            actor_colc_emit_flat_compact(self, pkt, 3, 0);
            break;
        case 3:
        case 8:
            actor_colc_emit_flat_compact(self, pkt, 4, 0);
            break;
        case 4:
            actor_colc_emit_gouraud_compact(self, pkt, 2);
            break;
        case 5:
        case 9:
            actor_colc_emit_gouraud_compact(self, pkt, 3);
            break;
        case 6:
        case 10:
            actor_colc_emit_gouraud_compact(self, pkt, 4);
            break;
        case 11:
            actor_colc_emit_flat_compact(self, pkt, 2, 1);
            break;
        case 12:
            actor_colc_emit_flat_strided(self, pkt, 2);
            break;
        case 13:
            actor_colc_emit_flat_strided(self, pkt, 3);
            break;
        case 14:
            actor_colc_emit_flat_strided(self, pkt, 4);
            break;
        case 15:
            actor_colc_emit_gouraud_strided(self, pkt, 2);
            break;
        case 16:
            actor_colc_emit_gouraud_strided(self, pkt, 3);
            break;
        case 17:
            actor_colc_emit_gouraud_strided(self, pkt, 4);
            break;
        case 18:
            actor_colc_emit_textured_flat(self, pkt, 3);
            break;
        case 19:
            actor_colc_emit_textured_flat(self, pkt, 4);
            break;
        case 20:
            actor_colc_emit_textured_gouraud(self, pkt, 3);
            break;
        case 21:
            actor_colc_emit_textured_gouraud(self, pkt, 4);
            break;
        case 22:
            actor_colc_emit_textured_sprite(self, pkt);
            break;
        default:
            break;
        }
    }

    ctx_idx = g_RenderViewContext;
    disp_addr = actor_colc_encode_ptr(disp_bytes + (ctx_idx << 12) + (self->disp_slot << 4));
    Core_ProcessStep_076(disp_addr, (s32)self->pkt_addr[ctx_idx], 0);

    if (self->has_alt_pkt != 0) {
        ctx_idx = g_RenderViewContext;
        disp_addr = actor_colc_encode_ptr(disp_bytes + (ctx_idx << 12) + (self->disp_slot << 4));
        Core_ProcessStep_077(disp_addr, actor_colc_encode_ptr(self->alt_pkt[ctx_idx]), 0);
    }

    return 0;
}
