/* Particle quad mesh emitter update, VU0 transform submission, GS blend/test setup, and pool init. */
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
#include "render/mesh_submit.h"

static void *mesh_unpack_addr(s32 addr) {
    uintptr_t raw = (uintptr_t)(u32)addr;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static s32 mesh_pack_addr(void *ptr) {
    uintptr_t raw = 0;

    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)(u32)raw;
}

static u32 mesh_float_to_u32(f32 val) {
    if (val >= 2147483648.0f) {
        return (u32)(s32)(val - 2147483648.0f) | MESH_U32_SIGN_BIT;
    }
    return (u32)(s32)val;
}

static f32 mesh_eval_fog_factor(f32 z, f32 fog_scale, f32 fog_bias) {
    if (z <= g_RenderBuffer_002[0]) {
        return MESH_FOG_MAX_FACTOR;
    }
    if (z < g_RenderBuffer_003[0]) {
        return (z * fog_scale) + fog_bias;
    }
    return 0.0f;
}

static s32 mesh_rand_signed_range(s16 half_span) {
    s32 full_span;

    if (half_span == 0) {
        return 0;
    }
    full_span = (s32)half_span << 1;
    return (rand() % full_span) - (s32)half_span;
}

static s32 mesh_rand_int_range(f32 min_val, f32 max_val) {
    s32 span = (s32)(max_val - min_val);

    if (span <= 0) {
        return 0;
    }
    return rand() % span;
}

static f32 mesh_rand_axis_jitter(f32 radius) {
    s32 span;

    if (radius == 0.0f) {
        return 0.0f;
    }
    span = (s32)(2.0f * radius);
    return (f32)(rand() % span) - radius;
}

static s32 mesh_wrap_angle_deg(s32 angle) {
    if (angle >= 360) {
        angle -= 360;
    }
    if (angle < 0) {
        angle += 360;
    }
    return angle;
}

static f32 mesh_interp_motion_field(f32 cur_val, f32 next_val, s16 frame, s16 duration) {
    f32 delta = next_val - cur_val;

    if (delta == 0.0f) {
        return cur_val;
    }
    return cur_val + ((f32)frame * (delta / (f32)duration));
}

static void mesh_pop_free_effect(MichMeshEmitterObj *self) {
    void *free_raw = g_EffectListHead;
    MichMeshEffectNode *free_head = free_raw;
    s32 free_head_addr = mesh_pack_addr(free_head);
    MichEffectNode *next_free = g_EffectListHead->next_node;

    if (self->active_tail_addr == 0) {
        self->active_head_addr = free_head_addr;
        self->active_tail_addr = free_head_addr;
        g_EffectListHead = next_free;
        if (next_free != NULL) {
            next_free->prev_node = NULL;
        }
        free_head = mesh_unpack_addr(self->active_tail_addr);
        free_head->next_addr = 0;
        free_head->prev_addr = 0;
    } else {
        MichMeshEffectNode *tail = mesh_unpack_addr(self->active_tail_addr);
        MichMeshEffectNode *new_tail;

        tail->next_addr = free_head_addr;
        g_EffectListHead = next_free;
        if (next_free != NULL) {
            next_free->prev_node = NULL;
        }
        tail = mesh_unpack_addr(self->active_tail_addr);
        new_tail = mesh_unpack_addr(tail->next_addr);
        new_tail->prev_addr = mesh_pack_addr(tail);
        self->active_tail_addr = mesh_pack_addr(new_tail);
        new_tail->next_addr = 0;
    }
}

static void mesh_spawn_particle(
    MichMeshEmitterObj *self,
    const MichMeshEmitterConfig *cfg,
    const MichMat44 *bone_copy,
    s32 use_bone_attach,
    const MichMeshBoneTransform *bone_tf
) {
    MichMat44 dir_mat;
    MichVec4 unit_z;
    MichVec4 dir_vec;
    MichMeshEffectNode *node;
    s32 pitch_deg;
    s32 yaw_deg;
    f32 rot_x_rad;
    f32 rot_y_rad;
    s32 rand_vx;
    s32 rand_vy;
    s32 rand_vz;
    f32 px;
    f32 py;
    f32 pz;

    mesh_pop_free_effect(self);

    pitch_deg = mesh_wrap_angle_deg(mesh_rand_signed_range(cfg->rot_x_jitter) + (s32)cfg->pitch_base);
    yaw_deg = mesh_wrap_angle_deg(mesh_rand_signed_range(cfg->rot_y_jitter) + (s32)cfg->yaw_base);

    rot_x_rad = MESH_DEG_TO_RAD * (f32)(pitch_deg - 180);
    rot_y_rad = MESH_DEG_TO_RAD * (f32)(yaw_deg - 180);

    sceVu0UnitMatrix(&dir_mat);
    sceVu0RotMatrixZ(&dir_mat, &dir_mat, 0.0f);
    sceVu0RotMatrixX(&dir_mat, &dir_mat, rot_x_rad);
    sceVu0RotMatrixY(&dir_mat, &dir_mat, rot_y_rad);

    if (use_bone_attach != 0) {
        sceVu0MulMatrix(&dir_mat, bone_copy, &dir_mat);
    }

    unit_z.x = 0.0f;
    unit_z.y = 0.0f;
    unit_z.z = 1.0f;
    unit_z.w = 1.0f;
    sceVu0ApplyMatrix(&dir_vec, &dir_mat, &unit_z);
    dir_vec.x /= dir_vec.w;
    dir_vec.y /= dir_vec.w;
    dir_vec.z /= dir_vec.w;

    rand_vx = mesh_rand_int_range(cfg->speed_x_min, cfg->speed_x_max);
    rand_vy = mesh_rand_int_range(cfg->speed_y_min, cfg->speed_y_max);
    rand_vz = mesh_rand_int_range(cfg->speed_z_min, cfg->speed_z_max);

    px = mesh_rand_axis_jitter(cfg->spawn_radius_x);
    py = mesh_rand_axis_jitter(cfg->spawn_radius_y);
    pz = mesh_rand_axis_jitter(cfg->spawn_radius_z);

    if (self->bone_mat_addr != 0) {
        px += bone_tf->world_mat.cells[3][0];
        py += bone_tf->world_mat.cells[3][1];
        pz += bone_tf->world_mat.cells[3][2];
    }

    node = mesh_unpack_addr(self->active_tail_addr);
    node->motion_frame = 0;
    node->color_frame = 0;
    node->age = 0;
    node->pos_x = px;
    node->pos_y = py;
    node->pos_z = pz;
    node->dir_x = dir_vec.x;
    node->dir_y = dir_vec.y;
    node->dir_z = dir_vec.z;
    node->rot_x = cfg->init_rot_x;
    node->rot_y = cfg->init_rot_y;
    node->rot_z = (f32)((rand() % 628) - 314) / 100.0f;
    node->uv_size_u = cfg->uv_size_u;
    node->uv_size_v = cfg->uv_size_v;
    node->u_offset = 0.0f;
    node->v_offset = 0.0f;
    node->scale = cfg->speed_x_min + (f32)rand_vx;
    node->speed_xy = cfg->speed_y_min + (f32)rand_vy;
    node->speed_z = cfg->speed_z_min + (f32)rand_vz;
    node->color_key_addr = cfg->color_key_addr;
    node->motion_key_addr = cfg->motion_key_addr;

    self->particle_count++;
}

static void mesh_step_particle_anim(MichMeshEffectNode *node, const MichMeshEmitterConfig *cfg) {
    MichMeshColorKey *ck = mesh_unpack_addr(node->color_key_addr);
    MichMeshMotionKey *mk;
    f32 d_rot_x;
    f32 d_rot_y;
    f32 d_rot_z;
    f32 d_scale;
    f32 d_speed;

    if (node->color_frame >= ck->duration && ck->next_addr != 0 && ck->duration != 0) {
        node->color_key_addr = ck->next_addr;
        node->color_frame = 0;
    }

    mk = mesh_unpack_addr(node->motion_key_addr);
    if (node->motion_frame >= mk->duration && mk->next_addr != 0 && mk->duration != 0) {
        node->motion_key_addr = mk->next_addr;
        node->motion_frame = 0;
    }

    mk = mesh_unpack_addr(node->motion_key_addr);
    d_rot_x = mk->rot_x;
    d_rot_y = mk->rot_y;
    d_rot_z = mk->rot_z;
    d_scale = mk->scale;
    d_speed = mk->speed;

    if (mk->next_addr != 0 && mk->duration != 0) {
        MichMeshMotionKey *mk_next = mesh_unpack_addr(mk->next_addr);

        d_rot_x = mesh_interp_motion_field(d_rot_x, mk_next->rot_x, node->motion_frame, mk->duration);
        d_rot_y = mesh_interp_motion_field(d_rot_y, mk_next->rot_y, node->motion_frame, mk->duration);
        d_rot_z = mesh_interp_motion_field(d_rot_z, mk_next->rot_z, node->motion_frame, mk->duration);
        d_scale = mesh_interp_motion_field(d_scale, mk_next->scale, node->motion_frame, mk->duration);
        d_speed = mesh_interp_motion_field(d_speed, mk_next->speed, node->motion_frame, mk->duration);
    }

    node->speed_xy += d_speed;
    node->dir_y -= node->speed_z;
    node->pos_x += node->dir_x * node->speed_xy;
    node->pos_y += node->dir_y * node->speed_xy;
    node->pos_z += node->dir_z * node->speed_xy;

    node->rot_x += d_rot_x;
    node->rot_y += d_rot_y;
    node->rot_z += d_rot_z;
    node->scale += d_scale;
    node->u_offset += cfg->uv_step_u;
    node->v_offset += cfg->uv_step_v;

    node->age++;
    node->color_frame++;
    node->motion_frame++;

    if (node->u_offset > 1.0f) {
        node->u_offset -= 1.0f;
    }
    if (node->v_offset > 1.0f) {
        node->v_offset -= 1.0f;
    }
    if (node->rot_x > MESH_PI) {
        node->rot_x -= MESH_TWO_PI;
    }
    if (node->rot_y > MESH_PI) {
        node->rot_y -= MESH_TWO_PI;
    }
    if (node->rot_z > MESH_PI) {
        node->rot_z -= MESH_TWO_PI;
    }
    if (node->rot_x < -MESH_PI) {
        node->rot_x += MESH_TWO_PI;
    }
    /* Preserve original binary behavior applying 2*PI wrap adjustment to rot_x. */
    if (node->rot_y < -MESH_PI) {
        node->rot_x += MESH_TWO_PI;
    }
    if (node->rot_z < -MESH_PI) {
        node->rot_x += MESH_TWO_PI;
    }
}

static void mesh_write_quad_vertex(
    MichMeshVertex *vtx,
    const MichVec4 *pos,
    f32 u_val,
    f32 v_val,
    f32 fog_val
) {
    f32 inv_w = 1.0f / pos->w;
    f32 xy_scale = 16.0f * inv_w;
    u32 z_fixed = mesh_float_to_u32(pos->z * inv_w);
    u32 fog_byte = mesh_float_to_u32(fog_val) & 0xFFU;

    vtx->q = inv_w;
    vtx->s = u_val * inv_w;
    vtx->t = v_val * inv_w;
    vtx->x = (u16)(mesh_float_to_u32(pos->x * xy_scale) & 0xFFFFU);
    vtx->y = (u16)(mesh_float_to_u32(pos->y * xy_scale) & 0xFFFFU);
    vtx->z_packed = (vtx->z_packed & MESH_Z_PRESERVE_MASK) | ((z_fixed & MESH_Z_VALUE_MASK) << 4);
    vtx->fog_adc = (vtx->fog_adc & ~MESH_FOG_VAL_MASK) | (fog_byte << 4);
}

static void mesh_write_particle_quad(
    MichMeshQuadPacket *quad_pkt,
    const MichMeshEffectNode *node,
    const MichVec4 *verts,
    const f32 *fogs
) {
    MichMeshColorKey *ck = mesh_unpack_addr(node->color_key_addr);
    f32 r = ck->r;
    f32 g = ck->g;
    f32 b = ck->b;
    f32 a = ck->a;
    u32 cr;
    u32 cg;
    u32 cb;
    u32 ca;
    s32 v;

    if (ck->next_addr != 0 && ck->duration != 0) {
        MichMeshColorKey *ck_next = mesh_unpack_addr(ck->next_addr);
        f32 t = (f32)node->color_frame;
        f32 dur = (f32)ck->duration;

        r += t * ((ck_next->r - r) / dur);
        g += t * ((ck_next->g - g) / dur);
        b += t * ((ck_next->b - b) / dur);
        a += t * ((ck_next->a - a) / dur);
    }

    cr = mesh_float_to_u32(r);
    cg = mesh_float_to_u32(g);
    cb = mesh_float_to_u32(b);
    ca = mesh_float_to_u32(a);

    for (v = 0; v < 4; v++) {
        quad_pkt->verts[v].r = cr;
        quad_pkt->verts[v].g = cg;
        quad_pkt->verts[v].b = cb;
        quad_pkt->verts[v].a = ca;
    }

    quad_pkt->verts[0].fog_adc = (quad_pkt->verts[0].fog_adc & MESH_ADC_CLEAR_MASK) | MESH_ADC_ENABLE_BIT;
    quad_pkt->verts[1].fog_adc = (quad_pkt->verts[1].fog_adc & MESH_ADC_CLEAR_MASK) | MESH_ADC_ENABLE_BIT;
    quad_pkt->verts[3].fog_adc &= MESH_ADC_CLEAR_MASK;
    quad_pkt->verts[2].fog_adc &= MESH_ADC_CLEAR_MASK;

    mesh_write_quad_vertex(&quad_pkt->verts[0], &verts[0], node->u_offset, node->v_offset, fogs[0]);
    mesh_write_quad_vertex(&quad_pkt->verts[1], &verts[1], node->u_offset + node->uv_size_u, node->v_offset, fogs[1]);
    mesh_write_quad_vertex(&quad_pkt->verts[3], &verts[2], node->u_offset + node->uv_size_u, node->v_offset + node->uv_size_v, fogs[2]);
    mesh_write_quad_vertex(&quad_pkt->verts[2], &verts[3], node->u_offset, node->v_offset + node->uv_size_v, fogs[3]);
}

static s32 mesh_emit_particle_quad(
    const MichMeshEmitterObj *self,
    const MichMeshEffectNode *node,
    const MichMeshMaterial *mat,
    const MichVec4 *unit_origin,
    f32 fog_scale,
    f32 fog_bias,
    MichMeshQuadPacket *quad_pkt
) {
    MichMat44 mvp_mat;
    MichMat44 view_mat;
    MichMat44 rot_mat;
    MichVec4 origin_vec = *unit_origin;
    MichVec4 center_clip;
    MichVec4 rot_vec;
    MichVec4 quad_local[4];
    MichVec4 clips[4];
    f32 fogs[4];
    f32 cx;
    f32 cy;
    f32 cz;
    s32 v;

    MichMat44_SetIdentity(mesh_unpack_addr(g_RenderMatrixDepth));
    Core_UpdateHelper_049(self->rot_x, self->rot_y, self->rot_z);
    Core_Vu0Transform_012(
        self->pos_x + node->pos_x,
        self->pos_y + node->pos_y,
        self->pos_z + node->pos_z
    );
    /* TODO: game_protos.h declares Core_Vu0Transform_003(void), omitting &mvp_mat ($a0). */
    memset(&mvp_mat, 0, sizeof(mvp_mat));
    Core_Vu0Transform_003();
    Core_Vu0Transform_007(mesh_pack_addr(&view_mat));

    sceVu0ApplyMatrix(&center_clip, &view_mat, unit_origin);
    cx = center_clip.x / center_clip.w;
    cy = center_clip.y / center_clip.w;
    cz = center_clip.z / center_clip.w;
    if (cx >= 1.0f || cx <= -1.0f ||
        cy >= 1.0f || cy <= -1.0f ||
        cz >= 1.0f || cz <= -1.0f) {
        return 0;
    }

    if (((mat->flags >> MESH_MAT_FLAG_BILLBOARD_SHIFT) & 1U) == 0U) {
        Core_Vu0Transform_004(mesh_pack_addr(&view_mat));
    } else {
        Core_Vu0Transform_005(mesh_pack_addr(&view_mat));
    }

    sceVu0UnitMatrix(&rot_mat);
    rot_vec.x = node->rot_x;
    rot_vec.y = node->rot_y;
    rot_vec.z = node->rot_z;
    rot_vec.w = 1.0f;
    sceVu0RotMatrix(&rot_mat, &rot_mat, &rot_vec);
    sceVu0MulMatrix(&view_mat, &view_mat, &rot_mat);

    Core_ProcessStep_037(quad_local, &origin_vec, node->scale);
    for (v = 0; v < 4; v++) {
        sceVu0ApplyMatrix(&clips[v], &mvp_mat, &quad_local[v]);
    }
    for (v = 0; v < 4; v++) {
        clips[v].z /= clips[v].w;
    }
    for (v = 0; v < 4; v++) {
        sceVu0ApplyMatrix(&quad_local[v], &view_mat, &quad_local[v]);
    }
    for (v = 0; v < 4; v++) {
        fogs[v] = mesh_eval_fog_factor(clips[v].z, fog_scale, fog_bias);
    }

    mesh_write_particle_quad(quad_pkt, node, quad_local, fogs);
    return 1;
}

s32 Render_Vu0Transform_006(void *obj_a) {
    MichMeshEmitterObj *self = obj_a;
    MichMeshOwner *owner;
    MichMeshOwnerSub *owner_sub;
    MichMeshEmitterConfig *cfg;
    MichMeshMaterial *mat;
    MichMeshBoneTransform *bone_tf = NULL;
    MichMat44 bone_copy;
    MichVec4 unit_origin;
    MichMeshEffectNode *node;
    MichMeshQuadPacket *quad_pkt;
    s32 pkt_addr;
    s32 check_buf;
    s32 use_bone_attach = 0;
    s32 rendered_count = 0;
    f32 fog_scale;
    f32 fog_bias;
    s32 i;

    if (self->phase_step < -1) {
        self->phase_step++;
        return 0;
    }

    Core_GetOrSetField_037();
    Core_UpdateHelper_047();

    cfg = mesh_unpack_addr(self->config_addr);
    if (self->phase_step <= cfg->start_phase) {
        if (self->bone_mat_addr != 0) {
            owner = mesh_unpack_addr(self->owner_addr);
            owner_sub = mesh_unpack_addr(owner->sub_addr);
            bone_tf = mesh_unpack_addr(self->bone_mat_addr);

            if (((owner_sub->flags >> MESH_OWNER_FLAG_ATTACH_SHIFT) & 1U) == 1U) {
                MichVec4 unit_z;
                MichVec4 out_z;

                use_bone_attach = 1;
                sceVu0CopyMatrix(&bone_copy, &bone_tf->world_mat);
                unit_z.x = 0.0f;
                unit_z.y = 0.0f;
                unit_z.z = 1.0f;
                unit_z.w = 1.0f;
                sceVu0ApplyMatrix(&out_z, &bone_copy, &unit_z);
                (void)out_z;
            }
        }

        for (i = 0; i < cfg->spawn_count; i++) {
            if (g_EffectListHead == NULL) {
                break;
            }
            if (self->active_count >= cfg->max_active) {
                break;
            }
            mesh_spawn_particle(self, cfg, &bone_copy, use_bone_attach, bone_tf);
        }
    }

    if (self->phase_step < cfg->end_phase) {
        self->phase_step++;
    } else {
        self->phase_step = 0;
    }

    if (self->particle_count == 0) {
        if (self->active_count >= cfg->max_active) {
            self->particle_count = -1;
        }
        Core_UpdateHelper_048();
        Core_GetOrSetField_038();
        return 0;
    }

    mat = mesh_unpack_addr(self->mat_addr);
    check_buf = g_CoreBuffer_002 + (self->particle_count * (s32)sizeof(MichMeshQuadPacket)) + 0x20;
    if (((mat->flags >> MESH_MAT_FLAG_ALPHA_SHIFT) & 1U) != 0U) {
        check_buf += 0x30;
    }
    if (check_buf >= g_RenderGpState_007) {
        Core_UpdateHelper_048();
        Core_GetOrSetField_038();
        return 0;
    }

    unit_origin.x = 0.0f;
    unit_origin.y = 0.0f;
    unit_origin.z = 0.0f;
    unit_origin.w = 1.0f;

    fog_scale = MESH_FOG_MAX_FACTOR / (g_RenderBuffer_002[0] - g_RenderBuffer_003[0]);
    fog_bias = (MESH_FOG_MAX_FACTOR * g_RenderBuffer_003[0]) / (g_RenderBuffer_003[0] - g_RenderBuffer_002[0]);

    pkt_addr = (s32)g_CoreGpState_007;
    quad_pkt = mesh_unpack_addr(pkt_addr + 0x20);

    node = mesh_unpack_addr(self->active_head_addr);
    while (node != NULL) {
        if (node->age >= cfg->max_life) {
            MichMeshEffectNode *next_node = mesh_unpack_addr(node->next_addr);

            if (node->prev_addr == 0) {
                self->active_head_addr = node->next_addr;
            }
            if (next_node == NULL) {
                self->active_tail_addr = 0;
            }
            Core_UpdateHelper_012(node);
            self->particle_count--;
            node = next_node;
            continue;
        }

        mesh_step_particle_anim(node, cfg);
        if (mesh_emit_particle_quad(self, node, mat, &unit_origin, fog_scale, fog_bias, quad_pkt) != 0) {
            rendered_count++;
            quad_pkt++;
        }
        node = mesh_unpack_addr(node->next_addr);
    }

    Core_UpdateHelper_048();
    Core_GetOrSetField_038();

    if (self->particle_count == 0) {
        owner = mesh_unpack_addr(self->owner_addr);
        owner_sub = mesh_unpack_addr(owner->sub_addr);
        if (self->active_count >= (s32)owner_sub->max_active_frames - 1) {
            self->particle_count = -1;
        }
        return 0;
    }

    g_CoreGpState_007 = (u32)(pkt_addr + 0x20 + (rendered_count * (s32)sizeof(MichMeshQuadPacket)));
    g_CoreBuffer_002 += 0x20 + (rendered_count * (s32)sizeof(MichMeshQuadPacket));

    if (((mat->flags >> MESH_MAT_FLAG_ALPHA_SHIFT) & 1U) != 0U) {
        Core_ProcessStep_032(mesh_unpack_addr(pkt_addr), 4, rendered_count, 0, 0, 0, 0);
    } else {
        Core_ProcessStep_034(mesh_unpack_addr(pkt_addr), 4, rendered_count, 0, 0, 0, 0);
    }

    Core_ProcessStep_076(
        mesh_pack_addr(&g_DisplayBufferState[g_RenderViewContext << 10]),
        pkt_addr,
        0
    );

    if (((mat->flags >> MESH_MAT_FLAG_ALPHA_SHIFT) & 1U) == 1U) {
        Core_ProcessStep_029(mesh_pack_addr(self));
    }

    return 0;
}

void Render_GetOrSetField_010(f32 scalar_a, f32 scalar_b) {
    g_RenderBuffer_002[0] = scalar_a;
    g_RenderBuffer_003[0] = scalar_b;
}

s32 Render_ProcessStep_094(s32 val_a, s32 val_b) {
    MichMeshGsSetup *setup = mesh_unpack_addr(val_a);
    s32 ret = Core_GsDisplaySetup_004(setup);

    if (val_b == 2) {
        setup->reg_alpha = (setup->reg_alpha & ~MESH_GS_ALPHA_CLEAR_MASK) | MESH_GS_ALPHA_VAL_ADDITIVE;
    } else {
        setup->reg_alpha = (setup->reg_alpha & ~MESH_GS_ALPHA_CLEAR_MASK) | MESH_GS_ALPHA_VAL_NORMAL;
    }

    setup->reg_test &= ~1ULL;
    setup->reg_clamp = (setup->reg_clamp & ~MESH_GS_REG40_CLEAR_MASK) | MESH_GS_REG40_SET_VAL;
    setup->reg_50 &= ~1ULL;
    return ret;
}

void Render_ProcessStep_095(s32 val_a, s32 val_b) {
    MichMeshGsSetup *setup = mesh_unpack_addr(val_a);

    Core_ProcessStep_081(setup, val_b, 0, 0, 0, 0);
    setup->reg_alpha &= ~MESH_GS_BIT_32;
    if (val_b == 0) {
        setup->reg_alpha |= MESH_GS_BIT_32;
    }
}

void Render_ProcessStep_096(s32 val_a, s32 val_b) {
    MichMeshGsSetup *setup = mesh_unpack_addr(val_a);

    Core_ProcessStep_083(setup, val_b, 0, 0);
    setup->reg_alpha &= ~MESH_GS_BIT_16;
    if (val_b != 0) {
        setup->reg_alpha |= MESH_GS_BIT_16;
    }
}

s32 Render_ProcessStep_097(s32 val_a, s32 val_b) {
    MichMeshEmitterObj *emitters;
    MichMeshEffectNode *effects;
    s32 i;

    if (g_TaskQueueActiveFlag != 0) {
        return 0;
    }

    g_CoreGpState_005 = (u32)val_b;
    g_TaskQueueActiveFlag = Boot_ProcessStep_007(val_b * (s32)sizeof(MichMeshEmitterObj));
    g_RenderGpState_007 = val_a;
    g_CoreGpState_008 = (u32)Boot_ProcessStep_007(val_a);
    g_CoreGpState_009 = (u32)Boot_ProcessStep_007(val_a);
    g_RenderBuffer_001 = Boot_ProcessStep_007(MESH_EFFECT_POOL_COUNT * (s32)sizeof(MichMeshEffectNode));

    emitters = mesh_unpack_addr(g_TaskQueueActiveFlag);
    for (i = val_b - 1; i >= 0; i--) {
        MichMeshEmitterObj *em = &emitters[i];
        void *em_raw = em;

        em->owner_addr = 0;
        em->reserved_04 = 0;
        em->mat_addr = 0;
        em->prev_link_addr = 0;
        em->next_link_addr = 0;
        em->active_count = 0;
        em->task_state = 3;
        TaskList_PushFront(em_raw);
    }

    effects = mesh_unpack_addr(g_RenderBuffer_001);
    for (i = MESH_EFFECT_POOL_COUNT - 1; i >= 0; i--) {
        MichMeshEffectNode *eff = &effects[i];
        void *eff_raw = eff;

        eff->pos_x = 0.0f;
        eff->pos_y = 0.0f;
        eff->pos_z = 0.0f;
        eff->dir_x = 0.0f;
        eff->dir_y = 0.0f;
        eff->dir_z = 0.0f;
        eff->scale = 0.0f;
        eff->speed_xy = 0.0f;
        eff->age = 0;
        eff->prev_addr = 0;
        eff->next_addr = 0;
        EffectList_PushFront(eff_raw);
    }

    return 0;
}

s32 Render_ProcessStep_098(s32 val_a, s32 val_b) {
    MichMeshViewportCfg *vp = mesh_unpack_addr(val_a);

    vp->mode_flag = (u8)val_b;
    if ((val_b & 0xFF) == 1) {
        vp->param_a90c = MESH_VP_A90C_MODE1;
        vp->param_a910 = MESH_VP_A910_MODE1;
        vp->param_a914 = MESH_VP_A914_MODE1;
        vp->param_a918 = MESH_VP_A918_MODE1;
        vp->param_a91c = MESH_VP_A91C_MODE1;
    } else {
        vp->param_a90c = MESH_VP_A90C_DEFAULT;
        vp->param_a918 = MESH_VP_A918_DEFAULT;
        vp->param_a914 = MESH_VP_A914_DEFAULT;
        vp->param_a910 = vp->param_a918 + (vp->param_a90c / 2);
        vp->param_a91c = MESH_VP_A91C_DEFAULT;
    }
    return Render_UpdateStateMachine_001(val_a);
}
