/* Memory card save/load state machines and initial save-system bootstrapper. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "sdk/ee_sdk.h"
#include "game_protos.h"
#include "save/save_profile.h"

static const u32 k_IconSysBgColors[16] = {
    0x7FU, 0x7FU, 0x7FU, 0x00U,
    0x30U, 0x7FU, 0x30U, 0x00U,
    0x7FU, 0x7FU, 0x7FU, 0x00U,
    0x30U, 0x7FU, 0x30U, 0x00U,
};

static const f32 k_IconSysLightDir[4] = {
    0.5f, 0.5f, 0.5f, 0.0f,
};

static void save_mc_retry_timeout_f(u32 retry_state) {
    Boot_UpdateHelper_008();
    g_SaveGpState_001 = (u8)(g_SaveGpState_001 + 1U);
    if (g_SaveGpState_001 == SAVE_MC_BUSY_RETRY_LIMIT) {
        g_SaveGpState_001 = 0;
        g_SaveFlowChannelF = 0x5AU;
    } else {
        g_SaveFlowChannelF = retry_state;
    }
}

static void save_mc_retry_timeout_e(u32 retry_state) {
    Boot_UpdateHelper_008();
    g_SaveGpState_001 = (u8)(g_SaveGpState_001 + 1U);
    if (g_SaveGpState_001 == SAVE_MC_BUSY_RETRY_LIMIT) {
        g_SaveGpState_001 = 0;
        g_SaveFlowChannelE = 0x5AU;
    } else {
        g_SaveFlowChannelE = retry_state;
    }
}

static s32 save_flow3_handle_card_removed(void) {
    g_SaveFlowChannelF = 0;
    g_SaveFlowChannelD = 0;
    g_SaveFlowChannelC = 0;

    if (g_SaveFlowChannelA == 0) {
        if (g_SaveFlowChannelB == 0) {
            Menu_GetOrSetField_023(0xEU);
            if ((s32)(s8)Save_ProcessStep_002(0, 0, 0, 0, 0) == 0) {
                Menu_GetOrSetField_022();
                g_SaveFlowChannelB = 0;
                return 1;
            }
            Menu_GetOrSetField_022();
            g_SaveFlowChannelB = 0;
            return 0;
        }
        if (g_SaveFlowChannelB == 1 || g_SaveFlowChannelB == 2) {
            g_SaveFlowChannelB = 0;
            g_SaveFlowChannelA = 0;
            g_SaveFlowChannelF = 0;
            g_SaveFlowChannelD = 0;
            Menu_GetOrSetField_022();
            return 0;
        }
        if (g_SaveFlowChannelB == 5) {
            s32 status = Boot_UpdateHelper_006();
            s32 res;
            if (status == 1 || status == 3) {
                Menu_GetOrSetField_022();
                g_SaveFlowChannelB = 0;
                g_SaveFlowChannelA = 1;
                g_SaveFlowChannelF = 0;
                g_SaveFlowChannelD = 0;
                return 0;
            }
            Menu_GetOrSetField_023(0x16);
            res = (s32)(s8)Save_ProcessStep_002(1, 0, 0, 0, 0);
            if (res == 0) {
                g_SaveFlowChannelB = 0;
                g_SaveFlowChannelA = 0;
                g_SaveFlowChannelF = 0;
                Menu_GetOrSetField_022();
                return 1;
            }
            if (res == 1) {
                Menu_GetOrSetField_022();
                g_SaveFlowChannelB = 0;
                g_SaveFlowChannelA = 0;
                g_SaveFlowChannelF = 0;
                g_SaveFlowChannelD = 0;
            }
            return 0;
        }
        return 0;
    }

    if (g_SaveFlowChannelB == 0) {
        s32 status = Boot_UpdateHelper_006();
        if (status == 1 || status == 3) {
            Menu_GetOrSetField_023(0x12);
            if ((s32)(s8)Save_ProcessStep_002(0, 0, 0, 0, 0) == 0) {
                Menu_GetOrSetField_022();
                g_SaveFlowChannelF = 0;
                g_SaveFlowChannelB = 1;
                g_SaveFlowChannelD = 0;
            }
        } else {
            g_SaveFlowChannelB = 5;
        }
    } else if (g_SaveFlowChannelB == 1) {
        s32 status = Boot_UpdateHelper_006();
        s32 res;
        if (status == 1 || status == 3) {
            Menu_GetOrSetField_023(0x16);
            res = (s32)(s8)Save_ProcessStep_002(1, 0, 0, 0, 0);
            if (res == 0) {
                g_SaveFlowChannelB = 0;
                g_SaveFlowChannelA = 0;
                g_SaveFlowChannelF = 0;
                Menu_GetOrSetField_022();
                return 1;
            }
            if (res == 1) {
                g_SaveFlowChannelB = 0;
                g_SaveFlowChannelA = 0;
                g_SaveFlowChannelD = 0;
                Menu_GetOrSetField_022();
            }
        } else {
            Menu_GetOrSetField_022();
            g_SaveFlowChannelB = 0;
            g_SaveFlowChannelA = 0;
            g_SaveFlowChannelF = 0;
            g_SaveFlowChannelD = 0;
        }
    }
    return 0;
}

static s32 save_flow3_handle_unformatted(void) {
    g_SaveFlowChannelB = 0;
    if (Boot_UpdateHelper_006() == 3) {
        if (g_SaveFlowChannelC == 0) {
            Menu_GetOrSetField_023(0x12);
            Menu_GetOrSetField_022();
            g_SaveFlowChannelF = 0;
            if ((s32)(s8)Save_ProcessStep_002(0, 0, 0, 0, 0) == 0) {
                g_SaveFlowChannelC = 1;
            }
            return 0;
        }
        if (g_SaveFlowChannelC == 1) {
            s32 res;
            Menu_GetOrSetField_023(0x16);
            res = (s32)(s8)Save_ProcessStep_002(0x16, 0, 0, 0, 0);
            if (res == 0) {
                Menu_GetOrSetField_022();
                g_SaveFlowChannelC = 0;
                g_SaveFlowChannelF = 0;
                g_SaveFlowChannelD = 0;
            } else if (res == 1) {
                g_SaveFlowChannelF = 0;
                g_SaveFlowChannelC = 0;
                return 1;
            }
        }
        return 0;
    }

    if (g_SaveFlowChannelF == 0x64U) {
        s32 res;
        Menu_GetOrSetField_023(0x16);
        g_SaveFlowChannelB = 0;
        res = (s32)(s8)Save_ProcessStep_002(1, 0, 0, 0, 0);
        if (res == 0) {
            g_SaveFlowChannelF = 0;
            return 1;
        }
        if (res == 1) {
            Menu_GetOrSetField_022();
            g_SaveFlowChannelF = 0;
            g_SaveFlowChannelD = 0;
        }
        return 0;
    }

    {
        s32 res;
        Menu_GetOrSetField_023(9);
        res = (s32)(s8)Save_ProcessStep_002(1, 0, 0, 0, 0);
        if (res == 0) {
            g_SaveFlowChannelB = 0;
            g_SaveFlowChannelF = 0x64U;
            g_SaveFlowChannelD = 0;
        } else if (res == 1) {
            Menu_GetOrSetField_023(8);
            g_SaveFlowChannelF = 0;
            g_SaveFlowChannelB = 2;
            g_SaveFlowChannelD = 1;
        }
    }
    return 0;
}

static void save_flow3_poll_wait(u32 pad_flags, s32 expected_cmd, u32 retry_state, u32 next_state) {
    if (Boot_UpdateHelper_010() == expected_cmd && (pad_flags & 1U) == 0U) {
        g_SaveGpState_001 = 0;
        g_SaveFlowChannelF = next_state;
    } else if ((pad_flags & 1U) != 0U) {
        save_mc_retry_timeout_f(retry_state);
    }
}

static s32 save_flow3_run_channel_f(u32 pad_flags) {
    s32 res;

    switch (g_SaveFlowChannelF) {
        case 0:
            Menu_GetOrSetField_023(0);
            if (Boot_UpdateHelper_007() < Boot_UpdateHelper_011(SAVE_REQUIRED_SPACE_BYTES, 0x190)) {
                g_SaveFlowChannelB = 0;
                g_SaveFlowChannelF = 2;
            } else {
                g_SaveFlowChannelF = 0xAU;
            }
            break;
        case 1:
            if ((Boot_UpdateHelper_005() & 0xFF) != 0) {
                Menu_GetOrSetField_023(0xB);
                g_SaveFlowChannelF = 0x28U;
                break;
            }
            Menu_GetOrSetField_023(0xA);
            res = (s32)(s8)Save_ProcessStep_002(1, 0, 0, 0, 0);
            if (res == 0) {
                g_SaveFlowChannelB = 0;
                g_SaveFlowChannelF = 0x64U;
            } else if (res == 1) {
                g_SaveFlowChannelB = 1;
                g_SaveFlowChannelF = 1;
            }
            break;
        case 2:
            Menu_GetOrSetField_023(2);
            if ((s32)(s8)Save_ProcessStep_002(0, 0, 0, 0, 0) == 0) {
                g_SaveFlowChannelB = 0;
                g_SaveFlowChannelF = 0x64U;
            }
            break;
        case 0xA:
            Menu_GetOrSetField_023(6);
            Boot_UpdateHelper_003(5);
            g_SaveFlowChannelF = 0xBU;
            break;
        case 0xB:
            save_flow3_poll_wait(pad_flags, 5, 0xAU, 0xCU);
            break;
        case 0xC:
            Boot_UpdateHelper_003(6);
            g_SaveFlowChannelF = 0xDU;
            break;
        case 0xD:
            save_flow3_poll_wait(pad_flags, 6, 0xCU, 0xEU);
            break;
        case 0xE:
            Boot_ProcessStep_003(save_prof_pack_ptr(SAVE_ICON_TITLE_SJIS), 0);
            Boot_ProcessStep_004(save_prof_pack_ptr("ghmicon.ico"), 0x61);
            Core_ProcessStep_086(save_prof_pack_ptr("BESLES-53073_GHMmcgn"), 0x203);
            Boot_UpdateHelper_003(7);
            g_SaveFlowChannelF = 0xFU;
            break;
        case 0xF:
            save_flow3_poll_wait(pad_flags, 7, 0xEU, 0x10U);
            break;
        case 0x10:
            Boot_ProcessStep_005(g_MenuBuffer_021, 0x190);
            Core_UpdateHelper_037(save_prof_pack_ptr(g_MenuBuffer_021), 0x190);
            Boot_UpdateHelper_003(9);
            g_SaveFlowChannelF = 0x11U;
            break;
        case 0x11:
            save_flow3_poll_wait(pad_flags, 9, 0x10U, 0x12U);
            break;
        case 0x12:
            Boot_UpdateHelper_003(8);
            g_SaveFlowChannelF = 0x13U;
            break;
        case 0x13:
            if (Boot_UpdateHelper_010() == 8) {
                Core_ProcessStep_086(save_prof_pack_ptr("ghmicon.ico"), 0x203);
                g_SaveFlowChannelF = 0x14U;
            } else if ((pad_flags & 1U) != 0U) {
                save_mc_retry_timeout_f(0x12U);
            }
            break;
        case 0x14:
            Boot_UpdateHelper_003(7);
            g_SaveFlowChannelF = 0x15U;
            break;
        case 0x15:
            save_flow3_poll_wait(pad_flags, 7, 0x14U, 0x16U);
            break;
        case 0x16:
            Core_UpdateHelper_036();
            Boot_UpdateHelper_003(9);
            g_SaveFlowChannelF = 0x17U;
            break;
        case 0x17:
            save_flow3_poll_wait(pad_flags, 9, 0x16U, 0x18U);
            break;
        case 0x18:
            Boot_UpdateHelper_003(8);
            g_SaveFlowChannelF = 0x19U;
            break;
        case 0x19:
            if (Boot_UpdateHelper_010() == 8) {
                g_SaveFlowChannelF = 0x1AU;
                Boot_ProcessStep_002(
                    save_prof_pack_ptr(k_IconSysBgColors),
                    save_prof_pack_ptr(g_SaveBuffer_004),
                    save_prof_pack_ptr(g_SaveBuffer_005),
                    save_prof_pack_ptr(k_IconSysLightDir)
                );
                Core_ProcessStep_086(save_prof_pack_ptr("icon.sys"), 0x203);
            } else if ((pad_flags & 1U) != 0U) {
                save_mc_retry_timeout_f(0x18U);
            }
            break;
        case 0x1A:
            Boot_UpdateHelper_003(7);
            g_SaveFlowChannelF = 0x1BU;
            break;
        case 0x1B:
            save_flow3_poll_wait(pad_flags, 7, 0x1AU, 0x1CU);
            break;
        case 0x1C:
            Core_UpdateHelper_035();
            Boot_UpdateHelper_003(9);
            g_SaveFlowChannelF = 0x1DU;
            break;
        case 0x1D:
            save_flow3_poll_wait(pad_flags, 9, 0x1CU, 0x1EU);
            break;
        case 0x1E:
            Boot_UpdateHelper_003(8);
            g_SaveFlowChannelF = 0x1FU;
            break;
        case 0x1F:
            if (Boot_UpdateHelper_010() == 8) {
                g_SaveFlowChannelB = 0;
                g_SaveFlowChannelC = 0;
                Menu_GetOrSetField_023(4);
                g_SaveFlowChannelF = 0x20U;
            } else if ((pad_flags & 1U) != 0U) {
                save_mc_retry_timeout_f(0x1EU);
            }
            break;
        case 0x20:
            if ((s32)(s8)Save_ProcessStep_002(0, 0, 0, 0, 0) == 0) {
                g_SaveFlowChannelF = 0;
                return 1;
            }
            g_SaveFlowChannelF = 0;
            break;
        case 0x28:
            g_SaveFlowChannelF = 0x29U;
            break;
        case 0x29:
            res = (s32)(s8)Save_ProcessStep_002(1, 0, 0, 0, 0);
            if (res == 0) {
                g_SaveFlowChannelB = 0;
                g_SaveFlowChannelF = 0x64U;
            } else if (res == 1) {
                g_SaveFlowChannelB = (u32)Menu_GetOrSetField_023(6);
                g_SaveFlowChannelF = 0x2AU;
            }
            break;
        case 0x2A:
            Boot_UpdateHelper_003(6);
            g_SaveFlowChannelF = 0x2BU;
            break;
        case 0x2B:
            save_flow3_poll_wait(pad_flags, 6, 0x2AU, 0x2CU);
            break;
        case 0x2C:
            Core_ProcessStep_086(save_prof_pack_ptr("BESLES-53073_GHMmcgn"), 3);
            Boot_UpdateHelper_003(7);
            g_SaveFlowChannelF = 0x2DU;
            break;
        case 0x2D:
            save_flow3_poll_wait(pad_flags, 7, 0x2CU, 0x2EU);
            break;
        case 0x2E:
            Boot_ProcessStep_005(g_MenuBuffer_021, 0x190);
            Core_UpdateHelper_037(save_prof_pack_ptr(g_MenuBuffer_021), 0x190);
            Boot_UpdateHelper_003(9);
            g_SaveFlowChannelF = 0x2FU;
            break;
        case 0x2F:
            save_flow3_poll_wait(pad_flags, 9, 0x2EU, 0x30U);
            break;
        case 0x30:
            Boot_UpdateHelper_003(8);
            g_SaveFlowChannelF = 0x31U;
            break;
        case 0x31:
            if (Boot_UpdateHelper_010() == 8) {
                Menu_GetOrSetField_023(4);
                g_SaveFlowChannelB = 0;
                g_SaveFlowChannelF = 0x32U;
            } else if ((pad_flags & 1U) != 0U) {
                save_mc_retry_timeout_f(0x30U);
            }
            break;
        case 0x32:
            if ((s32)(s8)Save_ProcessStep_002(0, 0, 0, 0, 0) == 0) {
                g_SaveFlowChannelF = 0;
                return 1;
            }
            break;
        case 0x5A:
            g_SaveFlowChannelB = 0;
            g_SaveFlowChannelC = 0;
            Menu_GetOrSetField_023(0xE);
            res = (s32)(s8)Save_ProcessStep_002(1, 0, 0, 0, 0);
            if (res == 0) {
                g_SaveFlowChannelF = 0;
                return 1;
            }
            if (res == 1) {
                Menu_GetOrSetField_022();
                g_SaveFlowChannelF = 0;
                g_SaveFlowChannelD = 0;
            }
            break;
        case 0x64:
            g_SaveFlowChannelB = 0;
            g_SaveFlowChannelC = 0;
            Menu_GetOrSetField_023(0x16);
            res = (s32)(s8)Save_ProcessStep_002(1, 0, 0, 0, 0);
            if (res == 0) {
                g_SaveFlowChannelF = 0;
                return 1;
            }
            if (res == 1) {
                Menu_GetOrSetField_022();
                g_SaveFlowChannelF = 0;
                g_SaveFlowChannelD = 0;
            }
            break;
        case 0x80:
            if (g_SaveFlowChannelC == 0) {
                Menu_GetOrSetField_023(0x12);
                if ((s32)(s8)Save_ProcessStep_002(0, 0, 0, 0, 0) == 0) {
                    g_SaveFlowChannelC = 1;
                    g_SaveFlowChannelF = 0;
                }
            } else if (g_SaveFlowChannelC == 1) {
                Menu_GetOrSetField_023(0x16);
                res = (s32)(s8)Save_ProcessStep_002(1, 0, 0, 0, 0);
                if (res == 0) {
                    g_SaveFlowChannelF = 0;
                    g_SaveFlowChannelC = 0;
                    return 0;
                }
                if (res == 1) {
                    Menu_GetOrSetField_022();
                    g_SaveFlowChannelC = 0;
                    g_SaveFlowChannelF = 0;
                    g_SaveFlowChannelD = 0;
                }
            }
            break;
        case 0xC8:
            g_SaveFlowChannelB = 0;
            Menu_GetOrSetField_022();
            if ((Boot_UpdateHelper_004() & 0xFF) == 0) {
                g_SaveFlowChannelF = 0xC8U;
                break;
            }
            if ((Boot_UpdateHelper_005() & 0xFF) != 0) {
                Menu_GetOrSetField_023(0xB);
                g_SaveFlowChannelF = 0x28U;
                break;
            }
            Menu_GetOrSetField_023(0xA);
            res = (s32)(s8)Save_ProcessStep_002(1, 0, 0, 0, 0);
            if (res == 0) {
                g_SaveFlowChannelB = 0;
                g_SaveFlowChannelF = 0x64U;
            } else if (res == 1) {
                g_SaveFlowChannelB = 1;
                g_SaveFlowChannelF = 1;
            }
            break;
        default:
            break;
    }

    return 0;
}

static s32 save_flow4_handle_card_removed(void) {
    g_SaveFlowChannelE = 0;
    g_SaveFlowChannelC = 0;

    if (g_SaveFlowChannelA == 0) {
        if (g_SaveFlowChannelB == 0) {
            Menu_GetOrSetField_023(0xFU);
            g_SaveSubtitleActiveFlag = 0;
            if ((s32)(s8)Save_ProcessStep_002(0, 0, 0, 0, 0) == 0) {
                Menu_GetOrSetField_022();
                g_SaveFlowChannelB = 0;
                return 1;
            }
            Menu_GetOrSetField_022();
            g_SaveFlowChannelB = 0;
            return 0;
        }
        if (g_SaveFlowChannelB == 1) {
            Menu_GetOrSetField_022();
            g_SaveFlowChannelB = 0;
            g_SaveFlowChannelA = 0;
            g_SaveFlowChannelE = 0;
            return 0;
        }
        if (g_SaveFlowChannelB == 5) {
            s32 status = Boot_UpdateHelper_006();
            s32 res;
            if (status == 1 || status == 3) {
                Menu_GetOrSetField_022();
                g_SaveFlowChannelB = 0;
                g_SaveFlowChannelA = 1;
                g_SaveFlowChannelE = 0;
                return 0;
            }
            Menu_GetOrSetField_023(0x15);
            res = (s32)(s8)Save_ProcessStep_002(1, 0, 0, 0, 0);
            if (res == 0) {
                Menu_GetOrSetField_022();
                g_SaveFlowChannelB = 0;
                g_SaveFlowChannelE = 0;
                return 1;
            }
            if (res == 1) {
                Menu_GetOrSetField_022();
                g_SaveFlowChannelB = 0;
                g_SaveFlowChannelE = 0;
            }
            return 0;
        }
        Menu_GetOrSetField_022();
        g_SaveFlowChannelB = 0;
        g_SaveFlowChannelA = 0;
        g_SaveFlowChannelE = 0;
        return 0;
    }

    if (g_SaveFlowChannelB == 0) {
        s32 status = Boot_UpdateHelper_006();
        if (status == 1 || status == 3) {
            Menu_GetOrSetField_023(0x13);
            if ((s32)(s8)Save_ProcessStep_002(0, 0, 0, 0, 0) == 0) {
                Menu_GetOrSetField_022();
                g_SaveFlowChannelE = 0;
                g_SaveFlowChannelB = 1;
            }
        } else {
            g_SaveFlowChannelB = 5;
        }
    } else if (g_SaveFlowChannelB == 1) {
        s32 status = Boot_UpdateHelper_006();
        s32 res;
        if (status == 1 || status == 3) {
            Menu_GetOrSetField_023(0x15);
            res = (s32)(s8)Save_ProcessStep_002(1, 0, 0, 0, 0);
            if (res == 0) {
                g_SaveFlowChannelB = 0;
                g_SaveFlowChannelA = 0;
                g_SaveFlowChannelE = 0;
                Menu_GetOrSetField_022();
                return 1;
            }
            if (res == 1) {
                g_SaveFlowChannelB = 0;
                g_SaveFlowChannelA = 0;
                Menu_GetOrSetField_022();
            }
        } else {
            Menu_GetOrSetField_022();
            g_SaveFlowChannelB = 0;
            g_SaveFlowChannelA = 0;
            g_SaveFlowChannelE = 0;
        }
    }
    return 0;
}

static s32 save_flow4_handle_unformatted(void) {
    g_SaveFlowChannelB = 0;
    if (Boot_UpdateHelper_006() == 3) {
        if (g_SaveFlowChannelC == 0) {
            Menu_GetOrSetField_023(0x13);
            Menu_GetOrSetField_022();
            g_SaveFlowChannelE = 0;
            if ((s32)(s8)Save_ProcessStep_002(0, 0, 0, 0, 0) == 0) {
                g_SaveFlowChannelC = 1;
            }
            return 0;
        }
        if (g_SaveFlowChannelC == 1) {
            s32 res;
            Menu_GetOrSetField_023(0x15);
            g_SaveFlowChannelB = 0;
            res = (s32)(s8)Save_ProcessStep_002(1, 0, 0, 0, 0);
            if (res == 0) {
                g_SaveFlowChannelE = 0;
                g_SaveFlowChannelC = 0;
                return 0;
            }
            if (res == 1) {
                Menu_GetOrSetField_022();
                g_SaveFlowChannelE = 0;
                g_SaveFlowChannelC = 0;
                g_SaveFlowChannelD = 0;
            }
        }
        return 0;
    }

    if (g_SaveFlowChannelE == 0x64U) {
        s32 res;
        Menu_GetOrSetField_023(0x15);
        g_SaveFlowChannelB = 0;
        g_SaveFlowChannelC = 0;
        res = (s32)(s8)Save_ProcessStep_002(1, 0, 0, 0, 0);
        if (res == 0) {
            g_SaveFlowChannelE = 0;
            return 0;
        }
        if (res == 1) {
            Menu_GetOrSetField_022();
            g_SaveFlowChannelE = 0;
            g_SaveFlowChannelD = 0;
        }
        return 0;
    }

    Menu_GetOrSetField_023(0xD);
    if ((s32)(s8)Save_ProcessStep_002(0, 0, 0, 0, 0) == 0) {
        g_SaveFlowChannelE = 0x64U;
    }
    return 0;
}

s32 Save_SaveDataFlow_003(void) {
    u32 pad_flags = (u32)Boot_UpdateHelper_002();
    s32 card_status;

    if ((pad_flags & 2U) != 0U) {
        return save_flow3_handle_card_removed();
    }

    switch (g_SaveFlowChannelD) {
        case 0:
            if ((pad_flags & 4U) != 0U) {
                return save_flow3_handle_unformatted();
            }
            card_status = Boot_UpdateHelper_006();
            if (card_status == 1 || card_status == 3) {
                g_SaveFlowChannelB = 0;
                g_SaveFlowChannelF = 0x80U;
            }
            return save_flow3_run_channel_f(pad_flags);
        case 1:
            Boot_UpdateHelper_003(3);
            g_SaveFlowChannelD = 2;
            break;
        case 2:
            if (Boot_UpdateHelper_001() == 0) {
                if ((pad_flags & 1U) != 0U) {
                    Boot_UpdateHelper_008();
                    g_SaveGpState_001 = (u8)(g_SaveGpState_001 + 1U);
                    if (g_SaveGpState_001 == SAVE_MC_BUSY_RETRY_LIMIT) {
                        g_SaveGpState_001 = 0;
                        g_SaveFlowChannelD = 0xAU;
                    } else {
                        g_SaveFlowChannelD = 1;
                    }
                } else {
                    g_SaveGpState_001 = 0;
                    g_SaveFlowChannelD = 3;
                }
            }
            break;
        case 3:
            Boot_UpdateHelper_003(0xC);
            g_SaveFlowChannelD = 4;
            break;
        case 4:
            if (Boot_UpdateHelper_001() == 0) {
                g_SaveFlowChannelD = 5;
            }
            break;
        case 5:
            g_SaveGpState_001 = (u8)(g_SaveGpState_001 + 1U);
            if (g_SaveGpState_001 == SAVE_MC_FORMAT_DONE_FRAMES) {
                Menu_GetOrSetField_023(5);
                g_SaveGpState_001 = 0;
                g_SaveFlowChannelD = 6;
            }
            break;
        case 6:
            g_SaveFlowChannelB = 0;
            if ((s32)(s8)Save_ProcessStep_002(0, 0, 0, 0, 0) == 0) {
                g_SaveFlowChannelF = 0;
                g_SaveFlowChannelD = 0;
                Menu_GetOrSetField_023(0);
                return -1;
            }
            break;
        case 0xA:
            g_SaveFlowChannelB = 0;
            Menu_GetOrSetField_023(0x10);
            {
                s32 res = (s32)(s8)Save_ProcessStep_002(1, 0, 0, 0, 0);
                if (res == 0) {
                    g_SaveFlowChannelF = 0;
                    g_SaveFlowChannelD = 0;
                } else if (res == 1) {
                    g_SaveFlowChannelF = 0;
                    g_SaveFlowChannelD = 0;
                    return -1;
                }
            }
            break;
        default:
            break;
    }

    return 0;
}

s32 Save_SaveDataFlow_004(void) {
    u32 pad_flags = (u32)Boot_UpdateHelper_002();
    s32 card_status;
    s32 res;

    if ((pad_flags & 2U) != 0U) {
        return save_flow4_handle_card_removed();
    }
    if ((pad_flags & 4U) != 0U) {
        return save_flow4_handle_unformatted();
    }

    card_status = Boot_UpdateHelper_006();
    if (card_status == 1 || card_status == 3) {
        Menu_GetOrSetField_023(0xC);
        g_SaveFlowChannelE = 1;
        return 0;
    }

    for (;;) {
        switch (g_SaveFlowChannelE) {
            case 0:
                g_SaveFlowChannelB = 0;
                Menu_GetOrSetField_022();
                if ((Boot_UpdateHelper_004() & 0xFF) == 0) {
                    g_SaveFlowChannelE = 0xC8U;
                    return 0;
                }
                if ((Boot_UpdateHelper_005() & 0xFF) != 0) {
                    g_SaveFlowChannelB = 0;
                    g_SaveFlowChannelE = 0x80U;
                    continue;
                }
                Menu_GetOrSetField_023(0xD);
                if ((s32)(s8)Save_ProcessStep_002(0, 0, 0, 0, 0) == 0) {
                    g_SaveFlowChannelE = 0x64U;
                } else {
                    res = (s32)(s8)Save_ProcessStep_002(0, 0, 0, 0, 0);
                    if (res == 0) {
                        g_SaveFlowChannelB = 0;
                        g_SaveFlowChannelE = 0x64U;
                    } else if (res == 1) {
                        g_SaveFlowChannelB = 1;
                        Menu_GetOrSetField_023(7);
                        g_SaveFlowChannelE = 2;
                    }
                }
                return 0;
            case 1:
                Menu_GetOrSetField_023(0x15);
                res = (s32)(s8)Save_ProcessStep_002(1, 0, 0, 0, 0);
                if (res == 0) {
                    g_SaveFlowChannelE = 0;
                    g_SaveSubtitleActiveFlag = 0;
                    return 1;
                }
                if (res == 1) {
                    Menu_GetOrSetField_022();
                    g_SaveFlowChannelE = 0;
                    g_SaveFlowChannelC = 0;
                    g_SaveFlowChannelD = 0;
                }
                return 0;
            case 2:
                Boot_UpdateHelper_003(6);
                g_SaveFlowChannelE = 3;
                return 0;
            case 3:
                if (Boot_UpdateHelper_010() == 6) {
                    Core_ProcessStep_086(save_prof_pack_ptr("BESLES-53073_GHMmcgn"), 3);
                    g_SaveFlowChannelE = 4;
                } else if ((pad_flags & 1U) != 0U) {
                    save_mc_retry_timeout_e(2);
                }
                return 0;
            case 4:
                Boot_UpdateHelper_003(7);
                g_SaveFlowChannelE = 5;
                return 0;
            case 5:
                if (Boot_UpdateHelper_010() == 7) {
                    Core_UpdateHelper_037(save_prof_pack_ptr(g_MenuBuffer_021), 0x190);
                    g_SaveFlowChannelE = 6;
                } else if ((pad_flags & 1U) != 0U) {
                    save_mc_retry_timeout_e(4);
                }
                return 0;
            case 6:
                Boot_UpdateHelper_003(0xA);
                g_SaveFlowChannelE = 7;
                return 0;
            case 7:
                if (Boot_UpdateHelper_010() == 0xA) {
                    g_SaveFlowChannelE = 8;
                } else if ((pad_flags & 1U) != 0U) {
                    save_mc_retry_timeout_e(6);
                }
                return 0;
            case 8:
                Boot_UpdateHelper_003(8);
                g_SaveFlowChannelE = 9;
                return 0;
            case 9:
                if (Boot_UpdateHelper_010() == 8) {
                    if ((Boot_ProcessStep_006(g_MenuBuffer_021, 0x190) & 0xFF) == 0) {
                        g_SaveFlowChannelB = 0;
                        Menu_GetOrSetField_023(0xF);
                        g_SaveFlowChannelE = 0x5AU;
                    } else {
                        g_SaveFlowChannelB = 0;
                        Menu_GetOrSetField_023(3);
                        g_SaveFlowChannelE = 0xAU;
                    }
                } else if ((pad_flags & 1U) != 0U) {
                    save_mc_retry_timeout_e(8);
                }
                return 0;
            case 0xA:
                if ((s32)(s8)Save_ProcessStep_002(0, 0, 0, 0, 0) == 0) {
                    g_SaveFlowChannelE = 0;
                    g_SaveSubtitleActiveFlag = 1;
                    return 1;
                }
                return 0;
            case 0x5A:
                g_SaveFlowChannelB = 0;
                g_SaveFlowChannelC = 0;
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
                    g_SaveFlowChannelD = 0;
                }
                return 0;
            case 0x64:
                g_SaveFlowChannelB = 0;
                g_SaveFlowChannelC = 0;
                Menu_GetOrSetField_023(0x15);
                res = (s32)(s8)Save_ProcessStep_002(1, 0, 0, 0, 0);
                if (res == 0) {
                    g_SaveFlowChannelE = 0;
                    g_SaveSubtitleActiveFlag = 0;
                    return 1;
                }
                if (res == 1) {
                    Menu_GetOrSetField_022();
                    g_SaveFlowChannelE = 0;
                    g_SaveFlowChannelD = 0;
                }
                return 0;
            case 0x80:
                if (g_SaveFlowChannelC == 0) {
                    g_SaveFlowChannelB = 0;
                    Menu_GetOrSetField_023(0x13);
                    if ((s32)(s8)Save_ProcessStep_002(0, 0, 0, 0, 0) == 0) {
                        g_SaveFlowChannelC = 1;
                    }
                    return 0;
                }
                if (g_SaveFlowChannelC == 1) {
                    Menu_GetOrSetField_023(0x15);
                    res = (s32)(s8)Save_ProcessStep_002(1, 0, 0, 0, 0);
                    if (res == 0) {
                        g_SaveFlowChannelE = 0;
                        g_SaveSubtitleActiveFlag = 0;
                        return 1;
                    }
                    if (res == 1) {
                        Menu_GetOrSetField_022();
                        g_SaveFlowChannelE = 0;
                        g_SaveFlowChannelC = 0;
                        g_SaveFlowChannelD = 0;
                    }
                }
                return 0;
            case 0xC8:
                if ((Boot_UpdateHelper_005() & 0xFF) != 0) {
                    g_SaveFlowChannelB = 0;
                    g_SaveFlowChannelE = 0x80U;
                    continue;
                }
                Menu_GetOrSetField_023(0xD);
                if ((s32)(s8)Save_ProcessStep_002(0, 0, 0, 0, 0) == 0) {
                    g_SaveFlowChannelE = 0x64U;
                    return 0;
                }
                res = (s32)(s8)Save_ProcessStep_002(0, 0, 0, 0, 0);
                if (res == 0) {
                    g_SaveFlowChannelB = 0;
                    g_SaveFlowChannelE = 0x64U;
                } else if (res == 1) {
                    g_SaveFlowChannelB = 1;
                    Menu_GetOrSetField_023(7);
                    g_SaveFlowChannelE = 2;
                }
                return 0;
            default:
                return 0;
        }
    }
}

s32 Save_UpdateHelper_001(void) {
    g_SaveGpState_002 = 1;
    AmbientGlobals_SetRgb(0, 0, 0);
    /* Binary passes Save_SaveDataFlow_005 as task entry callback along with priority/flags. */
    return Core_UpdateHelper_039();
}

s32 Save_GetOrSetField_003(void) {
    return (s32)g_SaveGpState_002;
}
