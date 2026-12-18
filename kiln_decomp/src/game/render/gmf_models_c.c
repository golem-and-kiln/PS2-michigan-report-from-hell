/* GMF quad primitive setup, model animation/audio state sync, and bone node helpers. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "render/gmf_models_c.h"
#include "sdk/ee_sdk.h"
#include "game_protos.h"

static void *gmf_c_unpack_ptr(s32 addr_val) {
    uintptr_t raw = (uintptr_t)(u32)addr_val;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static s32 gmf_c_pack_ptr(void *ptr) {
    uintptr_t raw = 0;

    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)(u32)raw;
}

static u32 gmf_c_f32_to_u32(f32 val) {
    if (val >= GMF_F32_U32_MAX_BOUND) {
        return GMF_GS_MAX_Z;
    }
    if (val >= GMF_F32_SIGN_BOUND) {
        return (u32)(s32)(val - GMF_F32_SIGN_BOUND) | GMF_U32_MSB_BIT;
    }
    return (u32)(s32)val;
}

static void gmf_c_sync_cam_vectors(MichGmfWorldRef *world, s32 slot_handle) {
    MichVec4 vec_a;
    MichVec4 vec_b;
    MichVec4 vec_c;
    MichVec4 vec_d;
    void *cam_raw = g_FieldBuffer_008;
    MichGmfCamPair *cam = cam_raw;
    void *slot_obj = gmf_c_unpack_ptr(slot_handle);

    Render_UpdateHelper_028(gmf_c_pack_ptr(&vec_a), slot_handle);
    Actor_GetOrSetField_022(&vec_b, &vec_a);
    Render_UpdateHelper_030(gmf_c_pack_ptr(&vec_c), slot_handle);
    Actor_GetOrSetField_022(&vec_d, &vec_c);
    Audio_UpdateHelper_035(slot_obj, &vec_b);
    Audio_UpdateHelper_037(slot_obj, &vec_d);
    Anim_ProcessStep_031(world->sub_1180, &vec_b.x, &vec_b.y, &vec_b.z);
    Anim_UpdateHelper_013(world->sub_1180, &vec_d.x, &vec_d.y, &vec_d.z);
    Actor_GetOrSetField_022(&cam->vec_00, &vec_b);
    Actor_GetOrSetField_022(&cam->vec_10, &vec_d);
    Actor_GetOrSetField_022(&cam->vec_20, &vec_b);
    Actor_GetOrSetField_022(&cam->vec_30, &vec_d);
}

f32 Render_ProcessStep_106(s32 val_a, void *obj_b) {
    MichGmfSceneRef *scene = gmf_c_unpack_ptr(val_a);
    MichGmfQuadSprite *quad = obj_b;
    MichGmfQuadContext *ctx = &quad->contexts[g_RenderViewContext];
    void *disp_raw = g_DisplayBufferState;
    MichGmfDisplayBufferList *disp_list = disp_raw;
    f32 x_left = GMF_GS_COORD_CENTER_OFFSET + (quad->pos_x - quad->half_w);
    f32 x_right = GMF_GS_COORD_CENTER_OFFSET + (quad->pos_x + quad->half_w);
    f32 y_top = (f32)scene->viewport_y_a910 + (quad->pos_y - quad->half_h);
    f32 y_bottom = (f32)scene->viewport_y_a910 + (quad->pos_y + quad->half_h);
    s32 i;

    for (i = 0; i < 4; i++) {
        u32 color_val = gmf_c_f32_to_u32(quad->color[i]);
        ctx->v0_rgba[i] = color_val;
        ctx->v1_rgba[i] = color_val;
        ctx->v3_rgba[i] = color_val;
        ctx->v2_rgba[i] = color_val;
    }

    ctx->v0_x = (u16)gmf_c_f32_to_u32(x_left);
    ctx->v0_y = (u16)gmf_c_f32_to_u32(y_top);
    ctx->v0_z = GMF_GS_MAX_Z;

    ctx->v1_x = (u16)gmf_c_f32_to_u32(x_right);
    ctx->v1_y = (u16)gmf_c_f32_to_u32(y_top);
    ctx->v1_z = GMF_GS_MAX_Z;

    ctx->v2_x = (u16)gmf_c_f32_to_u32(x_left);
    ctx->v2_y = (u16)gmf_c_f32_to_u32(y_bottom);
    ctx->v2_z = GMF_GS_MAX_Z;

    ctx->v3_x = (u16)gmf_c_f32_to_u32(x_right);
    ctx->v3_y = (u16)gmf_c_f32_to_u32(y_bottom);
    ctx->v3_z = GMF_GS_MAX_Z;

    Core_ProcessStep_076(
        gmf_c_pack_ptr(disp_list->entries[g_RenderViewContext].queue_130),
        gmf_c_pack_ptr(ctx),
        g_RenderViewContext
    );
    return 0.0f;
}

void Render_GetOrSetField_013(void *obj_a, s32 val_b) {
    MichGmfSimpleNode *node = obj_a;

    node->actor_slot1_10 = val_b;
}

void Render_GetOrSetField_014(void *obj_a, s32 val_b) {
    MichGmfSimpleNode *node = obj_a;

    node->actor_slot0_0c = val_b;
}

void Render_GetOrSetField_015(void *obj_a, s32 val_b, s32 val_c) {
    MichGmfSimpleNode *node = obj_a;

    node->stage_id_3c = val_b;
    node->room_id_40 = val_c;
}

s32 Render_GetOrSetField_016(void *obj_a) {
    MichGmfSimpleNode *node = obj_a;

    return node->state_04;
}

s32 Render_ProcessStep_107(s32 val_a) {
    MichGmfController *ctrl = gmf_c_unpack_ptr(val_a);
    MichGmfWorldRef *world = gmf_c_unpack_ptr(ctrl->world_5384);
    s32 *slots;
    s32 state;

    if (Render_GetOrSetField_020(&ctrl->sub_10) == 0) {
        slots = gmf_c_unpack_ptr(world->slots_2520);
        Render_GetOrSetField_019(&ctrl->sub_10, slots[0]);
        Render_GetOrSetField_018(&ctrl->sub_10, gmf_c_pack_ptr(world->sub_1180));
        Render_GetOrSetField_017(&ctrl->sub_10, ctrl->mode_param_5430);
        Audio_GetOrSetField_054(gmf_c_unpack_ptr(slots[0]), 0);
        Audio_GetOrSetField_051(gmf_c_unpack_ptr(slots[0]), 0);
    }

    Event_ProcessStep_014(&ctrl->sub_10);
    state = Render_GetOrSetField_020(&ctrl->sub_10);
    if (state == 4) {
        world = gmf_c_unpack_ptr(ctrl->world_5384);
        slots = gmf_c_unpack_ptr(world->slots_2520);
        gmf_c_sync_cam_vectors(world, slots[0]);
        Event_GetOrSetField_007(&ctrl->sub_10);
        Audio_GetOrSetField_051(gmf_c_unpack_ptr(slots[0]), 1);
        ctrl->active_53dc = 0;
    }
    return 0;
}

void Render_GetOrSetField_017(void *obj_a, s32 val_b) {
    MichGmfSubCtrlA *sub = obj_a;

    sub->mode_param_0c = val_b;
}

void Render_GetOrSetField_018(void *obj_a, s32 val_b) {
    MichGmfSubCtrlA *sub = obj_a;

    sub->anim_sub_08 = val_b;
}

void Render_GetOrSetField_019(void *obj_a, s32 val_b) {
    MichGmfSubCtrlA *sub = obj_a;

    sub->actor_addr_04 = val_b;
}

s32 Render_GetOrSetField_020(void *obj_a) {
    MichGmfSubCtrlA *sub = obj_a;

    return sub->state_00;
}

s32 Render_ProcessStep_108(s32 val_a) {
    MichGmfController *ctrl = gmf_c_unpack_ptr(val_a);
    MichGmfWorldRef *world = gmf_c_unpack_ptr(ctrl->world_5384);
    s32 *slots;
    s32 state;

    if (Render_GetOrSetField_025(&ctrl->sub_370) == 0) {
        slots = gmf_c_unpack_ptr(world->slots_2520);
        Render_GetOrSetField_024(&ctrl->sub_370, slots[0]);
        Render_GetOrSetField_023(&ctrl->sub_370, 0);
        Render_GetOrSetField_022(&ctrl->sub_370, gmf_c_pack_ptr(world->sub_1180));
        Render_GetOrSetField_021(&ctrl->sub_370, ctrl->mode_param_5430);
    }

    Core_ProcessStep_012(&ctrl->sub_370);
    state = Render_GetOrSetField_025(&ctrl->sub_370);
    if (state == 3) {
        world = gmf_c_unpack_ptr(ctrl->world_5384);
        slots = gmf_c_unpack_ptr(world->slots_2520);
        gmf_c_sync_cam_vectors(world, slots[0]);
        Core_GetOrSetField_005(&ctrl->sub_370);
        Audio_GetOrSetField_054(gmf_c_unpack_ptr(slots[0]), 0);
        ctrl->active_53dc = 0;
    }
    return 0;
}

s32 Render_GetOrSetField_021(void *obj_a, s32 val_b) {
    MichGmfSubCtrlB *sub = obj_a;

    sub->mode_param_434 = val_b;
    return 0;
}

s32 Render_GetOrSetField_022(void *obj_a, s32 val_b) {
    MichGmfSubCtrlB *sub = obj_a;

    sub->anim_sub_430 = val_b;
    return 0;
}

void Render_GetOrSetField_023(void *obj_a, s32 val_b) {
    MichGmfSubCtrlB *sub = obj_a;

    sub->sub_state_42c = val_b;
}

void Render_GetOrSetField_024(void *obj_a, s32 val_b) {
    MichGmfSubCtrlB *sub = obj_a;

    sub->actor_addr_428 = val_b;
}

s32 Render_GetOrSetField_025(void *obj_a) {
    MichGmfSubCtrlB *sub = obj_a;

    return sub->state_420;
}

s32 Render_ProcessStep_109(void *obj_a) {
    MichGmfController *ctrl = obj_a;
    MichGmfWorldRef *world = gmf_c_unpack_ptr(ctrl->world_5384);
    s32 focus_val = Field_GetOrSetField_061(gmf_c_unpack_ptr(world->event_host_2524));

    Render_ProcessStep_191(world->slots_2520, focus_val);
    g_FieldBuffer_008[0] = g_RenderGpState_015;
    g_FieldBuffer_009[0] = g_RenderGpState_016;
    g_FieldBuffer_010[0] = g_RenderGpState_017;
    g_RenderBuffer_009[0] = g_FieldGpState_003;
    g_RenderState_001 = g_FieldGpState_008;
    g_FieldState_003 = g_FieldGpState_009;

    world = gmf_c_unpack_ptr(ctrl->world_5384);
    if (Field_GetOrSetField_052(gmf_c_unpack_ptr(world->sub_251c)) == 0) {
        ctrl->active_53dc = 0;
        world = gmf_c_unpack_ptr(ctrl->world_5384);
        Anim_UpdateHelper_010(world->sub_1180, g_RenderGpState_015, g_RenderGpState_016, g_RenderGpState_017);
        world = gmf_c_unpack_ptr(ctrl->world_5384);
        Anim_UpdateHelper_012(world->sub_1180, g_FieldGpState_003, g_FieldGpState_008, g_FieldGpState_009);
    }
    return 0;
}

s32 Render_ProcessStep_110(void *obj_a) {
    MichGmfController *ctrl = obj_a;

    if (ctrl->state_53e0 == 0) {
        MichGmfWorldRef *world = gmf_c_unpack_ptr(ctrl->world_5384);

        Audio_ProcessStep_062(world->event_host_2524, -1);
        world = gmf_c_unpack_ptr(ctrl->world_5384);
        Field_UpdateStateMachine_002(world->ptr_2530_s32, world->ptr_258c_s32);
        ctrl->state_53e0 = 1;
    }
    return 0;
}

s32 Render_ProcessStep_111(void *obj_a) {
    MichGmfController *ctrl = obj_a;
    MichGmfWorldRef *world = gmf_c_unpack_ptr(ctrl->world_5384);
    s32 *slots = gmf_c_unpack_ptr(world->slots_2520);
    s32 slot_res = Audio_GetOrSetField_049(gmf_c_unpack_ptr(slots[0]));

    if (slot_res != 0) {
        MichGmfAudioSlot *slot = gmf_c_unpack_ptr(slot_res);
        s32 next_tag = (s32)((slot->flags_28 >> 3) & GMF_ANIM_SLOT_MASK);

        if (ctrl->cur_anim_tag_5440 != next_tag) {
            ctrl->prev_anim_tag_5444 = ctrl->cur_anim_tag_5440;
            ctrl->cur_anim_tag_5440 = next_tag;
            ctrl->anim_tag_frames_5448 = 0;
        } else {
            ctrl->anim_tag_frames_5448 += 1;
        }
    } else {
        ctrl->anim_tag_frames_5448 += 1;
    }
    return 0;
}

s32 Render_GetOrSetField_026(void *obj_a) {
    MichGmfController *ctrl = obj_a;

    return ctrl->active_flag_53fc;
}

s32 Render_ProcessStep_112(void *obj_a, void *obj_b) {
    MichGmfModelState *model = obj_a;
    MichGmfModelData *data = obj_b;
    s32 i;

    model->world_root_00 = data->world_root_00;
    model->group_obj_04 = gmf_c_pack_ptr(data->block_10);
    model->cam_pair_buf_08 = gmf_c_pack_ptr(data->block_1fb0);
    model->anim_bank_0c = gmf_c_pack_ptr(data->block_1fc8);
    model->aux_anim_bank_10 = gmf_c_pack_ptr(data->block_20d8);
    model->ik_state_a_cc0 = 0;

    for (i = 0; i < 80; i++) {
        Camera_UpdateHelper_004(&model->items_f8[i]);
        Camera_UpdateHelper_003(gmf_c_unpack_ptr(model->cam_pair_buf_08), &model->items_f8[i]);
    }

    model->blend_state_cc8 = 0;
    Anim_UpdateHelper_018(gmf_c_pack_ptr(model->sub_c40), 0);
    Render_GetOrSetField_034(gmf_c_pack_ptr(model), gmf_c_pack_ptr(model->sub_c40));
    Render_GetOrSetField_035(gmf_c_pack_ptr(model));
    Render_ProcessStep_020(&model->sub_20, 0, 0, 0, 0, 0, 0);
    Render_ProcessStep_016(gmf_c_unpack_ptr(model->group_obj_04), gmf_c_pack_ptr(&model->sub_20));

    model->bone_state_cd0 = 0;
    model->bone_state_cd4 = 0;
    model->bone_state_cd8 = 0;
    model->bone_state_cdc = 0;
    model->bone_state_ce0 = 0;
    model->bone_state_ce4 = 0;
    model->bone_state_ce8 = 0;
    model->bone_state_cec = 0;
    model->active_slot_d00 = -1;
    model->anim_sub_mode_d0e = 0;
    model->anim_flags_d08 = 0;
    model->anim_frame_d0c = 0;
    model->anim_timer_d10 = 0;
    model->anim_slot_d12 = 0;
    model->anim_extra_d14 = 0;
    model->cur_anim_id_f4 = -1;
    Anim_UpdateHelper_018(gmf_c_pack_ptr(model->sub_c40), 0);
    return 0;
}

void Render_UpdateHelper_021(s32 val_a, s32 val_b) {
    MichGmfModelState *model = gmf_c_unpack_ptr(val_a);

    if (val_b >= 0) {
        model->cur_anim_id_f4 = (s16)val_b;
        Render_UpdateHelper_046(gmf_c_pack_ptr(&model->sub_20), model->anim_bank_0c, val_b);
    }
}

s32 Render_GetOrSetField_027(void *obj_a) {
    MichGmfModelState *model = obj_a;
    MichGmfSpawnNode *node;

    model->cur_anim_id_f4 = -1;
    model->anim_sub_mode_d0e = 0;
    node = gmf_c_unpack_ptr(Render_ProcessStep_134());
    node->model_target_00 = gmf_c_pack_ptr(&model->sub_20);
    node->cmd_0c = 0;
    node->val_14 = 0;
    node->state_10 = -1;
    return gmf_c_pack_ptr(node);
}

void Render_GetOrSetField_028(void) {
}

s32 Render_UpdateHelper_022(void *obj_a) {
    MichGmfModelState *model = obj_a;

    Render_UpdateHelper_048(
        gmf_c_pack_ptr(&model->ik_state_a_cc0),
        gmf_c_pack_ptr(model->items_f8),
        model->aux_anim_bank_10,
        (s32)model->cur_anim_id_f4
    );
    return 0;
}

void Render_UpdateHelper_023(void *obj_a) {
    MichGmfModelState *model = obj_a;

    if (model->ik_state_a_cc0 != 0) {
        Render_UpdateHelper_054(gmf_c_pack_ptr(&model->ik_state_a_cc0), gmf_c_pack_ptr(model->items_f8));
    }
}

void Render_UpdateHelper_024(void *obj_a) {
    MichGmfModelState *model = obj_a;
    u8 *base_bytes = obj_a;

    if (model->ik_state_b_cc4 != 0) {
        Render_UpdateHelper_054(gmf_c_pack_ptr(&model->ik_state_b_cc4), gmf_c_pack_ptr(&base_bytes[0x800]));
    }
}

void Render_UpdateHelper_025(s32 val_a) {
    Render_UpdateHelper_032(val_a);
    Render_UpdateHelper_023(gmf_c_unpack_ptr(val_a));
}

s32 Render_UpdateHelper_026(s32 val_a, void *obj_b) {
    MichGmfModelState *model = gmf_c_unpack_ptr(val_a);
    MichVec3 *vec = obj_b;

    return Field_GetOrSetField_025(&model->sub_20, vec->x, vec->y, vec->z);
}

s32 Render_UpdateHelper_027(s32 val_a, void *obj_b) {
    MichGmfModelState *model = gmf_c_unpack_ptr(val_a);
    MichVec3 *vec = obj_b;

    Render_GetOrSetField_029(&model->sub_20, vec->x, vec->y, vec->z);
    return 0;
}

void Render_GetOrSetField_029(void *obj_a, f32 scalar_a, f32 scalar_b, f32 scalar_c) {
    MichGmfSub20 *sub = obj_a;

    sub->vec_80.x = scalar_a;
    sub->vec_80.y = scalar_b;
    sub->vec_80.z = scalar_c;
}

s32 Render_GetOrSetField_030(s32 val_a, void *obj_b) {
    MichGmfModelState *model = gmf_c_unpack_ptr(val_a);
    MichVec3 *vec = obj_b;

    return Field_GetOrSetField_025(&model->sub_20, vec->x, vec->y, vec->z);
}

s32 Render_GetOrSetField_031(s32 val_a, void *obj_b) {
    MichGmfModelState *model = gmf_c_unpack_ptr(val_a);
    MichVec3 *vec = obj_b;

    Render_GetOrSetField_029(&model->sub_20, vec->x, vec->y, vec->z);
    return 0;
}

f32 Render_UpdateHelper_028(s32 val_a, s32 val_b) {
    MichVec3 *out = gmf_c_unpack_ptr(val_a);
    MichGmfModelState *model = gmf_c_unpack_ptr(val_b);
    MichVec4 tmp;

    Render_UpdateHelper_029(&model->sub_20, &tmp);
    out->x = tmp.x;
    out->y = tmp.y;
    out->z = tmp.z;
    return tmp.z;
}

f32 Render_UpdateHelper_029(void *obj_a, void *obj_b) {
    MichGmfSub20 *sub = obj_a;
    MichVec4 *out = obj_b;

    out->x = sub->vec_90.x;
    out->y = sub->vec_90.y;
    out->z = sub->vec_90.z;
    out->w = 1.0f;
    return out->z;
}
