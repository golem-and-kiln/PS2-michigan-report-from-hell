/* Field runner state machine dispatch, debug stage selector, and navigation grid reset. */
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
#include "field/nav_grid.h"

static const s32 k_DebugStartAreaIds[26] = {
    0x0E, 0x6B, 0x5E, 0x68, 0x64, 0x3C, 0x3A, 0x16,
    0x3E, 0x4E, 0x40, 0x20, 0x48, 0x04, 0x00, 0x0C,
    0x17, 0x08, 0x06, 0x11, 0x4C, 0x50, 0x42, 0x52,
    0x56, 0x01
};

static const char *const k_DebugStageNames[126] = {
    "(11) 1-0 CAMPING GROUND",
    "(00) 2-0 TUTORIAL",
    "1-0 garage out",
    "1-2( TEST",
    "(12) 1-1 LODGE",
    NULL,
    "(07) 2-3 BRODY NURSING HOME",
    "2-3 izzac house out",
    "(08) 2-1 MIRROR 1F",
    "2-0 angela house out",
    "2-2 ANGELA HOUSE F2 L",
    "2-1 angela house F2 L out",
    "(10) 2-4 CHURCH",
    "2-0 church out",
    "(SP) 2-5 REPORTER SHOW",
    "2-0 emiri house out",
    "2-0 shikyoku out",
    "(06) 2-8 ZaKa TV OFFICE",
    "(EX3) 2-7 INRIN HOTEL ROOM",
    "2-0 barrel house out",
    "(EX4) 2-6 INRIN HOTEL LOBBY",
    "2-0 hanebashiJimusyo out",
    "(18) 3-0 CHICAGO 2",
    "(09) 2-2 MIRROR 2F",
    "2-1 angela hosue F2 R out",
    NULL,
    NULL,
    NULL,
    NULL,
    "2-0 office bldg1 elv out",
    "2-0 office bldg1 room out",
    NULL,
    "(14) 3-4 VON ERICH LIBRARY",
    "3-0 bookstore out",
    "3-2 office bldg2 in",
    "3-0 office bldg2 out",
    "3-3 office bldg3 in",
    "3-0 office bldg3 out",
    "5-5 office bldg3 in",
    "5-0 office bldg4 out",
    "4-0 LAGRANTPARK",
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    "4-1 FOUNTAIN",
    "4-0 fountain out",
    "(V) 4-2 MAZE & PARK",
    "4-0 maze out",
    "4-3 cart place in",
    "4-0 cart place out",
    NULL,
    NULL,
    "(19) 4-4 STATION",
    "4-0 station out",
    "(20) 4-5 CONVENIENCE STORE",
    "4-0 24station out",
    "(17) 3-5 FOREST BLDG",
    "3-0 office bldg1 out",
    "(15) 3-1 SHAKEDOWN",
    "3-0 shake down out",
    "(03) 5-0 CHICAGO",
    "4-0 center bldg elv out",
    "4-0 center bldg view room",
    "4-0 office bldg5 evl",
    "4-0 office bldg5 room",
    "(M) 4-6 HONKYOKU 1F",
    "(13) 4-7 ZaKa TV HEADQUARTERS",
    NULL,
    NULL,
    NULL,
    "(05) 5-1 CENTER BLDG",
    "5-0 center bldg out",
    "(16) 5-2 CLUB GOTCH",
    "5-0 bar out",
    "(04) 5-3 OFFICE A",
    "5-0 office bldgA out1",
    "(01) 5-4 HOTEL LOBBY",
    "5-0 hotel lobby out",
    "6-0 HIGHWAY",
    "5-5 international elv",
    "(01) 5-5 HOTEL ROOM",
    "5-0 office bldg4 elv",
    "5-0 office bldg4 room",
    "5-4 inter lobby elv",
    "5-0 office bldgA(5) out2",
    "5-0 center bldg out2",
    NULL,
    NULL,
    "(23) 7-0 AIRPORT",
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    "(21) 6-1 MOTEL",
    "6-0 motel out",
    NULL,
    NULL,
    "(22) 7-1 DEFENSE OFFICE",
    "7-0 defense office out",
    NULL,
    "(24) 7-2 LIGHTHOUSE",
    "7-0 light house out",
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    "7-0 airport pointD",
    "7-0 airport pointC",
    "7-0 airport pointB",
    "7-0 airport pointA",
    "5-1 view room 1F elv",
    "5-1 view room 2F",
    "5-4 conbini water",
    "5-4 pc info",
    "5-4 piano",
    "5-4 ann encounter"
};

static const char *const k_DebugCharNames[11] = {
    "Ann",
    "Carly",
    "Nina",
    "Justin",
    "Mark",
    "Porla",
    "Inrin",
    "Pamera",
    "ZombA",
    "ZombB",
    "N/A"
};

static const char *const k_DebugCostumeNames[3] = {
    "Normal Costume",
    "Second Costume",
    "Swimming Costume"
};

static void *field_n_unpack_obj(s32 raw_addr) {
    void *result = NULL;
    u64 addr64 = (u64)(u32)raw_addr;
    memcpy(&result, &addr64, sizeof(result));
    return result;
}

static s32 field_n_pack_obj(void *obj) {
    u64 addr64 = 0;
    memcpy(&addr64, &obj, sizeof(addr64));
    return (s32)addr64;
}

static s32 field_runner_state_00(MichFieldRunner *runner) {
    s32 runner_handle = field_n_pack_obj(runner);
    s32 stage_handle = field_n_pack_obj(&runner->stage);

    Audio_ProcessStep_005(runner->ctx_ptr);
    Field_ProcessStep_031(stage_handle, runner->ctx_ptr);
    Input_ProcessStep_004(runner->save_27dec, runner->ctx_ptr, runner_handle + 0x160);
    if (runner->is_active_18 != 0) {
        Field_GetOrSetField_019(runner_handle, RUNNER_STATE_01);
    } else {
        Audio_UpdateHelper_076();
        Field_GetOrSetField_019(runner_handle, RUNNER_STATE_05);
    }
    return 0;
}

static s32 field_runner_state_01(MichFieldRunner *runner) {
    s32 runner_handle = field_n_pack_obj(runner);
    s32 event_code = Field_ProcessStep_020(runner->save_27dec);

    switch ((MichFieldEventCode)event_code) {
    case FIELD_EVENT_01:
        Field_ProcessStep_033(&runner->stage);
        Field_GetOrSetField_019(runner_handle, RUNNER_STATE_01);
        break;
    case FIELD_EVENT_02:
        Menu_UpdateHelper_006(1);
        Field_GetOrSetField_019(runner_handle, RUNNER_STATE_09);
        break;
    case FIELD_EVENT_03:
        Menu_UpdateHelper_002();
        Field_GetOrSetField_019(runner_handle, RUNNER_STATE_04);
        break;
    case FIELD_EVENT_04:
        Field_GetOrSetField_019(runner_handle, RUNNER_STATE_10);
        break;
    case FIELD_EVENT_05:
        Field_GetOrSetField_019(runner_handle, RUNNER_STATE_11);
        break;
    case FIELD_EVENT_06:
        Audio_UpdateHelper_076();
        runner->field_27de8 = 1;
        Field_GetOrSetField_019(runner_handle, RUNNER_STATE_05);
        break;
    case FIELD_EVENT_07:
        Field_GetOrSetField_019(runner_handle, RUNNER_STATE_12);
        break;
    case FIELD_EVENT_08:
        Field_GetOrSetField_019(runner_handle, RUNNER_STATE_13);
        break;
    case FIELD_EVENT_09:
        Field_GetOrSetField_019(runner_handle, RUNNER_STATE_14);
        break;
    case FIELD_EVENT_10:
        Field_GetOrSetField_019(runner_handle, RUNNER_STATE_16);
        break;
    case FIELD_EVENT_11:
        Field_GetOrSetField_019(runner_handle, RUNNER_STATE_17);
        break;
    case FIELD_EVENT_12:
        Field_GetOrSetField_019(runner_handle, RUNNER_STATE_18);
        break;
    case FIELD_EVENT_13:
        Field_GetOrSetField_019(runner_handle, RUNNER_STATE_19);
        break;
    case FIELD_EVENT_14:
        Field_GetOrSetField_019(runner_handle, RUNNER_STATE_15);
        break;
    case FIELD_EVENT_15:
        runner->field_27de8 = 1;
        Field_GetOrSetField_019(runner_handle, RUNNER_STATE_25);
        break;
    default:
        break;
    }
    return 0;
}

static s32 field_runner_state_02(MichFieldRunner *runner) {
    s32 runner_handle = field_n_pack_obj(runner);
    s32 stage_handle = field_n_pack_obj(&runner->stage);

    Field_ProcessStep_034(stage_handle);
    switch ((MichStagePollResult)Field_GetOrSetField_043(stage_handle)) {
    case STAGE_POLL_02:
        Field_GetOrSetField_019(runner_handle, RUNNER_STATE_12);
        break;
    case STAGE_POLL_03:
        Field_GetOrSetField_019(runner_handle, RUNNER_STATE_10);
        break;
    case STAGE_POLL_04:
        Field_GetOrSetField_019(runner_handle, RUNNER_STATE_11);
        break;
    case STAGE_POLL_05:
        Audio_UpdateHelper_076();
        Field_GetOrSetField_019(runner_handle, RUNNER_STATE_05);
        break;
    case STAGE_POLL_06:
        if (runner->is_active_18 == 0) {
            Field_GetOrSetField_019(runner_handle, RUNNER_STATE_02);
        }
        break;
    case STAGE_POLL_07:
        Field_GetOrSetField_019(runner_handle, runner->next_state_41410);
        break;
    case STAGE_POLL_08:
        runner->field_27de4 = Field_ProcessStep_025(stage_handle);
        Field_GetOrSetField_019(runner_handle, RUNNER_STATE_07);
        Field_ProcessStep_046(stage_handle, 9);
        break;
    case STAGE_POLL_10:
        Field_GetOrSetField_019(runner_handle, RUNNER_STATE_15);
        Field_ProcessStep_046(stage_handle, 9);
        break;
    default:
        break;
    }
    return 0;
}

static s32 field_runner_state_03(MichFieldRunner *runner) {
    s32 runner_handle = field_n_pack_obj(runner);
    s32 stage_handle = field_n_pack_obj(&runner->stage);

    if (Menu_GetOrSetField_002() == 0) {
        Field_GetOrSetField_019(runner_handle, RUNNER_STATE_02);
    } else if (Menu_GetOrSetField_003() != 0) {
        s32 char_id;
        Menu_GetOrSetField_004();
        char_id = Field_ProcessStep_026(stage_handle);
        Field_ProcessStep_033(&runner->stage);
        Field_GetOrSetField_013(stage_handle, char_id);
        Field_ProcessStep_041(stage_handle, Field_GetOrSetField_012(runner->stage.block_0010));
        Field_GetOrSetField_019(runner_handle, RUNNER_STATE_03);
    }
    return 0;
}

static s32 field_runner_state_04(MichFieldRunner *runner) {
    s32 runner_handle = field_n_pack_obj(runner);

    if ((Audio_GetOrSetField_108() & 0xFF) == 0) {
        Field_GetOrSetField_019(runner_handle, RUNNER_STATE_02);
    }
    return 0;
}

static void field_debug_update_area_input(MichPadDriverState *pad, s32 menu_dir) {
    u16 trig = pad->buttons_trigger;

    if ((trig & 0x100U) != 0U) {
        g_FieldGpState_005 = (g_FieldGpState_005 == 0U) ? 1U : 0U;
    }

    if (g_FieldGpState_005 != 0U) {
        if ((trig & 0x2000U) != 0U || menu_dir == 2) {
            s32 next_idx = (g_FieldGpState_004 - 1) % 26;
            g_FieldGpState_004 = (next_idx < 0) ? 25 : next_idx;
        } else if ((trig & 0x1000U) != 0U || menu_dir == 3) {
            s32 next_idx = (g_FieldGpState_004 - 5) % 26;
            g_FieldGpState_004 = (next_idx < 0) ? 25 : next_idx;
        } else if ((trig & 0x8000U) != 0U || menu_dir == 1) {
            g_FieldGpState_004 = (g_FieldGpState_004 + 1) % 26;
        } else if ((trig & 0x4000U) != 0U || menu_dir == 4) {
            g_FieldGpState_004 = (g_FieldGpState_004 + 5) % 26;
        }
        g_FieldTable_005 = k_DebugStartAreaIds[g_FieldGpState_004];
    } else {
        if ((trig & 0x8000U) != 0U || menu_dir == 1) {
            g_FieldTable_005 -= 1;
        } else if ((trig & 0x2000U) != 0U || menu_dir == 2) {
            g_FieldTable_005 += 1;
        } else if ((trig & 0x4000U) != 0U || menu_dir == 4) {
            g_FieldTable_005 -= 10;
        } else if ((trig & 0x1000U) != 0U || menu_dir == 3) {
            g_FieldTable_005 += 10;
        }

        if (g_FieldTable_005 >= 0x7F) {
            g_FieldTable_005 -= 0x7E;
        }
        if (g_FieldTable_005 < 0) {
            g_FieldTable_005 += 0x7E;
        }
    }
}

static void field_debug_draw_options(MichPadDriverState *pad) {
    char line_buf[268];
    char area_code[16];
    u16 trig = pad->buttons_trigger;
    s32 costume_idx = 0;

    strcpy(line_buf, "LOAD ");
    Input_ProcessStep_003(g_FieldTable_005, field_n_pack_obj(area_code));
    strcat(line_buf, area_code);
    strcat(line_buf, ":");
    if ((u32)g_FieldTable_005 < 126U && k_DebugStageNames[g_FieldTable_005] != NULL) {
        strcat(line_buf, k_DebugStageNames[g_FieldTable_005]);
    }
    Core_UpdateHelper_025(0x14, 0xC8);
    Core_UpdateHelper_026(field_n_pack_obj(line_buf), 0xFF);

    if ((trig & 0x1U) != 0U) {
        g_FieldGpState_011 -= 1;
        if (g_FieldGpState_011 < 0) {
            g_FieldGpState_011 = 0;
        }
    } else if ((trig & 0x2U) != 0U) {
        g_FieldGpState_011 += 1;
        if (g_FieldGpState_011 >= 11) {
            g_FieldGpState_011 = 10;
        }
    }
    if ((u32)g_FieldGpState_011 < 11U) {
        sprintf(line_buf, "%s", k_DebugCharNames[g_FieldGpState_011]);
    }
    Core_UpdateHelper_025(0x14, 0x64);
    Core_UpdateHelper_026(field_n_pack_obj(line_buf), 0xFF);

    memcpy(&costume_idx, g_FieldBuffer_002, sizeof(costume_idx));
    if ((trig & 0x4U) != 0U) {
        costume_idx -= 1;
        if (costume_idx < 0) {
            costume_idx = 0;
        }
        memcpy(g_FieldBuffer_002, &costume_idx, sizeof(costume_idx));
    } else if ((trig & 0x8U) != 0U) {
        costume_idx += 1;
        if (g_FieldGpState_011 == 7 || g_FieldGpState_011 == 4) {
            if (costume_idx >= 2) {
                costume_idx = 1;
            }
        } else if (costume_idx >= 3) {
            costume_idx = 2;
        }
        memcpy(g_FieldBuffer_002, &costume_idx, sizeof(costume_idx));
    }
    if ((u32)costume_idx < 3U) {
        sprintf(line_buf, "%s", k_DebugCostumeNames[costume_idx]);
    }
    Core_UpdateHelper_025(0x14, 0x6C);
    Core_UpdateHelper_026(field_n_pack_obj(line_buf), 0xFF);

    if ((trig & 0x80U) != 0U) {
        g_FieldGpState_012 ^= 1;
    }
    sprintf(line_buf, (g_FieldGpState_012 != 0) ? "Hopper Buri" : "Normal Buri");
    Core_UpdateHelper_025(0x14, 0x74);
    Core_UpdateHelper_026(field_n_pack_obj(line_buf), 0xFF);

    if ((trig & 0x10U) != 0U) {
        g_FieldGpState_013 ^= 1;
    }
    if (g_FieldGpState_013 != 0) {
        sprintf(line_buf, "Game Clear");
        RenderModeFlags_SetGroup(1);
    } else {
        sprintf(line_buf, "Game Not Clear");
        RenderModeFlags_SetGroup(0);
    }
    Core_UpdateHelper_025(0x14, 0x7C);
    Core_UpdateHelper_026(field_n_pack_obj(line_buf), 0xFF);

    if (g_FieldGpState_005 != 0U) {
        strcpy(line_buf, "START AREA SELECT");
        Core_UpdateHelper_025(0x14, 0xB4);
    } else {
        strcpy(line_buf, "ALL AREA SELECT");
        Core_UpdateHelper_025(0x168, 0xB4);
    }
    Core_UpdateHelper_026(field_n_pack_obj(line_buf), 0xFF);
}

static s32 field_runner_state_05(MichFieldRunner *runner) {
    s32 runner_handle = field_n_pack_obj(runner);
    s32 stage_handle = field_n_pack_obj(&runner->stage);
    void *pad1_raw = g_ActivePadState;
    MichPadDriverState *pad1 = pad1_raw;
    MichPadDriverState *pad2 = field_n_unpack_obj(g_FieldState_001);
    s32 menu_dir;
    s32 slot_idx;

    AmbientGlobals_SetRgb(0, 0, 0);
    if (g_FieldGpState_010 == 0) {
        Core_GsDisplaySetup_003();
        Core_ProcessStep_088(field_n_unpack_obj(runner->ctx_ptr), 0, 0, 0);
        g_FieldGpState_010 = 1;
    }

    if (runner->is_active_18 == 0) {
        Field_ProcessStep_033(&runner->stage);
        Field_ProcessStep_027(stage_handle, 0x17);
        Field_ProcessStep_041(stage_handle, 1);
        Field_GetOrSetField_019(runner_handle, RUNNER_STATE_03);
        Audio_ProcessStep_024(g_ActorEventPool, 0, 0x80);
        return 0;
    }

    runner->debug_flag_28200 = 1;
    menu_dir = PadInput_ReadMenuDirection();
    field_debug_update_area_input(pad1, menu_dir);
    field_debug_draw_options(pad1);

    if ((pad1->buttons_trigger & 0x800U) != 0U) {
        for (slot_idx = 0; slot_idx < 6; slot_idx++) {
            Field_GetOrSetField_017(stage_handle, slot_idx, (s32)g_FieldBuffer_002[0]);
        }
        Field_GetOrSetField_017(stage_handle, 6, (s32)(u8)g_FieldGpState_012);
        Field_GetOrSetField_013(stage_handle, g_FieldGpState_011);
        Field_GetOrSetField_016(stage_handle, -1);

        if (g_FieldTable_005 == 1) {
            Field_ProcessStep_027(stage_handle, 0x17);
        } else if (g_FieldTable_005 == 0x56) {
            Field_ProcessStep_027(stage_handle, 0x19);
        } else if (g_FieldTable_005 == 0x52) {
            Field_ProcessStep_027(stage_handle, 0x1A);
        }
        Field_ProcessStep_041(stage_handle, g_FieldTable_005);
        Field_GetOrSetField_019(runner_handle, RUNNER_STATE_03);
    } else if ((pad2->buttons_trigger & 0x200U) != 0U) {
        Audio_UpdateHelper_076();
        Field_GetOrSetField_019(runner_handle, RUNNER_STATE_05);
    }
    return 0;
}

static s32 field_runner_state_06(MichFieldRunner *runner) {
    Field_GetOrSetField_019(field_n_pack_obj(runner), RUNNER_STATE_06);
    return 0;
}

static s32 field_runner_state_07(MichFieldRunner *runner) {
    s32 runner_handle = field_n_pack_obj(runner);
    s32 stage_handle = field_n_pack_obj(&runner->stage);
    void *router_raw = g_StageEntityState;
    MichAudioRouter *router = router_raw;
    s32 stage_entity_handle = field_n_pack_obj(g_StageEntityState);

    Menu_GetOrSetField_011(runner->field_27de4);
    Movie_ProcessStep_016(0, 0, runner->field_27de4, 0, 0);
    while (Movie_GetOrSetField_010() != 0) {
        Core_ProcessStep_088(field_n_unpack_obj(runner->ctx_ptr), 0, 0, 0);
    }

    if (runner->field_27de4 == 0x11) {
        Field_GetOrSetField_019(runner_handle, RUNNER_STATE_22);
        Field_GetOrSetField_014(stage_handle, 3);
    } else if (Field_ProcessStep_028(stage_handle) == -1) {
        GlobalBuffers_SwapActivePair();
        Field_GetOrSetField_018(stage_entity_handle, 0);
        AudioRouter_SetActiveChannel(router, 1);
        Field_GetOrSetField_019(runner_handle, RUNNER_STATE_22);
        Field_GetOrSetField_014(stage_handle, 3);
    } else {
        g_ActiveBufferPrimary = RUNNER_STATE_15;
        Core_GsDisplaySetup_003();
    }
    return 0;
}

static s32 field_runner_state_08(MichFieldRunner *runner) {
    s32 runner_handle = field_n_pack_obj(runner);
    s32 res = Field_ProcessStep_016(runner->save_27dec);

    if (res == 1) {
        Field_GetOrSetField_019(runner_handle, RUNNER_STATE_01);
    } else if (res == 2) {
        Field_GetOrSetField_019(runner_handle, RUNNER_STATE_02);
    }
    return 0;
}

static s32 field_runner_state_09(MichFieldRunner *runner) {
    s32 runner_handle = field_n_pack_obj(runner);
    s32 stage_handle = field_n_pack_obj(&runner->stage);

    if ((Menu_GetOrSetField_018() & 0xFF) == 0) {
        if ((Save_GetOrSetField_002() & 0xFF) == 0) {
            Field_GetOrSetField_019(runner_handle, RUNNER_STATE_02);
        } else {
            MichFieldWorkD230 *work = field_n_unpack_obj(Field_GetOrSetField_015(stage_handle));
            Audio_ProcessStep_062(work->audio_bank_2524, -1);
            Field_ProcessStep_041(stage_handle, Field_GetOrSetField_012(runner->stage.block_0010));
            Field_GetOrSetField_019(runner_handle, RUNNER_STATE_03);
        }
    }
    return 0;
}

static s32 field_runner_state_10(MichFieldRunner *runner) {
    s32 stage_handle = field_n_pack_obj(&runner->stage);

    if (Field_ProcessStep_019(runner->save_27dec) == 0) {
        GlobalBuffers_SwapActivePair();
        Field_ProcessStep_046(stage_handle, 1);
    }
    return 0;
}

static s32 field_runner_state_11(MichFieldRunner *runner) {
    s32 runner_handle = field_n_pack_obj(runner);
    s32 stage_handle = field_n_pack_obj(&runner->stage);

    if (Field_ProcessStep_017(runner->save_27dec) != 0) {
        Field_GetOrSetField_019(runner_handle, RUNNER_STATE_02);
        Field_GetOrSetField_014(stage_handle, 3);
    } else {
        MichFieldWorkD230 *work;

        if (runner->flag_413e4 == 0) {
            Field_UpdateStateMachine_001(runner->stage.nav_d0c0);
        }
        work = field_n_unpack_obj(Field_GetOrSetField_015(stage_handle));
        Audio_ProcessStep_062(work->audio_bank_2524, -5);
        GlobalBuffers_SwapActivePair();
        Field_ProcessStep_046(stage_handle, 1);
    }
    return 0;
}

static s32 field_runner_state_12(MichFieldRunner *runner) {
    s32 stage_handle = field_n_pack_obj(&runner->stage);

    if (Field_ProcessStep_018(runner->save_27dec) == 0) {
        GlobalBuffers_SwapActivePair();
        Field_ProcessStep_046(stage_handle, 1);
    }
    return 0;
}

static void field_apply_ending_count_flags(s32 stage_handle, s32 clear_count) {
    s32 bitset_handle = Field_ProcessStep_029(stage_handle);

    if (clear_count == 4) {
        static const s32 k_AllClearFlags[10] = {
            0x03, 0x26, 0x29, 0x2E, 0x34, 0x37, 0x39, 0x3A, 0x3B, 0x3C
        };
        s32 i;
        for (i = 0; i < 10; i++) {
            Actor_UpdateHelper_023(bitset_handle, k_AllClearFlags[i]);
        }
    } else if (clear_count == 3) {
        Actor_UpdateHelper_023(bitset_handle, 0x39);
        Actor_UpdateHelper_023(bitset_handle, 0x3A);
        Actor_UpdateHelper_023(bitset_handle, 0x3B);
    } else if (clear_count == 2) {
        Actor_UpdateHelper_023(bitset_handle, 0x39);
        Actor_UpdateHelper_023(bitset_handle, 0x3A);
    } else if (clear_count == 1) {
        Actor_UpdateHelper_023(bitset_handle, 0x39);
    }
}

static s32 field_runner_state_13(MichFieldRunner *runner) {
    s32 stage_handle = field_n_pack_obj(&runner->stage);
    s32 i;
    s32 clear_count = 0;

    if (Field_ProcessStep_021(runner->save_27dec) != 0) {
        return 0;
    }

    GlobalBuffers_SwapActivePair();
    Field_ProcessStep_046(stage_handle, 1);

    if (runner->flag_413e4 == 1) {
        field_apply_ending_count_flags(stage_handle, 4);
        return 0;
    }
    if (runner->flag_413e4 != 0) {
        return 0;
    }

    for (i = 0; i < 4; i++) {
        s32 base_flag = 0;
        switch ((MichDebugSlotMode)runner->slot_flags_413fc[i]) {
        case DEBUG_SLOT_MODE_1:
            base_flag = 0x29;
            break;
        case DEBUG_SLOT_MODE_4:
            base_flag = 0x2A;
            break;
        case DEBUG_SLOT_MODE_7:
            base_flag = 0x2B;
            break;
        case DEBUG_SLOT_MODE_9:
            base_flag = 0x2C;
            break;
        default:
            break;
        }
        if (base_flag != 0) {
            Actor_UpdateHelper_023(Field_ProcessStep_029(stage_handle), base_flag + (i * 4));
        }
    }

    for (i = 0; i < 4; i++) {
        if (runner->slot_flags_413fc[i] > 0) {
            clear_count++;
        }
    }
    field_apply_ending_count_flags(stage_handle, clear_count);
    return 0;
}

static s32 field_runner_state_20(MichFieldRunner *runner) {
    Movie_ProcessStep_016(0, 0, 2, 0, 0);
    Menu_GetOrSetField_011(2);
    while (Movie_GetOrSetField_010() != 0) {
        Core_ProcessStep_088(field_n_unpack_obj(runner->ctx_ptr), 0, 0, 0);
    }
    Field_GetOrSetField_019(field_n_pack_obj(runner), RUNNER_STATE_01);
    return 0;
}

static s32 field_runner_state_21(MichFieldRunner *runner) {
    s32 runner_handle = field_n_pack_obj(runner);
    s32 stage_handle = field_n_pack_obj(&runner->stage);

    Movie_ProcessStep_016(0, 0, g_FieldGpState_006, 0, 0);
    while (Movie_GetOrSetField_010() != 0) {
        Core_ProcessStep_088(field_n_unpack_obj(runner->ctx_ptr), 0, 0, 0);
    }
    Field_GetOrSetField_019(runner_handle, RUNNER_STATE_02);
    Field_GetOrSetField_014(stage_handle, 3);
    return 0;
}

static s32 field_runner_state_22(MichFieldRunner *runner) {
    s32 runner_handle = field_n_pack_obj(runner);

    switch ((MichResultsSubPhase)runner->field_27de0) {
    case RESULTS_PHASE_0:
        Menu_ResultsScreen_001();
        runner->field_27de0 = RESULTS_PHASE_1;
        break;
    case RESULTS_PHASE_1:
        if ((Menu_GetOrSetField_012() & 0xFF) == 0) {
            runner->field_27de0 = RESULTS_PHASE_2;
        }
        break;
    case RESULTS_PHASE_2:
        if (Math_ProcessStep_016(runner->save_27dec) == 0) {
            runner->field_27de0 = RESULTS_PHASE_3;
        }
        break;
    case RESULTS_PHASE_3:
        runner->field_27de0 = RESULTS_PHASE_0;
        Field_GetOrSetField_019(runner_handle, RUNNER_STATE_20);
        break;
    default:
        break;
    }
    return 0;
}

static s32 field_runner_state_23(MichFieldRunner *runner) {
    if (runner->field_27de0 == 0) {
        Save_UpdateHelper_001();
        runner->field_27de0 = 1;
    } else if (runner->field_27de0 == 1 && Save_GetOrSetField_003() == 0) {
        runner->field_27de0 = 0;
        Field_GetOrSetField_019(field_n_pack_obj(runner), RUNNER_STATE_00);
    }
    return 0;
}

static s32 field_runner_state_24(MichFieldRunner *runner) {
    if (runner->field_27de0 == 0) {
        Menu_UpdateHelper_001();
        runner->field_27de0 = 1;
    } else if (runner->field_27de0 == 1 && Menu_GetOrSetField_001() == 0) {
        runner->field_27de0 = 0;
        Field_GetOrSetField_019(field_n_pack_obj(runner), RUNNER_STATE_23);
    }
    return 0;
}

static s32 field_runner_state_25(MichFieldRunner *runner) {
    Movie_ProcessStep_016(0, 0, 0x21, 0, 0);
    Menu_GetOrSetField_011(0x21);
    while (Movie_GetOrSetField_010() != 0) {
        Core_ProcessStep_088(field_n_unpack_obj(runner->ctx_ptr), 0, 0, 0);
    }
    Field_GetOrSetField_019(field_n_pack_obj(runner), RUNNER_STATE_02);
    return 0;
}

s32 Field_ProcessStep_024(s32 val_a) {
    MichFieldRunner *runner = field_n_unpack_obj(val_a);
    s32 disp_addr = field_n_pack_obj(g_DisplayBufferState) + (g_RenderViewContext << 12) + 0x800;

    switch ((MichFieldRunnerState)g_ActiveBufferPrimary) {
    case RUNNER_STATE_00:
        field_runner_state_00(runner);
        break;
    case RUNNER_STATE_01:
        field_runner_state_01(runner);
        break;
    case RUNNER_STATE_02:
        field_runner_state_02(runner);
        break;
    case RUNNER_STATE_03:
        field_runner_state_03(runner);
        break;
    case RUNNER_STATE_04:
        field_runner_state_04(runner);
        break;
    case RUNNER_STATE_05:
        field_runner_state_05(runner);
        break;
    case RUNNER_STATE_06:
        field_runner_state_06(runner);
        break;
    case RUNNER_STATE_07:
        field_runner_state_07(runner);
        break;
    case RUNNER_STATE_08:
        field_runner_state_08(runner);
        break;
    case RUNNER_STATE_09:
        field_runner_state_09(runner);
        break;
    case RUNNER_STATE_10:
        field_runner_state_10(runner);
        break;
    case RUNNER_STATE_11:
        field_runner_state_11(runner);
        break;
    case RUNNER_STATE_12:
        field_runner_state_12(runner);
        break;
    case RUNNER_STATE_13:
        field_runner_state_13(runner);
        break;
    case RUNNER_STATE_14:
        Field_RunnerState14(runner);
        break;
    case RUNNER_STATE_15:
        Field_RunnerState15(runner);
        break;
    case RUNNER_STATE_16:
        Field_RunnerState16(runner);
        break;
    case RUNNER_STATE_17:
        Field_RunnerState17(runner);
        break;
    case RUNNER_STATE_18:
        Field_RunnerState18(runner);
        break;
    case RUNNER_STATE_19:
        Field_RunnerState19(runner);
        break;
    case RUNNER_STATE_20:
        field_runner_state_20(runner);
        break;
    case RUNNER_STATE_21:
        field_runner_state_21(runner);
        break;
    case RUNNER_STATE_22:
        field_runner_state_22(runner);
        break;
    case RUNNER_STATE_23:
        field_runner_state_23(runner);
        break;
    case RUNNER_STATE_24:
        field_runner_state_24(runner);
        break;
    case RUNNER_STATE_25:
        field_runner_state_25(runner);
        break;
    default:
        break;
    }

    Audio_ProcessStep_042();
    Audio_ProcessStep_025(g_ActorEventPool);
    Audio_ProcessStep_026(g_ActorEventPool, disp_addr);
    Audio_ProcessStep_006();
    return 0;
}

s32 Field_ProcessStep_025(s32 val_a) {
    MichFieldStage *stage = field_n_unpack_obj(val_a);
    return stage->field_26f64;
}

s32 Field_GetOrSetField_012(void *obj_a) {
    MichFieldSub0010 *sub = obj_a;
    return sub->area_id_5408;
}

s32 Field_GetOrSetField_013(s32 val_a, s32 val_b) {
    MichFieldStage *stage = field_n_unpack_obj(val_a);
    stage->field_26fa4 = val_b;
    return val_b;
}

s32 Field_ProcessStep_026(s32 val_a) {
    MichFieldStage *stage = field_n_unpack_obj(val_a);
    return stage->field_26fa4;
}

void Field_GetOrSetField_014(s32 val_a, s32 val_b) {
    MichFieldStage *stage = field_n_unpack_obj(val_a);
    stage->field_26f3c = val_b;
}

s32 Field_GetOrSetField_015(s32 val_a) {
    return val_a + 0xD230;
}

s32 Field_UpdateStateMachine_001(void *obj_a) {
    MichFieldNavGrid *grid = obj_a;
    s32 row;
    s32 col;
    s32 i;

    grid->grid_state_00 = 0;
    grid->grid_sub_04 = 0;
    for (row = 0; row < 7; row++) {
        for (col = 0; col < 3; col++) {
            grid->cells_0c[row][col].words[0] = 0;
            grid->cells_0c[row][col].words[1] = 0;
            grid->cells_0c[row][col].words[2] = 0;
        }
    }
    grid->tail_count_08 = 0;
    for (i = 0; i < 8; i++) {
        grid->tail_words_108[i] = 0;
    }
    grid->active_128 = 1U;
    return 1;
}

s32 Field_GetOrSetField_016(s32 val_a, s32 val_b) {
    MichFieldStage *stage = field_n_unpack_obj(val_a);
    stage->field_26f7c = val_b;
    return val_b;
}

s32 Field_GetOrSetField_017(s32 val_a, s32 val_b, s32 val_c) {
    MichFieldStage *stage = field_n_unpack_obj(val_a);
    stage->reserved_26f80[val_b] = (u8)val_c;
    return val_c;
}

s32 Field_ProcessStep_027(s32 val_a, s32 val_b) {
    MichFieldStage *stage = field_n_unpack_obj(val_a);
    stage->field_26f74 = val_b;
    return val_b;
}

void Field_GetOrSetField_018(s32 val_a, s32 val_b) {
    MichFieldStage *stage = field_n_unpack_obj(val_a);
    stage->nav_state_a850 = val_b;
}

s32 Field_ProcessStep_028(s32 val_a) {
    MichFieldStage *stage = field_n_unpack_obj(val_a);
    return stage->field_26f88;
}
