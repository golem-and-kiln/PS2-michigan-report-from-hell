/* Core actor ring buffers, 3D audio panning, GS sprite packets, and particle emitters. */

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
#include "actor/actor_core.h"

#define ACTOR_PI        3.1415927f
#define ACTOR_TWO_PI    6.2831855f
#define ACTOR_HALF_PI   1.5707964f
#define ACTOR_QUARTER_PI 0.7853982f
#define ACTOR_EPSILON   1.0e-5f

static void *actor_decode_ptr(s32 addr) {
    uintptr_t raw = (uintptr_t)(u32)addr;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static s32 actor_encode_ptr(void *obj) {
    uintptr_t raw = 0;

    memcpy(&raw, &obj, sizeof(raw));
    return (s32)(u32)raw;
}

static f32 actor_rand_unit_plus_one(void) {
    s32 r = rand() % 10000000;
    return 1.0f + ((f32)r * 1.0e-7f);
}

static f32 actor_wrap_angle_pi(f32 angle) {
    while (angle > ACTOR_PI) {
        angle -= ACTOR_TWO_PI;
    }
    while (angle < -ACTOR_PI) {
        angle += ACTOR_TWO_PI;
    }
    return angle;
}

static void actor_set_gs_alpha_bits(u64 *reg, u64 a, u64 b, u64 c, u64 d, u64 fix) {
    u64 v = *reg;

    v = (v & ~0x03ULL) | (a & 0x03ULL);
    v = (v & ~0x0CULL) | ((b & 0x03ULL) << 2);
    v = (v & ~0x30ULL) | ((c & 0x03ULL) << 4);
    v = (v & ~0xC0ULL) | ((d & 0x03ULL) << 6);
    v = (v & ~(0xFFULL << 32)) | ((fix & 0xFFULL) << 32);
    *reg = v;
}

static void actor_set_gs_prim_bits(u64 *reg, u64 bit5, u64 field6) {
    u64 v = *reg;

    v &= ~0x01ULL;
    v &= ~0x1CULL;
    v = (v & ~0x20ULL) | ((bit5 & 0x01ULL) << 5);
    v = (v & ~0x1C0ULL) | ((field6 & 0x07ULL) << 6);
    v &= ~0x200ULL;
    v &= ~(0x03ULL << 19);
    v &= ~(0xFFFULL << 32);
    *reg = v;
}

static void actor_init_sprite_quad(MichActorSpriteVertex *verts, s16 y_offset) {
    static const f32 s_coords[4][2] = {
        { 0.0f, 0.0f },
        { 1.0f, 0.0f },
        { 0.0f, 1.0f },
        { 1.0f, 1.0f }
    };
    s32 i;

    for (i = 0; i < 4; i++) {
        s32 raw_y = (i < 2) ? (0x1000 - (s32)y_offset) : ((s32)y_offset + 0x1000);
        verts[i].stq[0] = s_coords[i][0];
        verts[i].stq[1] = s_coords[i][1];
        verts[i].stq[2] = 1.0f;
        verts[i].rgba[0] = 0x80U;
        verts[i].rgba[1] = 0x80U;
        verts[i].rgba[2] = 0x80U;
        verts[i].rgba[3] = 0x80U;
        verts[i].x_20 = ((i & 1) == 0) ? 0x6C00U : 0x9400U;
        verts[i].y_24 = (u16)(raw_y << 3);
        verts[i].z_28 = -1;
        verts[i].xyz_flags_2c &= ~0x8000U;
    }
}

static void actor_init_quad_positions(MichActorQuadVertex *quad, f32 half_size) {
    quad[0].x = -half_size;
    quad[0].y = -half_size;
    quad[0].z = 0.0f;
    quad[0].w = 1.0f;
    quad[0].q = 1.0f;

    quad[1].x = half_size;
    quad[1].y = -half_size;
    quad[1].z = 0.0f;
    quad[1].w = 1.0f;
    quad[1].q = 1.0f;

    quad[2].x = -half_size;
    quad[2].y = half_size;
    quad[2].z = 0.0f;
    quad[2].w = 1.0f;
    quad[2].q = 1.0f;

    quad[3].x = half_size;
    quad[3].y = half_size;
    quad[3].z = 0.0f;
    quad[3].w = 1.0f;
    quad[3].q = 1.0f;
}

static void actor_init_particle_matrix(f32 *mat, f32 color_val) {
    s32 i;

    mat[0] = 0.0f;
    mat[1] = 0.0f;
    mat[2] = 0.0f;
    mat[3] = 1.0f;
    mat[4] = 0.0f;
    mat[5] = 0.0f;
    mat[6] = 0.0f;
    mat[7] = 1.0f;
    mat[8] = 0.0f;
    mat[9] = 0.0f;
    mat[10] = 0.0f;
    mat[11] = 1.0f;

    for (i = 0; i < 4; i++) {
        mat[12 + i * 4 + 0] = color_val;
        mat[12 + i * 4 + 1] = color_val;
        mat[12 + i * 4 + 2] = color_val;
    }
}

s32 Actor_UpdateHelper_001(void) {
    Movie_MpegIpuStep_003(g_MovieBuffer_008);
    return 1;
}

s32 Actor_UpdateHelper_002(void) {
    Movie_MpegIpuStep_004(g_MovieBuffer_008);
    return 1;
}

s32 Actor_UpdateHelper_003(s32 val_a, s32 val_b) {
    u64 buf[2];
    MichActorMovieInfo *out = actor_decode_ptr(val_b);

    (void)val_a;
    Movie_MpegIpuStep_005(g_MovieBuffer_008, actor_encode_ptr(buf));
    out->info_08 = buf[0];
    out->info_10 = buf[1];
    return 1;
}

s32 Actor_ProcessStep_001(s32 val_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e, s32 val_f, s32 val_g, s32 val_h) {
    u8 *dst1 = actor_decode_ptr(val_a);
    u8 *dst2 = actor_decode_ptr(val_c);
    u8 *src1 = actor_decode_ptr(val_e);
    u8 *src2 = actor_decode_ptr(val_g);
    s32 total = val_f + val_h;

    if ((val_b + val_d) < total) {
        return 0;
    }

    if (val_f < val_b) {
        s32 rem1 = val_b - val_f;

        memcpy(dst1, src1, (size_t)val_f);
        if (val_h < rem1) {
            memcpy(dst1 + val_f, src2, (size_t)val_h);
        } else {
            memcpy(dst1 + val_f, src2, (size_t)rem1);
            memcpy(dst2, src2 + rem1, (size_t)(val_h - rem1));
        }
        return total;
    }

    memcpy(dst1, src1, (size_t)val_b);
    memcpy(dst2, src1 + val_b, (size_t)(val_f - val_b));
    memcpy(dst2 + (val_f - val_b), src2, (size_t)val_h);
    return total;
}

s32 Actor_ProcessStep_002(void *obj_a, s32 val_b, s32 val_c, s32 val_d) {
    MichActorRingQueue *queue = obj_a;

    queue->base_ptr_00 = val_b;
    queue->entries_04 = val_c;
    queue->read_idx_08 = 0;
    queue->count_0c = 0;
    queue->capacity_10 = val_d;

    if (val_d > 0) {
        MichActorRingEntry *entries = actor_decode_ptr(val_c);
        s32 i;

        for (i = 0; i < val_d; i++) {
            entries[i].state_00 = 0;
        }
    }
    return 0;
}

void Actor_GetOrSetField_001(void) {
}

s32 Actor_GetOrSetField_002(void *obj_a) {
    MichActorRingQueue *queue = obj_a;

    queue->read_idx_08 = 0;
    queue->count_0c = 0;
    return 0;
}

s32 Actor_GetOrSetField_003(void *obj_a) {
    MichActorRingQueue *queue = obj_a;

    return (queue->count_0c == queue->capacity_10) ? 1 : 0;
}

s32 Actor_ProcessStep_003(s32 val_a) {
    MichActorRingQueue *queue = actor_decode_ptr(val_a);
    MichActorRingEntry *entries = actor_decode_ptr(queue->entries_04);

    SCE__DIntr();
    entries[queue->read_idx_08].state_00 = 2;
    queue->count_0c++;
    queue->read_idx_08 = (queue->read_idx_08 + 1) % queue->capacity_10;
    return EIntr();
}

s32 Actor_UpdateHelper_004(s32 val_a) {
    MichActorRingQueue *queue = actor_decode_ptr(val_a);

    if (Actor_GetOrSetField_003(queue) != 0) {
        return 0;
    }
    return queue->base_ptr_00 + (queue->read_idx_08 * 0x168000);
}

s32 Actor_GetOrSetField_004(void *obj_a) {
    MichActorRingQueue *queue = obj_a;

    return (queue->count_0c == 0) ? 1 : 0;
}

s32 Actor_ProcessStep_004(s32 val_a) {
    MichActorRingQueue *queue = actor_decode_ptr(val_a);
    MichActorRingEntry *entries;
    s32 idx;

    if (Actor_GetOrSetField_004(queue) != 0) {
        return 0;
    }
    entries = actor_decode_ptr(queue->entries_04);
    idx = (queue->capacity_10 + (queue->read_idx_08 - queue->count_0c)) % queue->capacity_10;
    return actor_encode_ptr(&entries[idx]);
}

void Actor_GetOrSetField_005(void *obj_a) {
    MichActorRingQueue *queue = obj_a;

    if (queue->count_0c > 0) {
        queue->count_0c--;
    }
}

s32 Actor_UpdateHelper_005(void) {
    f32 val = actor_rand_unit_plus_one();
    s32 bits = 0;

    memcpy(&bits, &val, sizeof(bits));
    return bits;
}

s32 Actor_TrigCalc_001(s32 val_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e, f32 scalar_a, f32 scalar_b) {
    f32 *src_pos = actor_decode_ptr(val_b);
    s16 *out_left = actor_decode_ptr(val_c);
    s16 *out_right = actor_decode_ptr(val_d);
    f32 diff[4];
    f32 sum = 0.0f;
    f32 dist;
    f32 vol;
    f32 rel_angle;

    diff[0] = g_RenderGpState_015;
    diff[1] = g_RenderGpState_016;
    diff[2] = g_RenderGpState_017;
    diff[3] = 1.0f;
    sceVu0SubVector(diff, diff, src_pos);
    sceVu0MulVector(diff, diff, diff);

    if ((val_e & 1) != 0) {
        sum += diff[0];
    }
    if ((val_e & 2) != 0) {
        sum += diff[1];
    }
    if ((val_e & 4) != 0) {
        sum += diff[2];
    }
    dist = sqrtf(sum);

    if (dist < scalar_a) {
        vol = (f32)val_a;
    } else if (dist <= scalar_b) {
        f32 t = (dist - scalar_a) / (ACTOR_EPSILON + (scalar_b - scalar_a));
        vol = (f32)val_a - ((f32)val_a * t);
    } else {
        vol = 0.0f;
    }

    diff[0] = g_RenderGpState_015;
    diff[1] = g_RenderGpState_016;
    diff[2] = g_RenderGpState_017;
    diff[3] = 1.0f;
    sceVu0SubVector(diff, src_pos, diff);

    rel_angle = atan2f(diff[0], diff[2]) - g_FieldGpState_008;
    rel_angle = actor_wrap_angle_pi(rel_angle);

    if (rel_angle > ACTOR_HALF_PI) {
        rel_angle = ACTOR_HALF_PI - (rel_angle - ACTOR_HALF_PI);
    }
    if (rel_angle < -ACTOR_HALF_PI) {
        f64 half_pi_d = (f64)ACTOR_HALF_PI;
        rel_angle = (f32)(-half_pi_d + (fabs((f64)rel_angle) - half_pi_d));
    }

    if ((rel_angle * 0.5f) < 0.0f) {
        rel_angle = (rel_angle * 0.5f) - ACTOR_QUARTER_PI;
    } else {
        rel_angle = (rel_angle * 0.5f) + ACTOR_QUARTER_PI;
    }
    rel_angle = actor_wrap_angle_pi(rel_angle);

    if (rel_angle > 0.0f) {
        *out_left = (s16)abs((s32)(vol * sinf(rel_angle)));
        *out_right = (s16)abs((s32)(vol * cosf(rel_angle)));
    } else {
        *out_left = (s16)abs((s32)(vol * cosf(rel_angle)));
        *out_right = (s16)abs((s32)(vol * sinf(rel_angle)));
    }
    return 0;
}

s32 Actor_UpdateHelper_006(s32 val_a) {
    MichActorGsDualState *state = actor_decode_ptr(val_a);

    Core_GsDisplaySetup_004(state);
    Core_GsDisplaySetup_004(&state->mid_58[8]);
    state->reg_50 &= ~1ULL;
    state->reg_b0 &= ~1ULL;
    Actor_ProcessStep_005(state, 0);
    return 0;
}

void Actor_ProcessStep_005(void *obj_a, s32 val_b) {
    MichActorGsDualState *state = obj_a;

    if (val_b == 0) {
        actor_set_gs_alpha_bits(&state->reg_20, 0ULL, 1ULL, 0ULL, 1ULL, ACTOR_GS_ALPHA_STD_FIX);
        actor_set_gs_alpha_bits(&state->reg_80, 0ULL, 1ULL, 0ULL, 1ULL, ACTOR_GS_ALPHA_STD_FIX);
    } else if (val_b == 1) {
        actor_set_gs_alpha_bits(&state->reg_20, 0ULL, 2ULL, 0ULL, 1ULL, ACTOR_GS_ALPHA_STD_FIX);
        actor_set_gs_alpha_bits(&state->reg_80, 0ULL, 2ULL, 0ULL, 1ULL, ACTOR_GS_ALPHA_STD_FIX);
    } else if (val_b == 2) {
        actor_set_gs_alpha_bits(&state->reg_20, 1ULL, 0ULL, 0ULL, 2ULL, ACTOR_GS_ALPHA_STD_FIX);
        actor_set_gs_alpha_bits(&state->reg_80, 1ULL, 0ULL, 0ULL, 2ULL, ACTOR_GS_ALPHA_STD_FIX);
    }
}

s32 Actor_UpdateHelper_007(void *obj_a) {
    MichActorQuadGifHeader *hdr = obj_a;

    hdr->header_00 = 0x20000002ULL;
    hdr->pad_08 = 0ULL;
    hdr->tag_lo_10 = ACTOR_GIF_PRE_TAG_LO;
    hdr->tag_hi_18 = ACTOR_GIF_PRE_TAG_HI;
    hdr->addr_28 = 0x15ULL;

    hdr->header_30 = 0x20000002ULL;
    hdr->pad_38 = 0ULL;
    hdr->tag_lo_40 = ACTOR_GIF_PRE_TAG_LO;
    hdr->tag_hi_48 = ACTOR_GIF_PRE_TAG_HI;
    hdr->addr_58 = 0x15ULL;

    Actor_ProcessStep_006(obj_a, 0, 0);
    return 0;
}

void Actor_ProcessStep_006(void *obj_a, s32 val_b, s32 val_c) {
    MichActorQuadGifHeader *hdr = obj_a;
    u64 bit5 = (u64)(val_b & 1);
    u64 field6 = (u64)(val_c & 7);

    actor_set_gs_prim_bits(&hdr->reg_20, bit5, field6);
    actor_set_gs_prim_bits(&hdr->reg_50, bit5, field6);
}

void Actor_GetOrSetField_006(void *obj_a) {
    MichActorSpritePacket *pkt = obj_a;

    pkt->target_ptr_1e0 = 0;
}

s32 Actor_ProcessStep_007(s32 val_a) {
    MichActorSpritePacket *pkt = actor_decode_ptr(val_a);

    pkt->header_00 = ACTOR_GIF_PRE_HEADER;
    pkt->pad_08 = 0ULL;
    pkt->tag_lo_10 = ACTOR_GIF_QUAD_TAG_LO;
    pkt->tag_hi_18 = ACTOR_GIF_QUAD_TAG_HI;
    Actor_ProcessStep_008(pkt, 0);

    actor_init_sprite_quad(pkt->verts_a_30, g_MathBuffer_001);
    actor_init_sprite_quad(pkt->verts_b_f0, g_MathBuffer_001);
    return 0;
}

void Actor_GetOrSetField_007(void *obj_a, s32 val_b) {
    MichActorSpritePacket *pkt = obj_a;

    pkt->target_ptr_1e0 = val_b;
}

void Actor_ProcessStep_008(void *obj_a, s32 val_b) {
    MichActorSpritePacket *pkt = obj_a;
    u64 mod = (val_b != 0) ? (ACTOR_GIF_QUAD_MOD_ON << 47) : (ACTOR_GIF_QUAD_MOD_OFF << 47);
    u64 mask = ~(ACTOR_GIF_QUAD_MOD_MASK << 47);

    pkt->tag_lo_10 = (pkt->tag_lo_10 & mask) | mod;
    {
        u64 *second_tag = actor_decode_ptr(actor_encode_ptr(pkt) + 0x100);
        *second_tag = (*second_tag & mask) | mod;
    }
}

f32 Actor_ProcessStep_009(s32 val_a, void *obj_b, s32 val_c) {
    MichActorQuadVertex *quad = obj_b;
    f32 half = 0.5f * (f32)val_c;

    (void)val_a;
    actor_init_quad_positions(quad, half);
    quad[0].u = 0.0f;
    quad[0].v = 1.0f;
    quad[0].uv_pad_18 = 0U;

    quad[1].u = 0.0f;
    quad[1].v = 0.0f;
    quad[1].uv_pad_18 = 0U;

    quad[2].u = 1.0f;
    quad[2].v = 1.0f;
    quad[2].uv_pad_18 = 0U;

    quad[3].u = 1.0f;
    quad[3].v = 0.0f;
    quad[3].uv_pad_18 = 0U;
    return 0.0f;
}

s32 Actor_ProcessStep_010(void *obj_a, s32 val_b) {
    MichActorParticleEmitter *emitter = obj_a;
    s32 i;

    emitter->count_358 = val_b;
    emitter->gif_array_3ac = Boot_ProcessStep_007(val_b << 9);
    emitter->particles_3a8 = Boot_ProcessStep_007(val_b * (s32)ACTOR_PARTICLE_STRIDE);

    for (i = 0; i < emitter->count_358; i++) {
        u8 *gif_base = actor_decode_ptr(emitter->gif_array_3ac);
        u8 *part_base = actor_decode_ptr(emitter->particles_3a8);
        MichActorSpritePacket *pkt = actor_decode_ptr(actor_encode_ptr(gif_base) + (i * (s32)ACTOR_GIF_QUAD_STRIDE));
        MichActorParticle *p = actor_decode_ptr(actor_encode_ptr(part_base) + (i * (s32)ACTOR_PARTICLE_STRIDE));
        f32 rgb_val = ((rand() & 1) != 0) ? 75.0f : 0.0f;
        f32 alpha_val;

        Actor_GetOrSetField_006(pkt);
        Actor_ProcessStep_007(actor_encode_ptr(pkt));
        Actor_ProcessStep_008(pkt, 1);
        Actor_GetOrSetField_007(pkt, actor_encode_ptr(p->quad_70));

        actor_init_particle_matrix(p->mat_00, rgb_val);
        alpha_val = 64.0f * actor_rand_unit_plus_one();
        p->color_30[3] = alpha_val;
        p->color_30[7] = alpha_val;
        p->color_30[11] = alpha_val;
        p->color_30[15] = alpha_val;

        Actor_ProcessStep_009(actor_encode_ptr(emitter), p->quad_70, 0x96);
        p->flags_104 = 0;
        p->spin_fc = 0.0f;
        p->rot_f8 = 0.0f;
        p->dir_f4 = 0.0f;
        p->vel_f0 = 0.0f;
        p->mat_00[9] = ACTOR_TWO_PI * (actor_rand_unit_plus_one() - 1.0f);
        p->mat_00[8] = ACTOR_PI * (actor_rand_unit_plus_one() - 1.0f);
        p->life_100 = actor_rand_unit_plus_one();
        p->mat_00[4] = 1000000.0f;
        p->mat_00[6] = 180.0f - (90.0f * actor_rand_unit_plus_one());
        p->mat_00[7] = 1.0f;
    }

    Actor_GetOrSetField_008(emitter, 0.0f, 0.0f, 0.0f);
    emitter->mode_flags_37c = 0;
    emitter->vec_380[0] = 0.0f;
    emitter->vec_380[1] = 0.0f;
    emitter->vec_380[2] = 1.0f;
    emitter->vec_380[3] = 12.0f;
    emitter->fade_alpha_398 = 0.0f;

    Anim_ProcessStep_028(emitter->anim_3c0, ACTOR_COL_NODE_TAG, 0, 0, 0);
    emitter->bounds_3f0[0] = 50.0f;
    emitter->bounds_3f0[1] = 95.0f;
    emitter->bounds_3f0[2] = 50.0f;
    emitter->offset_430[0] = 0.0f;
    emitter->offset_430[1] = 95.0f;
    emitter->offset_430[2] = 0.0f;

    Actor_UpdateHelper_007(emitter);
    Actor_ProcessStep_006(emitter, 1, 1);
    Audio_ProcessStep_011(emitter->audio_290, 0, 0, 0, 0, 0, 0);
    Actor_UpdateHelper_006(actor_encode_ptr(&emitter->gs_60));
    Actor_ProcessStep_005(&emitter->gs_60, 0);
    Audio_UpdateHelper_012(actor_encode_ptr(emitter->audio_120));
    Audio_ProcessStep_014(emitter->audio_120, 0);
    Audio_UpdateHelper_012(actor_encode_ptr(emitter->audio_180));
    Audio_ProcessStep_014(emitter->audio_180, 1);
    Audio_UpdateHelper_013(actor_encode_ptr(emitter->audio_1e0));
    Audio_ProcessStep_015(emitter->audio_1e0, 1);
    return 0;
}

void Actor_ProcessStep_011(s32 val_a) {
    MichActorParticleEmitter *emitter = actor_decode_ptr(val_a);

    Audio_UpdateHelper_008(emitter->audio_240);
    if (emitter->gif_array_3ac != 0) {
        Boot_ProcessStep_009(emitter->gif_array_3ac);
    }
    if (emitter->particles_3a8 != 0) {
        Boot_ProcessStep_009(emitter->particles_3a8);
    }
    emitter->gif_array_3ac = 0;
    emitter->particles_3a8 = 0;
    emitter->tim2_buf_350 = 0;
    emitter->load_task_354 = 0;
    emitter->state_35c = 0;
}

s32 Actor_ProcessStep_012(void *obj_a, s32 val_b, s32 val_c) {
    MichActorParticleEmitter *emitter = obj_a;

    if (emitter->state_35c == 1) {
        if (Core_UpdateHelper_016(emitter->load_task_354) != 0) {
            void *disp_raw = g_DisplayBufferState;
            u8 *disp_bytes = disp_raw;

            Audio_UpdateHelper_009(emitter->audio_240, emitter->tim2_buf_350);
            Audio_ProcessStep_012(emitter->audio_290, emitter->audio_240);
            Audio_GetOrSetField_008(actor_encode_ptr(emitter->audio_240),
                                    actor_encode_ptr(disp_bytes + (g_RenderViewContext << 12)));
            emitter->state_35c = 2;
            emitter->anim_timer_3a0 = 0;
            emitter->anim_duration_3a4 = 0x3C;
        }
    } else if (emitter->state_35c == 0) {
        Actor_ProcessStep_010(emitter, 0x32);
        emitter->load_task_354 = Core_ProcessStep_063(actor_decode_ptr(val_b), val_c, &emitter->tim2_buf_350, 0);
        if (emitter->load_task_354 >= 0) {
            emitter->state_35c = 1;
        }
    }
    return 0;
}

s32 Actor_GetOrSetField_008(void *obj_a, f32 scalar_a, f32 scalar_b, f32 scalar_c) {
    MichActorParticleEmitter *emitter = obj_a;

    emitter->pos_360[0] = scalar_a;
    emitter->pos_360[1] = scalar_b;
    emitter->pos_360[2] = scalar_c;
    return 0;
}

s32 Actor_GetOrSetField_009(void) {
    return 0;
}

s32 Actor_GetOrSetField_010(void *obj_a, s32 val_b) {
    MichActorParticleEmitter *emitter = obj_a;

    emitter->state_35c = val_b;
    return 0;
}

s32 Actor_GetOrSetField_011(void *obj_a) {
    MichActorParticleEmitter *emitter = obj_a;

    return emitter->state_35c;
}

void Actor_GetOrSetField_012(void *obj_a) {
    MichActorBurstEmitter *burst = obj_a;

    burst->node_addr_00 = 0;
    burst->gif_array_04 = 0;
    burst->particles_08 = 0;
    burst->count_18 = 0xF;
}

s32 Actor_ProcessStep_013(s32 val_a, void *obj_b, s32 val_c) {
    MichActorQuadVertex *quad = obj_b;
    f32 half = (f32)val_c / 2.0f;
    s32 variant;

    (void)val_a;
    actor_init_quad_positions(quad, half);
    variant = rand() % 3;
    if (variant == 0) {
        quad[0].u = 1.0f;
        quad[0].v = 0.0f;
        quad[1].u = 1.0f;
        quad[1].v = 1.0f;
        quad[2].u = 0.0f;
        quad[2].v = 0.0f;
        quad[3].u = 0.0f;
        quad[3].v = 1.0f;
    } else if (variant == 1) {
        quad[0].u = 0.0f;
        quad[0].v = 1.0f;
        quad[1].u = 0.0f;
        quad[1].v = 0.0f;
        quad[2].u = 1.0f;
        quad[2].v = 1.0f;
        quad[3].u = 1.0f;
        quad[3].v = 0.0f;
    } else if (variant == 2) {
        quad[0].u = 0.0f;
        quad[0].v = 0.0f;
        quad[1].u = 1.0f;
        quad[1].v = 0.0f;
        quad[2].u = 0.0f;
        quad[2].v = 1.0f;
        quad[3].u = 1.0f;
        quad[3].v = 1.0f;
    }
    return 0;
}

s32 Actor_ProcessStep_014(void *obj_a, s32 val_b, s32 val_c) {
    MichActorBurstEmitter *burst = obj_a;
    s32 i;

    burst->node_addr_00 = val_b;
    burst->tex_src_0c = val_c;
    burst->gif_array_04 = Boot_ProcessStep_007(burst->count_18 << 9);
    burst->particles_08 = Boot_ProcessStep_007(burst->count_18 * (s32)ACTOR_PARTICLE_STRIDE);

    for (i = 0; i < burst->count_18; i++) {
        u8 *gif_base = actor_decode_ptr(burst->gif_array_04);
        u8 *part_base = actor_decode_ptr(burst->particles_08);
        MichActorSpritePacket *pkt = actor_decode_ptr(actor_encode_ptr(gif_base) + (i * (s32)ACTOR_GIF_QUAD_STRIDE));
        MichActorParticle *p = actor_decode_ptr(actor_encode_ptr(part_base) + (i * (s32)ACTOR_PARTICLE_STRIDE));
        f32 size_f;

        Actor_GetOrSetField_006(pkt);
        Actor_ProcessStep_007(actor_encode_ptr(pkt));
        Actor_ProcessStep_008(pkt, 1);
        Actor_GetOrSetField_007(pkt, actor_encode_ptr(p->quad_70));

        actor_init_particle_matrix(p->mat_00, 128.0f);
        p->color_30[3] = 3.0f * actor_rand_unit_plus_one();
        p->color_30[7] = 3.0f * actor_rand_unit_plus_one();
        p->color_30[11] = 3.0f * actor_rand_unit_plus_one();
        p->color_30[15] = 3.0f * actor_rand_unit_plus_one();

        size_f = burst->scale_10 * actor_rand_unit_plus_one();
        Actor_ProcessStep_013(actor_encode_ptr(burst), p->quad_70, (s32)size_f);
        p->flags_104 = 0;
        p->vel_f0 = actor_rand_unit_plus_one();
        p->dir_f4 = actor_rand_unit_plus_one();
        p->rot_f8 = actor_rand_unit_plus_one();
        p->spin_fc = actor_rand_unit_plus_one();
        p->mat_00[9] = ACTOR_TWO_PI * (actor_rand_unit_plus_one() - 1.0f);
        p->life_100 = actor_rand_unit_plus_one();
    }
    return 0;
}

void Actor_UpdateHelper_008(void *obj_a) {
    MichActorBurstEmitter *burst = obj_a;

    burst->node_addr_00 = 0;
    if (burst->gif_array_04 != 0) {
        Boot_ProcessStep_009(burst->gif_array_04);
    }
    if (burst->particles_08 != 0) {
        Boot_ProcessStep_009(burst->particles_08);
    }
    Actor_GetOrSetField_012(burst);
}
