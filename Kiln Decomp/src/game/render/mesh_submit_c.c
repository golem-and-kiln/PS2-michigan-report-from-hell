/* Rigged mesh slot binding, preset parameter setup, and animation channel initialization. */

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
#include "render/mesh_submit_c.h"

static const MichMeshPresetEntry s_MeshPresetTable[4] = {
    { 200U, 2, 100, 200, 0 },
    { 100U, 1,  60, 100, 1 },
    { 200U, 1, 120, 160, 0 },
    { 100U, 1,  60, 100, 0 },
};

static void *mesh_mc_unpack_obj(s32 handle) {
    uintptr_t raw = (uintptr_t)(u32)handle;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static s32 mesh_mc_pack_obj(void *obj) {
    uintptr_t raw = 0;

    memcpy(&raw, &obj, sizeof(raw));
    return (s32)(u32)raw;
}

static s32 mesh_mc_bind_slot(s32 bone_handle, u64 bone_tag, MichMeshRigSlot *slot,
                             s32 call_set37, s32 set37_val) {
    s32 model_handle = Actor_GetOrSetField_037(bone_handle);
    void *bone_node;
    s32 slot_res;
    u32 slot_obj;

    /* TODO: game_protos.h declares val_b as s32; binary passes 64-bit packed bone tag. */
    bone_node = mesh_mc_unpack_obj(
        Render_ProcessStep_051(mesh_mc_unpack_obj(model_handle), (s32)(u32)bone_tag));
    if (bone_node == NULL) {
        return 0;
    }

    slot_res = Actor_GetOrSetField_037(mesh_mc_pack_obj(slot));
    slot_obj = ResourceHandle_GetSlotValue(mesh_mc_unpack_obj(slot_res), 0);
    if (slot_obj != 0U) {
        Camera_ProcessStep_010(mesh_mc_unpack_obj((s32)slot_obj), bone_node, 0, 0, 0);
    }
    if (call_set37 != 0) {
        Render_GetOrSetField_037(slot, set37_val);
    }
    return 1;
}

static s32 mesh_mc_unbind_slot(u32 is_bound, MichMeshRigSlot *slot) {
    s32 slot_res;
    u32 slot_obj;

    if (is_bound == 0U) {
        return 0;
    }

    slot_res = Actor_GetOrSetField_037(mesh_mc_pack_obj(slot));
    slot_obj = ResourceHandle_GetSlotValue(mesh_mc_unpack_obj(slot_res), 0);
    if (slot_obj != 0U) {
        Camera_UpdateHelper_001(mesh_mc_unpack_obj((s32)slot_obj));
    }
    return 1;
}

static void mesh_mc_update_rig_slot(s32 slot_handle, s32 val_b, s32 val_c, s32 val_d) {
    Render_UpdateHelper_037(slot_handle, val_b, val_c, val_d);
    Render_GetOrSetField_070(slot_handle);
    /* TODO: game_protos.h omits s32 active_flag ($a1 = 1) passed to Render_GetOrSetField_035. */
    Render_GetOrSetField_035(slot_handle);
}

static void mesh_mc_set_anim_block_vecs(MichMeshAnimChannelBlock *blk, u16 ch_id,
                                        f32 ax, f32 ay, f32 az,
                                        f32 bx, f32 by, f32 bz) {
    blk->channel_id = ch_id;
    blk->vec_a[0] = ax;
    blk->vec_a[1] = ay;
    blk->vec_a[2] = az;
    blk->vec_b[0] = bx;
    blk->vec_b[1] = by;
    blk->vec_b[2] = bz;
}

s32 Render_UpdateHelper_074(void *obj_a) {
    MichMeshRigManager *mgr = obj_a;

    if (mgr->aux_active_flag == 0U) {
        return 0;
    }
    Render_UpdateHelper_053(mesh_mc_pack_obj(&mgr->aux_active_flag),
                            mesh_mc_pack_obj(&mgr->aux_slots[0]));
    return 1;
}

s32 Render_ProcessStep_198(s32 val_a, s32 val_b, s32 val_c) {
    MichMeshRigManager *mgr = mesh_mc_unpack_obj(val_a);
    MichMeshSlotUnit *unit;

    if (mgr->active_unit_count >= 4 || val_b < 0) {
        return 0;
    }

    unit = &mgr->units[val_c];
    if (Actor_GetOrSetField_035(unit) != -1) {
        return 0;
    }

    Render_ProcessStep_212(unit, val_b);
    mgr->active_unit_count = (s16)(mgr->active_unit_count + 1);
    return 1;
}

s32 Render_GetOrSetField_069(s32 val_a, s32 val_b) {
    MichMeshRigManager *mgr = mesh_mc_unpack_obj(val_a);
    s32 i;

    for (i = 0; i < 4; i++) {
        MichMeshSlotUnit *unit = &mgr->units[i];
        if (Actor_GetOrSetField_035(unit) == val_b) {
            Render_UpdateHelper_082(unit);
            mgr->active_unit_count = (s16)(mgr->active_unit_count - 1);
        }
    }
    return 0;
}

void Render_ProcessStep_199(void) {
    /* 0x001BAFF0 is the internal loop body of Render_GetOrSetField_069 (0x001BAFD0). */
}

void Render_ProcessStep_200(s32 val_a) {
    MichMeshRigManager *mgr = mesh_mc_unpack_obj(val_a);
    s32 i;

    for (i = 2; i < 4; i++) {
        MichMeshSlotUnit *unit = &mgr->units[i];
        if (Actor_GetOrSetField_035(unit) != -1) {
            Render_UpdateHelper_082(unit);
            mgr->active_unit_count = (s16)(mgr->active_unit_count - 1);
        }
    }
}

void Render_ProcessStep_201(s32 val_a) {
    MichMeshRigManager *mgr = mesh_mc_unpack_obj(val_a);
    s32 i;

    for (i = 0; i < 4; i++) {
        MichMeshSlotUnit *unit = &mgr->units[i];
        if (Actor_GetOrSetField_035(unit) != -1) {
            Render_UpdateHelper_082(unit);
            mgr->active_unit_count = (s16)(mgr->active_unit_count - 1);
        }
    }
}

void Render_ProcessStep_202(s32 val_a) {
    MichMeshRigManager *mgr = mesh_mc_unpack_obj(val_a);

    if (mgr->slot_bound[0] == 0U && Render_ProcessStep_203(mgr) != 0) {
        mgr->slot_bound[0] = 1U;
    }
    if (mgr->slot_bound[1] == 0U && Render_ProcessStep_204(mgr) != 0) {
        mgr->slot_bound[1] = 1U;
    }
    if (mgr->slot_bound[2] == 0U && Render_ProcessStep_205(mgr) != 0) {
        mgr->slot_bound[2] = 1U;
    }
    if (mgr->slot_bound[3] == 0U && Render_ProcessStep_206(mgr) != 0) {
        mgr->slot_bound[3] = 1U;
    }
}

s32 Render_ProcessStep_203(void *obj_a) {
    MichMeshRigManager *mgr = obj_a;

    return mesh_mc_bind_slot(mgr->bone_handle_04, MESH_BONE_TAG_MIKEOYA, &mgr->slots[0], 0, 0);
}

s32 Render_ProcessStep_204(void *obj_a) {
    MichMeshRigManager *mgr = obj_a;

    return mesh_mc_bind_slot(mgr->bone_handle_04, MESH_BONE_TAG_MIKEOYA, &mgr->slots[1], 1, 0);
}

s32 Render_ProcessStep_205(void *obj_a) {
    MichMeshRigManager *mgr = obj_a;

    return mesh_mc_bind_slot(mgr->bone_handle_04, MESH_BONE_TAG_MIKEOYA, &mgr->slots[2], 1, 0);
}

s32 Render_ProcessStep_206(void *obj_a) {
    MichMeshRigManager *mgr = obj_a;

    return mesh_mc_bind_slot(mgr->bone_handle_08, MESH_BONE_TAG_L_HAND_A, &mgr->slots[3], 1, 1);
}

s32 Render_ProcessStep_207(s32 val_a, s32 val_b, s32 val_c, s32 val_d) {
    MichMeshRigManager *mgr = mesh_mc_unpack_obj(val_a);
    const u64 *tag_ptr = mesh_mc_unpack_obj(val_d);
    s32 bone_handle;
    s32 model_handle;
    void *bone_node;
    MichMeshAuxSlot *aux;
    void *aux_res_raw;
    MichModelHandle *aux_handle;
    u32 slot_obj;

    switch (val_b) {
        case 1:
            bone_handle = mgr->bone_handle_04;
            break;
        case 2:
            bone_handle = mgr->bone_handle_08;
            break;
        case 3:
            bone_handle = mgr->bone_handle_0c;
            break;
        case 4:
            bone_handle = mgr->bone_handle_10;
            break;
        default:
            return 0;
    }

    model_handle = Actor_GetOrSetField_037(bone_handle);
    /* TODO: game_protos.h declares val_b as s32; binary passes 64-bit packed bone tag *tag_ptr. */
    bone_node = mesh_mc_unpack_obj(
        Render_ProcessStep_051(mesh_mc_unpack_obj(model_handle), (s32)(u32)(*tag_ptr)));
    if (bone_node == NULL) {
        return 0;
    }

    aux = &mgr->aux_slots[val_c];
    aux_res_raw = aux;
    slot_obj = ResourceHandle_GetSlotValue(aux_res_raw, 0);
    if (slot_obj != 0U) {
        Camera_ProcessStep_010(mesh_mc_unpack_obj((s32)slot_obj), bone_node, 0, 0, 0);
    }
    aux_handle = aux_res_raw;
    ModelHandle_SetActiveBit(aux_handle, 0U);
    return 1;
}

s32 Render_UpdateHelper_075(s32 val_a, s32 val_b) {
    MichMeshRigManager *mgr = mesh_mc_unpack_obj(val_a);
    void *aux_res_raw = &mgr->aux_slots[val_b];
    u32 slot_obj = ResourceHandle_GetSlotValue(aux_res_raw, 0);

    if (slot_obj == 0U) {
        return 0;
    }
    Camera_UpdateHelper_001(mesh_mc_unpack_obj((s32)slot_obj));
    return 1;
}

s32 Render_UpdateHelper_076(s32 val_a, s32 val_b, s32 val_c) {
    MichMeshRigManager *mgr = mesh_mc_unpack_obj(val_a);
    void *aux_res_raw = &mgr->aux_slots[val_b];
    MichModelHandle *aux_handle = aux_res_raw;

    return ModelHandle_SetActiveBit(aux_handle, (u32)(val_c & 0xFF));
}

s32 Render_ProcessStep_208(s32 val_a) {
    MichMeshRigManager *mgr = mesh_mc_unpack_obj(val_a);

    if (Render_UpdateHelper_079(val_a) != 0) {
        mgr->slot_bound[2] = 0U;
    }
    if (Render_UpdateHelper_078(val_a) != 0) {
        mgr->slot_bound[1] = 0U;
    }
    if (Render_UpdateHelper_077(val_a) != 0) {
        mgr->slot_bound[0] = 0U;
    }
    if (Render_UpdateHelper_080(val_a) != 0) {
        mgr->slot_bound[3] = 0U;
    }
    return 0;
}

s32 Render_UpdateHelper_077(s32 val_a) {
    MichMeshRigManager *mgr = mesh_mc_unpack_obj(val_a);

    return mesh_mc_unbind_slot(mgr->slot_bound[0], &mgr->slots[0]);
}

s32 Render_UpdateHelper_078(s32 val_a) {
    MichMeshRigManager *mgr = mesh_mc_unpack_obj(val_a);

    return mesh_mc_unbind_slot(mgr->slot_bound[1], &mgr->slots[1]);
}

s32 Render_UpdateHelper_079(s32 val_a) {
    MichMeshRigManager *mgr = mesh_mc_unpack_obj(val_a);

    return mesh_mc_unbind_slot(mgr->slot_bound[2], &mgr->slots[2]);
}

s32 Render_UpdateHelper_080(s32 val_a) {
    MichMeshRigManager *mgr = mesh_mc_unpack_obj(val_a);

    return mesh_mc_unbind_slot(mgr->slot_bound[3], &mgr->slots[3]);
}

void Render_ProcessStep_209(void *obj_a, s32 val_b, s32 val_c, s32 val_d) {
    MichMeshRigManager *mgr = obj_a;

    if (mgr->reserved_00 != 0U) {
        mesh_mc_update_rig_slot((s32)mgr->reserved_00, val_b, val_c, val_d);
    }
    if (mgr->bone_handle_08 != 0) {
        mesh_mc_update_rig_slot(mgr->bone_handle_08, val_b, val_c, val_d);
    }
    if (mgr->bone_handle_04 != 0) {
        mesh_mc_update_rig_slot(mgr->bone_handle_04, val_b, val_c, val_d);
    }
    if (mgr->bone_handle_0c != 0) {
        mesh_mc_update_rig_slot(mgr->bone_handle_0c, val_b, val_c, val_d);
    }
    if (mgr->bone_handle_10 != 0) {
        mesh_mc_update_rig_slot(mgr->bone_handle_10, val_b, val_c, val_d);
    }

    mesh_mc_update_rig_slot(mesh_mc_pack_obj(&mgr->slots[0]), val_b, val_c, val_d);
    mesh_mc_update_rig_slot(mesh_mc_pack_obj(&mgr->slots[1]), val_b, val_c, val_d);
    mesh_mc_update_rig_slot(mesh_mc_pack_obj(&mgr->slots[2]), val_b, val_c, val_d);
    mesh_mc_update_rig_slot(mesh_mc_pack_obj(&mgr->slots[3]), val_b, val_c, val_d);
}

s32 Render_GetOrSetField_070(s32 val_a) {
    MichMeshRigSlot *slot = mesh_mc_unpack_obj(val_a);
    u8 *slot_bytes = mesh_mc_unpack_obj(val_a);

    /* Sets slot->sub20 + 0x70 (offset 0x90) to slot + 0xC40. */
    slot = mesh_mc_unpack_obj(mesh_mc_pack_obj(slot_bytes + 0x20));
    slot->target_handle = mesh_mc_pack_obj(slot_bytes + 0xC40);
    return val_a;
}

s32 Render_ProcessStep_210(void *obj_a, void *obj_b) {
    MichMeshSlotUnit *unit = obj_a;
    MichMeshSourceData *src = obj_b;

    unit->slot_val_0 = src->slot_val_0;
    unit->param_ptr_10 = src->block_10;
    unit->param_ptr_1fb0 = src->block_1fb0;
    unit->param_ptr_1fc8 = src->block_1fc8;
    unit->param_ptr_20d8 = src->block_20d8;
    unit->param_251c = src->param_251c;
    unit->owner_b = src;

    Render_ProcessStep_112(unit, src);
    ViewportRect_InitDefault(&unit->rect_d3c);
    ViewportRect_InitDefault(&unit->rect_d50);
    Audio_ProcessStep_073(mesh_mc_pack_obj(unit->aux_buf_dd0),
                          mesh_mc_pack_obj(src->block_21e8), 0x30);
    return Render_ProcessStep_211(unit);
}

s32 Render_ProcessStep_211(void *obj_a) {
    MichMeshSlotUnit *unit = obj_a;

    unit->active_preset_id = -1;
    unit->interact_flag_313c = 0;
    unit->turn_mode_3140 = 0;
    unit->stamina_d6c = 1000;
    unit->height_offset_d78 = 20.0f;
    unit->pos_d7c[0] = 0.0f;
    unit->pos_d7c[1] = 0.0f;
    unit->pos_d7c[2] = 0.0f;
    unit->rot_d88[0] = 0.0f;
    unit->rot_d88[1] = 0.0f;
    unit->rot_d88[2] = 0.0f;

    Render_UpdateHelper_026(mesh_mc_pack_obj(unit), unit->pos_d7c);
    Render_UpdateHelper_027(mesh_mc_pack_obj(unit), unit->rot_d88);

    g_FieldBuffer_008[0] = 0.0f;
    g_FieldBuffer_009[0] = 0.0f;
    g_FieldBuffer_010[0] = 0.0f;
    g_RenderBuffer_009[0] = 0.0f;
    g_RenderState_001 = 0.0f;
    g_FieldState_003 = 0.0f;

    unit->mode_2d88 = 2;
    unit->pose_state_2d8a = 0;
    unit->cam_saved_yaw_3020 = 0U;
    unit->cam_param_3044 = 0U;
    unit->fov_angle = 0.87266463f;
    unit->cam_mode_30b8 = 1U;
    unit->cam_range_a_30f0 = 0U;
    unit->cam_dist_30f4 = 155.0f;
    unit->cam_range_b_30f8 = 0U;
    unit->cam_aux_30e0 = 0U;
    unit->cam_lock_30e4 = 0U;
    unit->cam_aux_30e8 = 0U;
    unit->clip_active_312c = 1U;
    unit->zoom_idx_3090 = 0U;
    unit->move_x_2d90 = 0U;
    unit->move_y_2d98 = 0U;
    unit->idle_step_2da4 = 0;
    unit->input_mode_2d8c = 1;
    unit->state_2d86 = 0;
    unit->state_2d82 = -1;
    unit->state_2d80 = -1;
    unit->state_2d84 = 0;
    unit->step_accum_2da0 = 0U;
    unit->cam_state_a_30c0 = 0U;
    unit->cam_state_b_30c4 = 0U;
    unit->lock_flag_311c = 0U;
    unit->airborne_flag_3120 = 0U;
    unit->player_state_3128 = 0U;
    unit->slow_move_32e8 = 0U;
    unit->slot_flags_d64 = 0U;
    unit->cam_param_a_30c8 = -1;
    unit->cam_param_b_30cc = 0U;

    Anim_ProcessStep_028(&unit->anim_blocks[0], mesh_mc_pack_obj(&unit->anim_blocks[0]), 0, 0, 0);
    mesh_mc_set_anim_block_vecs(&unit->anim_blocks[0], (u16)MESH_COLOR_TAG_FFF0,
                                30.0f, 85.0f, 30.0f, 0.0f, 85.0f, 0.0f);

    Anim_ProcessStep_028(&unit->anim_blocks[1], mesh_mc_pack_obj(&unit->anim_blocks[1]), 0, 0, 0);
    mesh_mc_set_anim_block_vecs(&unit->anim_blocks[1], (u16)MESH_COLOR_TAG_FF00,
                                30.0f, 30.0f, 30.0f, 0.0f, 90.0f, 0.0f);

    Anim_ProcessStep_028(&unit->anim_blocks[2], mesh_mc_pack_obj(&unit->anim_blocks[2]), 0, 0, 0);
    mesh_mc_set_anim_block_vecs(&unit->anim_blocks[2], 0U,
                                40.0f, 80.0f, 40.0f, 0.0f, 140.0f, 0.0f);

    Anim_ProcessStep_028(&unit->extra_blocks[0], mesh_mc_pack_obj(&unit->extra_blocks[0]), 0, 0, 0);
    mesh_mc_set_anim_block_vecs(&unit->extra_blocks[0], (u16)MESH_COLOR_TAG_EFF1,
                                20.0f, 10.0f, 20.0f, 0.0f, 140.0f, 0.0f);

    Anim_ProcessStep_028(&unit->extra_blocks[1], mesh_mc_pack_obj(&unit->extra_blocks[1]), 0, 0, 0);
    mesh_mc_set_anim_block_vecs(&unit->extra_blocks[1], (u16)MESH_COLOR_TAG_EFF0,
                                40.0f, 40.0f, 40.0f, 0.0f, 140.0f, 0.0f);

    Anim_ProcessStep_028(&unit->anim_blocks[3], mesh_mc_pack_obj(&unit->anim_blocks[3]), 0, 0, 0);
    unit->anim_blocks[3].vec_a[0] = 10.0f;
    unit->anim_blocks[3].vec_a[1] = 10.0f;
    unit->anim_blocks[3].vec_a[2] = 10.0f;
    unit->anim_blocks[3].vec_a[3] = 1.0f;
    unit->anim_blocks[3].vec_b[0] = 0.0f;
    unit->anim_blocks[3].vec_b[1] = 0.0f;
    unit->anim_blocks[3].vec_b[2] = 0.0f;
    unit->anim_blocks[3].vec_b[3] = 1.0f;
    unit->hit_slot_2ff0 = 0U;
    unit->step_event_3130 = 0U;

    Render_GetOrSetField_072(mesh_mc_pack_obj(unit));

    g_RenderGpState_021 = 0U;
    g_RenderGpState_020 = 0;
    g_RenderBuffer_005 = 0;
    unit->unit_ready_3138 = 1;
    return 1;
}

s32 Render_ProcessStep_212(void *obj_a, s32 val_b) {
    MichMeshSlotUnit *unit = obj_a;

    unit->active_preset_id = (s16)val_b;
    if (val_b >= 0) {
        const MichMeshPresetEntry *preset;

        Render_UpdateHelper_021(mesh_mc_pack_obj(unit), (s32)unit->active_preset_id);
        Render_UpdateHelper_022(unit);
        preset = &s_MeshPresetTable[unit->active_preset_id];
        unit->preset_entry = preset;
        unit->stamina_d6c = 1000;
        unit->preset_w = (s32)preset->width;
        unit->preset_h = (s32)preset->height;
        unit->anim_blocks[0].channel_id = (u16)MESH_COLOR_TAG_FF00;
        unit->interact_flag_313c = 1;
        unit->pose_state_2d8a = 0;
        unit->input_mode_2d8c = 0;
        unit->mode_2d88 = 0;
        unit->fade_param_32e1 = 1U;
        unit->fade_mode_32e0 = 0U;
        g_RenderGpState_021 = 0U;
        g_RenderGpState_020 = 0;
        g_RenderBuffer_005 = 0;
        Field_GetOrSetField_036(unit);
        unit->slow_move_32e8 = 0U;
        unit->unit_ready_3138 = 1;
    } else {
        Actor_ProcessStep_079(mesh_mc_pack_obj(unit), 0);
        unit->fade_mode_32e0 = 1U;
        unit->anim_blocks[0].channel_id = (u16)MESH_COLOR_TAG_FF00;
        unit->pose_state_2d8a = 0;
        unit->input_mode_2d8c = 0;
        unit->stamina_d6c = 100;
        unit->slow_move_32e8 = 0U;
        unit->height_offset_d78 = 0.0f;
        g_RenderGpState_024 = 0U;
        unit->unit_ready_3138 = 1;
    }
    return 1;
}

s32 Render_GetOrSetField_071(void) {
    /* TODO: 0x001BBEF0 tail-jumps to label 0x001B4860 inside Render_UpdateHelper_022 without args. */
    Render_UpdateHelper_048(0, 0, 0, 0);
    return 0;
}

s32 Render_UpdateHelper_081(s32 val_a) {
    Render_UpdateHelper_032(val_a);
    Render_UpdateHelper_024(mesh_mc_unpack_obj(val_a));
    return 0;
}

void Render_GetOrSetField_072(s32 val_a) {
    MichMeshSlotUnit *unit = mesh_mc_unpack_obj(val_a);
    MichMeshTransformMat *mat = &unit->transform_mat;

    mat->row0[0] = 0.0f;
    mat->row0[1] = 0.0f;
    mat->row0[2] = 0.0f;
    mat->row0[3] = 1.0f;
    mat->row1[0] = 0.0f;
    mat->row1[1] = 0.0f;
    mat->row1[2] = 0.0f;
    mat->row1[3] = 1.0f;
    mat->row2_xyz[0] = 0.0f;
    mat->row2_xyz[1] = 0.0f;
    mat->row2_xyz[2] = 0.0f;
    mat->mat_flags = 7U;
}

s32 Render_GetOrSetField_073(s32 val_a) {
    MichMeshSlotUnit *unit = mesh_mc_unpack_obj(val_a);

    /* TODO: game_protos.h declares Anim_GetOrSetField_008 as void(void*, void*); binary returns s32. */
    Anim_GetOrSetField_008(&unit->transform_mat, NULL);
    return 0;
}

s32 Render_UpdateHelper_082(void *obj_a) {
    MichMeshSlotUnit *unit = obj_a;

    if (unit->active_preset_id < 0) {
        return 0;
    }
    unit->active_preset_id = -1;
    Render_UpdateHelper_032(mesh_mc_pack_obj(unit));
    Render_UpdateHelper_025(mesh_mc_pack_obj(unit));
    Render_GetOrSetField_027(unit);
    return 0;
}
