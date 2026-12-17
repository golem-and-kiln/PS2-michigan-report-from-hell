/* Keypad, numeric code entry, selection menu, play-time clock, and UI widget drivers. */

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
#include "math/vec_matrix.h"

static void play_ui_sfx(MichRectConfig *rect_slot, s32 sound_id, s32 sub_id) {
    void *raw = rect_slot;
    s32 *sfx_args = raw;

    ViewportRect_InitDefault(rect_slot);
    sfx_args[0] = sound_id;
    sfx_args[1] = sub_id;
    Audio_ProcessStep_007(math_pack_obj(raw));
}

static void init_sprite_from_archive(MichSpriteQuadObj *sprite, s32 archive_handle, s32 entry_idx,
                                     u8 alpha_flag, f32 x, f32 y, f32 w, f32 h) {
    MichArchiveHeader *archive = math_unpack_obj(archive_handle);

    /* TODO: game_protos.h omits f32 w, h, rot_x, rot_y, rot_z ($f14..$f18) from Math_ProcessStep_026. */
    (void)w;
    (void)h;
    Math_ProcessStep_026(sprite, 1, x, y);
    sprite->tex_handle = (s32)Archive_GetEntryOffset(archive, entry_idx);
    sprite->tex_info_handle = Core_UpdateHelper_032(math_unpack_obj(sprite->tex_handle));
    Math_ProcessStep_027(math_pack_obj(sprite));
    sprite->alpha_flag = alpha_flag;
    Math_ProcessStep_025(math_pack_obj(sprite), 1, 0.0f);
}

static void init_playtime_sprite_from_archive(MichSpriteQuadObj *sprite, s32 archive_handle, s32 entry_idx,
                                              u8 alpha_flag, f32 x, f32 y, f32 w, f32 h) {
    MichArchiveHeader *archive = math_unpack_obj(archive_handle);

    /* TODO: game_protos.h omits f32 w, h, rot_x, rot_y, rot_z ($f14..$f18) from Math_ProcessStep_026. */
    (void)w;
    (void)h;
    Math_ProcessStep_026(sprite, 1, x, y);
    sprite->tex_handle = (s32)Archive_GetEntryOffset(archive, entry_idx);
    sprite->tex_info_handle = Core_UpdateHelper_032(math_unpack_obj(sprite->tex_handle));
    Math_ProcessStep_027(math_pack_obj(sprite));
    sprite->alpha_flag = alpha_flag;
    Math_ProcessStep_025(math_pack_obj(sprite), 1, 0.0f);
    Math_UpdateHelper_008(sprite);
}

static s32 numpad_handle_confirm(MichNumberPadWidget *self, s32 *continue_dpad) {
    *continue_dpad = 1;

    switch (self->cursor_x) {
        case 0:
            switch (self->cursor_y) {
                case 0:
                    *continue_dpad = (s32)(u8)Math_UpdateHelper_003(math_pack_obj(self), 1);
                    break;
                case 1:
                    *continue_dpad = (s32)(u8)Math_UpdateHelper_003(math_pack_obj(self), 4);
                    break;
                case 2:
                    *continue_dpad = (s32)(u8)Math_UpdateHelper_003(math_pack_obj(self), 7);
                    break;
                case 3:
                    *continue_dpad = (s32)(u8)Math_UpdateHelper_003(math_pack_obj(self), 0);
                    break;
                default:
                    return 0;
            }
            break;

        case 1:
            switch (self->cursor_y) {
                case 0:
                    *continue_dpad = (s32)(u8)Math_UpdateHelper_003(math_pack_obj(self), 2);
                    break;
                case 1:
                    *continue_dpad = (s32)(u8)Math_UpdateHelper_003(math_pack_obj(self), 5);
                    break;
                case 2:
                    *continue_dpad = (s32)(u8)Math_UpdateHelper_003(math_pack_obj(self), 8);
                    break;
                default:
                    return 0;
            }
            break;

        case 2:
            switch (self->cursor_y) {
                case 0:
                    *continue_dpad = (s32)(u8)Math_UpdateHelper_003(math_pack_obj(self), 3);
                    break;
                case 1:
                    *continue_dpad = (s32)(u8)Math_UpdateHelper_003(math_pack_obj(self), 6);
                    break;
                case 2:
                    *continue_dpad = (s32)(u8)Math_UpdateHelper_003(math_pack_obj(self), 9);
                    break;
                case 3: {
                    s32 all_match = 1;
                    s32 i;

                    if (self->digit_active[3] == 0) {
                        break;
                    }
                    if (Math_UpdateHelper_003(math_pack_obj(self), 0) != 0) {
                        break;
                    }
                    for (i = 0; i < 4; i++) {
                        if (self->digit_values[i] != self->target_digits[i]) {
                            all_match = 0;
                        }
                    }
                    if (all_match == 0) {
                        return 0;
                    }
                    self->hold_timer = 0x3C;
                    break;
                }
                default:
                    return 0;
            }
            break;

        default:
            return 0;
    }

    if (*continue_dpad == 0) {
        self->cursor_x = 2;
        self->cursor_y = 3;
        return 1;
    }

    return 2;
}

void Math_UpdateHelper_001(void *obj_a) {
    MichKeypadWidget *self = obj_a;

    Boot_ProcessStep_009(self->sprite_array);
    Boot_ProcessStep_009(self->archive);
}

s32 Math_ProcessStep_001(s32 val_a) {
    MichKeypadWidget *self = math_unpack_obj(val_a);
    MichSpriteQuadObj *sprites = math_unpack_obj(self->sprite_array);
    s32 slot_idx = (g_RenderViewContext << 10) + ((s32)self->alpha_flag << 2);
    s32 i;

    for (i = 0; i < 4; i++) {
        f32 coord = (f32)(i * 0x40);
        self->slots[i].pos_x = coord;
        self->slots[i].pos_y = coord;
        if (self->slots[i].active != 0) {
            /* Note: Math_ProcessStep_019 omits $f13 (pos_y) in game_protos.h. */
            Math_ProcessStep_019(&sprites[6 + i], self->slots[i].pos_x);
        }
    }

    for (i = 0; i < 6; i++) {
        Math_ProcessStep_018(&sprites[i], 0);
    }

    Audio_GetOrSetField_018(math_pack_obj(self->ui_block),
                            math_pack_obj(&g_DisplayBufferState[slot_idx]));
    return 0;
}

s32 Math_ProcessStep_002(s32 val_a, s32 val_b, s32 val_c) {
    MichKeypadWidget *self = math_unpack_obj(val_a);
    const s8 *extra_bytes = math_unpack_obj(val_c);
    MichSpriteQuadObj *sprites;
    s32 slot_idx;
    s32 load_id;
    s32 i;

    AmbientGlobals_SetRgb(0, 0, 0);
    self->extra_cfg = val_c;
    self->hold_timer = 0;
    memset(self->slots, 0, sizeof(self->slots));
    self->alpha_flag = 0;

    for (i = 0; i < 4; i++) {
        if (extra_bytes[0x101 + (i * 3)] != 0) {
            self->slots[i].active = 1;
        }
    }
    for (i = 0; i < 4; i++) {
        self->slots[i].active = 1;
    }

    for (i = 0; i < 2; i++) {
        ViewportRect_InitDefault(&self->rects[i]);
    }

    self->archive_cfg = val_b;
    self->archive = 0;
    do {
        load_id = Core_ProcessStep_063(math_unpack_obj(val_b), 0x14, self, 0);
    } while (load_id < 0);

    while (Core_UpdateHelper_016(load_id) == 0) {
    }

    self->sprite_array = 0;
    self->sprite_array = Boot_ProcessStep_007(0x4241);
    self->sprite_array = Boot_ProcessStep_007(0x4241);
    sprites = math_unpack_obj(self->sprite_array);

    for (i = 0; i < 10; i++) {
        f32 x = 0.0f;
        f32 y = 0.0f;
        f32 w = 64.0f;
        f32 h = 256.0f;

        switch (i) {
            case 0:
                w = 512.0f;
                h = 256.0f;
                break;
            case 1:
                x = 512.0f;
                w = 128.0f;
                h = 256.0f;
                break;
            case 2:
                y = 256.0f;
                w = 512.0f;
                h = 128.0f;
                break;
            case 3:
                x = 512.0f;
                y = 256.0f;
                w = 128.0f;
                h = 128.0f;
                break;
            case 4:
                y = 384.0f;
                w = 512.0f;
                h = 64.0f;
                break;
            case 5:
                x = 512.0f;
                y = 384.0f;
                w = 128.0f;
                h = 64.0f;
                break;
            default:
                break;
        }
        init_sprite_from_archive(&sprites[i], self->archive, i, self->alpha_flag, x, y, w, h);
    }

    /* TODO: game_protos.h declares Audio_GetOrSetField_017(void); asm passes ui_block in $a0. */
    Audio_GetOrSetField_017();
    Audio_UpdateHelper_013(math_pack_obj(self->ui_block));
    Audio_ProcessStep_015(self->ui_block, 0);

    slot_idx = (g_RenderViewContext << 10) + ((s32)self->alpha_flag << 2);
    Audio_GetOrSetField_018(math_pack_obj(self->ui_block),
                            math_pack_obj(&g_DisplayBufferState[slot_idx]));
    return 0;
}

s32 Math_ProcessStep_003(void *obj_a) {
    MichKeypadWidget *self = obj_a;
    void *pad_raw = g_ActivePadState;
    MichPadDriverState *pad = pad_raw;
    u16 confirm_or_cancel;

    if (self->hold_timer != 0) {
        self->hold_timer--;
        return (self->hold_timer != 0) ? 1 : 2;
    }

    if ((g_RenderConst_002 & (pad->buttons_trigger | pad->stick_trigger)) != 0U) {
        return 0;
    }

    PadInput_ReadMenuDirection();
    confirm_or_cancel = g_RenderConst_001 & (pad->buttons_trigger | pad->stick_trigger);
    if (confirm_or_cancel != 0U) {
        self->hold_timer = 0x3C;
    }
    return 1;
}

void Math_UpdateHelper_002(void *obj_a) {
    MichNumberPadWidget *self = obj_a;

    Boot_ProcessStep_009(self->sprite_array);
    Boot_ProcessStep_009(self->archive);
}

s32 Math_ProcessStep_004(void *obj_a) {
    MichNumberPadWidget *self = obj_a;
    MichSpriteQuadObj *sprites = math_unpack_obj(self->sprite_array);
    s32 slot_idx = (g_RenderViewContext << 10) + ((s32)self->alpha_flag << 2);
    s32 i;

    self->cursor_x_px = (f32)((self->cursor_x * 0x44) + 0x102);
    self->cursor_y_px = (f32)((self->cursor_y * 0x44) + 0xA6);
    /* Note: Math_ProcessStep_019 omits $f13 (cursor_y_px) in game_protos.h. */
    Math_ProcessStep_019(&sprites[6], self->cursor_x_px);

    if (self->digit_active[3] != 0) {
        self->digit_x[0] = 0.0f;
        self->digit_x[1] = 46.0f;
        self->digit_x[2] = 92.0f;
        self->digit_x[3] = 138.0f;
    } else if (self->digit_active[2] != 0) {
        self->digit_x[0] = 46.0f;
        self->digit_x[1] = 92.0f;
        self->digit_x[2] = 138.0f;
    } else if (self->digit_active[1] != 0) {
        self->digit_x[0] = 92.0f;
        self->digit_x[1] = 138.0f;
    } else if (self->digit_active[0] != 0) {
        self->digit_x[0] = 138.0f;
    }

    for (i = 0; i < 4; i++) {
        if (self->digit_active[i] != 0) {
            f32 u0 = 0.1f * (f32)self->digit_values[i];

            /* TODO: game_protos.h omits v0, u1, v1 ($f15..$f17) from Math_ProcessStep_020. */
            Math_ProcessStep_020(&sprites[7 + i], 228.0f + self->digit_x[i], 43.0f, u0);
        }
    }

    for (i = 0; i < 6; i++) {
        Math_ProcessStep_018(&sprites[i], 0);
    }

    Audio_GetOrSetField_018(math_pack_obj(self->ui_block),
                            math_pack_obj(&g_DisplayBufferState[slot_idx]));
    return 0;
}

s32 Math_ProcessStep_005(s32 val_a, s32 val_b, s32 val_c, s32 val_d) {
    MichNumberPadWidget *self = math_unpack_obj(val_a);
    const s32 *code_src = math_unpack_obj(val_c);
    const s32 *param_src = math_unpack_obj(val_d);
    MichSpriteQuadObj *sprites;
    s32 slot_idx;
    s32 load_id;
    s32 i;

    AmbientGlobals_SetRgb(0, 0, 0);
    memset(self->digit_active, 0, sizeof(self->digit_active));
    memset(self->digit_values, 0, sizeof(self->digit_values));
    memset(self->target_digits, 0, sizeof(self->target_digits));
    memset(self->reserved_10, 0, sizeof(self->reserved_10));

    self->cursor_x = 1;
    self->cursor_y = 1;
    if (val_c != 0) {
        self->target_code = *code_src;
        self->state_1c = 0;
        self->hold_timer = 0;
        self->extra_arg_b = param_src[1];
        self->extra_arg_a = param_src[2];
        memset(self->digit_x, 0, sizeof(self->digit_x));
        memset(self->digit_y, 0, sizeof(self->digit_y));
        self->cursor_x_px = 0.0f;
        self->cursor_y_px = 0.0f;
        self->alpha_flag = 0;

        self->target_digits[0] = (s8)((self->target_code / 1000) % 10);
        self->target_digits[1] = (s8)((self->target_code / 100) % 10);
        self->target_digits[2] = (s8)((self->target_code / 10) % 10);
        self->target_digits[3] = (s8)(self->target_code % 10);

        for (i = 0; i < 2; i++) {
            ViewportRect_InitDefault(&self->rects[i]);
        }

        self->archive_cfg = val_b;
        self->archive = 0;
        do {
            load_id = Core_ProcessStep_063(math_unpack_obj(val_b), 0x10, &self->archive, 0);
        } while (load_id < 0);

        while (Core_UpdateHelper_016(load_id) == 0) {
        }

        self->sprite_array = 0;
        self->sprite_array = Boot_ProcessStep_007(0x48E0);
        sprites = math_unpack_obj(self->sprite_array);

        for (i = 0; i < 11; i++) {
            s32 entry_idx = i;
            f32 x = 0.0f;
            f32 y = 0.0f;
            f32 w = 64.0f;
            f32 h = 64.0f;

            switch (i) {
                case 0:
                    w = 513.0f;
                    h = 257.0f;
                    break;
                case 1:
                    x = 512.0f;
                    w = 129.0f;
                    h = 257.0f;
                    break;
                case 2:
                    y = 256.0f;
                    w = 513.0f;
                    h = 129.0f;
                    break;
                case 3:
                    x = 512.0f;
                    y = 256.0f;
                    w = 129.0f;
                    h = 129.0f;
                    break;
                case 4:
                    y = 384.0f;
                    w = 513.0f;
                    h = 65.0f;
                    break;
                case 5:
                    x = 512.0f;
                    y = 384.0f;
                    w = 129.0f;
                    h = 65.0f;
                    break;
                case 6:
                    w = 64.0f;
                    h = 64.0f;
                    break;
                default:
                    entry_idx = 7;
                    w = 51.0f;
                    h = 64.0f;
                    break;
            }
            init_sprite_from_archive(&sprites[i], self->archive, entry_idx, self->alpha_flag, x, y, w, h);
            Math_UpdateHelper_008(&sprites[i]);
        }

        /* TODO: game_protos.h declares Audio_GetOrSetField_017(void); asm passes ui_block in $a0. */
        Audio_GetOrSetField_017();
        Audio_UpdateHelper_013(math_pack_obj(self->ui_block));
        Audio_ProcessStep_015(self->ui_block, 0);

        slot_idx = (g_RenderViewContext << 10) + ((s32)self->alpha_flag << 2);
        Audio_GetOrSetField_018(math_pack_obj(self->ui_block),
                                math_pack_obj(&g_DisplayBufferState[slot_idx]));
    }

    return 0;
}

s32 Math_ProcessStep_006(void *obj_a) {
    MichNumberPadWidget *self = obj_a;
    void *pad_raw = g_ActivePadState;
    MichPadDriverState *pad = pad_raw;
    s32 check_dpad = 1;

    if (self->hold_timer != 0) {
        self->hold_timer--;
        return (self->hold_timer != 0) ? 1 : 2;
    }

    if ((g_RenderConst_002 & (pad->buttons_trigger | pad->stick_trigger)) != 0U) {
        s32 continue_dpad = 1;
        s32 status;

        play_ui_sfx(&self->rects[0], 0x4E, 2);
        status = numpad_handle_confirm(self, &continue_dpad);
        if (status != 2) {
            return status;
        }
        check_dpad = continue_dpad;
    } else if ((g_RenderConst_001 & (pad->buttons_trigger | pad->stick_trigger)) != 0U) {
        play_ui_sfx(&self->rects[0], 0x4E, 4);
        if (self->digit_active[0] == 0) {
            return 0;
        } else {
            s32 i;
            for (i = 3; i >= 0; i--) {
                if (self->digit_active[i] != 0) {
                    self->digit_active[i] = 0;
                    return 1;
                }
            }
            return 1;
        }
    }

    if (check_dpad != 0) {
        u16 rep;

        PadInput_ReadMenuDirection();
        rep = pad->buttons_repeat | pad->stick_repeat;

        if ((rep & 0x1000U) != 0U) {
            play_ui_sfx(&self->rects[0], 0x4E, 0);
            if (self->cursor_y > 0) {
                self->cursor_y--;
            }
        } else if ((rep & 0x4000U) != 0U) {
            s32 max_y = (self->cursor_x == 1) ? 2 : 3;

            play_ui_sfx(&self->rects[0], 0x4E, 0);
            if (self->cursor_y < max_y) {
                self->cursor_y++;
            }
        } else if ((rep & 0x8000U) != 0U) {
            play_ui_sfx(&self->rects[0], 0x4E, 0);
            if (self->cursor_y < 3 && self->cursor_x > 0) {
                self->cursor_x--;
            }
        } else if ((rep & 0x2000U) != 0U) {
            play_ui_sfx(&self->rects[0], 0x4E, 0);
            if (self->cursor_y < 3 && self->cursor_x < 2) {
                self->cursor_x++;
            }
        }
    }

    return 1;
}

s32 Math_UpdateHelper_003(s32 val_a, s32 val_b) {
    MichNumberPadWidget *self = math_unpack_obj(val_a);
    s32 i;

    for (i = 0; i < 4; i++) {
        if (self->digit_active[i] == 0) {
            self->digit_active[i] = 1;
            self->digit_values[i] = (s8)val_b;
            return (i != 3) ? 1 : 0;
        }
    }

    return 0;
}

void Math_UpdateHelper_004(void *obj_a) {
    MichSelectWidget10 *self = obj_a;

    Boot_ProcessStep_009(self->sprite_array);
    Boot_ProcessStep_009(self->archive);
}

s32 Math_ProcessStep_007(s32 val_a) {
    MichSelectWidget10 *self = math_unpack_obj(val_a);
    MichSpriteQuadObj *sprites = math_unpack_obj(self->sprite_array);
    s32 slot_idx = (g_RenderViewContext << 10) + ((s32)self->alpha_flag << 2);
    s32 i;

    for (i = 0; i < 6; i++) {
        Math_ProcessStep_018(&sprites[i], 0);
    }

    Audio_GetOrSetField_018(math_pack_obj(self->ui_block),
                            math_pack_obj(&g_DisplayBufferState[slot_idx]));
    return 0;
}

s32 Math_ProcessStep_008(s32 val_a, s32 val_b, s32 val_c, s32 val_d) {
    MichSelectWidget10 *self = math_unpack_obj(val_a);
    s32 default_flag = 0;
    const s32 *flag_ptr = (val_d != 0) ? math_unpack_obj(val_d) : &default_flag;
    MichSpriteQuadObj *sprites;
    s32 slot_idx;
    s32 load_id;
    s32 i;

    AmbientGlobals_SetRgb(0, 0, 0);
    self->initial_flag = *flag_ptr;
    self->hold_timer = 0;
    self->alpha_flag = 0;

    for (i = 0; i < 2; i++) {
        ViewportRect_InitDefault(&self->rects[i]);
    }

    self->archive_cfg = val_c;
    self->archive = 0;
    do {
        load_id = Core_ProcessStep_063(math_unpack_obj(val_c), 0x12, self, 0);
    } while (load_id < 0);

    while (Core_UpdateHelper_016(load_id) == 0) {
    }

    self->sprite_array = 0;
    self->sprite_array = Boot_ProcessStep_007(0x27C0);
    sprites = math_unpack_obj(self->sprite_array);

    for (i = 0; i < 6; i++) {
        f32 x = 0.0f;
        f32 y = 0.0f;
        f32 w = 512.0f;
        f32 h = 256.0f;

        switch (i) {
            case 0:
                w = 512.0f;
                h = 256.0f;
                break;
            case 1:
                x = 512.0f;
                w = 128.0f;
                h = 256.0f;
                break;
            case 2:
                y = 256.0f;
                w = 512.0f;
                h = 128.0f;
                break;
            case 3:
                x = 512.0f;
                y = 256.0f;
                w = 128.0f;
                h = 128.0f;
                break;
            case 4:
                y = 384.0f;
                w = 512.0f;
                h = 64.0f;
                break;
            case 5:
                x = 512.0f;
                y = 384.0f;
                w = 128.0f;
                h = 64.0f;
                break;
            default:
                break;
        }
        init_sprite_from_archive(&sprites[i], self->archive, i, self->alpha_flag, x, y, w, h);
    }

    /* TODO: game_protos.h declares Audio_GetOrSetField_017(void); asm passes ui_block in $a0. */
    Audio_GetOrSetField_017();
    Audio_UpdateHelper_013(math_pack_obj(self->ui_block));
    Audio_ProcessStep_015(self->ui_block, 0);

    slot_idx = (g_RenderViewContext << 10) + ((s32)self->alpha_flag << 2);
    Audio_GetOrSetField_018(math_pack_obj(self->ui_block),
                            math_pack_obj(&g_DisplayBufferState[slot_idx]));
    return val_b;
}

s32 Math_ProcessStep_009(void *obj_a) {
    MichSelectWidget10 *self = obj_a;
    void *pad_raw = g_ActivePadState;
    MichPadDriverState *pad = pad_raw;

    if (self->hold_timer == 0) {
        if ((g_RenderConst_002 & (pad->buttons_trigger | pad->stick_trigger)) == 0U) {
            return 1;
        }
        return 0;
    }

    self->hold_timer--;
    return (self->hold_timer == 0) ? 2 : 0;
}

s32 Math_ProcessStep_010(s32 val_a, s32 val_b, s32 val_c, s32 val_d) {
    MichPlayTimeWidget *self = math_unpack_obj(val_a);
    MichSpriteQuadObj *sprites;
    s32 load_id;
    s32 entry_idx = 0;
    s32 i;

    AmbientGlobals_SetRgb(0, 0, 0);
    self->state_04 = 0;
    self->choice = 0;
    self->hold_timer = self->choice;
    self->host_obj = val_d;

    if (Audio_GetOrSetField_002(0x4A) == 0) {
        scePrintf("SE\x83\x8d\x81[\x83h\x8e\xb8\x94s\n");
    }

    if (Audio_UpdateHelper_002(0x4A) == 0) {
        do {
            Core_ProcessStep_088(math_unpack_obj(val_b), 0, 0, 0);
        } while (Audio_UpdateHelper_002(0x4A) == 0);
    }

    for (i = 0; i < 2; i++) {
        ViewportRect_InitDefault(&self->rects[i]);
    }

    self->archive = 0;
    do {
        load_id = Core_ProcessStep_063(math_unpack_obj(val_c), 1, self, 0);
    } while (load_id < 0);

    while (Core_UpdateHelper_016(load_id) == 0) {
    }

    self->sprite_array = 0;
    self->sprite_array = Boot_ProcessStep_007(0x9860);
    sprites = math_unpack_obj(self->sprite_array);

    for (i = 0; i < 23; i++) {
        f32 x = 0.0f;
        f32 y = 0.0f;
        f32 w = 2.0f;
        f32 h = 2.0f;

        switch (i) {
            case 0:
                entry_idx = 0;
                w = 512.0f;
                h = 256.0f;
                break;
            case 1:
                entry_idx = 1;
                x = 512.0f;
                w = 128.0f;
                h = 256.0f;
                break;
            case 2:
                entry_idx = 2;
                y = 256.0f;
                w = 512.0f;
                h = 128.0f;
                break;
            case 3:
                entry_idx = 3;
                x = 512.0f;
                y = 256.0f;
                w = 128.0f;
                h = 128.0f;
                break;
            case 4:
                entry_idx = 4;
                y = 384.0f;
                w = 512.0f;
                h = 64.0f;
                break;
            case 5:
                entry_idx = 5;
                x = 512.0f;
                y = 384.0f;
                w = 128.0f;
                h = 64.0f;
                break;
            case 6:
                entry_idx = 6;
                x = 192.0f;
                y = -28.0f;
                w = 256.0f;
                h = 256.0f;
                break;
            case 7:
                entry_idx = 7;
                x = 188.0f;
                y = 201.0f;
                w = 256.0f;
                h = 256.0f;
                break;
            case 8:
            case 10:
                entry_idx = 8;
                w = 512.0f;
                h = 128.0f;
                break;
            case 9:
            case 11:
                entry_idx = 9;
                w = 128.0f;
                h = 128.0f;
                break;
            case 12:
                entry_idx = 10;
                y = 203.0f;
                w = 512.0f;
                h = 16.0f;
                break;
            case 13:
                entry_idx = 11;
                x = 512.0f;
                y = 203.0f;
                w = 128.0f;
                h = 16.0f;
                break;
            case 14:
                entry_idx = 12;
                y = 219.0f;
                w = 512.0f;
                h = 16.0f;
                break;
            case 15:
                entry_idx = 13;
                x = 512.0f;
                y = 219.0f;
                w = 128.0f;
                h = 16.0f;
                break;
            case 16:
                entry_idx = 14;
                y = 235.0f;
                w = 512.0f;
                h = 16.0f;
                break;
            case 17:
                entry_idx = 15;
                x = 512.0f;
                y = 235.0f;
                w = 128.0f;
                h = 16.0f;
                break;
            case 18:
                entry_idx = 16;
                y = 203.0f;
                w = 512.0f;
                h = 16.0f;
                break;
            case 19:
                entry_idx = 17;
                x = 512.0f;
                y = 203.0f;
                w = 128.0f;
                h = 16.0f;
                break;
            case 20:
                entry_idx = 18;
                y = 235.0f;
                w = 512.0f;
                h = 16.0f;
                break;
            case 21:
                entry_idx = 19;
                x = 512.0f;
                y = 235.0f;
                w = 128.0f;
                h = 16.0f;
                break;
            default:
                break;
        }

        init_playtime_sprite_from_archive(&sprites[i], self->archive, entry_idx, 0, x, y, w, h);

        if (i == 6) {
            /* Note: Math_ProcessStep_031 takes extra EABI64 args ($t0=1,$t1=0x80,$t2=4,$t3=0). */
            Math_ProcessStep_031(&sprites[i], 2, 0, 1);
            Math_ProcessStep_022(&sprites[i]);
            Math_ProcessStep_025(math_pack_obj(&sprites[i]), 1, 0.0f);
        } else {
            if (i == 7) {
                Math_ProcessStep_029(&sprites[i], 0);
            }
            Math_ProcessStep_025(math_pack_obj(&sprites[i]), 1, 0.0f);
        }
    }

    return 0;
}

s32 Math_CdvdStreamOp_001(s32 val_a) {
    MichPlayTimeWidget *self = math_unpack_obj(val_a);
    void *pad_raw = g_ActivePadState;
    MichPadDriverState *pad = pad_raw;
    u16 trig = pad->buttons_trigger | pad->stick_trigger;

    if ((g_RenderConst_001 & trig) != 0U) {
        u8 cd_clock[8];

        play_ui_sfx(&self->rects[0], 0x4A, 1);
        memset(cd_clock, 0, sizeof(cd_clock));
        if (SCE__sceCdReadClock(cd_clock) != 0) {
            MichPlayTimeHostObj *host = math_unpack_obj(self->host_obj);
            s32 second = (s32)cd_clock[1];
            s32 minute = (s32)cd_clock[2];
            s32 hour = (s32)cd_clock[3];

            host->play_time_ms = (hour * 3600000) + (minute * 60000) + (second * 1000);
        }

        while (self->choice != 0 && self->choice != 1) {
            scePrintf("\x83G\x83\x89\x81[\x81" "FSetPlayTime\x81@noCCharSlct::Main\n");
        }

        return (self->choice == 0) ? 1 : 2;
    }

    if ((trig & 0x5000U) != 0U) {
        play_ui_sfx(&self->rects[0], 0x4A, 0);
        self->choice = (self->choice == 0) ? 1 : 0;
    }

    return 0;
}

s32 Math_ProcessStep_011(void *obj_a) {
    MichMathSession *self = obj_a;
    void *pool_raw = g_ActorEventPool;
    MichTintChannel *tint = pool_raw;

    switch (self->state) {
        case 0:
            self->exit_status = 0;
            self->number_pad_widget = Boot_ProcessStep_007(0xF0);
            Math_ProcessStep_005(self->number_pad_widget,
                                 math_pack_obj(self->config_data),
                                 self->option_flags_ptr,
                                 math_pack_obj(self->extra_data));
            Audio_UpdateHelper_019(g_ActorEventPool, 0x80, 0, 0x1E);
            self->state = 0x0A;
            return 1;

        case 0x0A:
            if (Field_GetOrSetField_002(g_ActorEventPool) == 0) {
                s32 step_result = Math_ProcessStep_006(math_unpack_obj(self->number_pad_widget));
                if (step_result == 2) {
                    self->exit_status = 1;
                } else if (step_result != 0) {
                    Math_ProcessStep_004(math_unpack_obj(self->number_pad_widget));
                    return 1;
                }
                TintChannel_SetRgb(tint, 0, 0, 0);
                Audio_UpdateHelper_019(g_ActorEventPool, 0, 0x80, 0x0A);
                self->state = 0x0B;
                Math_ProcessStep_004(math_unpack_obj(self->number_pad_widget));
            } else {
                Math_ProcessStep_004(math_unpack_obj(self->number_pad_widget));
            }
            return 1;

        case 0x0B:
            if (Field_GetOrSetField_002(g_ActorEventPool) != 0) {
                Math_ProcessStep_004(math_unpack_obj(self->number_pad_widget));
                return 1;
            }
            Audio_UpdateHelper_019(g_ActorEventPool, 0, 0, 0);
            Math_UpdateHelper_002(math_unpack_obj(self->number_pad_widget));
            Boot_ProcessStep_009(self->number_pad_widget);
            self->number_pad_widget = 0;
            self->state = 0;
            return 0;

        case 0x14:
            if (Field_GetOrSetField_002(g_ActorEventPool) == 0) {
                self->state = 0x14;
            } else {
                Math_ProcessStep_004(math_unpack_obj(self->number_pad_widget));
            }
            return 1;

        default:
            return 1;
    }
}

s32 Math_ProcessStep_012(void *obj_a) {
    MichMathSession *self = obj_a;
    void *pool_raw = g_ActorEventPool;
    MichTintChannel *tint = pool_raw;

    switch (self->state) {
        case 0:
            self->exit_status = 0;
            self->render_menu_widget = Boot_ProcessStep_007(0xB0);
            Render_ProcessStep_005(self->render_menu_widget,
                                   math_pack_obj(self->config_data),
                                   self->option_flags_ptr);
            Audio_UpdateHelper_019(g_ActorEventPool, 0x80, 0, 0x1E);
            self->state = 0x0A;
            return 1;

        case 0x0A:
            if (Field_GetOrSetField_002(g_ActorEventPool) == 0) {
                s32 step_result = Render_ProcessStep_006(math_unpack_obj(self->render_menu_widget));
                if (step_result == 2) {
                    self->exit_status = 1;
                } else if (step_result != 0) {
                    Render_ProcessStep_004(math_unpack_obj(self->render_menu_widget));
                    return 1;
                }
                TintChannel_SetRgb(tint, 0, 0, 0);
                Audio_UpdateHelper_019(g_ActorEventPool, 0, 0x80, 0x0A);
                self->state = 0x0B;
                Render_ProcessStep_004(math_unpack_obj(self->render_menu_widget));
            } else {
                Render_ProcessStep_004(math_unpack_obj(self->render_menu_widget));
            }
            return 1;

        case 0x0B:
            if (Field_GetOrSetField_002(g_ActorEventPool) != 0) {
                Render_ProcessStep_004(math_unpack_obj(self->render_menu_widget));
                return 1;
            }
            Audio_UpdateHelper_019(g_ActorEventPool, 0, 0, 0);
            Render_UpdateHelper_002(math_unpack_obj(self->render_menu_widget));
            Boot_ProcessStep_009(self->render_menu_widget);
            self->render_menu_widget = 0;
            self->state = 0;
            return 0;

        case 0x14:
            if (Field_GetOrSetField_002(g_ActorEventPool) == 0) {
                self->state = 0x14;
            } else {
                Render_ProcessStep_004(math_unpack_obj(self->render_menu_widget));
            }
            return 1;

        default:
            return 1;
    }
}

s32 Math_ProcessStep_013(void *obj_a) {
    MichMathSession *self = obj_a;
    void *pool_raw = g_ActorEventPool;
    MichTintChannel *tint = pool_raw;

    switch (self->state) {
        case 0:
            self->exit_status = 0;
            self->select_widget10 = Boot_ProcessStep_007(0xB0);
            Math_ProcessStep_008(self->select_widget10,
                                 self->render_param,
                                 math_pack_obj(self->config_data),
                                 self->option_flags_ptr);
            Audio_UpdateHelper_019(g_ActorEventPool, 0x80, 0, 0x1E);
            self->state = 0x0A;
            return 1;

        case 0x0A:
            if (Field_GetOrSetField_002(g_ActorEventPool) == 0) {
                s32 step_result = Math_ProcessStep_009(math_unpack_obj(self->select_widget10));
                if (step_result == 2) {
                    self->exit_status = 1;
                } else if (step_result != 0) {
                    Math_ProcessStep_007(self->select_widget10);
                    return 1;
                }
                TintChannel_SetRgb(tint, 0, 0, 0);
                Audio_UpdateHelper_019(g_ActorEventPool, 0, 0x80, 0x0A);
                self->state = 0x0B;
                Math_ProcessStep_007(self->select_widget10);
            } else {
                Math_ProcessStep_007(self->select_widget10);
            }
            return 1;

        case 0x0B:
            if (Field_GetOrSetField_002(g_ActorEventPool) != 0) {
                Math_ProcessStep_007(self->select_widget10);
                return 1;
            }
            Audio_UpdateHelper_019(g_ActorEventPool, 0, 0, 0);
            Math_UpdateHelper_004(math_unpack_obj(self->select_widget10));
            Boot_ProcessStep_009(self->select_widget10);
            self->select_widget10 = 0;
            self->state = 0;
            return 0;

        case 0x14:
            if (Field_GetOrSetField_002(g_ActorEventPool) == 0) {
                self->state = 0x14;
            } else {
                Math_ProcessStep_007(self->select_widget10);
            }
            return 1;

        default:
            return 1;
    }
}
