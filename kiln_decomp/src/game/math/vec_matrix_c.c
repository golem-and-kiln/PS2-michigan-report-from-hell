/* Sprite GS state blending, VU0 vertex transforms, and title menu setup/input. */

#include <math.h>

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
#include "input/pad_driver.h"
#include "math/vec_matrix_c.h"

#define SPRITE_ANIM_FADE_STOP   0x001U
#define SPRITE_ANIM_FADE_IN     0x002U
#define SPRITE_ANIM_FADE_OUT    0x004U
#define SPRITE_ANIM_ROT_INIT    0x100U
#define SPRITE_ANIM_ROT_ACTIVE  0x200U
#define DEG_TO_RAD_F            0.017453292f

static u16 vec_float_to_gs_u16(f32 val) {
    if (val >= 2147483648.0f) {
        u32 bits = (u32)(s32)(val - 2147483648.0f) | 0x80000000U;
        return (u16)bits;
    }
    return (u16)(s32)val;
}

static u32 vec_float_to_gs_u32(f32 val) {
    if (val >= 2147483648.0f) {
        return (u32)(s32)(val - 2147483648.0f) | 0x80000000U;
    }
    return (u32)(s32)val;
}

static void title_play_sfx(MichRectConfig *rect_slot, s32 sound_id, s32 sub_id) {
    void *raw = rect_slot;
    s32 *sfx_args = raw;

    ViewportRect_InitDefault(rect_slot);
    sfx_args[0] = sound_id;
    sfx_args[1] = sub_id;
    Audio_ProcessStep_007(math_pack_obj(raw));
}

static void sprite_init_gs_packets_uv(MichSpriteQuadObj *self, f32 u0, f32 v0, f32 u1, f32 v1) {
    s32 buf_idx;

    for (buf_idx = 0; buf_idx < 2; buf_idx++) {
        MichSpriteDrawBuffer *draw_buf = &self->draw_bufs[buf_idx];
        MichTexHandle *tex = math_unpack_tex(self->tex_handle);
        MichTexInfoHandle *tex_info = math_unpack_tex_info(self->tex_info_handle);
        u64 tex0 = draw_buf->gs_tex0;
        u64 tex_word = tex->gs_tex0;
        u32 dims = tex->dims_word;
        u64 clut_word = tex_info->gs_clut;
        u64 cpsm = (u64)((u32)g_AudioSystemState[0] & 0x0FU);
        u16 y_top = (u16)((0x1000 - (s32)g_MathBuffer_001) << 3);
        u16 y_bot = (u16)(((s32)g_MathBuffer_001 + 0x1000) << 3);

        draw_buf->gif_tag_ad_lo = 0x2000000EULL;
        draw_buf->gif_tag_ad_hi = 0ULL;
        draw_buf->gif_tag_prim_lo = 0xD12EC00000008001ULL;
        draw_buf->gif_tag_prim_hi = 0xFFF5125125125127ULL;

        tex0 = (tex0 & ~0x3FFFULL) | (tex_word & 0x3FFFULL);
        tex0 = (tex0 & ~(0x3FULL << 14)) | (((tex_word >> 14) & 0x3FULL) << 14);
        tex0 = (tex0 & ~(0x3FULL << 20)) | (((tex_word >> 20) & 0x3FULL) << 20);
        tex0 = (tex0 & ~(0x0FULL << 26)) | ((u64)((dims >> 16) & 0x0FU) << 26);
        tex0 = (tex0 & ~(0x0FULL << 30)) | ((u64)((dims >> 24) & 0x0FU) << 30);
        tex0 = (tex0 & ~(1ULL << 34)) | (1ULL << 34);
        tex0 = (tex0 & ~(3ULL << 35));
        tex0 = (tex0 & ~(0x3FFFULL << 37)) | ((clut_word & 0x3FFFULL) << 37);
        tex0 = (tex0 & ~(0x0FULL << 51)) | (cpsm << 51);
        tex0 = (tex0 & ~(1ULL << 55));
        tex0 = (tex0 & ~(0x1FULL << 56));
        tex0 = (tex0 & ~(7ULL << 61)) | (1ULL << 61);
        draw_buf->gs_tex0 = tex0;

        draw_buf->verts[0].r = self->vert_rgb[0][0];
        draw_buf->verts[0].g = self->vert_rgb[0][1];
        draw_buf->verts[0].b = self->vert_rgb[0][2];
        draw_buf->verts[0].a = 0x80U;

        draw_buf->verts[1].r = self->vert_rgb[1][0];
        draw_buf->verts[1].g = self->vert_rgb[1][1];
        draw_buf->verts[1].b = self->vert_rgb[1][2];
        draw_buf->verts[1].a = 0x80U;

        draw_buf->verts[3].r = self->vert_rgb[2][0];
        draw_buf->verts[3].g = self->vert_rgb[2][1];
        draw_buf->verts[3].b = self->vert_rgb[2][2];
        draw_buf->verts[3].a = 0x80U;

        draw_buf->verts[2].r = self->vert_rgb[3][0];
        draw_buf->verts[2].g = self->vert_rgb[3][1];
        draw_buf->verts[2].b = self->vert_rgb[3][2];
        draw_buf->verts[2].a = 0x80U;

        draw_buf->verts[0].s = u0;
        draw_buf->verts[0].t = v0;
        draw_buf->verts[0].q = 1.0f;

        draw_buf->verts[1].s = u1;
        draw_buf->verts[1].t = v0;
        draw_buf->verts[1].q = 1.0f;

        draw_buf->verts[3].s = u0;
        draw_buf->verts[3].t = v1;
        draw_buf->verts[3].q = 1.0f;

        draw_buf->verts[2].s = u1;
        draw_buf->verts[2].t = v1;
        draw_buf->verts[2].q = 1.0f;

        draw_buf->verts[0].x = 0x6C00U;
        draw_buf->verts[0].y = y_top;
        draw_buf->verts[0].z = 0xFFFFFFFFU;

        draw_buf->verts[1].x = 0x9400U;
        draw_buf->verts[1].y = y_top;
        draw_buf->verts[1].z = 0xFFFFFFFFU;

        draw_buf->verts[3].x = 0x6C00U;
        draw_buf->verts[3].y = y_bot;
        draw_buf->verts[3].z = 0xFFFFFFFFU;

        draw_buf->verts[2].x = 0x9400U;
        draw_buf->verts[2].y = y_bot;
        draw_buf->verts[2].z = 0xFFFFFFFFU;

        draw_buf->verts[0].flags &= 0xFFFF7FFFU;
        draw_buf->verts[1].flags &= 0xFFFF7FFFU;
        draw_buf->verts[3].flags &= 0xFFFF7FFFU;
        draw_buf->verts[2].flags &= 0xFFFF7FFFU;

        Core_ProcessStep_080(self->pkt_200[buf_idx], math_unpack_obj(self->tex_handle));
    }
}

static void sprite_rotate_vertices_z(MichVec4 *verts, f32 angle_deg) {
    f32 rad = angle_deg * DEG_TO_RAD_F;
    f32 unit_mat[4][4];
    f32 rot_mat[4][4];
    s32 i;

    sceVu0UnitMatrix(unit_mat);
    for (i = 0; i < 4; i++) {
        unit_mat[3][0] = verts[i].x;
        unit_mat[3][1] = verts[i].y;
        unit_mat[3][2] = verts[i].z;
        sceVu0RotMatrixZ(rot_mat, unit_mat, rad);
        verts[i].x = rot_mat[3][0];
        verts[i].y = rot_mat[3][1];
        verts[i].z = rot_mat[3][2];
    }
}

static void sprite_scale_vertices(MichVec4 *verts, f32 scale) {
    f32 in_vec[4];
    f32 out_vec[4];
    s32 i;

    memset(in_vec, 0, sizeof(in_vec));
    for (i = 0; i < 4; i++) {
        in_vec[0] = verts[i].x;
        in_vec[1] = verts[i].y;
        in_vec[2] = verts[i].z;
        sceVu0ScaleVector(out_vec, in_vec, scale);
        verts[i].x = out_vec[0];
        verts[i].y = out_vec[1];
        verts[i].z = out_vec[2];
    }
}

static void sprite_start_fade(MichSpriteQuadObj *self, s32 flags, s32 start_alpha, s32 timer,
                              s32 interval, s32 max_alpha, s32 step, s32 mode_flag) {
    if ((self->anim_flags & SPRITE_ANIM_FADE_STOP) != 0U) {
        self->anim_flags ^= SPRITE_ANIM_FADE_STOP;
    }
    if ((self->anim_flags & SPRITE_ANIM_FADE_IN) != 0U) {
        self->anim_flags ^= SPRITE_ANIM_FADE_IN;
    }
    if ((self->anim_flags & SPRITE_ANIM_FADE_OUT) != 0U) {
        self->anim_flags ^= SPRITE_ANIM_FADE_OUT;
    }

    self->anim_flags |= (u32)flags;
    if ((self->anim_flags & (SPRITE_ANIM_FADE_IN | SPRITE_ANIM_FADE_OUT)) != 0U) {
        self->alpha_val = start_alpha;
        self->fade_timer = timer;
        self->fade_interval = interval;
        self->fade_min = ((mode_flag & 0xFF) == 1) ? 0xFF : 0x80;
        self->fade_max = max_alpha;
        self->fade_step = step;
    } else {
        self->anim_flags |= SPRITE_ANIM_FADE_STOP;
    }
}

static void sprite_start_rotation(MichSpriteQuadObj *self, s32 flags, s32 interval,
                                  f32 angle_deg, f32 angle_step) {
    self->anim_flags |= (u32)flags;

    if ((self->anim_flags & SPRITE_ANIM_ROT_ACTIVE) != 0U) {
        self->rot_interval = interval;
        self->rot_timer = interval;
        self->rot_angle = angle_deg;
        self->rot_step = angle_step;
    } else if ((self->anim_flags & SPRITE_ANIM_ROT_INIT) != 0U) {
        sprite_rotate_vertices_z(self->local_verts, self->rot_angle);
        self->rot_angle = 0.0f;
    }
}

static void sprite_project_vertex(MichSpriteVertex *dst_vert, f32 view_proj[4][4],
                                  const MichVec4 *world_pos, f32 s_scale, f32 t_scale) {
    f32 xform[4];
    f32 q;
    f32 xy_scale;

    sceVu0ApplyMatrix(xform, view_proj, world_pos);
    q = 1.0f / xform[3];
    dst_vert->q = q;
    dst_vert->s = s_scale * q;
    dst_vert->t = t_scale * q;
    xy_scale = 16.0f * q;
    dst_vert->x = vec_float_to_gs_u16(xform[0] * xy_scale);
    dst_vert->y = vec_float_to_gs_u16(xform[1] * xy_scale);
    dst_vert->z = vec_float_to_gs_u32(xform[2] * q);
}

static void title_sync_fade_timer(MichTitleMenuWidget *self) {
    self->idle_timer--;
    if (self->idle_timer < 0) {
        return;
    }

    if (self->confirm_hold != 0) {
        self->confirm_hold++;
        if (self->confirm_hold >= 8) {
            self->confirm_hold = 0;
            self->done_flag = 1;
        }
    }
}

s32 Math_ProcessStep_028(s32 val_a, f32 scalar_b, f32 scalar_c, f32 scalar_d) {
    MichSpriteQuadObj *self = math_unpack_obj(val_a);

    /* TODO: game_protos.h omits f32 v1 ($f15) from Math_ProcessStep_028. */
    sprite_init_gs_packets_uv(self, scalar_b, scalar_c, scalar_d, 1.0f);
    return 0;
}

f32 Math_Vu0Transform_001(s32 val_a, s32 val_b) {
    MichVec4 *verts = math_unpack_obj(val_b);

    /* TODO: game_protos.h omits f32 angle_deg ($f12) from Math_Vu0Transform_001. */
    (void)val_a;
    sprite_rotate_vertices_z(verts, 0.0f);
    /* Assembly leaves $f0 unmodified. */
    return 0.0f;
}

f32 Math_Vu0Transform_002(s32 val_a, s32 val_b) {
    MichVec4 *verts = math_unpack_obj(val_b);

    /* TODO: game_protos.h omits f32 scale ($f12) from Math_Vu0Transform_002. */
    (void)val_a;
    sprite_scale_vertices(verts, 1.0f);
    /* Assembly leaves $f0 unmodified. */
    return 0.0f;
}

s32 Math_ProcessStep_029(void *obj_a, s32 val_b) {
    MichSpriteQuadObj *self = obj_a;
    s32 buf_idx;

    if ((self->anim_flags & SPRITE_ANIM_FADE_STOP) != 0U) {
        self->anim_flags ^= SPRITE_ANIM_FADE_STOP;
    }
    if ((self->anim_flags & SPRITE_ANIM_FADE_IN) != 0U) {
        self->anim_flags ^= SPRITE_ANIM_FADE_IN;
    }
    if ((self->anim_flags & SPRITE_ANIM_FADE_OUT) != 0U) {
        self->anim_flags ^= SPRITE_ANIM_FADE_OUT;
    }

    self->alpha_val = val_b;
    for (buf_idx = 0; buf_idx < 2; buf_idx++) {
        self->draw_bufs[buf_idx].verts[0].a = (u32)val_b;
        self->draw_bufs[buf_idx].verts[1].a = (u32)val_b;
        self->draw_bufs[buf_idx].verts[3].a = (u32)val_b;
        self->draw_bufs[buf_idx].verts[2].a = (u32)val_b;
    }

    return val_b;
}

s32 Math_ProcessStep_030(void *obj_a, s32 val_b) {
    MichSpriteQuadObj *self = obj_a;
    s32 ctx = g_RenderViewContext;
    MichSpriteGsState *gs = &self->gs_states[ctx];
    s32 slot_idx = (ctx << 10) + ((s32)self->alpha_flag << 2);
    s32 slot_addr = math_pack_obj(&g_DisplayBufferState[slot_idx]);

    Core_GsDisplaySetup_004(gs);

    switch (val_b) {
        case 0:
            gs->clamp_val = (gs->clamp_val & ~0x03ULL);
            gs->clamp_val = (gs->clamp_val & ~0x0CULL) | (1ULL << 2);
            gs->clamp_val = (gs->clamp_val & ~0x30ULL);
            gs->clamp_val = (gs->clamp_val & ~0xC0ULL) | (1ULL << 6);
            gs->clamp_val = (gs->clamp_val & ~(0xFFULL << 32)) | (0x80ULL << 32);
            break;

        case 1:
            gs->clamp_val = (gs->clamp_val & ~0x03ULL);
            gs->clamp_val = (gs->clamp_val & ~0x0CULL) | (2ULL << 2);
            gs->clamp_val = (gs->clamp_val & ~0x30ULL);
            gs->clamp_val = (gs->clamp_val & ~0xC0ULL) | (1ULL << 6);
            gs->clamp_val = (gs->clamp_val & ~(0xFFULL << 32)) | (0x80ULL << 32);
            break;

        case 2:
            gs->clamp_val = (gs->clamp_val & ~0x03ULL) | 1ULL;
            gs->clamp_val = (gs->clamp_val & ~0x0CULL) | (2ULL << 2);
            gs->clamp_val = (gs->clamp_val & ~0x30ULL);
            gs->clamp_val = (gs->clamp_val & ~0xC0ULL) | (1ULL << 6);
            gs->clamp_val = (gs->clamp_val & ~(0xFFULL << 32)) | (0x80ULL << 32);
            break;

        default:
            break;
    }

    gs->test_val &= ~1ULL;
    gs->alpha_val = (gs->alpha_val & ~0xFFULL) | 0x80ULL;
    gs->alpha_val = (gs->alpha_val & ~(0xFFULL << 32)) | (0x80ULL << 32);
    gs->alpha_val = (gs->alpha_val & ~0x8000ULL) | 0x8000ULL;
    gs->fba_val &= ~1ULL;

    return Core_ProcessStep_076(slot_addr, math_pack_obj(gs), 0);
}

void Math_ProcessStep_031(void *obj_a, s32 val_b, s32 val_c, s32 val_d) {
    MichSpriteQuadObj *self = obj_a;

    /* TODO: game_protos.h omits interval, max_alpha, step, mode_flag ($t0..$t3). */
    sprite_start_fade(self, val_b, val_c, val_d, 0, 0x80, 1, 0);
}

s32 Math_ProcessStep_032(void *obj_a, s32 val_b, s32 val_c) {
    MichSpriteQuadObj *self = obj_a;

    /* TODO: game_protos.h omits f32 angle_deg, angle_step ($f12, $f13). */
    sprite_start_rotation(self, val_b, val_c, 0.0f, 0.0f);
    return 0;
}

s32 Math_GetOrSetField_001(void *obj_a, f32 scalar_b, f32 scalar_c) {
    MichSpriteQuadObj *self = obj_a;

    /* TODO: game_protos.h omits f32 pos_z ($f14) from Math_GetOrSetField_001. */
    self->pos.x = scalar_b;
    self->pos.y = scalar_c;
    self->pos.z = 0.0f;
    return 0;
}

s32 Math_UpdateHelper_006(void *obj_a, s32 val_b, s32 val_c, s32 val_d) {
    MichSpriteQuadObj *self = obj_a;
    s32 i;

    for (i = 0; i < 4; i++) {
        self->vert_rgb[i][0] = (u8)val_b;
        self->vert_rgb[i][1] = (u8)val_c;
        self->vert_rgb[i][2] = (u8)val_d;
    }

    return 0;
}

f32 Math_UpdateHelper_007(void *obj_a) {
    MichSpriteQuadObj *self = obj_a;
    f32 half_extent = 0.0f;

    /* TODO: game_protos.h omits f32 half_extent ($f12) from Math_UpdateHelper_007. */
    self->local_verts[0].x = -half_extent;
    self->local_verts[0].y = -half_extent;
    self->local_verts[1].x = half_extent;
    self->local_verts[1].y = -half_extent;
    self->local_verts[2].x = -half_extent;
    self->local_verts[2].y = half_extent;
    self->local_verts[3].x = half_extent;
    self->local_verts[3].y = half_extent;
    /* Assembly leaves $f0 unmodified. */
    return 0.0f;
}

s32 Math_Vu0Transform_003(void *obj_a) {
    MichSpriteQuadObj *self = obj_a;
    MichSpriteDrawBuffer *draw_buf = &self->draw_bufs[g_RenderViewContext];
    MichMat44 *render_mat = math_unpack_obj(g_RenderMatrixDepth);
    f32 origin[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
    f32 view_proj[4][4];
    f32 sx = sinf(self->rot_x);
    f32 dir_x = self->rot_z * sx;
    f32 cx = cosf(self->rot_x);
    f32 cy_scale = self->rot_z * cx;
    f32 cy = cosf(self->rot_y);
    f32 dir_y = cy_scale * cy;
    f32 sy = sinf(self->rot_y);
    f32 dir_z = cy_scale * sy;

    Core_TrigCalc_001(1.0471976f, 1.0f, 1.0f, 65535.0f);
    /* TODO: game_protos.h omits origin[1], origin[2], 0.0f ($f16..$f18) from Core_ProcessStep_094. */
    Core_ProcessStep_094(dir_z, dir_x, dir_y, origin[0]);
    MichMat44_SetIdentity(render_mat);
    Core_Vu0Transform_004(math_pack_obj(view_proj));

    sprite_project_vertex(&draw_buf->verts[0], view_proj, &self->world_verts[0], 0.0f, 0.0f);
    sprite_project_vertex(&draw_buf->verts[1], view_proj, &self->world_verts[1], 1.0f, 0.0f);
    sprite_project_vertex(&draw_buf->verts[3], view_proj, &self->world_verts[2], 0.0f, 1.0f);
    sprite_project_vertex(&draw_buf->verts[2], view_proj, &self->world_verts[3], 1.0f, 1.0f);
    return 0;
}

s32 Math_UpdateHelper_008(void *obj_a) {
    MichSpriteQuadObj *self = obj_a;
    s32 ctx = g_RenderViewContext;
    s32 slot_idx = (ctx << 10) + ((s32)self->alpha_flag << 2);

    return Core_ProcessStep_077(math_pack_obj(&g_DisplayBufferState[slot_idx]),
                                math_pack_obj(self->pkt_200[ctx]), 0);
}

s32 Math_ProcessStep_033(s32 val_a, s32 val_b, s32 val_c) {
    MichTitleMenuWidget *self = math_unpack_obj(val_a);
    void *cam_raw = g_MathFieldWork;
    MichCameraUnit *camera = cam_raw;
    MichSpriteQuadObj *sprites;
    s32 load_id;
    s32 i;

    AmbientGlobals_SetRgb(0, 0, 0);
    if (CameraUnit_IsFlagBit3Set(camera) != 0) {
        do {
            Core_ProcessStep_088(math_unpack_obj(val_b), 0, 0, 0);
        } while (CameraUnit_IsFlagBit3Set(camera) != 0);
    }

    self->done_flag = 0;
    memset(self->buf_008, 0, sizeof(self->buf_008));
    self->state_104 = 0;
    self->state_114 = 0;
    self->confirm_hold = 0;
    self->state_110 = 0;
    self->idle_timer = 0x384;
    self->state_11c = 0;
    self->cursor_choice = 1;

    for (i = 0; i < 250; i++) {
        self->scale_vals[i] = 10.0f;
    }

    if (Audio_GetOrSetField_002(0x50) == 0) {
        scePrintf("SE\x83\x8d\x81[\x83h\x8e\xb8\x94s\n");
    }

    if (Audio_UpdateHelper_002(0x50) == 0) {
        do {
            Core_ProcessStep_088(math_unpack_obj(val_b), 0, 0, 0);
        } while (Audio_UpdateHelper_002(0x50) == 0);
    }

    for (i = 0; i < 2; i++) {
        ViewportRect_InitDefault(&self->rects[i]);
    }

    self->archive = 0;
    do {
        load_id = Core_ProcessStep_063(math_unpack_obj(val_c), 0, &self->archive, 0);
    } while (load_id < 0);

    while (Core_UpdateHelper_016(load_id) == 0) {
    }

    self->sprite_array = 0;
    self->sprite_array = Boot_ProcessStep_007(0x6C120);
    sprites = math_unpack_obj(self->sprite_array);

    for (i = 0; i < 0x105; i++) {
        s32 entry_idx = 0x0A;
        f32 x = 0.0f;
        f32 y = 0.0f;
        f32 w = 10.0f;
        f32 h = 10.0f;
        s32 origin_mode = (i < 11) ? 1 : 0;

        if (i < 2) {
            entry_idx = i;
            x = 64.0f;
            y = 96.0f;
            w = 512.0f;
            h = 128.0f;
        } else if (i < 6) {
            entry_idx = i;
            x = 192.0f;
            y = 296.0f;
            w = 256.0f;
            h = 16.0f;
        } else if (i < 8) {
            entry_idx = i;
            x = 192.0f;
            y = 312.0f;
            w = 256.0f;
            h = 16.0f;
        } else if (i < 10) {
            entry_idx = i;
            x = 192.0f;
            y = 328.0f;
            w = 256.0f;
            h = 16.0f;
        }

        /* TODO: game_protos.h omits w, h, rot_x, rot_y, rot_z ($f14..$f18) from Math_ProcessStep_026. */
        (void)w;
        (void)h;
        Math_ProcessStep_026(&sprites[i], origin_mode, x, y);
        sprites[i].tex_handle = (s32)Archive_GetEntryOffset(math_unpack_obj(self->archive), entry_idx);
        sprites[i].tex_info_handle = Core_UpdateHelper_032(math_unpack_obj(sprites[i].tex_handle));
        Math_ProcessStep_027(math_pack_obj(&sprites[i]));
        Math_ProcessStep_025(math_pack_obj(&sprites[i]), 1, 0.0f);
        Math_UpdateHelper_008(&sprites[i]);
    }

    /* TODO: game_protos.h declares Audio_GetOrSetField_015/017(void); asm passes ui_block in $a0. */
    Audio_GetOrSetField_015();
    Audio_UpdateHelper_012(math_pack_obj(self->ui_block_a));
    Audio_ProcessStep_014(self->ui_block_a, 0);
    Audio_GetOrSetField_017();
    Audio_UpdateHelper_013(math_pack_obj(self->ui_block_b));
    Audio_ProcessStep_015(self->ui_block_b, 0);

    title_play_sfx(&self->rects[1], 0x50, 0);
    return 0;
}

s32 Math_ProcessStep_034(void *obj_a) {
    MichTitleMenuWidget *self = obj_a;
    void *pad_raw = g_ActivePadState;
    MichPadDriverState *pad = pad_raw;
    u16 trig = pad->buttons_trigger | pad->stick_trigger;

    if (self->done_flag == 0) {
        if (((g_RenderConst_001 | 0x800U) & trig) != 0U) {
            if (self->confirm_hold == 0) {
                title_play_sfx(&self->rects[0], 0x50, 2);
            }
            self->confirm_hold = 1;
        }
    } else {
        u16 rep = pad->buttons_repeat | pad->stick_repeat;

        if ((rep & 0x1000U) != 0U) {
            title_play_sfx(&self->rects[0], 0x50, 3);
            self->cursor_choice--;
            if (self->cursor_choice <= 0) {
                self->cursor_choice = 3;
            }
        } else if ((rep & 0x4000U) != 0U) {
            title_play_sfx(&self->rects[0], 0x50, 3);
            self->cursor_choice++;
            if (self->cursor_choice >= 4) {
                self->cursor_choice = 1;
            }
        }

        if ((g_RenderConst_001 & trig) != 0U) {
            switch (self->cursor_choice) {
                case 1:
                    title_play_sfx(&self->rects[0], 0x50, 4);
                    break;
                case 2:
                    title_play_sfx(&self->rects[0], 0x50, 5);
                    break;
                case 3:
                    title_play_sfx(&self->rects[0], 0x50, 6);
                    break;
                default:
                    break;
            }
            self->confirm_hold = 0;
            Audio_UpdateHelper_005(math_pack_obj(&self->rects[1]));
            return self->cursor_choice;
        }
    }

    if (trig != 0U) {
        self->idle_timer = 0x384;
    }

    title_sync_fade_timer(self);
    if (self->idle_timer < 0) {
        self->confirm_hold = 0;
        Audio_UpdateHelper_005(math_pack_obj(&self->rects[1]));
        return 0x0F;
    }

    return 0;
}
