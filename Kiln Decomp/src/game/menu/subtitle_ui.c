/* Subtitle/channel visibility sync, Movie Theater menu, and results/unlock stub helpers. */

#include <string.h>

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
#include "menu/subtitle_ui.h"

static const char s_movie_theater_timestamps[34][17] = {
    "",
    "",
    "  08/20 15:25",
    "  08/23 12:14",
    "  08/23 14:30",
    "",
    "  08/23 17:06",
    "  08/23 18:54",
    "  08/23 19:12",
    "  08/23 19:28",
    "  08/23 21:15",
    "  08/23 21:36",
    "  08/24 12:23",
    "  08/24 00:35",
    "  08/24 00:38",
    "",
    "  08/25 05:49",
    "  08/25 06:32",
    " 09/02 10:46 A",
    " 09/02 10:46 B",
    " 09/02 10:46 C",
    "  09/02 10:52",
    "08/17 13:26 ???",
    "08/22 18:07 ???",
    "08/22 19:45 ???",
    "08/23 18:09 ???",
    "  08/23 20:23",
    "  08/23 20:23",
    "",
    "",
    "",
    "",
    "",
    "  00/00 00:00",
};

/* TODO: models the 4x15 costume/secret unlock table in .data starting at "Ann Secret". */
static MenuCostumeEntry s_costume_unlock_table[4][15];

static s32 subtitle_pack_ptr(const void *ptr) {
    u32 raw = 0U;
    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)raw;
}

static void *subtitle_unpack_ptr(s32 raw) {
    u64 wide = (u64)(u32)raw;
    void *ptr = NULL;
    memcpy(&ptr, &wide, sizeof(ptr));
    return ptr;
}

static void subtitle_sync_channel_flag(s32 render_work_addr, s32 channel, s8 state, u32 bit_one, u32 bit_two) {
    s32 mode = 0;

    if (state == 1) {
        if ((g_RenderModeFlags & (1U << bit_one)) != 0U) {
            mode = 1;
        }
    } else if (state == 2) {
        if ((g_RenderModeFlags & (1U << bit_two)) != 0U) {
            mode = 2;
        }
    }
    Field_GetOrSetField_017(render_work_addr, channel, mode);
}

static s32 subtitle_next_movie_idx(s32 idx) {
    s32 next = idx + 1;
    if (next == 0x22) {
        next = 2;
    }
    if (next == 0x1C) {
        next = 0x21;
    }
    if (next == 5) {
        next = 6;
    }
    if (next == 0xF) {
        next = 0x10;
    }
    return next;
}

static s32 subtitle_prev_movie_idx(s32 idx) {
    s32 prev = idx - 1;
    if (prev == 1) {
        prev = 0x21;
    }
    if (prev == 0x20) {
        prev = 0x1B;
    }
    if (prev == 5) {
        prev = 4;
    }
    if (prev == 0xF) {
        prev = 0xE;
    }
    return prev;
}

static void subtitle_play_ui_sfx(s32 sfx_sub_id) {
    MichRectConfig rect;
    ViewportRect_InitDefault(&rect);
    rect.origin_x = 0x4E;
    rect.origin_y = sfx_sub_id;
    Audio_ProcessStep_007(subtitle_pack_ptr(&rect));
}

s32 Menu_ProcessStep_001(void) {
    s32 render_work_addr = subtitle_pack_ptr(g_MenuRenderWork);

    subtitle_sync_channel_flag(render_work_addr, 0, g_MenuState_001, 1U, 2U);
    subtitle_sync_channel_flag(render_work_addr, 1, g_MenuState_002, 3U, 4U);
    subtitle_sync_channel_flag(render_work_addr, 3, g_MenuState_003, 5U, 6U);
    subtitle_sync_channel_flag(render_work_addr, 5, g_MenuState_004, 7U, 8U);

    if (g_MenuState_005 != 0) {
        Field_GetOrSetField_017(render_work_addr, 4, (s32)(u8)g_MenuState_005);
    } else {
        Field_GetOrSetField_017(render_work_addr, 4, 0);
    }

    if (g_MenuState_006 != 0) {
        Field_GetOrSetField_017(render_work_addr, 6, (s32)(u8)g_MenuState_006);
    } else {
        Field_GetOrSetField_017(render_work_addr, 6, 0);
    }

    g_MenuGpState_007 = 0U;
    return 0;
}

s32 Menu_MovieTheaterMenu_001(s32 val_a) {
    void *task_ptr = subtitle_unpack_ptr(val_a);
    void *unlocked_raw = g_AudioBuffer_021;
    s8 *unlocked_movies = unlocked_raw;
    u16 confirm_mask = g_RenderConst_001;
    u16 cancel_mask = g_RenderConst_002;
    s32 movie_idx = 0x21;
    s32 keep_running = 1;
    char title_en[16];
    char title_fr[16];
    char title_it[16];
    char title_es[24];
    char text_buf[20];

    while (keep_running != 0) {
        void *pad_raw = g_ActivePadState;
        MenuPadStateView *pad = pad_raw;
        u16 pad_down = (u16)(pad->btn_down_a | pad->btn_down_b);
        u16 pad_held = (u16)(pad->btn_held_a | pad->btn_held_b);
        s32 prev_idx;
        s32 next_idx;

        DrawColorGlobals_SetRgba(0x50U, 0x80U, 0x50U, 0x7FU);
        DrawOriginGlobals_SetSubpixelPos(0xBE, 0x18);

        memcpy(title_en, "Movie Theater", 14U);
        memcpy(title_fr, "Th\xe8\xe1tre De Film", 16U);
        memcpy(title_it, "Teatro di film", 15U);
        memcpy(title_es, "Teatro De la Pel\xed" "cula", 22U);

        DrawColorGlobals_SetRgba(0x50U, 0x80U, 0x50U, 0x7FU);
        DrawOriginGlobals_SetSubpixelPos(0xBE, 0x10);

        switch (g_MenuGpState_002) {
            case 0U:
                Menu_UpdateHelper_004(title_en);
                break;
            case 1U:
                Menu_UpdateHelper_005(title_fr);
                break;
            case 2U:
                Menu_UpdateHelper_005(title_it);
                break;
            case 3U:
                Menu_UpdateHelper_005(title_es);
                break;
            default:
                break;
        }

        if ((pad_held & MENU_PAD_BTN_UP) != 0U) {
            movie_idx = subtitle_prev_movie_idx(movie_idx);
            subtitle_play_ui_sfx(0);
        } else if ((pad_held & MENU_PAD_BTN_DOWN) != 0U) {
            movie_idx = subtitle_next_movie_idx(movie_idx);
            subtitle_play_ui_sfx(0);
        } else if ((pad_down & cancel_mask) != 0U) {
            subtitle_play_ui_sfx(2);
            keep_running = 0;
        }

        DrawColorGlobals_SetRgba(0x60U, 0x80U, 0x60U, 0x7FU);
        DrawOriginGlobals_SetSubpixelPos(0xB4, 0x70);
        memcpy(text_buf, s_movie_theater_timestamps[movie_idx], 17U);
        Menu_UpdateHelper_004(text_buf);

        next_idx = subtitle_next_movie_idx(movie_idx);
        prev_idx = subtitle_prev_movie_idx(movie_idx);

        DrawColorGlobals_SetRgba(0x30U, 0x30U, 0x30U, 0x7FU);
        DrawOriginGlobals_SetSubpixelPos(0xB4, 0x5C);
        memcpy(text_buf, s_movie_theater_timestamps[prev_idx], 17U);
        Menu_UpdateHelper_004(text_buf);

        DrawOriginGlobals_SetSubpixelPos(0xB4, 0x84);
        memcpy(text_buf, s_movie_theater_timestamps[next_idx], 17U);
        Menu_UpdateHelper_004(text_buf);

        Menu_ProcessStep_004();
        Core_ProcessStep_088(task_ptr, 0, 0, 0);

        if ((pad_down & confirm_mask) != 0U) {
            if (unlocked_movies[movie_idx] != 0) {
                Movie_ProcessStep_016(0, 0, movie_idx, 0, 0);
                while (Movie_GetOrSetField_010() != 0) {
                    Core_ProcessStep_088(task_ptr, 0, 0, 0);
                }
                Core_ProcessStep_088(task_ptr, 0, 0, 0);
                AmbientGlobals_SetRgb(0U, 0U, 0U);
            } else {
                subtitle_play_ui_sfx(1);
            }
        }
    }

    Core_ProcessStep_088(task_ptr, 0, 0, 0);
    Core_ProcessStep_090(val_a, g_MenuGpState_006);
    return Core_ProcessStep_087(task_ptr);
}

s32 Menu_GetOrSetField_005(void) {
    return 0;
}

s32 Menu_GetOrSetField_006(s32 val_a) {
    void *raw = g_MenuBuffer_012;
    s8 *flags = raw;
    return (s32)flags[val_a];
}

s32 Menu_GetOrSetField_007(void) {
    return (s32)(g_RenderModeFlags & 1U);
}

s32 Menu_GetOrSetField_008(void) {
    return 0;
}

s32 Menu_GetOrSetField_009(void) {
    return 0;
}

s32 Menu_GetOrSetField_010(void) {
    return 0;
}

s32 Menu_GetOrSetField_011(s32 val_a) {
    void *raw = g_AudioBuffer_021;
    u8 *unlocked = raw;
    unlocked[(u16)val_a] = 1U;
    return 1;
}

s32 Menu_ResultsScreen_001(void) {
    u32 lang = (u32)g_MenuGpState_002;
    u32 idx;

    g_MenuGpState_008 = 1U;
    for (idx = 0U; idx < 15U; idx += 5U) {
        s_costume_unlock_table[lang][idx].unlocked = 0;
        s_costume_unlock_table[lang][idx + 1U].unlocked = 0;
        s_costume_unlock_table[lang][idx + 2U].unlocked = 0;
        s_costume_unlock_table[lang][idx + 3U].unlocked = 0;
        s_costume_unlock_table[lang][idx + 4U].unlocked = 0;
    }

    AmbientGlobals_SetRgb(0U, 0U, 0U);
    /* TODO: game_protos.h declares Core_UpdateHelper_039(void); binary passes (Menu_ResultsScreen_002, 0, 4, 0, 0). */
    return Core_UpdateHelper_039();
}

s32 Menu_GetOrSetField_012(void) {
    return (s32)g_MenuGpState_008;
}
