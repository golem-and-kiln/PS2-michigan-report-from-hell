/* VU0 actor lighting, handle transform accessors, facial animation triggers, and light-slot dispatchers. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "game_protos.h"
#include "render/vu0_lighting_c.h"

static void *vu0c_unpack_ptr(s32 addr) {
    uintptr_t raw = (uintptr_t)(u32)addr;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static s32 vu0c_pack_ptr(const void *ptr) {
    uintptr_t raw = 0;

    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)(u32)raw;
}

static s32 vu0c_dispatch_handle_slots(MichVu0Handle *handle, s32 arg_b) {
    if (handle->load_status_00 == 1) {
        MichVu0SlotTable *table = vu0c_unpack_ptr(handle->slot_table_ptr_20);
        u16 i;

        for (i = 0U; i < table->slot_count_0a; i++) {
            /* Binary calls Camera_ProcessStep_008(table->slot_ptrs_40[i], arg_b). */
            Camera_ProcessStep_008(vu0c_unpack_ptr(table->slot_ptrs_40[i]), arg_b);
        }
        return 1;
    }
    return 0;
}

static s32 vu0c_create_light_node(s32 owner_ptr, s32 slot_ptr, s32 param_b, s32 param_a) {
    s32 node_addr = Render_ProcessStep_134();
    MichVu0LightNode *node = vu0c_unpack_ptr(node_addr);

    node->owner_ptr_00 = owner_ptr;
    node->kind_0c = 0x16;
    node->node_param_b = param_b;
    node->node_param_a = param_a;
    node->slot_ptr_04 = slot_ptr;
    return node_addr;
}

f32 Render_UpdateHelper_030(s32 val_a, s32 val_b) {
    MichVec3 *dst = vu0c_unpack_ptr(val_a);
    MichVec4 temp;

    Render_UpdateHelper_031(vu0c_unpack_ptr(val_b + 0x20), &temp);
    dst->x = temp.x;
    dst->y = temp.y;
    dst->z = temp.z;
    return temp.z;
}

f32 Render_UpdateHelper_031(void *obj_a, void *obj_b) {
    MichVu0Handle *handle = obj_a;
    MichVec4 *out_vec = obj_b;

    out_vec->x = handle->pos_80.x;
    out_vec->y = handle->pos_80.y;
    out_vec->z = handle->pos_80.z;
    out_vec->w = VU0_HANDLE_SCALE_ONE;
    return out_vec->z;
}

s32 Render_ProcessStep_113(s32 val_a) {
    MichVu0Actor *actor = vu0c_unpack_ptr(val_a);
    void *res_raw = &actor->handle_20;

    actor->track_ptr_f0 = (s32)ResourceHandle_GetSlotValue(res_raw, 0);
    if (actor->track_ptr_f0 != 0) {
        /* TODO: game_protos.h declares Render_GetOrSetField_009(void); binary passes track_ptr_f0. */
        Render_GetOrSetField_009();
    }
    return 0;
}

void Render_UpdateHelper_032(s32 val_a) {
    MichVu0Actor *actor = vu0c_unpack_ptr(val_a);
    void *res_raw = &actor->handle_20;

    actor->track_ptr_f0 = (s32)ResourceHandle_GetSlotValue(res_raw, 0);
    if (actor->track_ptr_f0 != 0) {
        /* TODO: game_protos.h declares 2 args; binary passes only track_ptr_f0. */
        Render_ProcessStep_090(vu0c_unpack_ptr(actor->track_ptr_f0), 0);
    }
}

s32 Render_UpdateHelper_033(s32 val_a) {
    MichVu0Actor *actor = vu0c_unpack_ptr(val_a);
    void *res_raw = &actor->handle_20;

    actor->track_ptr_f0 = (s32)ResourceHandle_GetSlotValue(res_raw, 0);
    if (actor->track_ptr_f0 != 0) {
        Render_UpdateHelper_018(vu0c_unpack_ptr(actor->track_ptr_f0));
        actor->interp_flag_d0c = 1;
    }
    return 0;
}

s32 Render_ProcessStep_114(s32 val_a, s32 val_b) {
    MichVu0Actor *actor = vu0c_unpack_ptr(val_a);
    void *res_raw = &actor->handle_20;

    actor->track_ptr_f0 = (s32)ResourceHandle_GetSlotValue(res_raw, 0);
    if (actor->track_ptr_f0 != 0) {
        MichEventTrack *track = vu0c_unpack_ptr(actor->track_ptr_f0);

        Render_ProcessStep_089(actor->track_ptr_f0, vu0c_pack_ptr(&actor->anim_slots_f8[val_b]), 1, 0x14);
        EventTrack_SetEnabledFlag(track, 1U);
        EventTrack_SetTargetId(track, 0);
        actor->anim_timer_d08 = 0;
        actor->interp_flag_d0c = 0;
    }
    return 0;
}

s32 Render_ProcessStep_115(s32 val_a, s32 val_b, s32 val_c, s32 val_d) {
    MichVu0Actor *actor = vu0c_unpack_ptr(val_a);
    void *res_raw = &actor->handle_20;

    actor->track_ptr_f0 = (s32)ResourceHandle_GetSlotValue(res_raw, 0);
    if (actor->track_ptr_f0 != 0) {
        MichEventTrack *track = vu0c_unpack_ptr(actor->track_ptr_f0);

        /* TODO: game_protos.h declares 2 args; binary passes only track_ptr_f0. */
        Render_ProcessStep_090(vu0c_unpack_ptr(actor->track_ptr_f0), 0);
        Render_ProcessStep_089(actor->track_ptr_f0, vu0c_pack_ptr(&actor->anim_slots_f8[val_b]), 1, 0x14);
        EventTrack_SetEnabledFlag(track, (u32)val_d);
        EventTrack_SetTargetId(track, (s16)val_c);
        actor->anim_timer_d08 = val_c;
        actor->interp_flag_d0c = 0;
    }
    return 0;
}

s32 Render_ProcessStep_116(s32 val_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e) {
    MichVu0Actor *actor = vu0c_unpack_ptr(val_a);
    void *res_raw = &actor->handle_20;

    actor->track_ptr_f0 = (s32)ResourceHandle_GetSlotValue(res_raw, 0);
    if (actor->track_ptr_f0 != 0) {
        MichEventTrack *track = vu0c_unpack_ptr(actor->track_ptr_f0);

        Render_ProcessStep_089(actor->track_ptr_f0, vu0c_pack_ptr(&actor->anim_slots_f8[val_b]), val_d, 0x14);
        EventTrack_SetEnabledFlag(track, (u32)(val_e & 0xFF));
        EventTrack_SetTargetId(track, (s16)val_c);
        actor->anim_timer_d08 = val_c;
        actor->interp_flag_d0c = 0;
    }
    return 0;
}

s32 Render_GetOrSetField_032(s32 val_a, s32 val_b) {
    MichVu0Actor *actor = vu0c_unpack_ptr(val_a);

    return Camera_UpdateHelper_007(&actor->anim_slots_f8[val_b]);
}

s32 Render_GetOrSetField_033(void *obj_a) {
    MichVu0Actor *actor = obj_a;

    return actor->anim_timer_d08;
}

void Render_GetOrSetField_034(s32 val_a, s32 val_b) {
    MichVu0Actor *actor = vu0c_unpack_ptr(val_a);

    actor->handle_20.handle_state_70 = val_b;
}

void Render_GetOrSetField_035(s32 val_a) {
    MichVu0Actor *actor = vu0c_unpack_ptr(val_a);

    /* Tail-jump forwards caller's $a1; 0 passed when no second arg provided. */
    vu0c_dispatch_handle_slots(&actor->handle_20, 0);
}

f32 Render_GetOrSetField_036(s32 val_a, s32 val_b, s32 val_c) {
    MichVu0Actor *actor = vu0c_unpack_ptr(val_a);
    s32 res = Render_ProcessStep_080(&actor->handle_20, (f32)val_b, (f32)val_c);
    f32 out_val = 0.0f;

    memcpy(&out_val, &res, sizeof(out_val));
    return out_val;
}

s32 Render_UpdateHelper_034(s32 val_a) {
    MichVu0Actor *actor = vu0c_unpack_ptr(val_a);
    void *res_raw = &actor->handle_20;

    actor->track_ptr_f0 = (s32)ResourceHandle_GetSlotValue(res_raw, 0);
    return actor->track_ptr_f0;
}

s32 Render_GetOrSetField_037(void *obj_a, s32 val_b) {
    MichVu0Actor *actor = obj_a;
    void *handle_raw = &actor->handle_20;

    actor->active_flag_ccc = (u8)(val_b != 0 ? 1U : 0U);
    return ModelHandle_SetActiveBit(handle_raw, (u32)val_b);
}

s32 Render_ProcessStep_117(void *obj_a) {
    MichVu0Actor *actor = obj_a;

    if (actor->interp_steps_d00 >= 0) {
        actor->interp_pos_cd0.x += actor->interp_vel_cf0.x;
        actor->interp_pos_cd0.y += actor->interp_vel_cf0.y;
        actor->interp_pos_cd0.z += actor->interp_vel_cf0.z;
        actor->interp_steps_d00--;
        Render_GetOrSetField_038(&actor->handle_20, &actor->interp_pos_cd0);
    }
    return 0;
}

f32 Render_GetOrSetField_038(void *obj_a, void *obj_b) {
    MichVu0Handle *handle = obj_a;
    MichVec3 *src = obj_b;

    handle->interp_pos_90.x = src->x;
    handle->interp_pos_90.y = src->y;
    handle->interp_pos_90.z = src->z;
    return src->z;
}

s32 Render_UpdateHelper_035(void *obj_a) {
    MichVu0Actor *actor = obj_a;

    if (actor->interp_flag_d0c == 0) {
        actor->anim_timer_d08++;
    }
    return Render_ProcessStep_117(actor);
}

s32 Render_ProcessStep_118(void *obj_a, s32 val_b) {
    MichVu0Actor *actor = obj_a;
    s32 slot_addr;
    s32 face_track_addr;
    s32 face_slot_addr;
    MichVu0Track *face_track;
    MichEventTrack *face_ev_track;

    actor->face_active_d10 = 1;
    slot_addr = Audio_GetOrSetField_029(vu0c_pack_ptr(actor), val_b);
    actor->face_idx_d14 = Camera_UpdateHelper_007(vu0c_unpack_ptr(slot_addr)) - 1;
    face_track_addr = Render_ProcessStep_051(&actor->handle_20, VU0_TAG_FACE);
    face_slot_addr = Audio_GetOrSetField_029(vu0c_pack_ptr(actor), val_b);
    Render_ProcessStep_089(face_track_addr, face_slot_addr, 1, 0x14);
    face_track = vu0c_unpack_ptr(face_track_addr);
    face_track->flags_0c = (face_track->flags_0c & VU0_TRACK_MASK_BFFF) | VU0_TRACK_FLAG_4000;
    face_ev_track = vu0c_unpack_ptr(face_track_addr);
    EventTrack_SetEnabledFlag(face_ev_track, 1U);
    EventTrack_SetTargetId(face_ev_track, 0);
    return 0;
}

s32 Render_UpdateHelper_036(s32 val_a) {
    MichVu0Actor *actor = vu0c_unpack_ptr(val_a);
    s32 face_track_addr = Render_ProcessStep_051(&actor->handle_20, VU0_TAG_FACE);
    MichEventTrack *face_ev_track = vu0c_unpack_ptr(face_track_addr);

    actor->face_active_d10 = 0;
    EventTrack_SetTargetId(face_ev_track, 0);
    Render_UpdateHelper_018(face_ev_track);
    return 0;
}

s32 Render_ProcessStep_119(s32 val_a, s32 val_b) {
    MichVu0Actor *actor = vu0c_unpack_ptr(val_a);
    s32 count = Render_UpdateHelper_016(&actor->handle_20);

    if (actor->mat_init_d0e == 0 && count > 0) {
        s32 stride_off = val_b << 6;
        s32 i;

        for (i = 0; i < count; i++) {
            s32 base_a;
            s32 base_b;

            (void)i;
            /* TODO: game_protos.h declares 1 arg for Render_ProcessStep_086/087; binary passes (&actor->handle_20, i). */
            base_a = Render_ProcessStep_086(&actor->handle_20);
            base_b = Render_ProcessStep_087(&actor->handle_20);
            Render_ProcessStep_085(&actor->handle_20, i, base_a + stride_off, base_b + stride_off);
            actor->mat_init_d0e = 1;
        }
    }
    return Render_ProcessStep_054(vu0c_pack_ptr(&actor->handle_20));
}

void Render_UpdateHelper_037(s32 val_a, s32 val_b, s32 val_c, s32 val_d) {
    MichVu0Actor *actor = vu0c_unpack_ptr(val_a);

    Anim_UpdateHelper_021(actor->sub_c40, vu0c_unpack_ptr(val_b));
    Anim_UpdateHelper_020(actor->sub_c40, 0, vu0c_unpack_ptr(val_c));
    Anim_UpdateHelper_019(actor->sub_c40, 0, vu0c_unpack_ptr(val_d));
}

s32 Render_UpdateHelper_038(void *obj_a, s32 val_b) {
    MichVu0LightManager *mgr = obj_a;
    s32 i;

    mgr->base_offset_12d0 = val_b;
    for (i = 0; i < 50; i++) {
        Core_UpdateHelper_009(&mgr->slots_10[i]);
    }
    return 0;
}

s32 Render_UpdateHelper_039(void *obj_a, s32 val_b, s32 val_c) {
    MichVu0LightManager *mgr = obj_a;

    return vu0c_create_light_node(
        vu0c_pack_ptr(mgr->target_a_12d8),
        vu0c_pack_ptr(&mgr->slots_10[val_c]),
        mgr->base_offset_12d0 + 0x21E8,
        val_b
    );
}

s32 Render_GetOrSetField_039(void *obj_a) {
    MichVu0LightManager *mgr = obj_a;

    return vu0c_create_light_node(
        vu0c_pack_ptr(mgr->target_b_12dc),
        vu0c_pack_ptr(&mgr->slots_10[0]),
        mgr->base_offset_12d0 + 0x21E8,
        0
    );
}

void Render_GetOrSetField_040(void *obj_a) {
    MichVu0SubObj54 *sub = obj_a;

    sub->mode_54 = 8;
}

s32 Render_GetOrSetField_041(s32 val_a, s32 val_b) {
    MichVu0LightManager *mgr = vu0c_unpack_ptr(val_a);

    return vu0c_create_light_node(
        vu0c_pack_ptr(mgr->target_a_12d8),
        vu0c_pack_ptr(&mgr->slots_10[val_b]),
        0,
        -1
    );
}

s32 Render_GetOrSetField_042(s32 val_a) {
    MichVu0LightManager *mgr = vu0c_unpack_ptr(val_a);

    return vu0c_create_light_node(
        vu0c_pack_ptr(mgr->target_b_12dc),
        vu0c_pack_ptr(&mgr->slots_10[0]),
        0,
        -1
    );
}

s32 Render_ProcessStep_120(s32 val_a, s32 val_b, void *obj_c, void *obj_d) {
    MichVu0LightManager *mgr = vu0c_unpack_ptr(val_a);
    MichVec3 *vec_a = obj_c;
    MichVec3 *vec_b = obj_d;
    MichVu0LightSlot *slot = &mgr->slots_10[val_b];

    Core_UpdateHelper_013(slot, vec_a->x, vec_a->y, vec_a->z);
    Render_UpdateHelper_040(slot, vec_b->x, vec_b->y, vec_b->z);
    /* TODO: game_protos.h declares Core_GetOrSetField_009(void); binary passes slot. */
    Core_GetOrSetField_009();
    return 0;
}

void Render_UpdateHelper_040(void *obj_a, f32 scalar_a, f32 scalar_b, f32 scalar_c) {
    MichVu0LightSlot *slot = obj_a;

    if (slot->pos_block10_ptr_4c != 0) {
        MichVu0PosBlock10 *blk10 = vu0c_unpack_ptr(slot->pos_block10_ptr_4c);

        blk10->pos_10.x = scalar_a;
        blk10->pos_10.y = scalar_b;
        blk10->pos_10.z = scalar_c;
    } else {
        MichVu0PosBlock20 *blk20 = vu0c_unpack_ptr(slot->pos_block20_ptr_40);

        blk20->pos_20.x = scalar_a;
        blk20->pos_20.y = scalar_b;
        blk20->pos_20.z = scalar_c;
    }
}

s32 Render_ProcessStep_121(s32 val_a, s32 val_b, void *obj_c, s32 val_d) {
    MichVu0LightManager *mgr = vu0c_unpack_ptr(val_a);
    MichVec3 *vec_a = obj_c;
    MichVec3 *vec_b = vu0c_unpack_ptr(val_d);
    MichVu0LightSlot *slot = &mgr->slots_10[val_b];

    Core_UpdateHelper_013(slot, vec_a->x, vec_a->y, vec_a->z);
    Render_UpdateHelper_040(slot, vec_b->x, vec_b->y, vec_b->z);
    /* TODO: game_protos.h declares Core_GetOrSetField_009(void); binary passes slot. */
    Core_GetOrSetField_009();
    return 0;
}

s32 Render_UpdateHelper_041(s32 val_a, s32 val_b, s32 val_c) {
    MichVu0LightManager *mgr = vu0c_unpack_ptr(val_a);

    (void)val_b;
    (void)val_c;
    /* TODO: game_protos.h declares Render_GetOrSetField_043(void); binary passes (&mgr->slots_10[val_b], val_c). */
    mgr->active_task_00 = Render_GetOrSetField_043();
    return mgr->active_task_00;
}

s32 Render_GetOrSetField_043(void) {
    /* TODO: game_protos.h declares Render_GetOrSetField_043(void); binary tail-jumps to Core_ProcessStep_025 + 0x2E0. */
    return Core_ProcessStep_025(0, 0, 0);
}

s32 Render_ProcessStep_122(s32 val_a, s32 val_b) {
    (void)val_a;
    (void)val_b;
    /* TODO: game_protos.h declares Core_GetOrSetField_010(void); binary passes slots 0..5 of mgr with val_b and flags {0,0,1,1,1,1}. */
    Core_GetOrSetField_010();
    Core_GetOrSetField_010();
    Core_GetOrSetField_010();
    Core_GetOrSetField_010();
    Core_GetOrSetField_010();
    return Core_GetOrSetField_010();
}

s32 Render_ProcessStep_123(s32 val_a, s32 val_b) {
    (void)val_a;
    (void)val_b;
    /* TODO: game_protos.h declares Core_GetOrSetField_010(void); binary passes slots 6..11 of mgr with val_b and flags {1,0,1,3,1,0}. */
    Core_GetOrSetField_010();
    Core_GetOrSetField_010();
    Core_GetOrSetField_010();
    Core_GetOrSetField_010();
    Core_GetOrSetField_010();
    return Core_GetOrSetField_010();
}
