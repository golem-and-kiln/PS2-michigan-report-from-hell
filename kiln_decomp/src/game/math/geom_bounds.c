/* Screen-space sprite quad geometry, animation bounds, and session state helpers. */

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
#include "math/geom_bounds.h"

#define SPRITE_ANIM_FADE_STOP   0x001U
#define SPRITE_ANIM_FADE_IN     0x002U
#define SPRITE_ANIM_FADE_OUT    0x004U
#define SPRITE_ANIM_SCALE       0x040U
#define SPRITE_ANIM_ROT_STEP    0x080U
#define SPRITE_ANIM_ROT_ACTIVE  0x200U

static u16 float_to_gs_coord(f32 val) {
    if (val >= 2147483648.0f) {
        u32 bits = (u32)(s32)(val - 2147483648.0f) | 0x80000000U;
        return (u16)bits;
    }
    return (u16)(s32)val;
}

static void sprite_sync_vertex_alphas(MichSpriteQuadObj *self) {
    s32 buf_idx;
    u32 alpha = (u32)self->alpha_val;

    for (buf_idx = 0; buf_idx < 2; buf_idx++) {
        self->draw_bufs[buf_idx].verts[0].a = alpha;
        self->draw_bufs[buf_idx].verts[1].a = alpha;
        self->draw_bufs[buf_idx].verts[3].a = alpha;
        self->draw_bufs[buf_idx].verts[2].a = alpha;
    }
}

static void sprite_write_screen_quad(MichSpriteQuadObj *self, s32 pos_x, s32 pos_y, s32 width, s32 height) {
    MichSpriteDrawBuffer *draw_buf = &self->draw_bufs[g_RenderViewContext];
    f32 x0_fp = (f32)((pos_x << 4) + 0x6C00);
    f32 x1_fp = x0_fp + (f32)(width << 4);
    f32 y0_fp = (f32)((pos_y + (0x1000 - (s32)g_MathBuffer_001)) << 3);
    f32 y1_fp = y0_fp + (f32)(height << 3);

    draw_buf->verts[0].x = float_to_gs_coord(x0_fp);
    draw_buf->verts[0].y = float_to_gs_coord(y0_fp);
    draw_buf->verts[0].z = 0;

    draw_buf->verts[1].x = float_to_gs_coord(x1_fp);
    draw_buf->verts[1].y = float_to_gs_coord(y0_fp);
    draw_buf->verts[1].z = 0;

    draw_buf->verts[3].x = float_to_gs_coord(x1_fp);
    draw_buf->verts[3].y = float_to_gs_coord(y1_fp);
    draw_buf->verts[3].z = 0;

    draw_buf->verts[2].x = float_to_gs_coord(x0_fp);
    draw_buf->verts[2].y = float_to_gs_coord(y1_fp);
    draw_buf->verts[2].z = 0;
}

static void sprite_set_quad_rect_and_uv(MichSpriteQuadObj *self, f32 pos_x, f32 pos_y,
                                        f32 u0, f32 v0, f32 u1, f32 v1) {
    s32 int_x;
    s32 int_y;
    s32 int_w;
    s32 int_h;
    MichSpriteDrawBuffer *draw_buf;

    self->pos.x = pos_x;
    self->pos.y = pos_y;
    int_x = (s32)self->pos.x;
    int_y = (s32)self->pos.y;
    int_w = (s32)self->local_verts[3].x;
    int_h = (s32)self->local_verts[3].y;

    Math_ProcessStep_022(self);

    draw_buf = &self->draw_bufs[g_RenderViewContext];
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

    sprite_write_screen_quad(self, int_x, int_y, int_w, int_h);
    Math_ProcessStep_021(self, 0);
}

static void sprite_init_quad_transform(MichSpriteQuadObj *self, s32 origin_mode,
                                       f32 pos_x, f32 pos_y, f32 width, f32 height,
                                       f32 rot_x, f32 rot_y, f32 rot_z) {
    s32 i;

    self->alpha_flag = 0;
    Math_UpdateHelper_006(self, 0x80, 0x80, 0x80);

    self->pos.x = pos_x;
    self->pos.y = pos_y;
    self->pos.z = 0.0f;
    self->pos.w = 1.0f;

    if (origin_mode == 0) {
        f32 half_w = width * 0.5f;
        f32 half_h = height * 0.5f;

        self->rot_x = rot_x;
        self->rot_y = rot_y;
        self->rot_z = rot_z;

        self->local_verts[0].x = -half_w;
        self->local_verts[0].y = -half_h;
        self->local_verts[0].z = 0.0f;
        self->local_verts[0].w = 1.0f;

        self->local_verts[1].x = half_w;
        self->local_verts[1].y = -half_h;
        self->local_verts[1].z = 0.0f;
        self->local_verts[1].w = 1.0f;

        self->local_verts[2].x = -half_w;
        self->local_verts[2].y = half_h;
        self->local_verts[2].z = 0.0f;
        self->local_verts[2].w = 1.0f;

        self->local_verts[3].x = half_w;
        self->local_verts[3].y = half_h;
        self->local_verts[3].z = 0.0f;
        self->local_verts[3].w = 1.0f;
    } else {
        self->local_verts[0].x = 0.0f;
        self->local_verts[0].y = 0.0f;
        self->local_verts[0].z = 0.0f;
        self->local_verts[0].w = 1.0f;

        self->local_verts[1].x = width;
        self->local_verts[1].y = 0.0f;
        self->local_verts[1].z = 0.0f;
        self->local_verts[1].w = 1.0f;

        self->local_verts[2].x = 0.0f;
        self->local_verts[2].y = height;
        self->local_verts[2].z = 0.0f;
        self->local_verts[2].w = 1.0f;

        self->local_verts[3].x = width;
        self->local_verts[3].y = height;
        self->local_verts[3].z = 0.0f;
        self->local_verts[3].w = 1.0f;
    }

    for (i = 0; i < 4; i++) {
        self->world_verts[i].x = self->local_verts[i].x + self->pos.x;
        self->world_verts[i].y = self->local_verts[i].y + self->pos.y;
        self->world_verts[i].z = self->local_verts[i].z;
        self->world_verts[i].w = self->local_verts[i].w;
    }

    self->anim_flags = 0;
    self->alpha_val = 0x80;
    self->fade_timer = 0;
    self->fade_interval = 0;
    self->fade_max = 0;
    self->fade_step = 0;
    self->rot_timer = 0;
    self->rot_interval = 0;
    self->rot_angle = 0.0f;
    self->rot_step = 0.0f;
    self->scale_timer = 0;
    self->scale_interval = 0;
    self->scale_val = 0.0f;
    self->scale_step = 0.0f;
}

s32 Math_ProcessStep_014(void *obj_a) {
    MichMathSession *self = obj_a;
    void *pool_raw = g_ActorEventPool;
    MichTintChannel *tint = pool_raw;

    switch (self->state) {
        case 0: {
            s32 option_flags[2];

            self->exit_status = 0;
            self->render_obj = Boot_ProcessStep_007(0xD0);
            memset(option_flags, 0, sizeof(option_flags));
            if (Field_UpdateHelper_005(self->field_state, 0x32) != 0) {
                option_flags[0] = 1;
            }
            if (Field_UpdateHelper_005(self->field_state, 0x33) != 0) {
                option_flags[1] = 1;
            }
            self->option_flags_ptr = math_pack_obj(option_flags);
            Render_ProcessStep_008(self->render_obj, self->render_param,
                                   math_pack_obj(self->config_data), self->option_flags_ptr);
            Audio_UpdateHelper_019(g_ActorEventPool, 0x80, 0, 0x1E);
            self->state = 0x0A;
            return 1;
        }

        case 0x0A:
            if (Field_GetOrSetField_002(g_ActorEventPool) == 0) {
                s32 step_result = Render_ProcessStep_009(math_unpack_obj(self->render_obj));
                if (step_result == 2) {
                    self->exit_status = 1;
                } else if (step_result != 0) {
                    Render_ProcessStep_007(math_unpack_obj(self->render_obj));
                    return 1;
                }
                TintChannel_SetRgb(tint, 0, 0, 0);
                Audio_UpdateHelper_019(g_ActorEventPool, 0, 0x80, 0x0A);
                self->state = 0x0B;
                Render_ProcessStep_007(math_unpack_obj(self->render_obj));
            } else {
                Render_ProcessStep_007(math_unpack_obj(self->render_obj));
            }
            return 1;

        case 0x0B:
            if (Field_GetOrSetField_002(g_ActorEventPool) != 0) {
                Render_ProcessStep_007(math_unpack_obj(self->render_obj));
                return 1;
            }
            Audio_UpdateHelper_019(g_ActorEventPool, 0, 0, 0);
            Render_UpdateHelper_003(math_unpack_obj(self->render_obj));
            Boot_ProcessStep_009(self->render_obj);
            self->render_obj = 0;
            self->state = 0;
            return 0;

        case 0x14:
            if (Field_GetOrSetField_002(g_ActorEventPool) == 0) {
                self->state = 0x14;
            } else {
                Render_ProcessStep_007(math_unpack_obj(self->render_obj));
            }
            return 1;

        default:
            return 1;
    }
}

s32 Math_ProcessStep_015(void *obj_a) {
    MichMathSession *self = obj_a;
    void *pool_raw = g_ActorEventPool;
    MichTintChannel *tint = pool_raw;

    switch (self->state) {
        case 0:
            self->exit_status = 0;
            self->sub_widget = Boot_ProcessStep_007(0x100);
            Math_ProcessStep_002(self->sub_widget,
                                 math_pack_obj(self->config_data),
                                 math_pack_obj(self->extra_data));
            Audio_UpdateHelper_019(g_ActorEventPool, 0x80, 0, 0x1E);
            self->state = 0x0A;
            return 1;

        case 0x0A:
            if (Field_GetOrSetField_002(g_ActorEventPool) == 0) {
                s32 step_result = Math_ProcessStep_003(math_unpack_obj(self->sub_widget));
                if (step_result == 2) {
                    self->exit_status = 1;
                } else if (step_result != 0) {
                    Math_ProcessStep_001(self->sub_widget);
                    return 1;
                }
                TintChannel_SetRgb(tint, 0, 0, 0);
                Audio_UpdateHelper_019(g_ActorEventPool, 0, 0x80, 0x0A);
                self->state = 0x0B;
                Math_ProcessStep_001(self->sub_widget);
            } else {
                Math_ProcessStep_001(self->sub_widget);
            }
            return 1;

        case 0x0B:
            if (Field_GetOrSetField_002(g_ActorEventPool) != 0) {
                Math_ProcessStep_001(self->sub_widget);
                return 1;
            }
            Audio_UpdateHelper_019(g_ActorEventPool, 0, 0, 0);
            Math_UpdateHelper_001(math_unpack_obj(self->sub_widget));
            Boot_ProcessStep_009(self->sub_widget);
            self->sub_widget = 0;
            self->state = 0;
            return 0;

        case 0x14:
            if (Field_GetOrSetField_002(g_ActorEventPool) == 0) {
                self->state = 0x14;
                return 1;
            }
            Audio_UpdateHelper_019(g_ActorEventPool, 0, 0, 0);
            Math_UpdateHelper_001(math_unpack_obj(self->sub_widget));
            Boot_ProcessStep_009(self->sub_widget);
            self->sub_widget = 0;
            self->state = 0;
            return 0;

        default:
            return 1;
    }
}

s32 Math_ProcessStep_016(void *obj_a) {
    MichMathSession *self = obj_a;

    switch (self->state) {
        case 0:
            Menu_UpdateHelper_006(0);
            self->state = 0x0A;
            return 1;

        case 0x0A:
            if (Menu_GetOrSetField_018() == 0) {
                self->state = 0x14;
            }
            return 1;

        case 0x14:
            self->state = 0;
            return 0;

        default:
            return 1;
    }
}

s32 Math_ProcessStep_017(void *obj_a, s32 val_b) {
    MichSpriteQuadObj *self = obj_a;

    if ((self->anim_flags & SPRITE_ANIM_FADE_STOP) != 0U) {
        self->anim_flags ^= SPRITE_ANIM_FADE_STOP;
    }
    if ((self->anim_flags & SPRITE_ANIM_FADE_IN) != 0U) {
        self->anim_flags ^= SPRITE_ANIM_FADE_IN;
    }
    if ((self->anim_flags & SPRITE_ANIM_FADE_OUT) != 0U) {
        self->anim_flags ^= SPRITE_ANIM_FADE_OUT;
    }

    self->alpha_val += val_b;
    if (self->alpha_val < 0) {
        self->alpha_val = 0;
    } else if (self->alpha_val > 0x80) {
        self->alpha_val = 0x80;
    }

    sprite_sync_vertex_alphas(self);
    return self->alpha_val;
}

s32 Math_UpdateHelper_005(void *obj_a, f32 scalar_b, f32 scalar_c) {
    MichSpriteQuadObj *self = obj_a;

    /* TODO: game_protos.h omits f32 dz ($f14) parameter from Math_UpdateHelper_005. */
    self->pos.x += scalar_b;
    self->pos.y += scalar_c;
    self->pos.z += 0.0f;
    return 0;
}

s32 Math_ProcessStep_018(void *obj_a, s32 val_b) {
    MichSpriteQuadObj *self = obj_a;
    s32 int_x = (s32)self->pos.x;
    s32 int_y = (s32)self->pos.y;
    s32 int_w = (s32)self->local_verts[3].x;
    s32 int_h = (s32)self->local_verts[3].y;

    Math_ProcessStep_022(self);
    sprite_write_screen_quad(self, int_x, int_y, int_w, int_h);
    return Math_ProcessStep_021(self, val_b);
}

f32 Math_ProcessStep_019(void *obj_a, f32 scalar_b) {
    MichSpriteQuadObj *self = obj_a;
    s32 int_x;
    s32 int_y;
    s32 int_w;
    s32 int_h;

    /* TODO: game_protos.h omits f32 pos_y ($f13) parameter from Math_ProcessStep_019. */
    self->pos.x = scalar_b;
    int_x = (s32)self->pos.x;
    int_y = (s32)self->pos.y;
    int_w = (s32)self->local_verts[3].x;
    int_h = (s32)self->local_verts[3].y;

    Math_ProcessStep_022(self);
    sprite_write_screen_quad(self, int_x, int_y, int_w, int_h);
    Math_ProcessStep_021(self, 0);
    return 0.0f;
}

s32 Math_ProcessStep_020(void *obj_a, f32 scalar_b, f32 scalar_c, f32 scalar_d) {
    MichSpriteQuadObj *self = obj_a;

    /* TODO: game_protos.h omits f32 v0, u1, v1 ($f15..$f17) from Math_ProcessStep_020. */
    sprite_set_quad_rect_and_uv(self, scalar_b, scalar_c, scalar_d, 0.0f, 1.0f, 1.0f);
    return 0;
}

s32 Math_ProcessStep_021(void *obj_a, s32 val_b) {
    MichSpriteQuadObj *self = obj_a;
    s32 ctx = g_RenderViewContext;
    MichSpriteDrawBuffer *draw_buf = &self->draw_bufs[ctx];
    s32 slot_idx = (ctx << 10) + ((s32)self->alpha_flag << 2);
    s32 slot_addr = math_pack_obj(&g_DisplayBufferState[slot_idx]);

    draw_buf->verts[0].r = self->vert_rgb[0][0];
    draw_buf->verts[0].g = self->vert_rgb[0][1];
    draw_buf->verts[0].b = self->vert_rgb[0][2];

    draw_buf->verts[1].r = self->vert_rgb[1][0];
    draw_buf->verts[1].g = self->vert_rgb[1][1];
    draw_buf->verts[1].b = self->vert_rgb[1][2];

    draw_buf->verts[3].r = self->vert_rgb[2][0];
    draw_buf->verts[3].g = self->vert_rgb[2][1];
    draw_buf->verts[3].b = self->vert_rgb[2][2];

    draw_buf->verts[2].r = self->vert_rgb[3][0];
    draw_buf->verts[2].g = self->vert_rgb[3][1];
    draw_buf->verts[2].b = self->vert_rgb[3][2];

    Core_ProcessStep_076(slot_addr, 0, 0);
    Math_ProcessStep_030(self, val_b);
    return Core_ProcessStep_077(slot_addr, math_pack_obj(self->pkt_200[ctx]), 0);
}

void Math_ProcessStep_022(void *obj_a) {
    MichSpriteQuadObj *self = obj_a;

    if ((self->anim_flags & SPRITE_ANIM_FADE_IN) != 0U) {
        if (self->alpha_val < self->fade_min) {
            if (self->fade_timer == 0) {
                self->fade_timer = self->fade_interval;
                self->alpha_val += self->fade_step;
                sprite_sync_vertex_alphas(self);
                if (self->alpha_val <= self->fade_min) {
                    self->alpha_val = self->fade_min;
                    sprite_sync_vertex_alphas(self);
                }
                if (self->alpha_val >= self->fade_max) {
                    self->alpha_val = self->fade_max;
                    sprite_sync_vertex_alphas(self);
                    self->anim_flags ^= SPRITE_ANIM_FADE_IN;
                }
            } else {
                self->fade_timer--;
            }
        }
    } else if ((self->anim_flags & SPRITE_ANIM_FADE_OUT) != 0U) {
        if (self->alpha_val > 0) {
            if (self->fade_timer == 0) {
                self->fade_timer = self->fade_interval;
                self->alpha_val -= self->fade_step;
                sprite_sync_vertex_alphas(self);
                if (self->alpha_val < 0) {
                    self->alpha_val = 0;
                    sprite_sync_vertex_alphas(self);
                }
                if (self->alpha_val >= self->fade_max) {
                    self->alpha_val = self->fade_max;
                    sprite_sync_vertex_alphas(self);
                    self->anim_flags ^= SPRITE_ANIM_FADE_OUT;
                }
            } else {
                self->fade_timer--;
            }
        }
    }
}

s32 Math_ProcessStep_023(void *obj_a) {
    MichSpriteQuadObj *self = obj_a;

    if ((self->anim_flags & SPRITE_ANIM_ROT_ACTIVE) != 0U) {
        if (self->rot_timer > 0) {
            self->rot_timer--;
        } else {
            self->rot_timer = self->rot_interval;
            self->rot_angle += self->rot_step;
            if (self->rot_angle > 180.0f) {
                self->rot_angle -= 360.0f;
            } else if (self->rot_angle < -180.0f) {
                self->rot_angle += 360.0f;
            }
            /* Note: Math_Vu0Transform_001 expects f32 rot_angle in $f12. */
            Math_Vu0Transform_001(math_pack_obj(self), math_pack_obj(self->xform_verts));
        }
    } else if ((self->anim_flags & SPRITE_ANIM_ROT_STEP) != 0U) {
        /* Note: Math_Vu0Transform_001 expects f32 rot_angle in $f12. */
        Math_Vu0Transform_001(math_pack_obj(self), math_pack_obj(self->xform_verts));
    }

    return 0;
}

f32 Math_ProcessStep_024(void *obj_a) {
    MichSpriteQuadObj *self = obj_a;

    if ((self->anim_flags & SPRITE_ANIM_SCALE) != 0U) {
        if (self->scale_timer <= 0) {
            if ((self->scale_timer % self->scale_interval) == 0) {
                /* Note: Math_Vu0Transform_002 expects f32 scale_val in $f12. */
                Math_Vu0Transform_002(math_pack_obj(self), math_pack_obj(self->xform_verts));
                if (self->scale_val != 0.0f) {
                    self->scale_val += self->scale_step;
                    if (self->scale_val < 0.0f) {
                        self->scale_val = 0.0f;
                    }
                }
            }
            self->scale_timer--;
        }
    }

    /* Assembly leaves $f0 unmodified. */
    return 0.0f;
}

f32 Math_ProcessStep_025(s32 val_a, s32 val_b, f32 scalar_c) {
    MichSpriteQuadObj *self = math_unpack_obj(val_a);
    s32 i;

    /* TODO: game_protos.h omits f32 rot_y, rot_z ($f13, $f14) from Math_ProcessStep_025. */
    if (val_b == 0) {
        for (i = 0; i < 4; i++) {
            self->xform_verts[i].x = self->local_verts[i].x;
            self->xform_verts[i].y = self->local_verts[i].y;
            self->xform_verts[i].z = self->local_verts[i].z;
        }
        Math_ProcessStep_022(self);
        Math_ProcessStep_024(self);
        Math_ProcessStep_023(self);
        for (i = 0; i < 4; i++) {
            self->world_verts[i].x = self->xform_verts[i].x + self->pos.x;
            self->world_verts[i].y = self->xform_verts[i].y + self->pos.y;
            self->world_verts[i].z = self->xform_verts[i].z + self->pos.z;
        }
        self->rot_x = scalar_c;
        self->rot_y = 0.0f;
        self->rot_z = 0.0f;
        Math_Vu0Transform_003(self);
    } else {
        s32 int_x = (s32)self->pos.x;
        s32 int_y = (s32)self->pos.y;
        s32 int_w = (s32)self->local_verts[3].x;
        s32 int_h = (s32)self->local_verts[3].y;

        Math_ProcessStep_022(self);
        sprite_write_screen_quad(self, int_x, int_y, int_w, int_h);
    }

    /* Assembly leaves $f0 unmodified. */
    return 0.0f;
}

f32 Math_ProcessStep_026(void *obj_a, s32 val_b, f32 scalar_c, f32 scalar_d) {
    MichSpriteQuadObj *self = obj_a;

    /* TODO: game_protos.h omits f32 width, height, rot_x, rot_y, rot_z ($f14..$f18). */
    sprite_init_quad_transform(self, val_b, scalar_c, scalar_d, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    /* Assembly leaves $f0 unmodified. */
    return 0.0f;
}

s32 Math_ProcessStep_027(s32 val_a) {
    MichSpriteQuadObj *self = math_unpack_obj(val_a);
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

        draw_buf->verts[0].s = 0.0f;
        draw_buf->verts[0].t = 0.0f;
        draw_buf->verts[0].q = 1.0f;

        draw_buf->verts[1].s = 1.0f;
        draw_buf->verts[1].t = 0.0f;
        draw_buf->verts[1].q = 1.0f;

        draw_buf->verts[3].s = 0.0f;
        draw_buf->verts[3].t = 1.0f;
        draw_buf->verts[3].q = 1.0f;

        draw_buf->verts[2].s = 1.0f;
        draw_buf->verts[2].t = 1.0f;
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

    return 0;
}
