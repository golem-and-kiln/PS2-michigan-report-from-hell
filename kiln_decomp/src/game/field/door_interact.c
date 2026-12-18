/* Field stage initialization, loader polling, door state transitions, and runner phase handlers. */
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
#include "field/door_interact.h"

static const char *const k_ScriptBinPaths[4] = {
    "HAYA\\SCRIPTEN.BIN",
    "HAYA\\SCRIPTFR.BIN",
    "HAYA\\SCRIPTIT.BIN",
    "HAYA\\SCRIPTSP.BIN"
};

static const char *const k_NogskBinPaths[4] = {
    "NOGU\\NOGSK_E.BIN",
    "NOGU\\NOGSK_F.BIN",
    "NOGU\\NOGSK_I.BIN",
    "NOGU\\NOGSK_S.BIN"
};

static const char *const k_EffectBinPaths[4] = {
    "HAYA\\EFFECT.BIN",
    "HAYA\\EFFECTS.BIN",
    "HAYA\\EFFECTF.BIN",
    "HAYA\\EFFECTI.BIN"
};

static const MichFieldPtmf k_StagePtmfTable[5] = {
    { 0, -1, 0x001ACDF0 },
    { 0, -1, 0x001AD4F0 },
    { 0, -1, 0x001AD4E0 },
    { 0, -1, 0x001AC030 },
    { 0, -1, 0x001AC040 }
};

static void *field_d_unpack_obj(s32 handle) {
    uintptr_t raw = (uintptr_t)(u32)handle;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static s32 field_d_pack_obj(void *obj) {
    uintptr_t raw = 0;

    memcpy(&raw, &obj, sizeof(raw));
    return (s32)(u32)raw;
}

static void field_d_wait_loader(void *loader_obj, const char *path, void *ctx_obj) {
    (void)loader_obj;
    (void)path;
    /* game_protos.h declares Core_GetOrSetField_022(void); binary passes (loader_obj, path). */
    while (Core_GetOrSetField_022() < 0) {
        /* game_protos.h declares 4 args; original call passes ctx_obj in $a0. */
        Core_ProcessStep_088(ctx_obj, 0, 0, 0);
    }
}

static void field_d_ptmf_slot3_noop(void *stage_obj) {
    (void)stage_obj;
}

static void field_d_ptmf_slot4_dispatch(MichFieldStage *stage) {
    s32 stage_handle = field_d_pack_obj(stage);

    switch (stage->field_26f6c) {
    case DOOR_SUB_SWITCH_A:
        Field_ProcessStep_040(stage_handle, stage->state_f7bc);
        stage->field_26f3c = 3;
        break;
    case DOOR_SUB_SWITCH_B:
    case DOOR_SUB_SWITCH_C:
        Field_ProcessStep_041(stage_handle, stage->state_f7bc);
        stage->field_26f3c = 3;
        break;
    default:
        break;
    }
}

s32 Field_ProcessStep_029(s32 val_a) {
    return val_a + 0x23AB0;
}

s32 Field_RunnerState14(void *runner_obj) {
    MichFieldRunner *runner = runner_obj;
    s32 runner_handle = field_d_pack_obj(runner);

    if (Math_ProcessStep_011(runner->save_27dec) != 0) {
        return 0;
    }

    GlobalBuffers_SwapActivePair();
    Field_ProcessStep_046(field_d_pack_obj(&runner->stage), 1);

    if (runner->flag_413e4 == 1) {
        s32 *id_ptr = field_d_unpack_obj(runner->flag_ptr_413e0);
        s32 id_val = *id_ptr;
        s32 bs_handle = Field_ProcessStep_029(field_d_pack_obj(&runner->stage));
        void *bs_ptr = field_d_unpack_obj(bs_handle);

        Actor_ProcessStep_108(bs_ptr);
        if (id_val == 0x4D4 || id_val == 0x16CF || (u32)(id_val - 0x1BBD) < 4U) {
            Actor_ProcessStep_109(bs_ptr, 0x3B5);
        } else {
            Actor_ProcessStep_109(bs_ptr, 0x3B4);
        }
        Actor_GetOrSetField_033(bs_ptr);
    }

    (void)runner_handle;
    return 0;
}

s32 Field_RunnerState19(void *runner_obj) {
    MichFieldRunner *runner = runner_obj;
    s32 stage_handle = field_d_pack_obj(&runner->stage);

    if (Math_ProcessStep_016(runner->save_27dec) != 0) {
        return 0;
    }

    if (Field_ProcessStep_028(stage_handle) == -2 ||
        Field_ProcessStep_028(stage_handle) == -3) {
        Field_GetOrSetField_019(field_d_pack_obj(runner), 2);
        Field_GetOrSetField_014(stage_handle, 3);
    } else {
        Field_UpdateStateMachine_001(runner->stage.nav_d0c0);
        GlobalBuffers_SwapActivePair();
        Field_ProcessStep_046(stage_handle, 1);
    }
    return 0;
}

s32 Field_RunnerState15(void *runner_obj) {
    MichFieldRunner *runner = runner_obj;
    s32 stage_handle = field_d_pack_obj(&runner->stage);

    if (Math_ProcessStep_012(runner->save_27dec) != 0) {
        return 0;
    }

    GlobalBuffers_SwapActivePair();
    Field_ProcessStep_046(stage_handle, 1);

    if (runner->flag_413e4 == 0) {
        MichFlagBitset *bs = field_d_unpack_obj(Field_ProcessStep_029(stage_handle));
        FlagBitset_ClearBit(bs, 0x2C);
    } else if (runner->flag_413e4 == 1) {
        s32 bs_handle = Field_ProcessStep_029(stage_handle);
        Actor_UpdateHelper_023(bs_handle, 0x2C);
    }
    return 0;
}

s32 Field_RunnerState16(void *runner_obj) {
    MichFieldRunner *runner = runner_obj;

    if (Math_ProcessStep_013(runner->save_27dec) != 0) {
        return 0;
    }

    GlobalBuffers_SwapActivePair();
    Field_ProcessStep_046(field_d_pack_obj(&runner->stage), 1);
    return 0;
}

s32 Field_RunnerState17(void *runner_obj) {
    MichFieldRunner *runner = runner_obj;
    s32 stage_handle = field_d_pack_obj(&runner->stage);

    if (Math_ProcessStep_014(runner->save_27dec) != 0) {
        return 0;
    }

    GlobalBuffers_SwapActivePair();
    Field_ProcessStep_046(stage_handle, 1);

    if (runner->flag_413e4 == 1) {
        s32 bs_handle = Field_ProcessStep_029(stage_handle);
        MichFlagBitset *bs = field_d_unpack_obj(bs_handle);

        if (FlagBitset_TestBit(bs, 0x40) != 0) {
            Audio_UpdateHelper_045(bs, 0x3EA);
        } else {
            Audio_UpdateHelper_045(bs, 0x5C);
        }
    }
    return 0;
}

s32 Field_RunnerState18(void *runner_obj) {
    MichFieldRunner *runner = runner_obj;

    if (Math_ProcessStep_015(runner->save_27dec) != 0) {
        return 0;
    }

    GlobalBuffers_SwapActivePair();
    Field_ProcessStep_046(field_d_pack_obj(&runner->stage), 1);
    return 0;
}

s32 Field_GetOrSetField_019(s32 val_a, s32 val_b) {
    (void)val_a;
    g_ActiveBufferSecondary = g_ActiveBufferPrimary;
    g_ActiveBufferPrimary = (u32)val_b;
    return val_b;
}

s32 Field_ProcessStep_030(s32 val_a) {
    MichFieldStage *stage = field_d_unpack_obj(val_a);
    void *ctx_obj = field_d_unpack_obj(stage->work_d230_ptr);

    field_d_wait_loader(stage->block_f528, k_ScriptBinPaths[g_MenuGpState_002], ctx_obj);
    field_d_wait_loader(stage->block_f638, k_NogskBinPaths[g_MenuGpState_002], ctx_obj);
    return 0;
}

s32 Field_ProcessStep_031(s32 val_a, s32 val_b) {
    MichFieldStage *stage = field_d_unpack_obj(val_a);
    void *ctx_obj = field_d_unpack_obj(val_b);
    s32 ptr_table[10];

    field_d_wait_loader(stage->block_f418, k_EffectBinPaths[g_MenuGpState_002], ctx_obj);

    Core_ThreadSemaManage_001();
    Render_ProcessStep_097(0x00046500, 0x32);
    Render_UpdateHelper_045(field_d_pack_obj(&stage->work_d230_ptr));
    Render_ProcessStep_099(
        field_d_pack_obj(g_StageEntityState),
        field_d_pack_obj(stage->block_f418),
        stage->work_d230_ptr
    );
    Render_ProcessStep_188(field_d_pack_obj(stage->ctrl_actor_ptrs_104c0), &stage->work_d230_ptr);

    ptr_table[0] = stage->work_d230_ptr;
    ptr_table[1] = field_d_pack_obj(stage->block_d240);
    ptr_table[2] = field_d_pack_obj(stage->block_f1e0);
    ptr_table[3] = field_d_pack_obj(stage->block_f7d0);
    ptr_table[4] = field_d_pack_obj(stage->ctrl_actor_ptrs_104c0);
    ptr_table[5] = field_d_pack_obj(&stage->flag_bitset_23ab0);
    ptr_table[6] = field_d_pack_obj(stage->block_f1f8);
    ptr_table[7] = field_d_pack_obj(stage->block_f418);
    ptr_table[8] = field_d_pack_obj(stage->block_f308);
    ptr_table[9] = field_d_pack_obj(stage->block_f528);

    Render_ProcessStep_167(stage->block_f7d0, ptr_table);
    Field_ProcessStep_052(stage->block_0010, field_d_pack_obj(&stage->work_d230_ptr));
    Field_UpdateStateMachine_001(stage->nav_d0c0);
    Render_UpdateHelper_038(g_ActorWorldTable, field_d_pack_obj(&stage->work_d230_ptr));
    Audio_ThreadSemaManage_001(
        &stage->flag_bitset_23ab0,
        ptr_table,
        field_d_pack_obj(stage->block_0010),
        0,
        val_a,
        stage->stage_param_d228
    );
    return 0;
}

s32 Field_ProcessStep_032(s32 val_a, s32 val_b, s32 val_c) {
    MichFieldStage *stage = field_d_unpack_obj(val_a);
    void *work_obj = field_d_unpack_obj(val_b);
    s32 i;

    field_d_wait_loader(stage->block_f1f8, "HAYA\\CHARA.BIN", work_obj);
    field_d_wait_loader(stage->block_f308, "HAYA\\MOTION.BIN", work_obj);

    stage->ptmf_d210 = k_StagePtmfTable[0];
    stage->ptmf_d1ec = k_StagePtmfTable[1];
    stage->ptmf_d1f8 = k_StagePtmfTable[2];
    stage->ptmf_d204 = k_StagePtmfTable[3];
    stage->ptmf_d21c = k_StagePtmfTable[4];

    stage->work_d230_ptr = val_b;
    stage->sub_f748_ptr = val_c;
    stage->sub_f74c_ptr = field_d_pack_obj(stage->block_f7d0);
    stage->sub_f750_ptr = field_d_pack_obj(stage->ctrl_actor_ptrs_104c0);
    stage->sub_f754_ptr = field_d_pack_obj(&stage->flag_bitset_23ab0);
    stage->sub_f75c_ptr = field_d_pack_obj(stage->nav_d0c0);
    stage->sub_f760_ptr = val_a;
    stage->field_26f3c = 3;

    Anim_ThreadSemaManage_001(field_d_pack_obj(stage->block_d240));
    Camera_GetOrSetField_009(stage->block_d240, 0);
    Anim_ProcessStep_030(field_d_pack_obj(stage->anim_e3b0), 0x100);
    Camera_GetOrSetField_001(stage->block_f1e0);
    Render_ProcessStep_018(stage->block_d240, field_d_pack_obj(stage->block_f1e0));
    Anim_ProcessStep_033(stage->block_f140);

    for (i = 0; i < 4; i++) {
        Render_ProcessStep_020(&stage->slots_26bf0[i], 0, 0, 0, 0, 0, 0);
        Render_ProcessStep_016(stage->block_d240, field_d_pack_obj(&stage->slots_26bf0[i]));
    }

    Audio_UpdateHelper_072(stage->work_d230_ptr);
    stage->stage_id_f7b0 = -1;
    stage->room_id_f7b4 = -1;
    stage->state_f7bc = -1;
    stage->field_26f34 = 0;
    stage->field_26f44 = -1;
    stage->field_26f48 = -1;
    stage->field_26f4c = -1;
    stage->field_26f5c = -1;
    stage->field_26f60 = -1;
    stage->field_26f50 = 0;
    stage->field_26f54 = 0;
    stage->field_26f58 = 0;
    stage->field_26f40 = 1;
    stage->field_26f38 = 1;
    stage->vtable_id_0000 = 0x0001A5E0U;
    stage->field_26f64 = 2;
    stage->field_26f6c = 0;
    stage->field_26f74 = 0;
    stage->field_26f78 = 0;
    stage->field_26fa4 = -1;
    stage->field_26f88 = -1;
    stage->stage_param_d228 = val_c;
    return 0;
}

s32 Field_ProcessStep_033(void *obj_a) {
    MichFieldStage *stage = obj_a;

    stage->stage_id_f7b0 = -1;
    stage->room_id_f7b4 = -1;
    stage->state_f7bc = -1;
    stage->field_26f34 = 0;
    stage->field_26f44 = -1;
    stage->field_26f48 = -1;
    stage->field_26f4c = -1;
    stage->field_26f5c = -1;
    stage->field_26f60 = -1;
    stage->field_26f50 = 0;
    stage->field_26f54 = 0;
    stage->field_26f58 = 0;
    stage->field_26f40 = 1;
    stage->field_26f38 = 1;
    stage->vtable_id_0000 = 0x0001A5E0U;
    stage->field_26f64 = 2;
    stage->field_26f6c = 0;
    stage->field_26f74 = 0;
    stage->field_26f78 = 0;
    stage->field_26fa4 = -1;
    stage->field_26f88 = -1;
    Audio_ProcessStep_062(field_d_pack_obj(&stage->flag_bitset_23ab0), -1);
    Field_UpdateStateMachine_001(stage->nav_d0c0);
    return 0;
}

static void field_d_handle_ending_branch(MichFieldStage *stage) {
    switch (stage->field_26f54) {
    case DOOR_END_BRANCH_0:
        stage->field_26f38 = 6;
        stage->field_26f3c = 3;
        break;
    case DOOR_END_BRANCH_1:
        stage->field_26f38 = 8;
        stage->field_26f54 = 1;
        stage->field_26f3c = 4;
        break;
    case DOOR_END_BRANCH_2:
        stage->field_26f38 = 10;
        stage->field_26f54 = 0;
        stage->field_26f3c = 4;
        break;
    case DOOR_END_BRANCH_3:
        stage->field_26f38 = 4;
        stage->field_26f54 = 0;
        stage->field_26f3c = 4;
        break;
    default:
        break;
    }

    stage->field_26f34 = 0;
    /* game_protos.h declares 4 args; original call passes (work_ptr, 0, 0, 0). */
    Core_ProcessStep_088(field_d_unpack_obj(stage->work_d230_ptr), 0, 0, 0);
    Core_ProcessStep_088(field_d_unpack_obj(stage->work_d230_ptr), 0, 0, 0);
}

static void field_d_render_slot_batch(MichFieldStage *stage) {
    static const s32 k_SlotTexIds[4] = { 0x328A, 0x328B, 0x328E, 0x328F };
    s32 i;

    for (i = 0; i < 4; i++) {
        MichFieldSlotEntry *slot = &stage->slots_26bf0[i];
        s32 count = Render_UpdateHelper_016(slot);
        s32 j;

        for (j = 0; j < count; j++) {
            /* game_protos.h declares 1 arg for 086/087; binary also passes j in $a1. */
            Render_ProcessStep_086(slot);
            Render_ProcessStep_087(slot);
            Render_ProcessStep_085(slot, j, 0x3200, k_SlotTexIds[i]);
        }
    }
}

s32 Field_ProcessStep_034(s32 val_a) {
    MichFieldStage *stage = field_d_unpack_obj(val_a);
    void *router_raw = g_StageEntityState;
    MichAudioRouter *router = router_raw;
    s32 stage_entity_handle = field_d_pack_obj(g_StageEntityState);
    s32 status;

    Core_GetOrSetField_037();
    Render_UpdateHelper_004(field_d_pack_obj(stage->block_d240));
    Core_GetOrSetField_038();
    Core_ProcessStep_021();
    Render_ProcessStep_132();
    status = Render_UpdateHelper_062();
    stage->field_26f70 = status;

    switch (Audio_GetOrSetField_031()) {
    case DOOR_INIT_PHASE_1:
        if (stage->field_26f34 == 1) {
            Audio_GetOrSetField_030(3);
            AudioRouter_SetActiveChannel(router, 1);
            break;
        }
        Field_GetOrSetField_018(stage_entity_handle, 1);
        AudioRouter_SetActiveChannel(router, 1);
        Audio_UpdateHelper_027(stage_entity_handle);
        Menu_UpdateHelper_025();
        Field_GetOrSetField_023(&stage->field_26f8c);
        stage->field_26f90 = field_d_pack_obj(stage->block_f638);
        if (stage->field_26f74 != 0) {
            stage->field_26f94 = stage->field_26f74;
            stage->field_26f74 = 0;
        } else {
            stage->field_26f94 = 6;
        }
        Movie_GetOrSetField_002(stage->field_26f70);
        Movie_GetOrSetField_001((s32)g_MovieGpState_038);
        /* game_protos.h declares 1 arg; binary passes Movie_ProcessStep_003 in $a1. */
        Render_GetOrSetField_050(&stage->field_26f8c);
        Audio_GetOrSetField_030(2);
        return 0;
    case DOOR_INIT_PHASE_2:
        AudioRouter_SetActiveChannel(router, 1);
        Audio_UpdateHelper_027(stage_entity_handle);
        if (stage->field_26f9c == 2) {
            Audio_GetOrSetField_030(3);
        }
        break;
    case DOOR_INIT_PHASE_3:
        Field_ProcessStep_042(val_a, stage->field_26f48);
        stage->field_26f3c = 1;
        Audio_GetOrSetField_030(4);
        break;
    case DOOR_INIT_PHASE_4:
        if (stage->field_26f34 != 1) {
            Audio_UpdateHelper_028(stage_entity_handle);
            Movie_ProcessStep_004(stage->field_26f70);
        }
        break;
    case DOOR_INIT_PHASE_5:
        if (stage->field_26f34 != 1) {
            Movie_ProcessStep_004(stage->field_26f70);
        }
        if (stage->field_26f34 != 0) {
            Audio_UpdateHelper_028(stage_entity_handle);
            Audio_GetOrSetField_030(0);
            field_d_handle_ending_branch(stage);
        } else {
            Audio_GetOrSetField_030(6);
            field_d_render_slot_batch(stage);
            Field_GetOrSetField_022(field_d_unpack_obj(stage->ctrl_actor_ptrs_104c0[0]));
            Render_ProcessStep_192(field_d_pack_obj(stage->ctrl_actor_ptrs_104c0));
            /* game_protos.h declares (void); binary passes stage->block_f7d0. */
            Render_UpdateHelper_066();
            Render_ProcessStep_131(field_d_pack_obj(g_ActorWorldTable));
            Actor_ProcessStep_068(field_d_unpack_obj(Field_GetOrSetField_021(field_d_pack_obj(stage->block_0010))));
            Core_GsDisplaySetup_003();
        }
        return 0;
    case DOOR_INIT_PHASE_6:
        Audio_ProcessStep_062(field_d_pack_obj(&stage->flag_bitset_23ab0), stage->stage_id_f7b0);
        Audio_UpdateHelper_027(stage_entity_handle);
        AudioRouter_SetActiveChannel(router, 1);
        Audio_GetOrSetField_030(8);
        Render_ProcessStep_202(field_d_pack_obj(stage->ctrl_actor_ptrs_104c0));
        break;
    case DOOR_INIT_PHASE_8:
        Audio_GetOrSetField_030(0);
        /* game_protos.h declares 1 arg; binary passes Movie_ProcessStep_005 in $a1. */
        Render_GetOrSetField_051(stage->field_26f8c);
        stage->field_26f3c = 0;
        stage->field_26f40 = 1;
        Menu_UpdateHelper_023();
        Render_UpdateHelper_072(field_d_pack_obj(stage->ctrl_actor_ptrs_104c0));
        /* game_protos.h declares (void); binary passes (stage->block_f7d0, 1). */
        Render_GetOrSetField_053();
        Actor_GetOrSetField_056(field_d_unpack_obj(stage->ctrl_actor_ptrs_104c0[0]), 1);
        Render_ProcessStep_175(stage->block_f7d0, 0, 0x7E, 0, 1);
        Field_ProcessStep_051(val_a);
        Field_GetOrSetField_020(stage_entity_handle, 1);
        break;
    case DOOR_INIT_PHASE_READY:
    case DOOR_INIT_PHASE_7:
        break;
    default:
        return 0;
    }

    if (stage->field_26f3c == 3) {
        field_d_ptmf_slot3_noop(stage);
    } else if (stage->field_26f3c == 4) {
        field_d_ptmf_slot4_dispatch(stage);
    } else {
        CRT____ptmf_scall();
    }
    return 0;
}

s32 Field_GetOrSetField_020(s32 val_a, s32 val_b) {
    MichFieldStage *stage = field_d_unpack_obj(val_a);

    stage->door_state_a874 = val_b;
    return val_b;
}

s32 Field_GetOrSetField_021(s32 val_a) {
    return val_a + 0x5490;
}

s32 Field_GetOrSetField_022(void *obj_a) {
    u8 *base = obj_a;
    s32 zero = 0;

    memcpy(base + 0x30B8, &zero, sizeof(zero));
    return 0;
}

s32 Field_GetOrSetField_023(void *obj_a) {
    s32 *fields = obj_a;

    fields[0] = 0;
    fields[1] = 0;
    fields[2] = -1;
    fields[3] = -1;
    fields[4] = 0;
    return 0;
}

s32 Field_ProcessStep_035(s32 val_a) {
    MichFieldStage *stage = field_d_unpack_obj(val_a);
    const f32 rad_to_deg = 57.295776f;

    switch (stage->field_26f40) {
    case DOOR_STEP_MODE_WAIT:
        Field_ProcessStep_039(val_a);
        break;
    case DOOR_STEP_MODE_ACTIVATE:
        if (Field_GetOrSetField_002(g_ActorEventPool) == 0) {
            f32 pos[4];
            f32 rot[4];
            MichFieldSubF748 *sub = field_d_unpack_obj(stage->sub_f748_ptr);
            void *actor0 = field_d_unpack_obj(stage->ctrl_actor_ptrs_104c0[0]);

            stage->field_26f40 = 1;
            stage->field_26f38 = 2;
            Input_UpdateHelper_002(stage->sub_f748_ptr, stage->ctrl_actor_ptrs_104c0[0]);
            Audio_GetOrSetField_043(actor0, pos);
            Audio_GetOrSetField_045(actor0, rot);
            sub->pos_x_448 = pos[0];
            sub->pos_z_44c = pos[2];
            sub->yaw_deg_458 = rad_to_deg * rot[1];
        }
        break;
    case DOOR_STEP_MODE_TRIGGER:
        if (Field_GetOrSetField_002(g_ActorEventPool) == 0) {
            f32 pos[4];
            f32 rot[4];
            MichFieldSubF748 *sub = field_d_unpack_obj(stage->sub_f748_ptr);
            void *actor0 = field_d_unpack_obj(stage->ctrl_actor_ptrs_104c0[0]);

            stage->field_26f40 = 1;
            stage->field_26f38 = 3;
            Audio_GetOrSetField_043(actor0, pos);
            Audio_GetOrSetField_045(actor0, rot);
            sub->pos_x_448 = pos[0];
            sub->pos_z_44c = pos[2];
            sub->yaw_deg_458 = rad_to_deg * rot[1];
        }
        break;
    case DOOR_STEP_MODE_FINALIZE:
        if (stage->field_26f44 != -1) {
            Field_UpdateStateMachine_002(val_a, stage->field_26f44);
        }
        stage->field_26f44 = -1;
        break;
    default:
        break;
    }

    return 0;
}
