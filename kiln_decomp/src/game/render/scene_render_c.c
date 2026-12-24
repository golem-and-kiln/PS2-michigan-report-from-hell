/* Scene render loader tasks, stage slot lifecycle, raycast query wrappers, and actor animation helpers. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "game_protos.h"
#include "render/scene_render_c.h"

static const char *const k_SceneStageBinPaths[7] = {
    "HAYA\\STAGE1.BIN",
    "HAYA\\STAGE2.BIN",
    "HAYA\\STAGE3.BIN",
    "HAYA\\STAGE4.BIN",
    "HAYA\\STAGE5.BIN",
    "HAYA\\STAGE6.BIN",
    "HAYA\\STAGE7.BIN"
};

static void *scene_unpack_ptr(s32 addr) {
    uintptr_t raw = (uintptr_t)(u32)addr;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static s32 scene_pack_ptr(const void *ptr) {
    uintptr_t raw = 0;

    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)(u32)raw;
}

static s32 scene_anim_slot_advance_state(MichSceneCAnimSlot *slot) {
    if (slot->state_64 == 1U) {
        slot->state_64 = 3U;
        slot->flags_2a = (u16)(slot->flags_2a | SCENE_FLAG_0008);
        return 1;
    }
    return 0;
}

static s32 scene_anim_slot_rewind(MichSceneCAnimSlot *slot) {
    if ((slot->flags_2a & 0x0004U) != 0U || slot->active_ptr_24 == 0) {
        slot->frame_28 = 0;
    } else {
        MichSceneAnimHeader *header = scene_unpack_ptr(slot->header_ptr_20);
        u16 frame_count = header->frame_count_10;
        if ((s16)frame_count <= 0) {
            slot->frame_28 = -1;
        } else {
            slot->frame_28 = (s16)(frame_count - 1U);
        }
    }
    slot->state_64 = 4U;
    slot->flags_2a = (u16)(slot->flags_2a | SCENE_FLAG_0008);
    return 1;
}

void Render_ProcessStep_163(s32 val_a) {
    if ((s16)g_ModelLoadErrorCode == 2) {
        if (Actor_GetOrSetField_020(scene_unpack_ptr(val_a)) == 0) {
            Render_UpdateHelper_061();
        }
    } else if ((s16)g_ModelLoadErrorCode == 0) {
        if (Actor_GetOrSetField_020(scene_unpack_ptr(val_a)) >= 2) {
            Actor_ProcessStep_022(val_a);
        }
        g_ModelLoadErrorCode = 2U;
    }
}

void Render_ProcessStep_164(s32 val_a) {
    if ((s16)g_ModelLoadErrorCode == 2) {
        if (Render_GetOrSetField_046(scene_unpack_ptr(val_a)) == 0) {
            Render_UpdateHelper_061();
        }
    } else if ((s16)g_ModelLoadErrorCode == 0) {
        if (Render_GetOrSetField_046(scene_unpack_ptr(val_a)) >= 3) {
            Render_GetOrSetField_040(scene_unpack_ptr(val_a));
        }
        g_ModelLoadErrorCode = 2U;
    }
}

void Render_ProcessStep_165(s32 val_a, s32 val_b) {
    MichSceneIntWrap *handle = scene_unpack_ptr(val_a);
    MichSceneItem60 *items = scene_unpack_ptr(val_b);

    if ((s16)g_ModelLoadErrorCode == 4) {
        s32 count = Core_GetOrSetField_025(scene_unpack_ptr(handle->value_00));
        s32 ready = 0;
        s32 i;

        for (i = 0; i < count; i++) {
            if (Render_GetOrSetField_046(&items[i]) == 0) {
                ready++;
            }
        }
        if (count == ready) {
            Boot_ProcessStep_009(handle->value_00);
            handle->value_00 = 0;
            Render_UpdateHelper_061();
        }
    } else if ((s16)g_ModelLoadErrorCode == 0) {
        s32 count = Core_GetOrSetField_025(scene_unpack_ptr(handle->value_00));
        s32 i;

        for (i = 0; i < count; i++) {
            if (Render_GetOrSetField_046(&items[i]) != 0) {
                Render_GetOrSetField_045(&items[i]);
            }
        }
        g_ModelLoadErrorCode = 4U;
    }
}

s32 Render_UpdateHelper_060(void) {
    if ((s16)g_ModelLoadErrorCode == 2) {
        return Render_UpdateHelper_061();
    }
    if ((s16)g_ModelLoadErrorCode == 0) {
        MichSceneModelNode *node = scene_unpack_ptr(g_ModelActiveNode);

        Audio_GetOrSetField_003(-1 - node->slot_id_10);
        g_ModelLoadErrorCode = 2U;
    }
    return 0;
}

s32 Render_UpdateHelper_061(void) {
    MichSceneModelNode *node = scene_unpack_ptr(g_ModelActiveNode);

    g_ModelActiveNode = node->next_ptr_08;
    Boot_ProcessStep_009(scene_pack_ptr(node));
    g_ModelLoadErrorCode = 0U;
    if (g_ModelActiveNode == 0) {
        g_RenderBuffer_004 = 0;
        g_AudioGpState_006 = 5U;
    }
    return 0;
}

s32 Render_UpdateHelper_062(void) {
    MichSceneModelNode *node = scene_unpack_ptr(g_ModelActiveNode);
    s32 count = 0;

    while (node != NULL) {
        node = scene_unpack_ptr(node->next_ptr_08);
        count++;
    }
    return count;
}

s32 Render_GetOrSetField_050(void *obj_a) {
    MichSceneTask *task = obj_a;

    task->active_10 = 1;
    /* TODO: game_protos.h declares Core_UpdateHelper_039(void); binary passes (Render_ProcessStep_166, 0, 10, task, 0). */
    return Core_UpdateHelper_039();
}

s32 Render_GetOrSetField_051(s32 val_a) {
    (void)val_a;
    /* TODO: game_protos.h declares Core_UpdateHelper_039(void); binary passes (Render_UpdateHelper_063, 0, 11, val_a, 0). */
    return Core_UpdateHelper_039();
}

s32 Render_ProcessStep_166(s32 val_a) {
    MichSceneTask *task = scene_unpack_ptr(val_a);
    MichSceneTaskWork *work;

    printf("task!\n");
    work = scene_unpack_ptr(task->work_ptr_04);
    while (work->read_handle_0c < 0) {
        work->read_handle_0c = Core_ProcessStep_063(work->archive_path_04, work->entry_idx_08, work, 0);
        Core_ProcessStep_088(task, 0, 0, 0);
    }
    while (Core_UpdateHelper_016(work->read_handle_0c) == 0) {
        Core_ProcessStep_088(task, 0, 0, 0);
    }
    work->state_10 = 2;
    printf("file read ok!\n");
    return Core_ProcessStep_087(task);
}

void Render_UpdateHelper_063(void *obj_a) {
    MichSceneTask *task = obj_a;
    MichSceneTaskWork *work = scene_unpack_ptr(task->work_ptr_04);

    Boot_ProcessStep_009(work->buffer_00);
    Field_GetOrSetField_023(work);
    printf("taskend!\n");
    Core_ProcessStep_087(task);
}

s32 Render_CdvdStreamOp_001(s32 val_a) {
    u8 cd_clock[8];
    void *field_ctx_raw = &g_FieldBuffer_008[16];

    SCE__sceCdReadClock(cd_clock);
    CRT__vsprintf_wrap((s32)cd_clock[1] * (s32)cd_clock[2] * (s32)cd_clock[3]);
    Field_ProcessStep_023(scene_pack_ptr(field_ctx_raw), val_a);
    Render_GetOrSetField_052(field_ctx_raw, 0);
    for (;;) {
        /* TODO: game_protos.h declares Field_GetOrSetField_011(void); binary passes field_ctx_raw. */
        Field_GetOrSetField_011();
        Field_ProcessStep_024(scene_pack_ptr(field_ctx_raw));
        Core_ProcessStep_088(scene_unpack_ptr(val_a), 0, 0, 0);
    }
}

void Render_GetOrSetField_052(void *obj_a, s32 val_b) {
    MichSceneFieldCtx *ctx = obj_a;

    ctx->state_18 = (s16)val_b;
}

s32 Render_ProcessStep_167(void *obj_a, void *obj_b) {
    MichSceneActorSlot *slot = obj_a;
    MichSceneInitParams *params = obj_b;
    s32 i;

    slot->task_4fc = params->task_00;
    slot->world_4f0 = params->world_04;
    slot->light_4f4 = params->light_08;
    slot->anim_4f8 = params->anim_20;

    for (i = 0; i < 7; i++) {
        (void)k_SceneStageBinPaths[i];
        /* TODO: game_protos.h declares Core_GetOrSetField_022(void); binary passes (&slot->stage_res_554[i], k_SceneStageBinPaths[i]). */
        while (Core_GetOrSetField_022() < 0) {
            Core_ProcessStep_088(scene_unpack_ptr(slot->task_4fc), 0, 0, 0);
        }
    }

    for (i = 0; i < 24; i++) {
        Camera_UpdateHelper_004(&slot->cam_items_184[i]);
        Camera_UpdateHelper_003(scene_unpack_ptr(slot->light_4f4), &slot->cam_items_184[i]);
    }

    Render_ProcessStep_020(slot, 0, 0, 0, 0, 0, 0);
    Render_ProcessStep_016(scene_unpack_ptr(slot->world_4f0), scene_pack_ptr(slot));

    for (i = 0; i < 5; i++) {
        Anim_UpdateHelper_002(&slot->anim_slots_d0[i]);
        Render_UpdateHelper_005(scene_unpack_ptr(slot->world_4f0), scene_pack_ptr(&slot->anim_slots_d0[i]));
    }

    slot->slot_self_514 = scene_pack_ptr(slot);
    slot->slot_ptr_518 = scene_pack_ptr(&slot->anim_slots_d0[0]);
    slot->slot_ptr_520 = scene_pack_ptr(&slot->anim_slots_d0[1]);
    slot->slot_ptr_51c = scene_pack_ptr(&slot->anim_slots_d0[2]);
    slot->slot_ptr_524 = scene_pack_ptr(&slot->anim_slots_d0[3]);
    slot->slot_ptr_528 = scene_pack_ptr(&slot->anim_slots_d0[4]);
    slot->slot_self_538 = scene_pack_ptr(slot);
    slot->slot_ptr_53c = scene_pack_ptr(&slot->anim_slots_d0[0]);
    slot->slot_ptr_540 = scene_pack_ptr(&slot->anim_slots_d0[1]);
    slot->slot_ptr_544 = scene_pack_ptr(&slot->anim_slots_d0[2]);
    slot->active_flag_cc4 = 0;
    slot->timer_active_50c = 0;
    slot->timer_count_508 = 0;
    slot->timer_limit_500 = 0;
    slot->timer_param_504 = 0;
    slot->work_ptr_4e8 = 0;
    slot->work_ptr_4ec = 0;
    return 0;
}

s32 Render_ProcessStep_168(void *obj_a, s32 val_b, s32 val_c) {
    MichSceneActorSlot *slot = obj_a;

    slot->copy_world_530 = slot->world_4f0;
    slot->copy_world_54c = slot->world_4f0;
    Render_UpdateHelper_048(scene_pack_ptr(slot->aux_4e4), scene_pack_ptr(slot->cam_items_184), slot->anim_4f8, 0);
    Render_UpdateHelper_050(scene_pack_ptr(slot->aux_510), scene_pack_ptr(&slot->stage_res_554[val_b]), val_c);
    slot->active_flag_cc4 = 1;
    return 1;
}

s32 Render_ProcessStep_169(s32 val_a) {
    MichSceneActorSlot *slot = scene_unpack_ptr(val_a);

    Render_GetOrSetField_060(slot);
    Render_UpdateHelper_054(scene_pack_ptr(slot->aux_4e4), scene_pack_ptr(slot->cam_items_184));
    if (slot->active_flag_cc4 == 0) {
        Boot_ProcessStep_009(slot->work_ptr_4ec);
        slot->work_ptr_4ec = 0;
        Boot_ProcessStep_009(slot->work_ptr_4e8);
        slot->work_ptr_4e8 = 0;
    } else {
        Render_UpdateHelper_056(scene_pack_ptr(slot->aux_510));
        slot->active_flag_cc4 = 0;
        Boot_ProcessStep_009(slot->work_ptr_4ec);
        slot->work_ptr_4ec = 0;
        Boot_ProcessStep_009(slot->work_ptr_4e8);
        slot->work_ptr_4e8 = 0;
    }
    return 0;
}

s32 Render_ProcessStep_170(void *obj_a) {
    MichSceneActorSlot *slot = obj_a;

    if (slot->timer_active_50c == 1) {
        slot->timer_count_508++;
        if (slot->timer_count_508 >= slot->timer_limit_500) {
            slot->timer_active_50c = 0;
            Render_GetOrSetField_060(slot);
            Anim_UpdateHelper_014(scene_unpack_ptr(slot->world_4f0 + 0x1170), 0);
        }
    }
    return 0;
}

s32 Render_GetOrSetField_053(void) {
    /* TODO: game_protos.h declares ModelHandle_SetActiveBit(MichModelHandle *, u32); tail-jump forwards caller arguments. */
    return ModelHandle_SetActiveBit(NULL, 0U);
}

s32 Render_GetOrSetField_054(s32 val_a) {
    return val_a + 0xD0;
}

f32 Render_GetOrSetField_055(s32 val_a, s32 val_b, s32 val_c) {
    s32 res = Render_ProcessStep_080(scene_unpack_ptr(val_a), (f32)val_b, (f32)val_c);
    f32 out_val = 0.0f;

    memcpy(&out_val, &res, sizeof(out_val));
    return out_val;
}

f32 Render_ProcessStep_171(s32 val_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e) {
    MichSceneActorSlot *slot = scene_unpack_ptr(val_a);
    MichSceneQueryHit query;
    s32 hit_addr = 0;
    f32 out_val = 0.0f;

    (void)val_b;
    Core_GetOrSetField_037();
    Actor_GetOrSetField_060(&query);
    Anim_ProcessStep_029(val_e, val_c, val_d, 1);
    /* TODO: game_protos.h declares Anim_ProcessStep_012 taking void *; binary passes (&slot->anim_slots_d0[0], val_e, val_b, &query). */
    if (Anim_ProcessStep_012(&slot->anim_slots_d0[0]) > 0) {
        MichSceneCAnimSlot *hit_node;

        slot->hit_dist_ccc = query.dist_18;
        slot->hit_normal_cd0 = query.normal_00;
        hit_node = scene_unpack_ptr(Anim_ProcessStep_011(&slot->anim_slots_d0[0], (s32)query.target_10));
        if (hit_node != NULL && hit_node->hit_enabled_2c != 0U) {
            hit_addr = scene_pack_ptr(hit_node);
        }
        Core_GetOrSetField_038();
        memcpy(&out_val, &hit_addr, sizeof(out_val));
        return out_val;
    }
    slot->hit_dist_ccc = query.dist_18;
    slot->hit_normal_cd0 = query.normal_00;
    Core_GetOrSetField_038();
    return 0.0f;
}

s32 Render_ProcessStep_172(s32 val_a, s32 val_b, s32 val_c) {
    MichSceneActorSlot *slot = scene_unpack_ptr(val_a);
    MichSceneQueryHit query;

    (void)val_b;
    (void)val_c;
    Core_GetOrSetField_037();
    Actor_GetOrSetField_060(&query);
    /* TODO: game_protos.h declares Anim_ProcessStep_013 taking void *; binary passes (&slot->anim_slots_d0[0], val_c, val_b, &query). */
    if (Anim_ProcessStep_013(&slot->anim_slots_d0[0]) > 0) {
        MichSceneCAnimSlot *hit_node;

        slot->hit_dist_ccc = query.dist_18;
        slot->hit_normal_cd0 = query.normal_00;
        hit_node = scene_unpack_ptr(Anim_ProcessStep_011(&slot->anim_slots_d0[0], (s32)query.target_10));
        if (hit_node == NULL || hit_node->hit_enabled_2c == 0U) {
            hit_node = NULL;
        }
        Core_GetOrSetField_038();
        return scene_pack_ptr(hit_node);
    }
    slot->hit_dist_ccc = query.dist_18;
    slot->hit_normal_cd0 = query.normal_00;
    Core_GetOrSetField_038();
    return 0;
}

f32 Render_GetOrSetField_056(void *obj_a) {
    MichSceneActorSlot *slot = obj_a;

    return slot->hit_dist_ccc;
}

f32 Render_GetOrSetField_057(void *obj_a, void *obj_b) {
    MichSceneActorSlot *slot = obj_a;
    MichVec3 *out_vec = obj_b;

    out_vec->x = slot->hit_normal_cd0.x;
    out_vec->y = slot->hit_normal_cd0.y;
    out_vec->z = slot->hit_normal_cd0.z;
    return slot->hit_normal_cd0.z;
}

s32 Render_ProcessStep_173(s32 val_a, s32 val_b, s32 val_c) {
    MichSceneActorSlot *slot = scene_unpack_ptr(val_a);
    s32 track_addr;
    MichEventTrack *track;

    (void)val_b;
    /* TODO: game_protos.h declares Render_GetOrSetField_058(void); binary passes (val_a, val_b). */
    track_addr = Render_GetOrSetField_058();
    track = scene_unpack_ptr(track_addr);
    Render_ProcessStep_089(track_addr, scene_pack_ptr(&slot->cam_items_184[val_c]), 0, 0x3C);
    EventTrack_SetEnabledFlag(track, 0U);
    EventTrack_SetTargetId(track, 0);
    return 0;
}

s32 Render_GetOrSetField_058(void) {
    /* TODO: game_protos.h declares ResourceHandle_GetSlotValue(const MichResourceHandle *, s32); tail-jump forwards caller arguments. */
    return (s32)ResourceHandle_GetSlotValue(NULL, 0);
}

s32 Render_ProcessStep_174(s32 val_a, s32 val_b, s32 val_c, void *obj_d) {
    MichSceneActorSlot *slot = scene_unpack_ptr(val_a);
    s32 *tag_ptr = obj_d;
    s32 track_addr = Render_ProcessStep_051(scene_unpack_ptr(val_a), *tag_ptr);

    if (track_addr != 0) {
        MichSceneTrack *track = scene_unpack_ptr(track_addr);
        MichEventTrack *ev_track = scene_unpack_ptr(track_addr);
        s32 slot_addr = scene_pack_ptr(&slot->cam_items_184[val_b]);
        s32 *dst_ptr = scene_unpack_ptr(Camera_UpdateHelper_006(scene_unpack_ptr(slot_addr), 0));

        *dst_ptr = *tag_ptr;
        track->flags_0c = (track->flags_0c & SCENE_TRACK_MASK_BFFF) | SCENE_TRACK_FLAG_4000;
        Render_ProcessStep_089(track_addr, slot_addr, 0, 0x3C);
        EventTrack_SetEnabledFlag(ev_track, 1U);
        EventTrack_SetTargetId(ev_track, (s16)val_c);
    }
    return 0;
}

s32 Render_UpdateHelper_064(s32 val_a, void *obj_b) {
    s32 *tag_ptr = obj_b;
    s32 track_addr = Render_ProcessStep_051(scene_unpack_ptr(val_a), *tag_ptr);

    return Render_ProcessStep_090(scene_unpack_ptr(track_addr), 0);
}

void Render_UpdateHelper_065(s32 val_a, void *obj_b) {
    s32 *tag_ptr = obj_b;
    s32 track_addr = Render_ProcessStep_051(scene_unpack_ptr(val_a), *tag_ptr);

    Render_UpdateHelper_018(scene_unpack_ptr(track_addr));
}

void Render_GetOrSetField_059(s32 val_a) {
    Anim_ProcessStep_035(scene_unpack_ptr(val_a + 0xD90), 0);
}

s32 Render_ProcessStep_175(void *obj_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e) {
    MichSceneActorSlot *slot = obj_a;

    Anim_UpdateHelper_017(scene_unpack_ptr(slot->world_4f0 + 0x1F00), 0x7E);
    Anim_UpdateHelper_016(scene_unpack_ptr(slot->world_4f0 + 0x1F00), val_c);
    Anim_GetOrSetField_010(
        slot->world_4f0 + 0x1170,
        scene_pack_ptr(&slot->cam_items_184[val_b]),
        0,
        0x14
    );
    Camera_GetOrSetField_006(scene_unpack_ptr(slot->world_4f0 + 0x1170), val_e & 0xFF);
    Render_GetOrSetField_059(slot->world_4f0 + 0x1170);
    (void)val_d;
    return 0;
}

s32 Render_GetOrSetField_060(void *obj_a) {
    MichSceneActorSlot *slot = obj_a;

    return scene_anim_slot_rewind(scene_unpack_ptr(slot->world_4f0 + 0x1F00));
}

s32 Render_ProcessStep_176(s32 val_a, s32 val_b, void *obj_c) {
    MichSceneActorSlot *slot = scene_unpack_ptr(val_a);
    s32 *tag_ptr = obj_c;
    MichSceneTrack *track = scene_unpack_ptr(Render_ProcessStep_051(slot, *tag_ptr));

    if (track != NULL) {
        Anim_UpdateHelper_010(
            scene_unpack_ptr(slot->world_4f0 + 0x1170),
            track->pos_10.x,
            track->pos_10.y,
            track->pos_10.z
        );
        Anim_UpdateHelper_012(
            scene_unpack_ptr(slot->world_4f0 + 0x1170),
            track->rot_1c.x,
            track->rot_1c.y,
            track->rot_1c.z
        );
        Anim_UpdateHelper_016(scene_unpack_ptr(slot->world_4f0 + 0x1F00), 0x2E);
        Anim_GetOrSetField_010(
            slot->world_4f0 + 0x1170,
            scene_pack_ptr(&slot->cam_items_184[val_b]),
            0,
            0x3C
        );
        Camera_GetOrSetField_006(scene_unpack_ptr(slot->world_4f0 + 0x1170), 0);
        Render_GetOrSetField_059(slot->world_4f0 + 0x1170);
    }
    return 0;
}

s32 Render_GetOrSetField_061(void *obj_a) {
    MichSceneActorSlot *slot = obj_a;

    return scene_anim_slot_advance_state(scene_unpack_ptr(slot->world_4f0 + 0x1F00));
}

s32 Render_GetOrSetField_062(void *obj_a, s32 val_b, s32 val_c) {
    MichSceneActorSlot *slot = obj_a;

    slot->timer_active_50c = 1;
    slot->timer_limit_500 = val_b;
    slot->timer_param_504 = val_c;
    slot->timer_count_508 = 0;
    return 0;
}

s32 Render_ProcessStep_177(s32 val_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e) {
    MichSceneActorSlot *slot = scene_unpack_ptr(val_a);
    MichSceneQueryHit query;

    (void)val_b;
    Core_GetOrSetField_037();
    Actor_GetOrSetField_060(&query);
    Anim_ProcessStep_029(val_e, val_c, val_d, 1);
    /* TODO: game_protos.h declares Anim_ProcessStep_012 taking void *; binary passes (&slot->anim_slots_d0[1], val_e, val_b, &query). */
    if (Anim_ProcessStep_012(&slot->anim_slots_d0[1]) > 0) {
        s32 res = (s32)query.target_10;

        Core_GetOrSetField_038();
        return res;
    }
    Core_GetOrSetField_038();
    return 0;
}
