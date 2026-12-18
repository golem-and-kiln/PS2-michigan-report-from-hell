/* Audio footprint/trigger helpers and voice ADPCM bank/stream RPC driver. */

#include <stddef.h>
#include <string.h>

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "audio/voice_adpcm.h"
#include "sdk/ee_sdk.h"
#include "game_protos.h"

STATIC_ASSERT(offsetof(VoiceRotateObj, target_id_d68) == 0xD68, "voice_rot_d68");
STATIC_ASSERT(offsetof(VoiceRotateObj, yaw_d8c) == 0xD8C, "voice_rot_d8c");
STATIC_ASSERT(offsetof(VoiceRotateObj, vec_db0) == 0xDB0, "voice_rot_db0");
STATIC_ASSERT(offsetof(VoiceRotateObj, mode_2d88) == 0x2D88, "voice_rot_2d88");
STATIC_ASSERT(offsetof(VoiceRotateObj, yaw_step_3144) == 0x3144, "voice_rot_3144");
STATIC_ASSERT(sizeof(VoiceGsVertex) == 0x30, "voice_gs_vert_size");
STATIC_ASSERT(sizeof(VoiceFootprintContext) == 0xF20, "voice_fp_ctx_size");
STATIC_ASSERT(offsetof(VoiceFootprintSys, pos_x_1ea4) == 0x1EA4, "voice_fp_pos");
STATIC_ASSERT(offsetof(VoiceFootprintSys, model_handle) == 0x1EC0, "voice_fp_model");
STATIC_ASSERT(offsetof(VoiceFootprintSys, mat_banks) == 0x1ED0, "voice_fp_mats");
STATIC_ASSERT(offsetof(VoiceFootprintSys, count_1f90) == 0x1F90, "voice_fp_count");
STATIC_ASSERT(offsetof(VoiceFootprintSys, active_flag_1f94) == 0x1F94, "voice_fp_active");
STATIC_ASSERT(offsetof(VoiceBankSlot, state) == 0x1C, "voice_bank_slot_state");
STATIC_ASSERT(sizeof(VoiceBankSlot) == 0x20, "voice_bank_slot_size");
STATIC_ASSERT(sizeof(VoiceStreamSlot) == 0x24, "voice_stream_slot_size");
STATIC_ASSERT(offsetof(VoiceAdpcmSys, archive_handle) == 0x308, "voice_sys_arch");
STATIC_ASSERT(offsetof(VoiceAdpcmSys, init_flags) == 0x328, "voice_sys_flags");
STATIC_ASSERT(offsetof(VoiceAdpcmSys, bank_sema_id) == 0x354, "voice_sys_bsema");
STATIC_ASSERT(offsetof(VoiceAdpcmSys, stream_slots) == 0x360, "voice_sys_streams");

static const u32 k_FootprintTriggerDef[22] = {
    0x44BDE000U, 0x43250000U, 0x4510B000U, 0x3F800000U,
    0x0000003EU, 0x00000000U, 0x00000800U, 0x42C80000U,
    0x447A0000U, 0xFFFFFFFFU, 0x00000001U, 0x00000000U,
    0x00256450U, 0x00256470U, 0x00256490U, 0x002564B0U,
    0x00540280U, 0x00400214U, 0x00400214U, 0x00400214U,
    0x00400214U, 0x004C0280U
};

static void *voice_ptr_from_s32(s32 addr_val) {
    uintptr_t raw_addr = (uintptr_t)(u32)addr_val;
    void *ptr = NULL;
    memcpy(&ptr, &raw_addr, sizeof(ptr));
    return ptr;
}

static s32 voice_s32_from_ptr(const void *ptr) {
    uintptr_t raw_addr = 0U;
    memcpy(&raw_addr, &ptr, sizeof(ptr));
    return (s32)raw_addr;
}

static u32 voice_float_to_u32(f32 val) {
    if (val >= 2147483648.0f) {
        return ((u32)(s32)(val - 2147483648.0f)) | 0x80000000U;
    }
    return (u32)(s32)val;
}

static f32 voice_wrap_yaw_toward(f32 cur_yaw, f32 target_yaw) {
    const f32 pi_val = 3.14159274f;
    const f32 two_pi = 6.28318548f;
    f32 diff = target_yaw - cur_yaw;

    if (diff > pi_val) {
        return cur_yaw + two_pi;
    }
    if (diff < -pi_val) {
        return cur_yaw - two_pi;
    }
    return cur_yaw;
}

static void voice_pack_gs_vertex(VoiceGsVertex *vert, const VoiceVec4 *scr, f32 fog_z,
                                 f32 s_scale, f32 t_scale, s32 set_adc) {
    f32 inv_w = 1.0f / scr->w;
    f32 scale16 = 16.0f * inv_w;
    u32 x_val = voice_float_to_u32(scr->x * scale16) & 0xFFFFU;
    u32 y_val = voice_float_to_u32(scr->y * scale16) & 0xFFFFU;
    u32 z_val = voice_float_to_u32(scr->z * inv_w) & 0xFFFFFFU;
    u32 fog_val = voice_float_to_u32(fog_z) & 0xFFU;

    vert->s = inv_w * s_scale;
    vert->t = inv_w * t_scale;
    vert->q = inv_w;
    vert->rgba_r = 0xFFU;
    vert->rgba_g = 0xFFU;
    vert->rgba_b = 0xFFU;
    vert->rgba_a = 0x80U;
    vert->x_fixed = (u16)x_val;
    vert->y_fixed = (u16)y_val;
    vert->z_packed = (vert->z_packed & 0xF000000FU) | (z_val << 4);
    vert->fog_adc = (vert->fog_adc & 0xFFFFF00FU) | (fog_val << 4);
    if (set_adc != 0) {
        vert->fog_adc = (vert->fog_adc & 0xFFFF7FFFU) | 0x8000U;
    } else {
        vert->fog_adc &= 0xFFFF7FFFU;
    }
}

static f32 voice_compute_fog(f32 z_val, s32 near_z, s32 far_z, f32 fog_slope, f32 fog_bias) {
    if (z_val <= (f32)near_z) {
        return 255.0f;
    }
    if (z_val >= (f32)far_z) {
        return 0.0f;
    }
    return fog_bias + (z_val * fog_slope);
}

void Audio_GetOrSetField_093(void *obj_a, s32 val_b) {
    VoiceNodeFlags *node = obj_a;
    (void)val_b;
    node->flags_bc = (node->flags_bc & 0xFFFFFE7FU) | 0x80U;
}

s32 Audio_GetOrSetField_094(void *obj_a) {
    VoiceNodeFlags *node = obj_a;
    return (s32)((node->flags_bc >> 11) & 1U);
}

s32 Audio_ProcessStep_071(void *obj_a, f32 scalar_a, f32 scalar_b) {
    VoiceRotateObj *obj = obj_a;

    if (obj->target_id_d68 == -1) {
        f32 frames = (scalar_a == 0.0f) ? 1.0f : scalar_a;
        Actor_ProcessStep_079(voice_s32_from_ptr(obj), 1);
        obj->mode_2d88 = 6;
        obj->timer_dc0 = 0;
        obj->yaw_d8c = voice_wrap_yaw_toward(obj->yaw_d8c, scalar_b);
        obj->yaw_step_3144 = (scalar_b - obj->yaw_d8c) / frames;
        obj->yaw_timer_3148 = frames - 1.0f;
        return 0;
    }
    return Audio_ProcessStep_072(obj_a, scalar_b, scalar_a);
}

s32 Audio_ProcessStep_072(void *obj_a, f32 scalar_a, f32 scalar_b) {
    VoiceRotateObj *obj = obj_a;
    f32 frames = (scalar_b == 0.0f) ? 1.0f : scalar_b;

    obj->yaw_d8c = voice_wrap_yaw_toward(obj->yaw_d8c, scalar_a);
    obj->yaw_step_3144 = (scalar_a - obj->yaw_d8c) / frames;
    obj->yaw_timer_3148 = frames - 1.0f;
    return Actor_GetOrSetField_046(obj_a, 3);
}

s32 Audio_UpdateHelper_055(void *obj_a, void *obj_b, f32 scalar_a) {
    VoiceRotateObj *obj = obj_a;
    VoiceVec4 *vec = obj_b;

    obj->mode_2d88 = 4;
    obj->timer_dc0 = 0;
    obj->vec_db0 = *vec;
    obj->speed_d78 = scalar_a;
    obj->cam_param_b_30cc = 1;
    obj->now_pos_30ac = 0;
    return 0;
}

s32 Audio_ProcessStep_073(s32 val_a, s32 val_b, s32 val_c) {
    VoiceFootprintSys *sys = voice_ptr_from_s32(val_a);
    s32 i;

    Audio_ProcessStep_044(sys, 3);
    Audio_ProcessStep_044(sys->tex_info_30, 3);
    if (g_AudioGpState_007 == 0) {
        g_RenderBuffer_006 = Audio_ProcessStep_041();
        if (g_RenderBuffer_006 < 0) {
            return 0;
        }
        VoiceSlot_Activate(g_RenderBuffer_006, val_b, val_c);
        while (VoiceSlot_IsActive(g_RenderBuffer_006) != 3) {
            Audio_ProcessStep_042();
        }
        Render_UpdateHelper_071(val_a);
        g_AudioGpState_007 = 1;
    }

    Audio_ProcessStep_043(g_RenderBuffer_006, sys);
    Audio_ProcessStep_043(g_RenderBuffer_006, sys->tex_info_30);

    for (i = 0; i < 4; i++) {
        Core_ProcessStep_081(&sys->mat_banks[i], 0, 0, 0, 0, 0);
    }

    sys->mat_banks[0].flags_20 = (sys->mat_banks[0].flags_20 & 0xFFFFFFFEFFFFFFFFULL) | 0x0000000100000000ULL;
    sys->mat_banks[1].flags_20 = (sys->mat_banks[1].flags_20 & 0xFFFFFFFEFFFFFFFFULL) | 0x0000000100000000ULL;
    sys->mat_banks[2].flags_20 &= 0xFFFFFFFEFFFFFFFFULL;
    sys->mat_banks[3].flags_20 &= 0xFFFFFFFEFFFFFFFFULL;

    sys->y_1f98 = 0.0f;
    sys->active_flag_1f94 = 1;
    sys->count_1f90 = 2;
    sys->near_1f9c = 0;
    sys->far_1fa0 = 2000;
    return 0;
}

f32 Audio_Vu0Transform_002(void *obj_a) {
    VoiceFootprintSys *sys = obj_a;
    void *disp_raw = g_DisplayBufferState;
    u8 *disp_bytes = disp_raw;
    s32 ctx_idx;
    VoiceFootprintContext *fp_ctx;
    s32 i;
    s32 completed = 1;

    if (sys->active_flag_1f94 == 0) {
        return 0.0f;
    }

    ctx_idx = g_RenderViewContext;
    Core_ProcessStep_076(voice_s32_from_ptr(&disp_bytes[ctx_idx * 0x1000]),
                         voice_s32_from_ptr(&sys->mat_banks[ctx_idx]), 0);
    Core_GetOrSetField_037();
    Core_UpdateHelper_047();

    ctx_idx = g_RenderViewContext;
    fp_ctx = &sys->contexts[ctx_idx];
    Core_ProcessStep_032(&fp_ctx->gif_header[0], 4, sys->count_1f90, 0, 0, 0, 0);

    for (i = 0; i < sys->count_1f90; i++) {
        MichMat44 mat_local;
        MichMat44 mat_world;
        VoiceVec4 center_in;
        VoiceVec4 center_out;
        VoiceVec4 verts_in[4];
        VoiceVec4 verts_mid[4];
        VoiceVec4 verts_scr[4];
        s32 bone_addr;
        VoiceBoneData *bone;
        f32 inv_w;
        f32 nx;
        f32 ny;
        f32 nz;
        f32 fog_slope;
        f32 fog_bias;
        s32 k;

        memset(&mat_local, 0, sizeof(mat_local));
        memset(&mat_world, 0, sizeof(mat_world));
        MichMat44_SetIdentity(voice_ptr_from_s32(g_RenderMatrixDepth));
        if (sys->model_handle == 0) {
            Core_UpdateHelper_048();
            Core_GetOrSetField_038();
            completed = 0;
            break;
        }

        /* Packed ASCII prefixes "L_FO" / "R_FO" matching ELF 0x2555B0 / 0x2555C0 */
        bone_addr = Render_ProcessStep_051(
            voice_ptr_from_s32(sys->model_handle),
            (i == 0) ? 0x4F465F4C : 0x4F465F52);
        if (bone_addr == 0) {
            Core_UpdateHelper_048();
            Core_GetOrSetField_038();
            completed = 0;
            break;
        }

        bone = voice_ptr_from_s32(bone_addr);
        sys->pos_x_1ea4 = bone->pos_x;
        sys->pos_y_1ea8 = sys->y_1f98;
        sys->pos_z_1eac = bone->pos_z;

        Core_Vu0Transform_012(sys->pos_x_1ea4,
                              (0.5f + sys->pos_y_1ea8) + (0.1f * (f32)i),
                              sys->pos_z_1eac);
        Core_UpdateHelper_049(1.57079637f, sys->rot_1eb4, sys->rot_1eb8);
        Core_Vu0Transform_007(voice_s32_from_ptr(&mat_world));

        center_in.x = 0.0f;
        center_in.y = 0.0f;
        center_in.z = 0.0f;
        center_in.w = 1.0f;
        sceVu0ApplyMatrix(&center_out, &mat_world, &center_in);
        inv_w = 1.0f / center_out.w;
        nx = center_out.x * inv_w;
        ny = center_out.y * inv_w;
        nz = center_out.z * inv_w;

        if ((nx >= 1.2f) || (nx <= -1.2f) || (ny >= 1.2f) || (ny <= -1.2f) ||
            (nz >= 1.0f) || (nz <= -1.0f)) {
            Core_UpdateHelper_048();
            Core_GetOrSetField_038();
            completed = 0;
            break;
        }

        Core_Vu0Transform_004(voice_s32_from_ptr(&mat_world));
        /* Note: game_protos.h declares Core_Vu0Transform_003(void); local matrix omitted in proto. */
        Core_Vu0Transform_003();

        center_in.x = 0.0f;
        center_in.y = 0.0f;
        center_in.z = 0.0f;
        Core_ProcessStep_036(verts_in, &center_in, 40.0f);

        for (k = 0; k < 4; k++) {
            sceVu0ApplyMatrix(&verts_mid[k], &mat_local, &verts_in[k]);
        }
        for (k = 0; k < 4; k++) {
            sceVu0ApplyMatrix(&verts_scr[k], &mat_world, &verts_in[k]);
        }

        fog_slope = 255.0f / (f32)(sys->near_1f9c - sys->far_1fa0);
        fog_bias = (255.0f * (f32)sys->far_1fa0) / (f32)(sys->far_1fa0 - sys->near_1f9c);

        for (k = 0; k < 4; k++) {
            verts_mid[k].z = voice_compute_fog(verts_mid[k].z, sys->near_1f9c,
                                               sys->far_1fa0, fog_slope, fog_bias);
        }

        voice_pack_gs_vertex(&fp_ctx->quads[i].verts[0], &verts_scr[0], verts_mid[0].z, 0.0f, 0.0f, 1);
        voice_pack_gs_vertex(&fp_ctx->quads[i].verts[1], &verts_scr[1], verts_mid[1].z, 0.0f, 1.0f, 1);
        voice_pack_gs_vertex(&fp_ctx->quads[i].verts[3], &verts_scr[2], verts_mid[2].z, 1.0f, 1.0f, 0);
        voice_pack_gs_vertex(&fp_ctx->quads[i].verts[2], &verts_scr[3], verts_mid[3].z, 1.0f, 0.0f, 0);
    }

    if (completed != 0) {
        Core_UpdateHelper_048();
        Core_GetOrSetField_038();
        ctx_idx = g_RenderViewContext;
        Core_ProcessStep_076(voice_s32_from_ptr(&disp_bytes[ctx_idx * 0x1000]),
                             voice_s32_from_ptr(fp_ctx), 0);
        Core_ProcessStep_076(voice_s32_from_ptr(&disp_bytes[ctx_idx * 0x1000]),
                             voice_s32_from_ptr(&sys->mat_banks[ctx_idx + 2]), 0);
        Audio_UpdateHelper_031(voice_s32_from_ptr(sys), 0);
    }
    return 0.0f;
}

s32 Audio_ProcessStep_074(void *obj_a) {
    VoiceTriggerJob *job = obj_a;
    VoiceTriggerDef *def = voice_ptr_from_s32(job->trigger_def);
    MichRectConfig rect1;
    MichRectConfig rect2;
    VoiceTriggerProbe probe;
    VoiceVec4 diff;
    s32 bitset_addr;

    Actor_GetOrSetField_060(&probe);
    ViewportRect_InitDefault(&rect1);
    ViewportRect_InitDefault(&rect2);

    while (Audio_GetOrSetField_097() != 0) {
        Core_ProcessStep_088(obj_a, 0, 0, 0);
    }

    rect1.origin_x = def->bank_id;
    rect1.origin_y = def->sound_id;
    Audio_ProcessStep_007(voice_s32_from_ptr(&rect1));
    Audio_UpdateHelper_006(voice_s32_from_ptr(&rect1), 0);

    while (1) {
        if (def->flag_bit != -1) {
            bitset_addr = Field_ProcessStep_029(job->scene_ctx);
            if (FlagBitset_TestBit(voice_ptr_from_s32(bitset_addr), def->flag_bit) == 1) {
                break;
            }
        }
        if ((Audio_GetOrSetField_097() != 0) || (Audio_GetOrSetField_096(job->scene_ctx) != 0)) {
            break;
        }

        Core_GetOrSetField_037();
        diff.x = g_RenderGpState_015 - def->pos_x;
        diff.y = g_RenderGpState_016 - def->pos_y;
        diff.z = g_RenderGpState_017 - def->pos_z;
        diff.w = 0.0f;

        if (def->check_vis != 0) {
            s32 render_ctx = Render_GetOrSetField_054(Audio_GetOrSetField_095(job->scene_ctx));
            if (Anim_ProcessStep_013(voice_ptr_from_s32(render_ctx)) > 0) {
                probe.vol_7e = (s16)(probe.vol_7e - 0x40);
                probe.pan_7c = (s16)(probe.pan_7c - 0x40);
                if (probe.vol_7e < 0) {
                    probe.vol_7e = 0;
                    break;
                }
                if (probe.pan_7c < 0) {
                    probe.pan_7c = 0;
                }
            }
        }

        Actor_TrigCalc_001(def->trig_type, voice_s32_from_ptr(def),
                           voice_s32_from_ptr(&probe.vol_7e),
                           voice_s32_from_ptr(&probe.pan_7c),
                           7, def->scalar_1c, def->scalar_20);
        Core_GetOrSetField_038();
        Audio_ProcessStep_010(voice_s32_from_ptr(&rect1), probe.vol_7e, probe.pan_7c);
        Core_ProcessStep_088(obj_a, 0, 0, 0);
    }

    Audio_UpdateHelper_005(voice_s32_from_ptr(&rect1));
    Core_ProcessStep_087(obj_a);
    return 0;
}

s32 Audio_GetOrSetField_095(s32 val_a) {
    return val_a + 0xF7D0;
}

s32 Audio_GetOrSetField_096(s32 val_a) {
    const s32 *flag_ptr = voice_ptr_from_s32(val_a + 0x26F34);
    return *flag_ptr;
}

s32 Audio_GetOrSetField_097(void) {
    return Audio_GetOrSetField_031();
}

s32 Audio_UpdateHelper_056(s32 val_a) {
    s32 *flag_ptr = voice_ptr_from_s32(val_a + 0x26F50);

    if (*flag_ptr != 0) {
        Actor_UpdateHelper_023(val_a + 0x23AB0, 0);
    }
    return 0;
}

s32 Audio_UpdateHelper_057(s32 val_a) {
    Render_ProcessStep_198(val_a + 0x104C0, 0x3F, 2);
    return Field_UpdateHelper_015(voice_ptr_from_s32(val_a + 0x10), 0x64, 0x7D0, 0, 0, 0);
}

s32 Audio_UpdateHelper_058(s32 val_a) {
    Field_UpdateHelper_015(voice_ptr_from_s32(val_a + 0x10), 0x64, 0x5DC, 0, 0, 0);
    return Render_ProcessStep_198(val_a + 0x104C0, 0x2E, 2);
}

void Audio_GetOrSetField_098(void) {
}

s32 Audio_GetOrSetField_099(void) {
    return 0;
}

s32 Audio_GetOrSetField_100(s32 val_a) {
    return Render_ProcessStep_198(val_a + 0x104C0, 0x1A, 3);
}

s32 Audio_ProcessStep_075(s32 val_a) {
    VoiceFootprintScene *scene = voice_ptr_from_s32(val_a);

    Actor_GetOrSetField_040(voice_ptr_from_s32(scene->sub_obj_104c4), 0);
    Actor_GetOrSetField_040(voice_ptr_from_s32(scene->sub_obj_104c8), 0);
    Core_ThreadSemaManage_005(voice_s32_from_ptr(Audio_ProcessStep_074), 0, 4, val_a,
                              voice_s32_from_ptr(k_FootprintTriggerDef), 0, 0, 0);
    return Render_ProcessStep_198(val_a + 0x104C0, 0x20, 2);
}

s32 Audio_ThreadSemaManage_002(void *obj_a, s32 val_b) {
    VoiceAdpcmSys *sys = obj_a;
    VoiceAdpcmSemaParamLocal sema_param;
    s32 i;
    s32 th_id;

    if ((sys->init_flags & 1U) == 0U) {
        return 0;
    }

    Audio_ProcessStep_083(voice_s32_from_ptr(&sys->rpc_state_280[0]), (s32)VOICE_RPC_CMD_INIT_BUF, 0x4000);

    memset(&sema_param, 0, sizeof(sema_param));
    sema_param.max_count = 1;
    sema_param.init_count = 1;
    sys->bank_sema_id = CreateSema(&sema_param);
    sys->trans_sema_id = CreateSema(&sema_param);

    for (i = 0; i < 16; i++) {
        sys->bank_slots[i].bank_id = 0;
        sys->bank_slots[i].hd_index = 0;
        sys->bank_slots[i].hd_buf = i;
        sys->bank_slots[i].state = 0U;
        sys->bank_slots[i].bd_buf = 0;
        sys->bank_slots[i].reserved_04 = 0;
        sys->bank_slots[i].bd_size = 0;
        sys->bank_slots[i].spu2_addr = 0;
    }

    for (i = 0; i < 8; i++) {
        sys->stream_slots[i].reserved_00 = 0;
        sys->stream_slots[i].slot_ref = 0;
        sys->stream_slots[i].rpc_arg = 0;
        sys->stream_slots[i].cur_val = 0;
        sys->stream_slots[i].start_val = 0;
        sys->stream_slots[i].target_val = 0;
        sys->stream_slots[i].duration = 0;
        sys->stream_slots[i].elapsed = 0;
        sys->stream_slots[i].cmd_state = 0U;
    }

    sys->archive_handle = val_b;
    sys->voice_id_counter = 0;
    sys->init_flags |= 4U;

    th_id = Core_ThreadSemaManage_005(voice_s32_from_ptr(Audio_UpdateHelper_063),
                                      0, 0x1A, voice_s32_from_ptr(sys), 0, 0, 0, 0);
    return (th_id >= 0) ? 1 : 0;
}

s32 Audio_UpdateHelper_059(s32 val_a, s32 val_b) {
    VoiceAdpcmSys *sys = voice_ptr_from_s32(val_a);
    s32 i;

    for (i = 0; i < 8; i++) {
        if ((sys->bank_slots[i].state == 7U) && (sys->bank_slots[i].bank_id == val_b)) {
            return voice_s32_from_ptr(&sys->bank_slots[i]);
        }
    }
    return 0;
}

s32 Audio_UpdateHelper_060(s32 val_a, s32 val_b) {
    VoiceAdpcmSys *sys = voice_ptr_from_s32(val_a);
    s32 i;

    for (i = 0; i < 8; i++) {
        if ((sys->bank_slots[i].state == 7U) && (sys->bank_slots[i].bank_id == val_b)) {
            return i;
        }
    }
    return -1;
}

void Audio_UpdateHelper_061(void *obj_a) {
    VoiceBankExecJob *job = obj_a;

    Audio_ProcessStep_076(voice_ptr_from_s32(job->reserved_04), obj_a);
    Core_ProcessStep_087(obj_a);
}

s32 Audio_ProcessStep_076(void *obj_a, void *obj_b) {
    VoiceAdpcmSys *sys = obj_a;
    VoiceBankExecJob *job = obj_b;
    VoiceBankSlot *slot = voice_ptr_from_s32(job->slot_ptr);
    s32 task_id = -1;
    s32 bd_buf = 0;
    s32 hd_size = 0;
    s32 iop_addr = 0;
    u32 offset;
    s32 rpc_ret;
    s32 running = 1;

    while ((sys->init_flags & 2U) != 0U) {
        Core_ProcessStep_088(obj_b, 0, 0, 0);
    }
    sys->init_flags |= 2U;
    Core_ProcessStep_088(obj_b, 0, 0, 0);

    while (running != 0) {
        switch (slot->state) {
            case 0:
                slot->state = 9U;
                running = 0;
                break;
            case 1:
                bd_buf = 0;
                task_id = Core_ProcessStep_063(voice_ptr_from_s32(sys->archive_handle),
                                               slot->hd_index, &bd_buf, 1);
                if (task_id < 0) {
                    running = 0;
                } else {
                    slot->state = 2U;
                }
                break;
            case 2:
                if (Core_UpdateHelper_016(task_id) != 0) {
                    slot->state = 4U;
                }
                break;
            case 3:
                WaitSema(sys->trans_sema_id);
                iop_addr = Audio_ProcessStep_083(voice_s32_from_ptr(&sys->rpc_state_280[0]),
                                                 (s32)0xC00000E0U, voice_s32_from_ptr(slot));
                offset = 0U;
                do {
                    Audio_ProcessStep_085(voice_s32_from_ptr(sys), iop_addr,
                                          bd_buf + (s32)offset, 0x4000);
                    offset = (u32)Audio_ProcessStep_083(voice_s32_from_ptr(&sys->rpc_state_280[0]),
                                                        (s32)0xC00000C0U, voice_s32_from_ptr(slot));
                } while (offset < (u32)slot->bd_size);
                slot->state = 6U;
                Boot_ProcessStep_009(bd_buf);
                Audio_ProcessStep_083(voice_s32_from_ptr(&sys->rpc_state_280[0]), 0x100, 0);
                SignalSema(sys->trans_sema_id);
                break;
            case 4:
                hd_size = 0;
                task_id = Core_ProcessStep_066(voice_ptr_from_s32(sys->archive_handle),
                                               slot->bank_id, &hd_size);
                if (task_id < 0) {
                    running = 0;
                } else {
                    slot->state = 5U;
                }
                break;
            case 5:
                if (Core_UpdateHelper_016(task_id) != 0) {
                    slot->state = 3U;
                    slot->bd_buf = hd_size;
                }
                break;
            case 6:
                rpc_ret = Audio_ProcessStep_083(voice_s32_from_ptr(&sys->rpc_state_280[0]),
                                                slot->hd_buf | (s32)0xC00000A0U,
                                                voice_s32_from_ptr(slot));
                if (rpc_ret < 0) {
                    running = 0;
                } else {
                    slot->state = 7U;
                }
                break;
            case 7:
                running = 0;
                break;
            default:
                break;
        }
        Core_ProcessStep_088(obj_b, 0, 0, 0);
    }

    sys->init_flags &= ~2U;
    return 0;
}

s32 Audio_UpdateHelper_062(void *obj_a, s32 val_b) {
    VoiceAdpcmSys *sys = obj_a;
    s32 i;

    if ((sys->init_flags & 4U) == 0U) {
        return 0;
    }

    for (i = 0; i < 16; i++) {
        if (sys->bank_slots[i].bank_id == val_b) {
            return (sys->bank_slots[i].state != 7U) ? 1 : 0;
        }
    }
    return 0;
}

void Audio_UpdateHelper_063(void *obj_a) {
    VoiceBankExecJob *job = obj_a;

    Audio_ProcessStep_077(voice_ptr_from_s32(job->reserved_04), voice_s32_from_ptr(obj_a));
    Core_ProcessStep_087(obj_a);
}

void Audio_ProcessStep_077(void *obj_a, s32 val_b) {
    VoiceAdpcmSys *sys = obj_a;

    while ((sys->init_flags & 4U) != 0U) {
        Audio_ProcessStep_078(obj_a);
        FlushCache(0);
        Core_ProcessStep_088(voice_ptr_from_s32(val_b), 0, 0, 0);
    }
}

s32 Audio_ProcessStep_078(void *obj_a) {
    VoiceAdpcmSys *sys = obj_a;
    s32 i;

    if ((sys->init_flags & 4U) == 0U) {
        return 0;
    }

    for (i = 0; i < 8; i++) {
        VoiceStreamSlot *slot = &sys->stream_slots[i];
        VoiceBankSlot *bank;

        if (slot->cmd_state == 6U) {
            bank = voice_ptr_from_s32(slot->slot_ref);
            if (Audio_ProcessStep_083(voice_s32_from_ptr(&sys->rpc_state_280[0]),
                                      bank->hd_buf | (s32)VOICE_RPC_CMD_STOP_CHAN, 0) == 0) {
                slot->cmd_state = 4U;
            }
        } else if (slot->cmd_state == 5U) {
            bank = voice_ptr_from_s32(slot->slot_ref);
            if (Audio_ProcessStep_083(voice_s32_from_ptr(&sys->rpc_state_280[0]),
                                      bank->hd_buf | (s32)VOICE_RPC_CMD_STOP_CHAN, 0) == 0) {
                if (Audio_ProcessStep_083(voice_s32_from_ptr(&sys->rpc_state_280[0]),
                                          bank->hd_buf | (s32)VOICE_RPC_CMD_SET_PITCH, slot->rpc_arg) == 0) {
                    Audio_ProcessStep_083(voice_s32_from_ptr(&sys->rpc_state_280[0]),
                                          bank->hd_buf | (s32)VOICE_RPC_CMD_START, 0);
                }
            }
        }

        if ((slot->cmd_state == 5U) || (slot->cmd_state == 6U)) {
            if (slot->duration > 0) {
                s32 delta = slot->target_val - slot->start_val;
                s32 val;
                slot->cur_val = slot->start_val + ((slot->elapsed * delta) / slot->duration);
                bank = voice_ptr_from_s32(slot->slot_ref);
                val = slot->cur_val;
                Audio_ProcessStep_083(voice_s32_from_ptr(&sys->rpc_state_280[0]),
                                      bank->hd_buf | 0x160, val >> 8);
                slot->elapsed++;
                if (slot->elapsed > slot->duration) {
                    slot->duration = 0;
                }
            }
        }
    }

    return 0;
}

s32 Audio_ProcessStep_079(void *obj_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e) {
    VoiceAdpcmSys *sys = obj_a;
    VoiceAdpcmRpcPacket pkt;
    s32 voice_id;

    memset(&pkt, 0, sizeof(pkt));
    pkt.rpc_08 = val_c;
    pkt.rpc_0c = val_d;
    pkt.rpc_10 = val_e;
    pkt.rpc_20 = 0x40;
    voice_id = sys->voice_id_counter;
    pkt.voice_tag = voice_id + 0x10000000;
    sys->voice_id_counter = voice_id + 1;

    Audio_ProcessStep_083(voice_s32_from_ptr(&sys->rpc_state_280[0]), val_b | 0x160, 0x100);
    Audio_ProcessStep_083(voice_s32_from_ptr(&sys->rpc_state_280[0]), val_b | 0x400001E0,
                          voice_s32_from_ptr(&pkt));
    return voice_id;
}

s32 Audio_ProcessStep_080(void *obj_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e, s32 val_f) {
    VoiceAdpcmSys *sys = obj_a;
    VoiceAdpcmRpcPacket pkt;
    s32 voice_id;

    memset(&pkt, 0, sizeof(pkt));
    pkt.rpc_08 = val_c;
    pkt.rpc_0c = val_d;
    pkt.rpc_10 = val_e;
    pkt.rpc_20 = 0x40;
    pkt.rpc_24 = val_f;
    voice_id = sys->voice_id_counter;
    pkt.voice_tag = voice_id + 0x10000000;
    sys->voice_id_counter = voice_id + 1;

    Audio_ProcessStep_083(voice_s32_from_ptr(&sys->rpc_state_280[0]), val_b | 0x160, 0x100);
    Audio_ProcessStep_083(voice_s32_from_ptr(&sys->rpc_state_280[0]), val_b | 0x40000200,
                          voice_s32_from_ptr(&pkt));
    return voice_id;
}

s32 Audio_ProcessStep_081(void *obj_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e, s32 val_f, s32 val_g) {
    VoiceAdpcmSys *sys = obj_a;
    VoiceAdpcmRpcPacket pkt;
    s32 voice_id;

    memset(&pkt, 0, sizeof(pkt));
    pkt.rpc_08 = val_c;
    pkt.rpc_0c = val_d;
    pkt.rpc_10 = val_e;
    pkt.rpc_18 = val_f;
    pkt.rpc_1c = val_g;
    pkt.rpc_20 = 0x40;
    voice_id = sys->voice_id_counter;
    pkt.voice_tag = voice_id + 0x10000000;
    sys->voice_id_counter = voice_id + 1;

    Audio_ProcessStep_083(voice_s32_from_ptr(&sys->rpc_state_280[0]), val_b | 0x400001E0,
                          voice_s32_from_ptr(&pkt));
    Audio_ProcessStep_083(voice_s32_from_ptr(&sys->rpc_state_280[0]), val_b | 0x400002C0,
                          voice_s32_from_ptr(&pkt));
    return voice_id;
}

s32 Audio_UpdateHelper_064(s32 val_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e) {
    VoiceAdpcmSys *sys = voice_ptr_from_s32(val_a);
    VoiceAdpcmRpcPacket pkt;

    memset(&pkt, 0, sizeof(pkt));
    pkt.voice_tag = val_e + 0x10000000;
    pkt.rpc_08 = val_c;
    pkt.rpc_0c = val_d;
    return Audio_ProcessStep_083(voice_s32_from_ptr(&sys->rpc_state_280[0]), val_b | 0x40000220,
                                 voice_s32_from_ptr(&pkt));
}

s32 Audio_UpdateHelper_065(s32 val_a, s32 val_b, s32 val_c, s32 val_d) {
    VoiceAdpcmSys *sys = voice_ptr_from_s32(val_a);
    VoiceAdpcmRpcPacket pkt;

    memset(&pkt, 0, sizeof(pkt));
    pkt.voice_tag = val_c + 0x10000000;
    pkt.rpc_14 = val_d;
    return Audio_ProcessStep_083(voice_s32_from_ptr(&sys->rpc_state_280[0]), val_b | 0x400002A0,
                          voice_s32_from_ptr(&pkt));
}

s32 Audio_UpdateHelper_066(s32 val_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e) {
    VoiceAdpcmSys *sys = voice_ptr_from_s32(val_a);
    VoiceAdpcmRpcPacket pkt;

    memset(&pkt, 0, sizeof(pkt));
    pkt.voice_tag = val_c + 0x10000000;
    pkt.rpc_18 = val_d;
    pkt.rpc_1c = val_e;
    return Audio_ProcessStep_083(voice_s32_from_ptr(&sys->rpc_state_280[0]), val_b | 0x400002C0,
                                 voice_s32_from_ptr(&pkt));
}

s32 Audio_SoundSystemDriver_001(s32 val_a) {
    VoiceAdpcmSys *sys = voice_ptr_from_s32(val_a);
    VoiceAdpcmSemaParamLocal sema_param;

    CRT__sscanf_wrap(0);
    if (SCE__sceSkSsInit(0x18) == -1) {
        scePrintf("[sceSkSsInit] :: failed!!\n");
    } else {
        scePrintf("[sceSkSsInit] OK :: Wakeup Thread EE ---> \n");
    }

    memset(&sema_param, 0, sizeof(sema_param));
    sema_param.max_count = 1;
    sema_param.init_count = 1;
    sys->sd_sema_id = CreateSema(&sema_param);
    return 1;
}
