/* GS HUD ring state machine and trigonometric triangle sprite packet builders. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "render/gs_setup_c.h"
#include "sdk/ee_sdk.h"
#include "game_protos.h"

static void *gs_c_unpack_ptr(s32 addr_val) {
    uintptr_t raw = (uintptr_t)(u32)addr_val;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static s32 gs_c_pack_ptr(void *ptr) {
    uintptr_t raw = 0;

    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)(u32)raw;
}

static u32 gs_c_f32_to_u32(f32 val) {
    if (val >= GS_SETUP_C_F32_U32_MAX_BOUND) {
        return GS_SETUP_C_GS_MAX_Z;
    }
    if (val >= GS_SETUP_C_F32_SIGN_BOUND) {
        return (u32)(s32)(val - GS_SETUP_C_F32_SIGN_BOUND) | GS_SETUP_C_U32_MSB_BIT;
    }
    return (u32)(s32)val;
}

static void gs_c_set_tile_rgba(MichGsRingTile *tile, u32 r, u32 g, u32 b, u32 a) {
    static const s32 k_VertexOrder[4] = { 0, 1, 3, 2 };
    s32 idx;

    for (idx = 0; idx < 4; idx++) {
        MichGsRingVertex *vert = &tile->verts[k_VertexOrder[idx]];

        vert->rgba[0] = r;
        vert->rgba[1] = g;
        vert->rgba[2] = b;
        vert->rgba[3] = a;
    }
}

static void gs_c_set_tile_uv(MichGsRingTile *tile, f32 u0, f32 v0, f32 u1, f32 v1, f32 u2, f32 v2, f32 u3, f32 v3) {
    tile->verts[0].s = u0;
    tile->verts[0].t = v0;
    tile->verts[0].q = 1.0f;

    tile->verts[1].s = u1;
    tile->verts[1].t = v1;
    tile->verts[1].q = 1.0f;

    tile->verts[2].s = u2;
    tile->verts[2].t = v2;
    tile->verts[2].q = 1.0f;

    tile->verts[3].s = u3;
    tile->verts[3].t = v3;
    tile->verts[3].q = 1.0f;
}

static void gs_c_set_ring_prim(MichGsHudSceneState *scene, u64 prim_bits) {
    u64 shifted = prim_bits << GS_SETUP_C_GIF_PRIM_SHIFT;

    scene->ring_ctx[0].giftag_10 = (scene->ring_ctx[0].giftag_10 & GS_SETUP_C_GIF_PRIM_MASK) | shifted;
    scene->ring_ctx[1].giftag_10 = (scene->ring_ctx[1].giftag_10 & GS_SETUP_C_GIF_PRIM_MASK) | shifted;
}

static void gs_c_submit_ring(MichGsHudSceneState *scene, void *field_ptr) {
    void *disp_raw = g_DisplayBufferState;
    MichGsDisplayBufferList *disp_list = disp_raw;

    Core_ProcessStep_076(
        gs_c_pack_ptr(disp_list->entries[g_RenderViewContext].queue_130),
        gs_c_pack_ptr(&scene->ring_ctx[g_RenderViewContext]),
        g_RenderViewContext
    );
    Render_GetOrSetField_012(gs_c_pack_ptr(field_ptr));
}

static void gs_c_write_tri_vertex(
    MichGsHudSceneState *scene,
    MichGsTriSprite *tri,
    f32 angle_rad,
    u16 *out_x,
    u16 *out_y,
    u32 *out_z
) {
    f32 sin_val = sinf(angle_rad);
    f32 cos_val = cosf(angle_rad);
    f32 vx = GS_SETUP_C_COORD_CENTER + tri->center_x + (tri->radius_x * sin_val);
    f32 vy = (f32)scene->viewport_y_a910 + tri->center_y + (tri->radius_y * cos_val);

    *out_x = (u16)gs_c_f32_to_u32(vx);
    *out_y = (u16)gs_c_f32_to_u32(vy);
    *out_z = GS_SETUP_C_GS_MAX_Z;
}

s32 Render_UpdateStateMachine_003(s32 val_a) {
    MichGsHudSceneState *scene = gs_c_unpack_ptr(val_a);
    MichGsRingContext *ctx = &scene->ring_ctx[g_RenderViewContext];
    s32 i;

    if (scene->mode_a854 == 3) {
        if (g_RenderGpState_008 < 0x21) {
            g_RenderGpState_008 += 1;
        }
    } else {
        g_RenderGpState_008 = 0;
    }

    switch (scene->mode_a854) {
        case 0:
            for (i = 0; i < GS_SETUP_C_TILE_COUNT; i++) {
                f32 uv_span;
                f32 u0;
                f32 u1;

                gs_c_set_tile_rgba(&ctx->tiles[i], 0xFFU, 0xFFU, 0xFFU, scene->alpha_a868);
                if (g_ActorBuffer_001 == 0) {
                    g_RenderGpState_009 += 0.01f;
                    if (g_RenderGpState_009 > 1.0f) {
                        g_RenderGpState_009 = 0.0f;
                    }
                }
                uv_span = (200.0f + (200.0f - scene->radius_a838)) / 1000.0f;
                u0 = g_RenderGpState_009;
                u1 = u0 + uv_span;
                gs_c_set_tile_uv(&ctx->tiles[i], u0, u0, u1, u0, u0, u1, u1, u1);
                gs_c_set_ring_prim(scene, GS_SETUP_C_PRIM_MODE_DEFAULT);
            }
            gs_c_submit_ring(scene, scene->sub_9df0);
            break;

        case 1:
            for (i = 0; i < GS_SETUP_C_TILE_COUNT; i++) {
                f32 u0;
                f32 u1;

                gs_c_set_tile_rgba(&ctx->tiles[i], 0x80U, 0x80U, 0x80U, 0x0CU);
                g_RenderGpState_010 += 0.01f;
                if (g_RenderGpState_010 > 1.0f) {
                    g_RenderGpState_010 = 0.0f;
                }
                u0 = g_RenderGpState_010;
                u1 = u0 + 2.0f;
                switch (scene->dir_a8da) {
                    case 0:
                        gs_c_set_tile_uv(&ctx->tiles[i], u0, u0, u1, u0, u0, u1, u1, u1);
                        break;
                    case 1:
                        gs_c_set_tile_uv(&ctx->tiles[i], u1, u0, u0, u1, u1, u1, u0, u0);
                        break;
                    case 2:
                        gs_c_set_tile_uv(&ctx->tiles[i], u0, u1, u1, u1, u0, u0, u1, u0);
                        break;
                    case 3:
                        gs_c_set_tile_uv(&ctx->tiles[i], u1, u1, u0, u0, u1, u0, u0, u1);
                        break;
                    default:
                        break;
                }
                gs_c_set_ring_prim(scene, GS_SETUP_C_PRIM_MODE_SCAN);
            }
            gs_c_submit_ring(scene, scene->sub_9d70);
            break;

        case 2:
            for (i = 0; i < GS_SETUP_C_TILE_COUNT; i++) {
                f32 uv_span;
                f32 u0;
                f32 u1;

                gs_c_set_tile_rgba(&ctx->tiles[i], 0U, 0xFFU, 0U, 0x0EU);
                g_RenderGpState_011 += 0.01f;
                if (g_RenderGpState_011 > 1.0f) {
                    g_RenderGpState_011 = 0.0f;
                }
                uv_span = (1.0f + (1.0f - scene->radius_a838)) / 2.0f;
                u0 = g_RenderGpState_011;
                u1 = u0 + uv_span;
                gs_c_set_tile_uv(&ctx->tiles[i], u0, u0, u1, u0, u0, u1, u1, u1);
                gs_c_set_ring_prim(scene, GS_SETUP_C_PRIM_MODE_SCAN);
            }
            gs_c_submit_ring(scene, scene->sub_9d70);
            break;

        case 3:
            for (i = 0; i < GS_SETUP_C_TILE_COUNT; i++) {
                f32 uv_span;
                f32 u0;
                f32 u1;

                gs_c_set_tile_rgba(&ctx->tiles[i], 0xFFU, 0U, 0U, (u32)g_RenderGpState_008);
                if (g_ActorBuffer_001 == 0) {
                    g_RenderGpState_012 += 0.01f;
                    if (g_RenderGpState_012 > 1.0f) {
                        g_RenderGpState_012 = 0.0f;
                    }
                }
                uv_span = (200.0f + (200.0f - scene->radius_a838)) / 1000.0f;
                u0 = g_RenderGpState_012;
                u1 = u0 + uv_span;
                gs_c_set_tile_uv(&ctx->tiles[i], u0, u0, u1, u0, u0, u1, u1, u1);
            }
            gs_c_set_ring_prim(scene, GS_SETUP_C_PRIM_MODE_ALERT);
            gs_c_submit_ring(scene, scene->sub_9df0);
            break;

        default:
            for (i = 0; i < GS_SETUP_C_TILE_COUNT; i++) {
                gs_c_set_tile_rgba(&ctx->tiles[i], 0U, 0U, 0U, 0x80U);
            }
            gs_c_set_ring_prim(scene, GS_SETUP_C_PRIM_MODE_DEFAULT);
            gs_c_submit_ring(scene, scene->sub_9df0);
            break;
    }

    return 0;
}

s32 Render_TrigCalc_001(s32 val_a, void *obj_b) {
    MichGsHudSceneState *scene = gs_c_unpack_ptr(val_a);
    MichGsTriSprite *tri = obj_b;
    MichGsTriContext *ctx = &tri->contexts[g_RenderViewContext];
    void *disp_raw = g_DisplayBufferState;
    MichGsDisplayBufferList *disp_list = disp_raw;
    s32 i;

    for (i = 0; i < 4; i++) {
        u32 color_val = gs_c_f32_to_u32(tri->color[i]);
        ctx->v0_rgba[i] = color_val;
        ctx->v1_rgba[i] = color_val;
        ctx->v2_rgba[i] = color_val;
    }

    gs_c_write_tri_vertex(scene, tri, 0.0f, &ctx->v0_x, &ctx->v0_y, &ctx->v0_z);
    gs_c_write_tri_vertex(scene, tri, GS_SETUP_C_TWO_PI_OVER_3, &ctx->v1_x, &ctx->v1_y, &ctx->v1_z);
    gs_c_write_tri_vertex(scene, tri, GS_SETUP_C_FOUR_PI_OVER_3, &ctx->v2_x, &ctx->v2_y, &ctx->v2_z);

    return Core_ProcessStep_076(
        gs_c_pack_ptr(disp_list->entries[g_RenderViewContext].queue_130),
        gs_c_pack_ptr(ctx),
        g_RenderViewContext
    );
}

s32 Render_TrigCalc_002(s32 val_a, void *obj_b, s32 val_c) {
    MichGsHudSceneState *scene = gs_c_unpack_ptr(val_a);
    MichGsTriSprite *tri = obj_b;
    MichGsTriContext *ctx = &tri->contexts[g_RenderViewContext];
    void *disp_raw = g_DisplayBufferState;
    MichGsDisplayBufferList *disp_list = disp_raw;
    s32 deg1 = val_c + 120;
    s32 deg2 = val_c + 240;
    s32 i;

    for (i = 0; i < 4; i++) {
        u32 color_val = gs_c_f32_to_u32(tri->color[i]);
        ctx->v0_rgba[i] = color_val;
        ctx->v1_rgba[i] = color_val;
        ctx->v2_rgba[i] = color_val;
    }

    gs_c_write_tri_vertex(scene, tri, (f32)val_c * GS_SETUP_C_DEG_TO_RAD, &ctx->v0_x, &ctx->v0_y, &ctx->v0_z);

    if (deg1 >= 361) {
        deg1 -= 360;
    }
    gs_c_write_tri_vertex(scene, tri, (f32)deg1 * GS_SETUP_C_DEG_TO_RAD, &ctx->v1_x, &ctx->v1_y, &ctx->v1_z);

    if (deg2 >= 361) {
        deg2 -= 360;
    }
    gs_c_write_tri_vertex(scene, tri, (f32)deg2 * GS_SETUP_C_DEG_TO_RAD, &ctx->v2_x, &ctx->v2_y, &ctx->v2_z);

    return Core_ProcessStep_076(
        gs_c_pack_ptr(disp_list->entries[g_RenderViewContext].queue_130),
        gs_c_pack_ptr(ctx),
        g_RenderViewContext
    );
}
