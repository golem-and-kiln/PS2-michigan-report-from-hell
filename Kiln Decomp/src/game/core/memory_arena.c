/* VU0 triangle transform packet builder and GS GIFtag/DMA header helpers. */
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
#include "core/memory_arena.h"

static void *arena_unpack_ptr(s32 addr) {
    uintptr_t raw = (uintptr_t)(u32)addr;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static s32 arena_pack_ptr(void *ptr) {
    uintptr_t raw = 0;

    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)(u32)raw;
}

static u32 arena_float_to_gs_u32(f32 val) {
    if (val >= 2147483648.0f) {
        return (u32)(s32)(val - 2147483648.0f) | 0x80000000U;
    }
    return (u32)(s32)val;
}

static f32 arena_clamp_fog_z(f32 z, f32 fog_scale, f32 fog_bias) {
    if (z <= g_RenderBuffer_002[0]) {
        return 255.0f;
    }
    if (z < g_RenderBuffer_003[0]) {
        return (z * fog_scale) + fog_bias;
    }
    return 0.0f;
}

static void arena_fill_tri_vertex(
    CoreArenaGsVertex *vtx,
    const f32 screen_pos[4],
    f32 uv_u,
    f32 uv_v,
    f32 fog_val,
    const CoreArenaMaterial *mat
) {
    f32 inv_w = 1.0f / screen_pos[3];
    u32 z_fixed = arena_float_to_gs_u32(screen_pos[2] * inv_w * 16.0f);
    u32 fog_byte = arena_float_to_gs_u32(fog_val) & 0xFFU;

    vtx->r = arena_float_to_gs_u32(mat->color_r);
    vtx->g = arena_float_to_gs_u32(mat->color_g);
    vtx->b = arena_float_to_gs_u32(mat->color_b);
    vtx->a = arena_float_to_gs_u32(mat->color_a);

    vtx->fog_adc &= ~0x00008000U;

    vtx->q = inv_w;
    vtx->s = uv_u * inv_w;
    vtx->t = uv_v * inv_w;

    vtx->x = (u16)(arena_float_to_gs_u32(screen_pos[0] * inv_w * 16.0f) & 0xFFFFU);
    vtx->y = (u16)(arena_float_to_gs_u32(screen_pos[1] * inv_w * 16.0f) & 0xFFFFU);
    vtx->z_packed = (vtx->z_packed & 0xF000000FU) | ((z_fixed & 0x00FFFFFFU) << 4);
    vtx->fog_adc = (vtx->fog_adc & ~0x00000FF0U) | (fog_byte << 4);
}

static void arena_write_gif_quad_header(void *hdr_ptr, s32 prim_flags, s32 loop_count, u32 prim_base, u64 regs_val) {
    CoreArenaDmaGifHeader *hdr = hdr_ptr;
    u64 gif_lo = hdr->gif_lo;

    hdr->qwc = (u16)((loop_count * 12) + 1);
    hdr->dma_flags = (u16)((hdr->dma_flags & 0x8000U) | 0x2000U);
    hdr->dma_addr = 0U;
    hdr->vif_pad[0] = 0U;
    hdr->vif_pad[1] = 0U;

    gif_lo &= 0x00003FFFFFFF0000ULL;
    gif_lo |= (u64)(loop_count & 0x7FFF);
    gif_lo |= (1ULL << 15);
    gif_lo |= (1ULL << 46);
    gif_lo |= ((u64)((prim_flags | (s32)prim_base) & 0x7FF) << 47);
    gif_lo |= (0xCULL << 60);

    hdr->gif_lo = gif_lo;
    hdr->gif_hi = regs_val;
}

s32 Core_Vu0Transform_002(void *obj_a) {
    CoreArenaDrawObj *self = obj_a;
    CoreArenaMeshData *mesh = arena_unpack_ptr(self->mesh_ptr);
    CoreArenaMaterial *mat = arena_unpack_ptr(self->mat_ptr);
    const f32 *positions = arena_unpack_ptr(mesh->positions_ptr);
    const f32 *uvs = arena_unpack_ptr(mesh->uvs_ptr);
    s32 check_addr = g_CoreBuffer_002 + 0x20 + (mesh->vert_count * 0x90);
    f32 view_mat[4][4];
    f32 mvp_mat[4][4];
    f32 center_in[4];
    f32 center_clip[4];
    f32 center_x;
    f32 center_y;
    f32 center_z;
    s32 tri_count;
    s32 pkt_addr;
    CoreArenaTriPacket *tri_pkt;
    f32 fog_scale;
    f32 fog_bias;
    s32 tri_idx;
    s32 vert_base;

    if (((mat->flags >> 14) & 1U) != 0U) {
        check_addr += 0x30;
    }
    if (check_addr >= g_RenderGpState_007) {
        return 0;
    }

    Core_GetOrSetField_037();
    Core_UpdateHelper_047();
    MichMat44_SetIdentity(arena_unpack_ptr(g_RenderMatrixDepth));
    Core_Vu0Transform_012(self->pos_x, self->pos_y, self->pos_z);
    Core_UpdateHelper_049(self->rot_x, self->rot_y, self->rot_z);
    Core_Vu0Transform_007(arena_pack_ptr(view_mat));

    center_in[0] = 0.0f;
    center_in[1] = 0.0f;
    center_in[2] = 0.0f;
    center_in[3] = 1.0f;
    sceVu0ApplyMatrix(center_clip, view_mat, center_in);
    center_x = center_clip[0] / center_clip[3];
    center_y = center_clip[1] / center_clip[3];
    center_z = center_clip[2] / center_clip[3];
    if (center_x >= 1.0f || center_x <= -1.0f ||
        center_y >= 1.0f || center_y <= -1.0f ||
        center_z >= 1.0f || center_z <= -1.0f) {
        Core_UpdateHelper_048();
        Core_GetOrSetField_038();
        return 0;
    }

    tri_count = mesh->vert_count / 3;
    pkt_addr = (s32)g_CoreGpState_007;
    g_CoreGpState_007 = (u32)(pkt_addr + 0x20 + (tri_count * 0x90));
    g_CoreBuffer_002 = g_CoreBuffer_002 + 0x20 + (tri_count * 0x90);

    Audio_ProcessStep_047(arena_unpack_ptr(pkt_addr), 3, tri_count, 0, 0, 0, 0);
    Core_Vu0Transform_004(arena_pack_ptr(view_mat));
    /* TODO: game_protos.h omits mvp_mat ($a0) from Core_Vu0Transform_003. */
    memset(mvp_mat, 0, sizeof(mvp_mat));
    Core_Vu0Transform_003();

    fog_scale = 255.0f / (g_RenderBuffer_002[0] - g_RenderBuffer_003[0]);
    fog_bias = (255.0f * g_RenderBuffer_003[0]) / (g_RenderBuffer_003[0] - g_RenderBuffer_002[0]);

    tri_pkt = arena_unpack_ptr(pkt_addr + 0x20);
    vert_base = 0;
    for (tri_idx = 0; tri_idx < tri_count; tri_idx++) {
        f32 v0_in[4];
        f32 v1_in[4];
        f32 v2_in[4];
        f32 v0_clip[4];
        f32 v1_clip[4];
        f32 v2_clip[4];
        f32 v0_scr[4];
        f32 v1_scr[4];
        f32 v2_scr[4];
        f32 fog0;
        f32 fog1;
        f32 fog2;
        const f32 *pos = &positions[vert_base * 3];
        const f32 *uv = &uvs[vert_base * 2];

        v0_in[0] = pos[0];
        v0_in[1] = pos[1];
        v0_in[2] = pos[2];
        v0_in[3] = 1.0f;
        v1_in[0] = pos[3];
        v1_in[1] = pos[4];
        v1_in[2] = pos[5];
        v1_in[3] = 1.0f;
        v2_in[0] = pos[6];
        v2_in[1] = pos[7];
        v2_in[2] = pos[8];
        v2_in[3] = 1.0f;

        sceVu0ApplyMatrix(v0_clip, mvp_mat, v0_in);
        sceVu0ApplyMatrix(v1_clip, mvp_mat, v1_in);
        sceVu0ApplyMatrix(v2_clip, mvp_mat, v2_in);

        sceVu0ApplyMatrix(v0_scr, view_mat, v0_in);
        sceVu0ApplyMatrix(v1_scr, view_mat, v1_in);
        sceVu0ApplyMatrix(v2_scr, view_mat, v2_in);

        fog0 = arena_clamp_fog_z(v0_clip[2] / v0_clip[3], fog_scale, fog_bias);
        fog1 = arena_clamp_fog_z(v1_clip[2] / v1_clip[3], fog_scale, fog_bias);
        fog2 = arena_clamp_fog_z(v2_clip[2] / v2_clip[3], fog_scale, fog_bias);

        arena_fill_tri_vertex(&tri_pkt->verts[0], v0_scr, uv[0], uv[1], fog0, mat);
        arena_fill_tri_vertex(&tri_pkt->verts[1], v1_scr, uv[4], uv[5], fog1, mat);
        arena_fill_tri_vertex(&tri_pkt->verts[2], v2_scr, uv[2], uv[3], fog2, mat);

        vert_base += 3;
        tri_pkt++;
    }

    Core_UpdateHelper_048();
    Core_GetOrSetField_038();
    Core_ProcessStep_076(arena_pack_ptr(&g_DisplayBufferState[g_RenderViewContext << 10]), pkt_addr, 0);

    if (((mat->flags >> 14) & 1U) == 1U) {
        Core_ProcessStep_029(arena_pack_ptr(self));
    }

    return 0;
}

s32 Core_ProcessStep_030(void *obj_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e, s32 val_f, s32 val_g) {
    (void)val_d;
    (void)val_e;
    (void)val_f;
    (void)val_g;
    arena_write_gif_quad_header(obj_a, val_b, val_c, 0x258U, CORE_GIF_REGS_ST_RGBAQ_XYZF2);
    return 0;
}

void Core_ProcessStep_031(void *obj_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e, s32 val_f, s32 val_g) {
    (void)val_d;
    (void)val_e;
    (void)val_f;
    (void)val_g;
    arena_write_gif_quad_header(obj_a, val_b, val_c, 0x208U, CORE_GIF_REGS_ST_RGBAQ_XYZF2);
}

s32 Core_ProcessStep_032(void *obj_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e, s32 val_f, s32 val_g) {
    (void)val_d;
    (void)val_e;
    (void)val_f;
    (void)val_g;
    arena_write_gif_quad_header(obj_a, val_b, val_c, 0x278U, CORE_GIF_REGS_ST_RGBAQ_XYZ2);
    return 0;
}

void Core_ProcessStep_033(void *obj_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e, s32 val_f, s32 val_g) {
    (void)val_d;
    (void)val_e;
    (void)val_f;
    (void)val_g;
    arena_write_gif_quad_header(obj_a, val_b, val_c, 0x228U, CORE_GIF_REGS_ST_RGBAQ_XYZ2);
}
