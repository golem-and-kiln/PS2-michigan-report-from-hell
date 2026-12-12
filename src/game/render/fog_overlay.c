/* Fog overlay triangle and quad GS packet builders using VU0 matrix transforms. */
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
#include "render/fog_overlay.h"

static void *fog_unpack_addr(s32 addr) {
    uintptr_t raw = (uintptr_t)(u32)addr;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static s32 fog_pack_addr(void *ptr) {
    uintptr_t raw = 0;

    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)(u32)raw;
}

static u32 fog_float_to_u32(f32 val) {
    if (val >= 2147483648.0f) {
        return (u32)(s32)(val - 2147483648.0f) | FOG_U32_SIGN_BIT;
    }
    return (u32)(s32)val;
}

static f32 fog_eval_depth_factor(f32 z, f32 fog_scale, f32 fog_bias) {
    if (z <= g_RenderBuffer_002[0]) {
        return 255.0f;
    }
    if (z < g_RenderBuffer_003[0]) {
        return (z * fog_scale) + fog_bias;
    }
    return 0.0f;
}

static void fog_write_vert_colors(MichFogVertex *vtx, const MichFogMaterial *mat) {
    vtx->r = fog_float_to_u32(mat->color_r);
    vtx->g = fog_float_to_u32(mat->color_g);
    vtx->b = fog_float_to_u32(mat->color_b);
    vtx->a = fog_float_to_u32(mat->color_a);
}

static void fog_write_quad_vertex(
    MichFogVertex *vtx,
    const MichVec4 *pos,
    f32 s_coord,
    f32 t_coord,
    f32 fog_val
) {
    f32 inv_w = 1.0f / pos->w;
    f32 xy_scale = 16.0f * inv_w;
    u32 z_fixed = fog_float_to_u32(pos->z * inv_w);
    u32 fog_byte = fog_float_to_u32(fog_val) & 0xFFU;

    vtx->q = inv_w;
    vtx->s = s_coord;
    vtx->t = t_coord;
    vtx->x = (u16)(fog_float_to_u32(pos->x * xy_scale) & 0xFFFFU);
    vtx->y = (u16)(fog_float_to_u32(pos->y * xy_scale) & 0xFFFFU);
    vtx->z_packed = (vtx->z_packed & FOG_Z_PRESERVE_MASK) | ((z_fixed & FOG_Z_VALUE_MASK) << 4);
    vtx->fog_adc = (vtx->fog_adc & ~FOG_VAL_FIELD_MASK) | (fog_byte << 4);
}

s32 Render_Vu0Transform_004(void *obj_a) {
    MichFogDrawObj *self = obj_a;
    MichFogIndexData *idx_data = fog_unpack_addr(self->index_data_addr);
    MichFogMaterial *mat = fog_unpack_addr(self->mat_addr);
    s32 tri_count = idx_data->count;
    s32 pkt_addr = (s32)g_CoreGpState_007;
    MichFogTriPacket *tri_pkt = fog_unpack_addr(pkt_addr + 0x20);
    u8 *items = fog_unpack_addr(idx_data->items_addr);
    MichMat44 view_mat;
    s32 i;

    g_CoreGpState_007 = (u32)(pkt_addr + 0x20 + (tri_count * 0x90));
    g_CoreBuffer_002 += (tri_count * 0x90) + 0x20;

    if (((mat->flags >> FOG_MAT_FLAG_SHIFT) & 1U) != 0U) {
        Audio_ProcessStep_045(fog_unpack_addr(pkt_addr), 3, tri_count, 0, 0, 0, 0);
    } else {
        Audio_ProcessStep_048(fog_unpack_addr(pkt_addr), 3, tri_count, 0, 0, 0, 0);
    }

    MichMat44_SetIdentity(&view_mat);
    MichMat44_SetIdentity(fog_unpack_addr(g_RenderMatrixDepth));
    Core_Vu0Transform_004(fog_pack_addr(&view_mat));

    for (i = 0; i < tri_count; i++) {
        MichVec4 verts[3];
        s32 v;

        Core_ProcessStep_035(verts, items + (i * FOG_ITEM_STRIDE), 5.0f);
        for (v = 0; v < 3; v++) {
            sceVu0ApplyMatrix(&verts[v], &view_mat, &verts[v]);
        }

        for (v = 0; v < 3; v++) {
            fog_write_vert_colors(&tri_pkt->verts[v], mat);
        }

        for (v = 0; v < 3; v++) {
            f32 inv_w = 1.0f / verts[v].w;
            f32 xy_scale = 16.0f * inv_w;

            tri_pkt->verts[v].fog_adc &= FOG_ADC_CLEAR_MASK;
            tri_pkt->verts[v].q = inv_w;
            tri_pkt->verts[v].s = 0.0f;
            tri_pkt->verts[v].t = 0.0f;
            tri_pkt->verts[v].x = (u16)(fog_float_to_u32(verts[v].x * xy_scale) & 0xFFFFU);
            tri_pkt->verts[v].y = (u16)(fog_float_to_u32(verts[v].y * xy_scale) & 0xFFFFU);
            tri_pkt->verts[v].z_packed = fog_float_to_u32(verts[v].z * inv_w);
        }

        tri_pkt++;
    }

    return Core_ProcessStep_076(
        fog_pack_addr(&g_DisplayBufferState[g_RenderViewContext << 10]),
        pkt_addr,
        0
    );
}

s32 Render_Vu0Transform_005(void *obj_a) {
    MichFogDrawObj *self = obj_a;
    MichFogIndexData *idx_data = fog_unpack_addr(self->index_data_addr);
    MichFogMaterial *mat = fog_unpack_addr(self->mat_addr);
    s32 quad_count = idx_data->count;
    s32 next_buf = g_CoreBuffer_002 + 0x20 + (quad_count * 0xC0);
    s32 check_addr = next_buf;
    s32 pkt_addr;
    MichFogQuadPacket *quad_pkt;
    u8 *items;
    MichMat44 view_mat;
    MichMat44 mvp_mat;
    MichVec4 center_in;
    MichVec4 center_clip;
    f32 cx;
    f32 cy;
    f32 cz;
    f32 fog_scale;
    f32 fog_bias;
    s32 i;

    if (((mat->flags >> FOG_MAT_FLAG_SHIFT) & 1U) != 0U) {
        check_addr += 0x30;
    }
    if (check_addr >= g_RenderGpState_007) {
        return 0;
    }

    g_CoreBuffer_002 = next_buf;
    Core_GetOrSetField_037();
    Core_UpdateHelper_047();

    pkt_addr = (s32)g_CoreGpState_007;
    quad_pkt = fog_unpack_addr(pkt_addr + 0x20);
    g_CoreGpState_007 = (u32)(pkt_addr + 0x20 + (quad_count * 0xC0));

    if (((mat->flags >> FOG_MAT_FLAG_SHIFT) & 1U) != 0U) {
        Core_ProcessStep_032(fog_unpack_addr(pkt_addr), 4, quad_count, 0, 0, 0, 0);
    } else {
        Core_ProcessStep_033(fog_unpack_addr(pkt_addr), 4, quad_count, 0, 0, 0, 0);
    }

    MichMat44_SetIdentity(fog_unpack_addr(g_RenderMatrixDepth));
    Core_Vu0Transform_012(self->pos_x, self->pos_y, self->pos_z);
    Core_UpdateHelper_049(self->rot_x, self->rot_y, self->rot_z);
    Core_Vu0Transform_007(fog_pack_addr(&view_mat));

    center_in.x = 0.0f;
    center_in.y = 0.0f;
    center_in.z = 0.0f;
    center_in.w = 1.0f;
    sceVu0ApplyMatrix(&center_clip, &view_mat, &center_in);
    cx = center_clip.x / center_clip.w;
    cy = center_clip.y / center_clip.w;
    cz = center_clip.z / center_clip.w;
    if (cx >= 1.0f || cx <= -1.0f ||
        cy >= 1.0f || cy <= -1.0f ||
        cz >= 1.0f || cz <= -1.0f) {
        Core_UpdateHelper_048();
        Core_GetOrSetField_038();
        return 0;
    }

    Core_Vu0Transform_004(fog_pack_addr(&view_mat));
    /* TODO: game_protos.h declares Core_Vu0Transform_003(void), omitting &mvp_mat ($a0). */
    memset(&mvp_mat, 0, sizeof(mvp_mat));
    Core_Vu0Transform_003();

    fog_scale = 255.0f / (g_RenderBuffer_002[0] - g_RenderBuffer_003[0]);
    fog_bias = (255.0f * g_RenderBuffer_003[0]) / (g_RenderBuffer_003[0] - g_RenderBuffer_002[0]);

    items = fog_unpack_addr(idx_data->items_addr);
    for (i = 0; i < quad_count; i++) {
        MichVec4 verts[4];
        MichVec4 clips[4];
        f32 fogs[4];
        f32 q0;
        f32 q1;
        f32 q2;
        f32 q3;
        s32 v;

        Core_ProcessStep_036(verts, items + (i * FOG_ITEM_STRIDE), 6.0f);
        for (v = 0; v < 4; v++) {
            sceVu0ApplyMatrix(&clips[v], &mvp_mat, &verts[v]);
        }
        for (v = 0; v < 4; v++) {
            sceVu0ApplyMatrix(&verts[v], &view_mat, &verts[v]);
            fogs[v] = fog_eval_depth_factor(clips[v].z, fog_scale, fog_bias);
        }

        for (v = 0; v < 4; v++) {
            fog_write_vert_colors(&quad_pkt->verts[v], mat);
        }

        quad_pkt->verts[0].fog_adc = (quad_pkt->verts[0].fog_adc & FOG_ADC_CLEAR_MASK) | FOG_ADC_ENABLE_BIT;
        quad_pkt->verts[1].fog_adc = (quad_pkt->verts[1].fog_adc & FOG_ADC_CLEAR_MASK) | FOG_ADC_ENABLE_BIT;
        quad_pkt->verts[3].fog_adc &= FOG_ADC_CLEAR_MASK;
        quad_pkt->verts[2].fog_adc &= FOG_ADC_CLEAR_MASK;

        q0 = 1.0f / verts[0].w;
        q1 = 1.0f / verts[1].w;
        q2 = 1.0f / verts[2].w;
        q3 = 1.0f / verts[3].w;

        fog_write_quad_vertex(&quad_pkt->verts[0], &verts[0], 0.0f, 0.0f, fogs[0]);
        fog_write_quad_vertex(&quad_pkt->verts[1], &verts[1], 0.0f, q1, fogs[1]);
        fog_write_quad_vertex(&quad_pkt->verts[3], &verts[2], q2, q2, fogs[2]);
        fog_write_quad_vertex(&quad_pkt->verts[2], &verts[3], q3, 0.0f, fogs[3]);
        (void)q0;

        quad_pkt++;
    }

    Core_UpdateHelper_048();
    Core_GetOrSetField_038();
    Core_ProcessStep_076(
        fog_pack_addr(&g_DisplayBufferState[g_RenderViewContext << 10]),
        pkt_addr,
        0
    );

    if (((mat->flags >> FOG_MAT_FLAG_SHIFT) & 1U) == 1U) {
        Core_ProcessStep_029(fog_pack_addr(self));
    }

    return 0;
}
