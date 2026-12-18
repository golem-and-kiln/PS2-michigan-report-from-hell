/* Initial boot-time save check/creation flow and stage navigation layout selector. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "sdk/ee_sdk.h"
#include "game_protos.h"
#include "save/memcard_ops_c.h"

static void save_c_apply_layout_spec(MichSaveNavLayoutSetup *layout, const MichSaveNavLayoutSpec *spec) {
    layout->segments_4c = spec->segments_4c;
    layout->coords_50 = spec->coords_50;
    layout->callbacks_34 = spec->callbacks_34;
    layout->index_map_58 = spec->index_map_58;
    layout->col_count = spec->col_count;
    layout->row_count = spec->row_count;
    layout->alt_count = spec->alt_count;
    layout->extra_table_5c = spec->extra_table_5c;
}

static const MichSaveNavLayoutSpec *save_c_find_layout_spec(s32 stage_id, s32 room_id) {
    switch (stage_id) {
        case 0:
            if (room_id == 0) {
                return &k_NavLayout_s0_r0;
            }
            if (room_id == 1) {
                return &k_NavLayout_s0_r1;
            }
            break;
        case 1:
            switch (room_id) {
                case 0: return &k_NavLayout_s1_r0;
                case 1: return &k_NavLayout_s1_r1;
                case 2: return &k_NavLayout_s1_r2;
                case 3: return &k_NavLayout_s1_r3;
                case 4: return &k_NavLayout_s1_r4;
                case 5: return &k_NavLayout_s1_r5;
                case 6: return &k_NavLayout_s1_r6;
                case 7: return &k_NavLayout_s1_r7;
                case 8: return &k_NavLayout_s1_r8;
                default: break;
            }
            break;
        case 2:
            if (room_id == 1) {
                return &k_NavLayout_s2_r1;
            }
            if (room_id == 4) {
                return &k_NavLayout_s2_r4;
            }
            if (room_id == 5) {
                return &k_NavLayout_s2_r5;
            }
            break;
        case 3:
            if (room_id == 4) {
                return &k_NavLayout_s3_r4;
            }
            if (room_id == 5) {
                return &k_NavLayout_s3_r5;
            }
            if (room_id == 7) {
                return &k_NavLayout_s3_r7;
            }
            break;
        case 4:
            switch (room_id) {
                case 1: return &k_NavLayout_s4_r1;
                case 2: return &k_NavLayout_s4_r2;
                case 3: return &k_NavLayout_s4_r3;
                case 4: return &k_NavLayout_s4_r4;
                case 5: return &k_NavLayout_s4_r5;
                default: break;
            }
            break;
        case 5:
            if (room_id == 1) {
                return &k_NavLayout_s5_r1;
            }
            break;
        case 6:
            if (room_id == 1) {
                return &k_NavLayout_s6_r1;
            }
            if (room_id == 2) {
                return &k_NavLayout_s6_r2;
            }
            break;
        default:
            break;
    }

    return NULL;
}

s32 Save_SaveDataFlow_005(s32 val_a) {
    void *task_obj = NULL;
    uintptr_t raw_addr = (uintptr_t)(u32)val_a;
    void *pad_raw = g_ActivePadState;
    MichSavePadButtonsC *pad = pad_raw;
    s32 step_state;
    s32 active;
    u8 card_inserted = 0;
    u8 card_ready = 0;
    u8 card_checked = 0;
    u8 card_has_data = 0;
    u8 slot_blocked = 0;

    memcpy(&task_obj, &raw_addr, sizeof(task_obj));

    Core_UpdateHelper_033(save_c_pack_ptr("BESLES-53073_GHMmcgn"), 8, 0);
    save_c_flush_cache(0);
    Core_ProcessStep_088(task_obj, 0, 0, 0);

    if (Core_GetOrSetField_023(g_MenuBuffer_013) == 0) {
        /* Binary passes g_MenuBuffer_013 and localized YOSHI bin path to Core_GetOrSetField_022. */
        if (Core_GetOrSetField_022() < 0) {
            do {
                Core_ProcessStep_088(task_obj, 0, 0, 0);
            } while (Core_GetOrSetField_022() < 0);
        }
    }

    Menu_UpdateStateMachine_001(val_a);
    Menu_ProcessStep_007(0);
    Core_ProcessStep_085(0);
    SubtitleGlobals_ResetState();
    Menu_GetOrSetField_022();

    g_SaveFlowChannelB = 0;
    card_has_data = 0;
    card_inserted = 0;
    card_ready = 0;
    card_checked = 0;
    step_state = 0;
    active = 1;

    while (active != 0) {
        (void)pad->dir_buttons_p0;
        (void)pad->dir_buttons_p1;
        (void)pad->trig_buttons_p0;
        (void)pad->trig_buttons_p1;

        switch (step_state) {
            case 0:
                step_state = 1;
                break;
            case 1:
                SubtitleGlobals_ResetState();
                Menu_GetOrSetField_022();
                g_SaveFlowChannelB = 0;
                card_has_data = 0;
                card_inserted = 0;
                card_ready = 0;
                card_checked = 0;
                step_state = 2;
                break;
            case 2:
                if (card_checked == 0) {
                    s32 boot_ev = Boot_UpdateHelper_002();
                    if (boot_ev == 0) {
                        card_inserted = (Boot_UpdateHelper_006() == 2) ? 1U : 0U;
                    } else if ((boot_ev & 2) != 0) {
                        if (card_inserted == 1U) {
                            Menu_GetOrSetField_022();
                        }
                        card_inserted = 0;
                        Save_GetOrSetField_001();
                        Boot_UpdateHelper_009();
                        card_has_data = 0;
                        card_ready = 0;
                        card_checked = 0;
                    } else if ((boot_ev & 4) != 0) {
                        card_checked = (Boot_UpdateHelper_006() == 2) ? 1U : 0U;
                    } else if ((boot_ev & 1) != 0) {
                        card_ready = 1U;
                        card_has_data = 0;
                        card_inserted = 0;
                    }
                }

                if (card_checked != 0) {
                    g_SaveFlowChannelB = 0;
                    step_state = 3;
                    break;
                }

                if (card_ready == 0) {
                    if (card_inserted == 1U) {
                        if ((Boot_UpdateHelper_004() & 0xFF) == 0) {
                            card_ready = 1U;
                            card_has_data = (u8)(Boot_UpdateHelper_005() & 0xFF);
                        }
                    } else {
                        card_has_data = 0;
                        card_ready = 0;
                    }
                }

                slot_blocked = card_inserted;
                if (slot_blocked != 1U) {
                    s32 res;
                    Menu_GetOrSetField_023(0x17);
                    res = (s32)(s8)Save_ProcessStep_002(1, 0, 0, 0, 0);
                    if (res == 0) {
                        Save_GetOrSetField_001();
                        g_SaveFlowChannelB = 0;
                        Boot_UpdateHelper_009();
                        card_has_data = 0;
                        card_inserted = 0;
                        card_ready = 0;
                        card_checked = 0;
                        step_state = 3;
                    } else if (res == 1) {
                        step_state = 1;
                    }
                    break;
                }

                g_SaveFlowChannelB = 1;
                if (card_ready != 1U) {
                    Menu_GetOrSetField_023(0);
                    Menu_GetOrSetField_022();
                    break;
                }

                if (card_has_data == 1U) {
                    if ((Save_SaveDataFlow_006() & 0xFF) == 1) {
                        if ((Save_GetOrSetField_002() & 0xFF) != 0) {
                            Menu_GetOrSetField_023(3);
                        } else {
                            Menu_GetOrSetField_023(0xF);
                        }
                        step_state = 3;
                    }
                } else {
                    s32 free_bytes = Boot_UpdateHelper_007();
                    if (free_bytes < Boot_UpdateHelper_011(SAVE_C_REQUIRED_SPACE_BYTES, 0x190)) {
                        s32 res;
                        Menu_GetOrSetField_023(0x11);
                        res = (s32)(s8)Save_ProcessStep_002(1, 0, 0, 0, 0);
                        if (res == 0) {
                            step_state = 3;
                        } else if (res == 1) {
                            step_state = 1;
                        }
                    } else {
                        step_state = 3;
                    }
                }
                break;
            case 3:
                active = 0;
                break;
            default:
                break;
        }

        Menu_ProcessStep_009();
        save_c_flush_cache(0);
        Core_ProcessStep_088(task_obj, 0, 0, 0);
    }

    g_SaveFlowChannelB = 0;
    save_c_flush_cache(0);
    Core_ProcessStep_088(task_obj, 0, 0, 0);
    Menu_ProcessStep_008(-1, 0);
    Menu_ProcessStep_001();
    Core_UpdateHelper_034();
    Menu_UpdateHelper_009();
    save_c_flush_cache(0);
    Core_ProcessStep_088(task_obj, 0, 0, 0);

    g_SaveGpState_002 = 0;
    if (Core_GetOrSetField_023(g_MenuBuffer_013) != 0) {
        Core_GsDisplaySetup_001(save_c_pack_ptr(g_MenuBuffer_013), 0);
    }
    Core_ProcessStep_087(task_obj);
    return 0;
}

s32 Save_SaveDataFlow_006(void) {
    s32 res;

    switch (g_SaveFlowChannelE) {
        case 0:
            g_SaveFlowChannelE = (u32)Menu_GetOrSetField_023(7);
            break;
        case 1:
            Boot_UpdateHelper_003(6);
            g_SaveFlowChannelE = 2;
            break;
        case 2:
            if (Boot_UpdateHelper_010() == 6) {
                Core_ProcessStep_086(save_c_pack_ptr("BESLES-53073_GHMmcgn"), 3);
                g_SaveFlowChannelE = 3;
            }
            break;
        case 3:
            Boot_UpdateHelper_003(7);
            g_SaveFlowChannelE = 4;
            break;
        case 4:
            if (Boot_UpdateHelper_010() == 7) {
                Core_UpdateHelper_037(save_c_pack_ptr(g_MenuBuffer_021), 0x190);
                g_SaveFlowChannelE = 5;
            }
            break;
        case 5:
            Boot_UpdateHelper_003(0xA);
            g_SaveFlowChannelE = 6;
            break;
        case 6:
            if (Boot_UpdateHelper_010() == 0xA) {
                g_SaveFlowChannelE = 7;
            }
            break;
        case 7:
            Boot_UpdateHelper_003(8);
            g_SaveFlowChannelE = 8;
            break;
        case 8:
            if (Boot_UpdateHelper_010() == 8) {
                if ((Boot_ProcessStep_006(g_MenuBuffer_021, 0x190) & 0xFF) == 0) {
                    g_SaveFlowChannelE = 0x5AU;
                } else {
                    g_SaveFlowChannelE = 9;
                }
            }
            break;
        case 9:
            Menu_GetOrSetField_023(3);
            if ((s32)(s8)Save_ProcessStep_002(0, 0, 0, 0, 0) == 0) {
                g_SaveFlowChannelE = 0;
                g_SaveSubtitleActiveFlag = 1;
                return 1;
            }
            break;
        case 0x5A:
            Menu_GetOrSetField_023(0xF);
            res = (s32)(s8)Save_ProcessStep_002(1, 0, 0, 0, 0);
            if (res == 0) {
                g_SaveFlowChannelE = 0;
                g_SaveSubtitleActiveFlag = 0;
                return 1;
            }
            if (res == 1) {
                Menu_GetOrSetField_022();
                g_SaveFlowChannelE = 0;
            }
            break;
        default:
            break;
    }

    return 0;
}

s32 Save_ProcessStep_003(void *obj_a, s32 val_b, s32 val_c) {
    MichSaveNavLayoutSetup *layout = obj_a;

    layout->segments_4c = NULL;
    layout->coords_50 = NULL;
    layout->callbacks_34 = NULL;
    layout->index_map_58 = NULL;

    if ((u32)val_b < SAVE_C_STAGE_COUNT) {
        const MichSaveNavLayoutSpec *spec = save_c_find_layout_spec(val_b, val_c);
        if (spec != NULL) {
            save_c_apply_layout_spec(layout, spec);
        }
    }

    if (layout->coords_50 != NULL) {
        layout->alloc_slots_54 = Boot_ProcessStep_008((s32)layout->col_count * (s32)layout->row_count * 4);
    } else {
        layout->alloc_slots_54 = 0;
    }

    return Menu_ProcessStep_010(layout);
}
