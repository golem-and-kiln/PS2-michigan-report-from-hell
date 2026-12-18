/* GS UI keypad/selector widget setup and model fade/texture context helpers. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "render/gs_setup.h"
#include "sdk/ee_sdk.h"
#include "game_protos.h"

static void *gs_unpack_ptr(s32 addr_val) {
    uintptr_t raw = (uintptr_t)(u32)addr_val;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static s32 gs_pack_ptr(void *ptr) {
    uintptr_t raw = 0;

    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)(u32)raw;
}

static void gs_play_ui_sfx(MichRectConfig *rect, s32 bank_id, s32 sfx_id) {
    ViewportRect_InitDefault(rect);
    rect->width = bank_id;
    rect->height = sfx_id;
    Audio_ProcessStep_007(gs_pack_ptr(rect));
}

static void gs_init_sprite_item(
    MichSpriteQuadObj *sprite,
    const MichArchiveHeader *archive,
    s32 entry_idx,
    f32 x,
    f32 y,
    f32 w,
    f32 h,
    s32 uv_mode,
    u8 alpha_flag
) {
    /* TODO: game_protos.h omits w, h, rot_x, rot_y, rot_z ($f14..$f18) from Math_ProcessStep_026. */
    (void)w;
    (void)h;
    Math_ProcessStep_026(sprite, 1, x, y);
    sprite->tex_handle = (s32)Archive_GetEntryOffset(archive, entry_idx);
    sprite->tex_info_handle = Core_UpdateHelper_032(gs_unpack_ptr(sprite->tex_handle));

    if (uv_mode == 1) {
        Math_ProcessStep_028(gs_pack_ptr(sprite), 0.0f, 0.0f, 0.5f);
    } else if (uv_mode == 2) {
        Math_ProcessStep_028(gs_pack_ptr(sprite), 0.5f, 0.0f, 1.0f);
    } else {
        Math_ProcessStep_027(gs_pack_ptr(sprite));
    }

    sprite->alpha_flag = alpha_flag;
    Math_ProcessStep_025(gs_pack_ptr(sprite), 1, 0.0f);
    Math_UpdateHelper_008(sprite);
}

static void gs_submit_ui_block(u8 *ui_block, u8 alpha_flag) {
    s32 slot_idx = (g_RenderViewContext << 10) + ((s32)alpha_flag << 2);

    /* TODO: game_protos.h declares Audio_GetOrSetField_017(void); asm passes ui_block in $a0. */
    Audio_GetOrSetField_017();
    Audio_UpdateHelper_013(gs_pack_ptr(ui_block));
    Audio_ProcessStep_015(ui_block, 0);
    Audio_GetOrSetField_018(gs_pack_ptr(ui_block), gs_pack_ptr(&g_DisplayBufferState[slot_idx]));
}

static s32 gs_keypad_map_digit(s8 raw_slot) {
    switch (raw_slot) {
        case 0: return 1;
        case 1: return 4;
        case 2: return 7;
        case 3: return 9;
        default: return 0;
    }
}

static s32 gs_keypad_check_code(MichGsKeypad4Widget *self) {
    if (self->cursor_x < 4 &&
        self->digit_values_15[7] == 0 &&
        self->digit_values_15[6] == 1 &&
        self->digit_values_15[5] == 3 &&
        self->digit_values_15[4] == 2) {
        gs_play_ui_sfx(&self->rects[0], 0x4E, 0x18);
        self->hold_timer = 0x3C;
        self->done_flag = 1;
        return 1;
    }
    return 0;
}

s32 Render_ProcessStep_001(s32 val_a, s32 val_b, s32 val_c) {
    static const f32 k_DefaultDigitPos[8] = {
        228.0f, 352.0f, 298.0f, 352.0f, 368.0f, 352.0f, 438.0f, 352.0f
    };
    MichGsKeypad4Widget *self = gs_unpack_ptr(val_a);
    s32 *initial_cfg = gs_unpack_ptr(val_c);
    MichSpriteQuadObj *sprites;
    const MichArchiveHeader *archive_hdr;
    s32 fd;
    s32 i;

    AmbientGlobals_SetRgb(0U, 0U, 0U);
    self->done_flag = 0U;
    memset(self->slot_flags, 0, 4);
    memset(self->entered, 0, 8);
    self->cursor_x = 0;
    memset(self->digit_values_15, 0, 8);
    self->slot_1d = 4;
    self->input_state_20 = 0;
    self->input_sub_24 = 0;
    self->hold_timer = 0;
    self->digits_cfg = val_c;
    for (i = 0; i < 8; i++) {
        self->digit_pos[i] = 0.0f;
    }
    self->cursor_pos_x = 0.0f;
    self->cursor_pos_y = 0.0f;
    self->alpha_flag = 0U;

    for (i = 0; i < 4; i++) {
        if (initial_cfg[i] != 0) {
            self->slot_flags[i] = 1U;
        }
    }
    if (initial_cfg[0] != 0) {
        self->entered[3] = 1U;
    }
    if (initial_cfg[1] != 0) {
        self->entered[2] = 1U;
    }
    if (initial_cfg[2] != 0) {
        self->entered[1] = 1U;
    }
    if (initial_cfg[3] != 0) {
        self->entered[0] = 1U;
    }

    memset(self->digit_values_15, 4, 8);
    if (self->slot_flags[0] != 0U) {
        self->digit_values_15[3] = 0;
    }
    if (self->slot_flags[1] != 0U) {
        self->digit_values_15[2] = 1;
    }
    if (self->slot_flags[2] != 0U) {
        self->digit_values_15[1] = 2;
    }
    if (self->slot_flags[3] != 0U) {
        self->digit_values_15[0] = 3;
    }

    for (i = 0; i < 8; i++) {
        self->digit_pos[i] = k_DefaultDigitPos[i];
    }
    for (i = 0; i < 2; i++) {
        ViewportRect_InitDefault(&self->rects[i]);
    }

    self->host_obj = val_b;
    self->archive = 0;
    do {
        fd = Core_ProcessStep_063(gs_unpack_ptr(val_b), 0x0E, &self->archive, 0);
    } while (fd < 0);
    while (Core_UpdateHelper_016(fd) == 0) {
    }

    self->sprite_array = Boot_ProcessStep_007(0x6360);
    sprites = gs_unpack_ptr(self->sprite_array);
    archive_hdr = gs_unpack_ptr(self->archive);

    for (i = 0; i < 15; i++) {
        f32 x = 0.0f;
        f32 y = 0.0f;
        f32 w = 64.0f;
        f32 h = 64.0f;
        s32 entry_idx = 7;
        s32 uv_mode = 0;

        switch (i) {
            case 0:  x = 0.0f;   y = 0.0f;   w = 512.0f; h = 256.0f; entry_idx = 0; break;
            case 1:  x = 512.0f; y = 0.0f;   w = 128.0f; h = 256.0f; entry_idx = 1; break;
            case 2:  x = 0.0f;   y = 256.0f; w = 512.0f; h = 128.0f; entry_idx = 2; break;
            case 3:  x = 512.0f; y = 256.0f; w = 128.0f; h = 128.0f; entry_idx = 3; break;
            case 4:  x = 0.0f;   y = 384.0f; w = 512.0f; h = 64.0f;  entry_idx = 4; break;
            case 5:  x = 512.0f; y = 384.0f; w = 128.0f; h = 64.0f;  entry_idx = 5; break;
            case 6:  entry_idx = 6; uv_mode = 1; break;
            case 7:  entry_idx = 6; uv_mode = 2; break;
            case 8:  entry_idx = 7; uv_mode = 1; break;
            case 9:
            case 10:
            case 11:
            case 12: entry_idx = 7; uv_mode = 2; break;
            case 13: entry_idx = 8; break;
            case 14: entry_idx = 9; break;
            default: break;
        }
        gs_init_sprite_item(&sprites[i], archive_hdr, entry_idx, x, y, w, h, uv_mode, self->alpha_flag);
    }

    gs_submit_ui_block(self->ui_block, self->alpha_flag);
    return 0;
}

s32 Render_ProcessStep_002(void *obj_a) {
    MichGsKeypad4Widget *self = obj_a;
    void *pad_raw = g_ActivePadState;
    MichGsPadButtons *pad = pad_raw;
    u16 trig;
    u16 rep;

    if (self->hold_timer != 0) {
        self->hold_timer -= 1;
        return (self->hold_timer != 0) ? 1 : 2;
    }

    trig = pad->buttons_trigger | pad->stick_trigger;
    if ((g_RenderConst_002 & trig) != 0U) {
        MichGsHostTargets *host = gs_unpack_ptr(self->digits_cfg);

        gs_play_ui_sfx(&self->rects[0], 0x4E, 4);
        host->digit_values[0] = gs_keypad_map_digit(self->digit_values_15[7]);
        host->digit_values[1] = gs_keypad_map_digit(self->digit_values_15[6]);
        host->digit_values[2] = gs_keypad_map_digit(self->digit_values_15[5]);
        host->digit_values[3] = gs_keypad_map_digit(self->digit_values_15[4]);
        return 0;
    }

    PadInput_ReadMenuDirection();
    rep = pad->buttons_repeat | pad->stick_repeat;

    if ((rep & GS_SETUP_PAD_CONFIRM_MASK) != 0U) {
        if (self->cursor_x < 7) {
            gs_play_ui_sfx(&self->rects[0], 0x4E, 0);
            self->cursor_x += 1;
            return 1;
        }
        self->cursor_x = 1;
        if (gs_keypad_check_code(self) != 0) {
            return 1;
        }
        gs_play_ui_sfx(&self->rects[0], 0x4E, 2);
        return 1;
    }

    if ((rep & GS_SETUP_PAD_CANCEL_MASK) != 0U) {
        if (self->cursor_x > 0) {
            gs_play_ui_sfx(&self->rects[0], 0x4E, 0);
            self->cursor_x -= 1;
        }
        return 1;
    }

    if ((g_RenderConst_001 & trig) != 0U) {
        s32 idx = (s32)self->cursor_x;

        if (self->slot_1d == 4) {
            if (self->entered[idx] != 0U) {
                gs_play_ui_sfx(&self->rects[0], 0x4E, 2);
                self->entered[idx] = 0U;
                self->slot_1d = self->digit_values_15[idx];
                self->digit_values_15[idx] = 4;
                if (self->cursor_x < 4) {
                    self->cursor_x = 5;
                }
            }
            return 1;
        }

        if (self->entered[idx] == 0U) {
            self->entered[idx] = 1U;
            self->digit_values_15[idx] = self->slot_1d;
            if (self->slot_1d >= 0 && self->slot_1d < 4) {
                self->digit_pos[(self->slot_1d * 2) + 1] += 10.0f;
            }
            self->slot_1d = 4;
            if (gs_keypad_check_code(self) != 0) {
                return 1;
            }
            gs_play_ui_sfx(&self->rects[0], 0x4E, 2);
        }
        return 1;
    }

    return 1;
}

s32 Render_ProcessStep_003(void *obj_a) {
    static const f32 k_CursorCoords[8][2] = {
        { 309.0f,  74.0f },
        { 339.0f, 124.0f },
        { 312.0f, 171.0f },
        { 283.0f, 221.0f },
        { 250.0f, 380.0f },
        { 320.0f, 380.0f },
        { 390.0f, 380.0f },
        { 460.0f, 380.0f }
    };
    MichGsKeypad4Widget *self = obj_a;
    MichSpriteQuadObj *sprites = gs_unpack_ptr(self->sprite_array);
    s32 slot_sprite[4] = { 6, 14, 7, 8 };
    f32 cursor_y_off;
    s32 order[4];
    s32 i;

    if ((u32)(s32)self->cursor_x < 8U) {
        self->cursor_pos_x = k_CursorCoords[(s32)self->cursor_x][0];
        self->cursor_pos_y = k_CursorCoords[(s32)self->cursor_x][1];
    }

    cursor_y_off = (self->slot_1d == 4) ? 5.0f : -5.0f;
    Math_ProcessStep_019(&sprites[13], self->cursor_pos_x + 10.0f);
    (void)cursor_y_off;

    for (i = 0; i < 4; i++) {
        if (self->slot_flags[i] != 0U && self->slot_1d == i) {
            self->digit_pos[i * 2] = self->cursor_pos_x - 22.0f;
            self->digit_pos[(i * 2) + 1] = self->cursor_pos_y - 38.0f;
        }
    }

    switch (self->slot_1d) {
        case 0: order[0] = 1; order[1] = 2; order[2] = 3; order[3] = 0; break;
        case 1: order[0] = 0; order[1] = 2; order[2] = 3; order[3] = 1; break;
        case 2: order[0] = 0; order[1] = 1; order[2] = 3; order[3] = 2; break;
        case 3: order[0] = 2; order[1] = 1; order[2] = 0; order[3] = 3; break;
        default: order[0] = 0; order[1] = 1; order[2] = 2; order[3] = 3; break;
    }

    for (i = 0; i < 4; i++) {
        s32 slot = order[i];
        if (self->slot_flags[slot] != 0U) {
            Math_ProcessStep_019(&sprites[slot_sprite[slot]], self->digit_pos[slot * 2]);
        }
    }

    for (i = 0; i < 4; i++) {
        if (self->entered[i] != 0U) {
            Math_ProcessStep_019(&sprites[9 + i], (f32)(450 - (i * 70)));
        }
    }

    for (i = 0; i < 6; i++) {
        Math_ProcessStep_018(&sprites[i], 0);
    }

    Audio_GetOrSetField_018(
        gs_pack_ptr(self->ui_block),
        gs_pack_ptr(&g_DisplayBufferState[(g_RenderViewContext << 10) + ((s32)self->alpha_flag << 2)])
    );
    return 0;
}

void Render_UpdateHelper_001(void *obj_a) {
    MichGsKeypad4Widget *self = obj_a;

    Boot_ProcessStep_009(self->sprite_array);
    Boot_ProcessStep_009(self->archive);
}

void Render_UpdateHelper_002(void *obj_a) {
    MichGsDialog2Widget *self = obj_a;

    Boot_ProcessStep_009(self->sprite_array);
    Boot_ProcessStep_009(self->archive);
}

s32 Render_ProcessStep_004(void *obj_a) {
    MichGsDialog2Widget *self = obj_a;
    MichSpriteQuadObj *sprites = gs_unpack_ptr(self->sprite_array);
    s32 i;

    if (self->active_flag == 0U) {
        Math_ProcessStep_018(&sprites[6], 0);
    }
    for (i = 0; i < 6; i++) {
        Math_ProcessStep_018(&sprites[i], 0);
    }

    Audio_GetOrSetField_018(
        gs_pack_ptr(self->ui_block),
        gs_pack_ptr(&g_DisplayBufferState[(g_RenderViewContext << 10) + ((s32)self->alpha_flag << 2)])
    );
    return 0;
}

s32 Render_ProcessStep_005(s32 val_a, s32 val_b, s32 val_c) {
    MichGsDialog2Widget *self = gs_unpack_ptr(val_a);
    s32 *cfg_ptr = gs_unpack_ptr(val_c);
    s32 fallback_val = 0;
    MichSpriteQuadObj *sprites;
    const MichArchiveHeader *archive_hdr;
    s32 fd;
    s32 i;

    AmbientGlobals_SetRgb(0U, 0U, 0U);
    if (cfg_ptr == NULL) {
        scePrintf("Render_ProcessStep_005: null config\n");
        cfg_ptr = &fallback_val;
    }

    self->dialog_cfg_08 = *cfg_ptr;
    self->active_flag = (self->dialog_cfg_08 != 0) ? 1U : 0U;
    self->hold_timer = 0;
    self->alpha_flag = 0U;
    for (i = 0; i < 2; i++) {
        ViewportRect_InitDefault(&self->rects[i]);
    }

    self->host_obj = val_b;
    self->archive = 0;
    do {
        fd = Core_ProcessStep_063(gs_unpack_ptr(val_b), 0x11, &self->archive, 0);
    } while (fd < 0);
    while (Core_UpdateHelper_016(fd) == 0) {
    }

    self->sprite_array = Boot_ProcessStep_007(0x2E60);
    sprites = gs_unpack_ptr(self->sprite_array);
    archive_hdr = gs_unpack_ptr(self->archive);

    for (i = 0; i < 7; i++) {
        f32 x = 0.0f;
        f32 y = 0.0f;
        f32 w = 128.0f;
        f32 h = 128.0f;

        switch (i) {
            case 0: x = 0.0f;   y = 0.0f;   w = 512.0f; h = 256.0f; break;
            case 1: x = 512.0f; y = 0.0f;   w = 128.0f; h = 256.0f; break;
            case 2: x = 0.0f;   y = 256.0f; w = 512.0f; h = 128.0f; break;
            case 3: x = 512.0f; y = 256.0f; w = 128.0f; h = 128.0f; break;
            case 4: x = 0.0f;   y = 384.0f; w = 512.0f; h = 64.0f;  break;
            case 5: x = 512.0f; y = 384.0f; w = 128.0f; h = 64.0f;  break;
            case 6: x = 250.0f; y = 150.0f; w = 128.0f; h = 128.0f; break;
            default: break;
        }
        gs_init_sprite_item(&sprites[i], archive_hdr, i, x, y, w, h, 0, self->alpha_flag);
    }

    gs_submit_ui_block(self->ui_block, self->alpha_flag);
    return 0;
}

s32 Render_ProcessStep_006(void *obj_a) {
    MichGsDialog2Widget *self = obj_a;
    void *pad_raw = g_ActivePadState;
    MichGsPadButtons *pad = pad_raw;
    u16 trig;
    s32 dir;

    if (self->hold_timer != 0) {
        self->hold_timer -= 1;
        return (self->hold_timer != 0) ? 1 : 2;
    }

    dir = PadInput_ReadMenuDirection();
    trig = pad->buttons_trigger | pad->stick_trigger;

    if ((g_RenderConst_002 & trig) != 0U) {
        gs_play_ui_sfx(&self->rects[0], 0x4E, 4);
        return 0;
    }

    if ((g_RenderConst_001 & trig) != 0U || (trig & GS_SETUP_PAD_CIRCLE_BIT) != 0U || dir == 3) {
        if (self->active_flag == 0U) {
            gs_play_ui_sfx(&self->rects[0], 0x0A, 1);
            self->active_flag = 1U;
            self->hold_timer = 0x3C;
        }
    }
    return 1;
}

void Render_UpdateHelper_003(void *obj_a) {
    MichGsSelect2Widget *self = obj_a;

    Boot_ProcessStep_009(self->sprite_array);
    Boot_ProcessStep_009(self->archive);
}

s32 Render_ProcessStep_007(void *obj_a) {
    MichGsSelect2Widget *self = obj_a;
    MichSpriteQuadObj *sprites = gs_unpack_ptr(self->sprite_array);
    s32 i;

    Math_ProcessStep_029(&sprites[7], (s32)self->alpha_val);

    switch (self->cursor) {
        case 0:
            if (self->flags[2] != 0U) {
                Math_ProcessStep_019(&sprites[6], self->pos6_x);
            }
            if (self->flags[3] != 0U) {
                Math_ProcessStep_019(&sprites[7], self->pos7_x);
            }
            break;
        case 1:
            if (self->flags[3] != 0U) {
                Math_ProcessStep_019(&sprites[7], self->pos7_x);
            }
            if (self->flags[2] != 0U) {
                Math_ProcessStep_019(&sprites[6], self->pos6_x);
            }
            break;
        case 2:
            if (self->flags[2] != 0U) {
                Math_ProcessStep_019(&sprites[6], self->pos6_x);
            }
            if (self->flags[3] != 0U) {
                Math_ProcessStep_019(&sprites[7], self->pos7_x);
            }
            break;
        default:
            break;
    }

    for (i = 0; i < 6; i++) {
        Math_ProcessStep_018(&sprites[i], 0);
    }

    Audio_GetOrSetField_018(
        gs_pack_ptr(self->ui_block),
        gs_pack_ptr(&g_DisplayBufferState[(g_RenderViewContext << 10) + ((s32)self->alpha_flag << 2)])
    );
    return 0;
}

s32 Render_ProcessStep_008(s32 val_a, s32 val_b, s32 val_c, s32 val_d) {
    MichGsSelect2Widget *self = gs_unpack_ptr(val_a);
    s32 *cfg_ptr = gs_unpack_ptr(val_d);
    s32 fallback_vals[2] = { 0, 0 };
    MichSpriteQuadObj *sprites;
    const MichArchiveHeader *archive_hdr;
    s32 fd;
    s32 i;

    (void)val_b;
    AmbientGlobals_SetRgb(0U, 0U, 0U);
    if (cfg_ptr == NULL) {
        cfg_ptr = fallback_vals;
    }

    self->flags[0] = 0U;
    self->flags[1] = 0U;
    if (cfg_ptr[0] != 0) {
        self->flags[0] = 1U;
    }
    if (cfg_ptr[1] != 0) {
        self->flags[1] = 1U;
    }

    self->flags[2] = 0U;
    self->flags[3] = 0U;
    self->flags[4] = 0U;
    self->flags[5] = 0U;
    self->select_cfg_10 = cfg_ptr[0];
    self->alpha_val = 0U;
    self->hold_timer = 0;
    self->sel_a = 0;
    self->sel_b = 0;
    self->cursor = 0;
    self->state_28 = 0;
    self->pos6_x = 0.0f;
    self->pos6_y = 0.0f;
    self->pos7_x = 0.0f;
    self->pos7_y = 0.0f;
    self->alpha_flag = 0U;

    if (self->flags[0] != 0U) {
        self->flags[2] = 1U;
        self->cursor = 1;
        self->pos6_x = 283.0f;
        self->pos6_y = 224.0f;
    } else if (self->flags[1] != 0U) {
        self->flags[3] = 1U;
        self->cursor = 2;
        self->pos7_x = 283.0f;
        self->pos7_y = 224.0f;
    }

    for (i = 0; i < 2; i++) {
        ViewportRect_InitDefault(&self->rects[i]);
    }

    self->host_obj = val_c;
    self->archive = 0;
    do {
        fd = Core_ProcessStep_063(gs_unpack_ptr(val_c), 0x13, &self->archive, 0);
    } while (fd < 0);
    while (Core_UpdateHelper_016(fd) == 0) {
    }

    self->sprite_array = Boot_ProcessStep_007(0x3500);
    sprites = gs_unpack_ptr(self->sprite_array);
    archive_hdr = gs_unpack_ptr(self->archive);

    for (i = 0; i < 8; i++) {
        f32 x = 0.0f;
        f32 y = 0.0f;
        f32 w = 128.0f;
        f32 h = 128.0f;

        switch (i) {
            case 0: x = 0.0f;   y = 0.0f;   w = 512.0f; h = 256.0f; break;
            case 1: x = 512.0f; y = 0.0f;   w = 128.0f; h = 256.0f; break;
            case 2: x = 0.0f;   y = 256.0f; w = 512.0f; h = 128.0f; break;
            case 3: x = 512.0f; y = 256.0f; w = 128.0f; h = 128.0f; break;
            case 4: x = 0.0f;   y = 384.0f; w = 512.0f; h = 64.0f;  break;
            case 5: x = 512.0f; y = 384.0f; w = 128.0f; h = 64.0f;  break;
            case 6:
            case 7: x = 0.0f;   y = 0.0f;   w = 128.0f; h = 512.0f; break;
            default: break;
        }
        gs_init_sprite_item(&sprites[i], archive_hdr, i, x, y, w, h, 0, self->alpha_flag);
    }

    gs_submit_ui_block(self->ui_block, self->alpha_flag);
    return 0;
}

s32 Render_ProcessStep_009(void *obj_a) {
    MichGsSelect2Widget *self = obj_a;
    void *pad_raw = g_ActivePadState;
    MichGsPadButtons *pad = pad_raw;
    u16 trig;
    s32 dir;

    if (self->hold_timer != 0) {
        self->hold_timer -= 1;
        return (self->hold_timer != 0) ? 1 : 2;
    }

    if (self->state_28 != 0) {
        self->state_28 -= 1;
        if (self->alpha_val < 0x80U) {
            s32 next_alpha = (s32)self->alpha_val + 8;
            self->alpha_val = (next_alpha < 0x80) ? (u8)next_alpha : 0x80U;
        }
        return 1;
    }

    dir = PadInput_ReadMenuDirection();
    trig = pad->buttons_trigger | pad->stick_trigger;

    if ((g_RenderConst_002 & trig) != 0U) {
        return 0;
    }

    if ((trig & GS_SETUP_PAD_LEFT_BIT) != 0U || dir == 1) {
        if (self->cursor == 1) {
            self->pos6_x = 96.0f;
            self->pos6_y = 46.0f;
        } else if (self->cursor == 2) {
            self->pos7_x = 96.0f;
            self->pos7_y = 46.0f;
        }
    } else if ((trig & GS_SETUP_PAD_RIGHT_BIT) != 0U || dir == 2) {
        if (self->cursor == 1) {
            self->pos6_x = 538.0f;
            self->pos6_y = 46.0f;
        } else if (self->cursor == 2) {
            self->pos7_x = 538.0f;
            self->pos7_y = 46.0f;
        }
    }

    if ((g_RenderConst_001 & trig) != 0U) {
        s32 changed = 0;

        if (self->cursor == 1) {
            if (self->pos6_x == 283.0f) {
                return 1;
            }
            if (self->pos6_x == 96.0f) {
                if (self->sel_a == 0) {
                    self->sel_a = 1;
                    self->pos6_y = 16.0f;
                    self->flags[4] = 1U;
                    changed = 1;
                }
            } else if (self->pos6_x == 538.0f) {
                if (self->sel_b == 0) {
                    self->sel_b = 2;
                    self->pos6_y = 16.0f;
                    self->flags[4] = 2U;
                    changed = 1;
                }
            }
            if (changed != 0) {
                if (self->sel_a == 1 && self->sel_b == 2) {
                    self->hold_timer = 0x3C;
                    return 1;
                }
                if (self->flags[5] != 0U && self->flags[4] != 0U) {
                    return 0;
                }
                if (self->flags[5] == 0U) {
                    self->state_28 = 0x0F;
                    self->flags[3] = 1U;
                    self->cursor = 2;
                    self->pos7_x = 283.0f;
                    self->pos7_y = 224.0f;
                }
            }
            return 1;
        }

        if (self->cursor == 2) {
            if (self->pos7_x == 283.0f) {
                return 1;
            }
            if (self->pos7_x == 538.0f) {
                if (self->sel_b == 0) {
                    self->sel_b = 2;
                    self->pos7_y = 16.0f;
                    self->flags[5] = 1U;
                    changed = 1;
                }
            } else if (self->pos7_x == 96.0f) {
                if (self->sel_a == 0) {
                    self->sel_a = 1;
                    self->pos7_y = 16.0f;
                    self->flags[5] = 1U;
                    changed = 1;
                }
            }
            if (changed != 0) {
                if (self->sel_a == 1 && self->sel_b == 2) {
                    self->hold_timer = 0x3C;
                    return 1;
                }
                if (self->flags[4] == 0U) {
                    self->flags[2] = 1U;
                    self->cursor = 1;
                    self->pos6_x = 283.0f;
                    self->pos6_y = 224.0f;
                    return 1;
                }
                if (self->flags[5] != 0U) {
                    return 0;
                }
            }
        }
    }
    return 1;
}

s32 Render_ProcessStep_010(void *obj_a, s32 val_b) {
    MichGsModelFadeObj *model = obj_a;
    MichGsFadeCtx *ctx = &model->fade_ctx[g_RenderViewContext];

    ctx->color_40 = (ctx->color_40 & GS_SETUP_RGBA_R_MASK) | (u64)model->color_6c;
    ctx->color_40 = (ctx->color_40 & GS_SETUP_RGBA_G_MASK) | ((u64)model->color_6e << 8);
    ctx->color_40 = (ctx->color_40 & GS_SETUP_RGBA_B_MASK) | ((u64)model->color_6d << 16);

    if (((model->flags_10 >> 3) & 1U) != 0U) {
        AmbientGlobals_SetRgb(model->color_6c, model->color_6e, model->color_6d);
    }

    return Core_ProcessStep_076(val_b + 0x10, gs_pack_ptr(ctx), g_RenderViewContext);
}

void Render_ProcessStep_011(s32 val_a, s32 val_b) {
    MichGsModelFadeObj *model = gs_unpack_ptr(val_a);
    s32 ctx_idx = ((val_b & 1) != 0) ? g_RenderViewContext : (g_RenderViewContext ^ 1);
    MichGsTexSlotCtx *tex_ctx = &model->tex_ctx[ctx_idx];

    if (g_BootState_059 != 0) {
        tex_ctx->tex0_20 &= GS_SETUP_LOW14_CLEAR_MASK;
    } else {
        tex_ctx->tex0_20 = (tex_ctx->tex0_20 & GS_SETUP_LOW14_CLEAR_MASK) | GS_SETUP_DEFAULT_TBP;
    }
}
