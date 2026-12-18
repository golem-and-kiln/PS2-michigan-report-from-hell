/* Memory card path construction, save/load menu flow, and yes/no confirmation prompt rendering. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "sdk/ee_sdk.h"
#include "game_protos.h"
#include "save/memcard_ops.h"

#include <stdio.h>
#include <string.h>

static const MichSaveDialogSize k_SavePanelDims[4] = {
    { 236, 48, 136, 32 },
    { 384, 36, 184, 40 },
    { 384, 40, 136, 40 },
    { 384, 36, 172, 48 },
};

static const MichSaveDialogSize k_PromptButtonDims[4] = {
    { 64, 32, 52, 32 },
    { 64, 32, 64, 32 },
    { 40, 32, 52, 32 },
    { 40, 32, 52, 32 },
};

static void save_draw_localized_label(char *en, const char *fr, const char *it, const char *es) {
    char fr_buf[16];
    char it_buf[16];
    char es_buf[16];

    strcpy(fr_buf, fr);
    strcpy(it_buf, it);
    strcpy(es_buf, es);

    switch (g_MenuGpState_002) {
        case 0:
            Menu_UpdateHelper_004(en);
            break;
        case 1:
            Menu_UpdateHelper_005(fr_buf);
            break;
        case 2:
            Menu_UpdateHelper_005(it_buf);
            break;
        case 3:
            Menu_UpdateHelper_005(es_buf);
            break;
        default:
            break;
    }
}

static void save_draw_static_label(char *en, char *fr, char *it, char *es) {
    switch (g_MenuGpState_002) {
        case 0:
            Menu_UpdateHelper_004(en);
            break;
        case 1:
            Menu_UpdateHelper_004(fr);
            break;
        case 2:
            Menu_UpdateHelper_004(it);
            break;
        case 3:
            Menu_UpdateHelper_004(es);
            break;
        default:
            break;
    }
}

static s32 save_get_disp_ctx_addr(s32 sub_offset) {
    void *raw = g_DisplayBufferState;
    MichSaveDisplayBufferBank *bank = raw;

    return save_pack_ptr(&bank->bank_bytes[(g_RenderViewContext << 12) + sub_offset]);
}

static u64 save_pack_gs_xyz2(s32 x_coord, s32 y_coord, u32 z_adc_hi) {
    u64 x_bits = (u64)((u32)(x_coord << 4) & 0xFFFFU);
    u64 y_bits = (u64)((u32)(y_coord << 4) & 0xFFFFU) << 16;

    return x_bits | y_bits | ((u64)z_adc_hi << 32);
}

static void save_set_panel_quad_coords(u8 *pkt_base, s32 center_y, s16 half_src_w, s16 half_src_h) {
    void *raw = pkt_base;
    MichSaveMenuPacketSlot *slot = raw;
    s32 half_w = (s32)half_src_w >> 1;
    s32 half_h = (s32)half_src_h >> 1;

    slot->xy_start_z = save_pack_gs_xyz2(0x820 - half_w, center_y - half_h, 0xF000U);
    slot->xy_end_z = save_pack_gs_xyz2(0x820 + half_w, center_y + half_h, 0xF000U);
}

static void save_submit_panel_packets(s32 buf_addr, s32 center_y) {
    u8 *base = save_unpack_ptr(buf_addr);
    s32 ctx = g_RenderViewContext;
    s32 disp_addr = save_get_disp_ctx_addr(0xFC0);
    const MichSaveDialogSize *dims = &k_SavePanelDims[g_MenuGpState_002];

    save_set_panel_quad_coords(base + (ctx * 0x60), center_y, dims->width, dims->height);
    Core_ProcessStep_076(disp_addr, save_pack_ptr(base + (ctx * 0x60)), 0);
    Core_ProcessStep_076(disp_addr, save_pack_ptr(base + (ctx * 0x30) + 0x100), 0);
    Core_ProcessStep_077(disp_addr, save_pack_ptr(base + (ctx * 0x20) + 0xC0), 0);
}

static void save_draw_stage_stats_text(char *immoral_str, char *suspense_str, char *erotic_str) {
    char fr_immoral[16];

    DrawColorGlobals_SetRgba(0x80U, 0x60U, 0x60U, 0x80U);
    DrawOriginGlobals_SetSubpixelPos(0xDC, 0x38);
    save_draw_static_label("Stage Point", "Points de niveau", "Punti livello", "Puntos de nivel");

    strcpy(fr_immoral, "Immoralit\xe9 :");
    DrawColorGlobals_SetRgba(0x80U, 0x80U, 0x80U, 0x80U);
    DrawOriginGlobals_SetSubpixelPos(0xC0, 0x48);

    switch (g_MenuGpState_002) {
        case 0:
            Menu_UpdateHelper_004("Immoral  :");
            break;
        case 1:
            Menu_UpdateHelper_005(fr_immoral);
            break;
        case 2:
            Menu_UpdateHelper_004("Immorali :");
            break;
        case 3:
            Menu_UpdateHelper_004("Inmoralidad :");
            break;
        default:
            break;
    }

    DrawOriginGlobals_SetSubpixelPos(0xC0, 0x52);
    Menu_UpdateHelper_004("Suspense :");
    DrawOriginGlobals_SetSubpixelPos(0xC0, 0x5C);
    save_draw_static_label("Erotic   :", "Erotisme :", "Erotici  :", "Erotismo :");

    DrawColorGlobals_SetRgba(0x50U, 0x60U, 0x50U, 0x80U);
    DrawOriginGlobals_SetSubpixelPos(0x170, 0x48);
    Menu_UpdateHelper_004(erotic_str);
    DrawOriginGlobals_SetSubpixelPos(0x170, 0x52);
    Menu_UpdateHelper_004(immoral_str);
    DrawOriginGlobals_SetSubpixelPos(0x170, 0x5C);
    Menu_UpdateHelper_004(suspense_str);
}

static void save_draw_prompt_overlay(s32 mode_flag) {
    s32 ctx = g_RenderViewContext;
    u8 *base = save_unpack_ptr(g_MenuBuffer_008);
    void *raw_slot = base + (ctx * 0x60);
    MichSaveMenuPacketSlot *slot = raw_slot;
    const MichSaveDialogSize *btn = &k_PromptButtonDims[g_MenuGpState_002];
    s32 disp_addr = save_get_disp_ctx_addr(0xFC0);

    if (mode_flag != 0) {
        if (g_MenuGpState_013 != 0) {
            slot->xy_start_z = 0x0000F00081807A00ULL;
            slot->xy_end_z = 0x0000F00082807C00ULL;
        } else {
            slot->xy_start_z = 0x0000F00080807A00ULL;
            slot->xy_end_z = 0x0000F00081807C00ULL;
        }

        slot->xy_start_z_b = save_pack_gs_xyz2(0x800 - ((s32)btn->width >> 1), 0x818 - ((s32)btn->height >> 2), 0xF000U);
        slot->xy_end_z_b = save_pack_gs_xyz2(0x800 + ((s32)btn->width >> 1), 0x818, 0xF000U);
        slot->xy_start_z_c = save_pack_gs_xyz2(0x800 - ((s32)btn->secondary_width >> 1), 0x828 - ((s32)btn->secondary_height >> 2), 0xF000U);
        slot->xy_end_z_c = save_pack_gs_xyz2(0x800 + ((s32)btn->secondary_width >> 1), 0x828, 0xF000U);
    } else {
        if (g_MenuGpState_013 != 0) {
            slot->xy_start_z = 0x0000F00083007A00ULL;
            slot->xy_end_z = 0x0000F00084007C00ULL;
        } else {
            slot->xy_start_z = 0x0000F00082007A00ULL;
            slot->xy_end_z = 0x0000F00083007C00ULL;
        }

        slot->xy_start_z_b = 0x0000F00082007E00ULL;
        slot->xy_end_z_b = 0x0000F00083008200ULL;
        slot->xy_start_z_c = 0x0000F00083007E00ULL;
        slot->xy_end_z_c = 0x0000F00084008200ULL;
    }

    slot->rgba_word = 0x80808080U;
    slot->q_float_bits = 0x3F800000U;
    Core_ProcessStep_076(disp_addr, save_pack_ptr(base + (ctx * 0x60)), 0);
    Core_ProcessStep_076(disp_addr, save_pack_ptr(base + (ctx * 0x30) + 0x100), 0);
    Core_ProcessStep_077(disp_addr, save_pack_ptr(base + (ctx * 0x20) + 0xC0), 0);

    slot->rgba_word_b = 0x80808080U;
    slot->q_float_bits_b = 0x3F800000U;
    Core_ProcessStep_076(disp_addr, save_pack_ptr(base + (ctx * 0x60) + 0x160), 0);
    Core_ProcessStep_076(disp_addr, save_pack_ptr(base + (ctx * 0x30) + 0x260), 0);
    Core_ProcessStep_077(disp_addr, save_pack_ptr(base + (ctx * 0x20) + 0x220), 0);

    slot->rgba_word_c = 0x80808080U;
    slot->q_float_bits_c = 0x3F800000U;
    Core_ProcessStep_076(disp_addr, save_pack_ptr(base + (ctx * 0x60) + 0x2C0), 0);
    Core_ProcessStep_076(disp_addr, save_pack_ptr(base + (ctx * 0x30) + 0x3C0), 0);
    Core_ProcessStep_077(disp_addr, save_pack_ptr(base + (ctx * 0x20) + 0x380), 0);
}

s32 Save_ProcessStep_001(s32 val_a) {
    const char *dir_name = save_unpack_ptr(val_a);
    void *raw = g_CoreBuffer_034;
    MichSaveMenuPaths *paths = raw;
    s32 idx;

    for (idx = 0; idx < 0x10; idx += 7) {
        memset(&paths->dir_path[idx], 0, 7);
    }
    paths->dir_path[idx] = '\0';
    paths->dir_path[idx + 1] = '\0';

    strcpy(paths->dir_path, "/");
    strcat(paths->dir_path, dir_name);

    for (idx = 0; idx < 0x31; idx += 7) {
        memset(&paths->data_path[idx], 0, 7);
        memset(&paths->icon_sys_path[idx], 0, 7);
    }

    strcpy(paths->data_path, "/");
    strcat(paths->data_path, dir_name);
    strcat(paths->data_path, "/");
    strcat(paths->data_path, dir_name);

    strcpy(paths->icon_sys_path, "/");
    strcat(paths->icon_sys_path, dir_name);
    strcat(paths->icon_sys_path, "/");
    strcat(paths->icon_sys_path, "icon.sys");

    return save_pack_ptr(paths->icon_sys_path);
}

s32 Save_SaveDataFlow_001(s32 val_a) {
    void *task_obj = save_unpack_ptr(val_a);
    void *raw_pad = g_ActivePadState;
    MichSavePadButtons *pad = raw_pad;
    void *cam_raw = g_MathFieldWork;
    const MichCameraUnit *cam_unit = cam_raw;
    s32 menu_state = 0;
    s32 cursor_row = 0;
    s32 active = 1;
    s32 flow_result;
    u16 confirm_mask = g_RenderConst_001;
    u16 cancel_mask = g_RenderConst_002;

    Core_ProcessStep_088(task_obj, 0, 0, 0);
    Core_ProcessStep_088(task_obj, 0, 0, 0);
    do {
        Core_ProcessStep_088(task_obj, 0, 0, 0);
    } while (CameraUnit_IsFlagBit3Set(cam_unit) != 0);

    Core_ProcessStep_088(task_obj, 0, 0, 0);
    Core_ProcessStep_088(task_obj, 0, 0, 0);
    Core_UpdateHelper_033(save_pack_ptr("BESLES-53073_GHMmcgn"), 8, 0);
    Menu_UpdateStateMachine_001(val_a);
    SubtitleGlobals_ResetState();

    if (Field_GetOrSetField_012(&g_MenuBuffer_009) == -1) {
        Field_GetOrSetField_030(save_pack_ptr(g_MenuRenderWork), 1);
    }
    Menu_ProcessStep_007(0);

    while (active != 0) {
        u16 held = pad->dir_buttons_p0 | pad->dir_buttons_p1;
        u16 trig = pad->trig_buttons_p0 | pad->trig_buttons_p1;

        DrawColorGlobals_SetRgba(0x50U, 0x80U, 0x50U, 0x7FU);
        DrawOriginGlobals_SetSubpixelPos(0xE6, 0x18);
        save_draw_localized_label("SAVE/LOAD", "Sauv./Char.", "Salva/Carica", "Guardar/Cargar.");

        switch (menu_state) {
            case 0:
                menu_state = 1;
                break;
            case 1:
                if ((trig & SAVE_PAD_DIR_MASK) != 0) {
                    cursor_row ^= 1;
                } else if ((held & cancel_mask) != 0) {
                    active = 0;
                    break;
                } else if ((held & confirm_mask) != 0) {
                    menu_state = 2;
                }

                if (cursor_row == 0) {
                    DrawColorGlobals_SetRgba(0x80U, 0x80U, 0x80U, 0x7FU);
                } else {
                    DrawColorGlobals_SetRgba(0x30U, 0x30U, 0x30U, 0x7FU);
                }
                DrawOriginGlobals_SetSubpixelPos(0xE6, 0x60);
                save_draw_localized_label("DATA SAVE", "Sauv. donn\xe9" "es", "Salva dati", "Guardar datos");

                if (cursor_row == 0) {
                    DrawColorGlobals_SetRgba(0x30U, 0x30U, 0x30U, 0x7FU);
                } else {
                    DrawColorGlobals_SetRgba(0x80U, 0x80U, 0x80U, 0x7FU);
                }
                DrawOriginGlobals_SetSubpixelPos(0xE6, 0x80);
                save_draw_localized_label("DATA LOAD", "Char. donn\xe9" "es", "Carica dati", "Cargar datos");
                break;
            case 2:
                SubtitleGlobals_ResetState();
                Menu_GetOrSetField_022();
                menu_state = (cursor_row == 0) ? 3 : 4;
                break;
            case 3:
                flow_result = Save_SaveDataFlow_003();
                Menu_ProcessStep_009();
                if (flow_result == -1 || flow_result == 1) {
                    active = 0;
                }
                break;
            case 4:
                flow_result = (s32)((u32)Save_SaveDataFlow_004() & 0xFFU);
                Menu_ProcessStep_009();
                if (flow_result == -1 || flow_result == 1) {
                    active = 0;
                }
                break;
            default:
                break;
        }

        Menu_ProcessStep_004();
        Core_ProcessStep_088(task_obj, 0, 0, 0);
    }

    Core_ProcessStep_088(task_obj, 0, 0, 0);
    Menu_ProcessStep_008(-1, 0);
    Core_UpdateHelper_034();
    Menu_UpdateHelper_009();
    Core_ProcessStep_090(val_a, g_MenuGpState_006);
    Core_ProcessStep_087(task_obj);
    return 0;
}

s32 Save_SaveDataFlow_002(s32 val_a) {
    void *task_raw = save_unpack_ptr(val_a);
    MichSaveTaskObj *task_obj = task_raw;
    s32 pts_immoral;
    s32 pts_suspense;
    s32 pts_erotic;
    char str_immoral[8];
    char str_suspense[8];
    char str_erotic[8];
    s32 mode_flag = 0;
    s32 step_state = 0;
    s32 flow_result = 0;
    s32 loop_active;

    if (Core_GetOrSetField_023(g_MenuBuffer_013) == 0) {
        /* Binary calls Core_GetOrSetField_022(g_MenuBuffer_013, k_YoshiBinPaths[g_MenuGpState_002]). */
        if (Core_GetOrSetField_022() < 0) {
            do {
                Core_ProcessStep_088(task_obj, 0, 0, 0);
            } while (Core_GetOrSetField_022() < 0);
        }
    }

    pts_immoral = Field_GetOrSetField_033(g_MenuBuffer_010);
    pts_suspense = Field_GetOrSetField_032(g_MenuBuffer_010);
    pts_erotic = Field_GetOrSetField_031(g_MenuBuffer_010);

    memset(str_immoral, 0, sizeof(str_immoral));
    memset(str_suspense, 0, sizeof(str_suspense));
    memset(str_erotic, 0, sizeof(str_erotic));

    sprintf(str_immoral, "%6d", pts_immoral);
    sprintf(str_suspense, "%6d", pts_suspense);
    sprintf(str_erotic, "%6d", pts_erotic);

    if (g_MenuState_015 != -3 && g_MenuState_015 != -2 && g_MenuState_015 != -1) {
        g_MenuState_017 += pts_immoral;
        g_MenuState_019 += pts_erotic;
        g_MenuState_018 += pts_suspense;
    }

    mode_flag = (s32)task_obj->mode_flag;
    Core_UpdateHelper_033(save_pack_ptr("BESLES-53073_GHMmcgn"), 8, 0);
    save_flush_cache(0);
    Core_ProcessStep_088(task_obj, 0, 0, 0);
    Menu_UpdateStateMachine_001(val_a);
    SubtitleGlobals_ResetState();
    Core_ProcessStep_085(0);
    Menu_GetOrSetField_022();
    Menu_ProcessStep_003(val_a);
    Menu_ProcessStep_007((mode_flag == 0) ? 1 : 0);

    loop_active = 1;
    while (loop_active != 0) {
        if (step_state == 0) {
            if (mode_flag == 0) {
                s32 field_res = Field_ProcessStep_028(save_pack_ptr(g_MenuRenderWork));
                if (field_res == -3 || field_res == -2 || field_res == -1) {
                    s32 prompt_res;
                    save_submit_panel_packets(g_MenuBuffer_004, 0x7F0);
                    prompt_res = (s32)(s8)Save_ProcessStep_002(1, 0, 0, 0, 0);
                    if (prompt_res == 0) {
                        step_state = Menu_GetOrSetField_022();
                    } else if (prompt_res == 1) {
                        Menu_GetOrSetField_022();
                        step_state = 2;
                    }
                    save_submit_panel_packets(g_MenuBuffer_004, 0x810);
                } else {
                    s32 prompt_res;
                    save_draw_stage_stats_text(str_immoral, str_suspense, str_erotic);
                    save_submit_panel_packets(g_MenuBuffer_004, 0x810);
                    prompt_res = (s32)(s8)Save_ProcessStep_002(1, 0, 0, 0, 0);
                    if (prompt_res == 0) {
                        step_state = Menu_GetOrSetField_022();
                    } else if (prompt_res == 1) {
                        Menu_GetOrSetField_022();
                        step_state = 2;
                    }
                    save_submit_panel_packets(g_MenuBuffer_004, 0x810);
                }
            } else {
                step_state = 2;
            }
        } else if (step_state == 1) {
            s32 prompt_res;
            Menu_GetOrSetField_023(0x16);
            prompt_res = (s32)(s8)Save_ProcessStep_002(1, 0, 0, 0, 0);
            if (prompt_res == 0) {
                loop_active = 0;
            } else if (prompt_res == 1) {
                step_state = 0;
                Menu_GetOrSetField_022();
                Menu_ProcessStep_009();
            }
        } else if (step_state == 2) {
            if (mode_flag == 0) {
                flow_result = Save_SaveDataFlow_003();
            } else if (mode_flag == 1) {
                flow_result = (s32)((u32)Save_SaveDataFlow_004() & 0xFFU);
            }
            Menu_ProcessStep_009();
        }

        if (mode_flag == 0) {
            s32 disp_addr = save_get_disp_ctx_addr(0xF80);
            u8 *base3 = save_unpack_ptr(g_MenuBuffer_003);
            s32 ctx = g_RenderViewContext;

            Core_ProcessStep_076(disp_addr, save_pack_ptr(base3 + (ctx * 0x90)), 0);
            Core_ProcessStep_076(disp_addr, save_pack_ptr(base3 + (ctx * 0x30) + 0x160), 0);
            Core_ProcessStep_077(disp_addr, save_pack_ptr(base3 + (ctx * 0x20) + 0x120), 0);
        }

        if (flow_result == -1 || flow_result == 1) {
            loop_active = 0;
        }
        Menu_ProcessStep_004();
        save_flush_cache(0);
        Core_ProcessStep_088(task_obj, 0, 0, 0);
    }

    save_flush_cache(0);
    Core_ProcessStep_088(task_obj, 0, 0, 0);
    Core_UpdateHelper_034();
    Menu_UpdateHelper_003();
    Menu_UpdateHelper_009();
    save_flush_cache(0);
    Core_ProcessStep_088(task_obj, 0, 0, 0);

    Menu_ProcessStep_008(0, (mode_flag == 0) ? 0 : 1);
    Menu_ProcessStep_001();
    g_MenuGpState_012 = 0;
    if (Core_GetOrSetField_023(g_MenuBuffer_013) != 0) {
        Core_GsDisplaySetup_001(save_pack_ptr(g_MenuBuffer_013), 0);
    }
    Core_ProcessStep_087(task_obj);
    return 0;
}

s32 Save_ProcessStep_002(s32 val_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e) {
    void *raw_pad = g_ActivePadState;
    MichSavePadButtons *pad = raw_pad;
    u16 held = pad->dir_buttons_p0 | pad->dir_buttons_p1;
    u16 trig = pad->trig_buttons_p0 | pad->trig_buttons_p1;

    (void)val_c;
    (void)val_d;
    (void)val_e;

    if (val_a == 0) {
        if ((held & g_RenderConst_001) != 0) {
            g_MenuGpState_013 = 1;
            return 0;
        }
        return -1;
    }

    if ((trig & SAVE_PAD_DIR_MASK) != 0) {
        g_MenuGpState_013 ^= 1;
    }

    save_draw_prompt_overlay(val_b);

    if ((held & g_RenderConst_001) != 0) {
        s32 prev_choice = (s32)(s8)g_MenuGpState_013;
        g_MenuGpState_013 = 1;
        return prev_choice;
    }

    return -1;
}

s32 Save_GetOrSetField_001(void) {
    g_SaveFlowChannelE = 0;
    return 0;
}

s32 Save_GetOrSetField_002(void) {
    return (s32)g_SaveSubtitleActiveFlag;
}
