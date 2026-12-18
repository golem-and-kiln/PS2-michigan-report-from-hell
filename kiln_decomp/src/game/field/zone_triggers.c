/* Minimap radar UI, field sub-mode dispatchers, Euler extraction, and runner bootstrap. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#include "sdk/ee_sdk.h"
#pragma clang diagnostic pop
#include "game_protos.h"
#include "field/zone_triggers.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

static void *zone_triggers_unpack_ptr(s32 addr) {
    u64 raw = (u32)addr;
    void *ptr = NULL;
    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static s32 zone_triggers_pack_ptr(void *ptr) {
    u64 raw = 0;
    memcpy(&raw, &ptr, sizeof(ptr));
    return (s32)(u32)raw;
}

static s32 zone_triggers_pack_fn(s32 (*fn)(s32)) {
    u64 raw = 0;
    memcpy(&raw, &fn, sizeof(fn));
    return (s32)(u32)raw;
}

s32 Field_ProcessStep_014(void *obj_a) {
    MichMinimapCtrl *map = obj_a;
    MichMinimapUiSlot *ui_slots = zone_triggers_unpack_ptr(map->ui_slots_addr);
    MichMinimapFlagState *flag_state = zone_triggers_unpack_ptr(map->flag_state_addr);
    s32 i;

    /* Note: Math_GetOrSetField_001 omits $f14 (-770.0f) in game_protos.h. */
    Math_GetOrSetField_001(&ui_slots[6],
                           2.0f * map->player_map_x - 640.0f,
                           2.0f * map->player_map_y - 448.0f);
    Math_ProcessStep_025(zone_triggers_pack_ptr(&ui_slots[6]), 0, 0.0f);
    Math_ProcessStep_021(&ui_slots[6], 0);

    /* Note: Math_ProcessStep_019 omits $f13 (pos_y) in game_protos.h. */
    switch (map->map_stage_id) {
        case 1:
            if (flag_state->room_flags[0] != 0) {
                Math_ProcessStep_019(&ui_slots[7], 313.0f);
            }
            if (flag_state->room_flags[1] != 0) {
                Math_ProcessStep_019(&ui_slots[8], 193.0f);
            }
            break;
        case 2:
            if (flag_state->room_flags[2] != 0 || flag_state->room_flags[3] != 0) {
                Math_ProcessStep_019(&ui_slots[7], 383.0f);
            }
            if (flag_state->room_flags[4] != 0) {
                Math_ProcessStep_019(&ui_slots[8], 198.0f);
            }
            if (flag_state->room_flags[5] != 0) {
                Math_ProcessStep_019(&ui_slots[9], 308.0f);
            }
            if (flag_state->room_flags[6] != 0) {
                Math_ProcessStep_019(&ui_slots[10], 203.0f);
            }
            if (flag_state->room_flags[7] != 0) {
                Math_ProcessStep_019(&ui_slots[11], 403.0f);
            }
            if (flag_state->room_flags[8] != 0) {
                Math_ProcessStep_019(&ui_slots[12], 373.0f);
            }
            break;
        case 3:
            if (flag_state->room_flags[9] != 0) {
                Math_ProcessStep_019(&ui_slots[7], 333.0f);
            }
            if (flag_state->room_flags[10] != 0) {
                Math_ProcessStep_019(&ui_slots[8], 238.0f);
            }
            if (flag_state->room_flags[11] != 0) {
                Math_ProcessStep_019(&ui_slots[9], 278.0f);
            }
            if (flag_state->room_flags[12] != 0) {
                Math_ProcessStep_019(&ui_slots[10], 188.0f);
            }
            if (flag_state->room_flags[13] != 0) {
                Math_ProcessStep_019(&ui_slots[11], 288.0f);
            }
            break;
        case 4:
            if (flag_state->room_flags[14] != 0) {
                Math_ProcessStep_019(&ui_slots[7], 308.0f);
            }
            if (flag_state->room_flags[15] != 0) {
                Math_ProcessStep_019(&ui_slots[8], 308.0f);
            }
            if (flag_state->room_flags[16] != 0) {
                Math_ProcessStep_019(&ui_slots[9], 368.0f);
            }
            if (flag_state->room_flags[17] != 0) {
                Math_ProcessStep_019(&ui_slots[10], 188.0f);
            }
            if (flag_state->room_flags[18] != 0) {
                Math_ProcessStep_019(&ui_slots[11], 203.0f);
            }
            break;
        case 5:
            if (flag_state->room_flags[19] != 0) {
                Math_ProcessStep_019(&ui_slots[7], 18.0f);
            }
            if (flag_state->room_flags[20] != 0) {
                Math_ProcessStep_019(&ui_slots[8], 68.0f);
            }
            if (flag_state->room_flags[21] != 0) {
                Math_ProcessStep_019(&ui_slots[9], 118.0f);
            }
            if (flag_state->room_flags[22] != 0) {
                Math_ProcessStep_019(&ui_slots[10], 168.0f);
            }
            if (flag_state->room_flags[23] != 0) {
                Math_ProcessStep_019(&ui_slots[11], 218.0f);
            }
            if (flag_state->room_flags[24] != 0) {
                Math_ProcessStep_019(&ui_slots[12], 268.0f);
            }
            break;
        case 7:
            if (flag_state->room_flags[25] != 0) {
                Math_ProcessStep_019(&ui_slots[9], 18.0f);
            }
            if (flag_state->room_flags[26] != 0) {
                Math_ProcessStep_019(&ui_slots[7], 68.0f);
            }
            break;
        default:
            break;
    }

    for (i = 0; i < 6; i++) {
        Math_ProcessStep_018(&ui_slots[i], 0);
    }
    return 0;
}

s32 Field_ProcessStep_015(s32 val_a, s32 val_b, s32 val_c) {
    MichMinimapCtrl *map = zone_triggers_unpack_ptr(val_a);
    void *archive_path = zone_triggers_unpack_ptr(val_b);
    MichMinimapFlagState *flag_state = zone_triggers_unpack_ptr(val_c);
    s32 archive_idx;
    s32 handle;
    MichMinimapUiSlot *ui_slots;
    f32 yaw;
    s32 i;

    AmbientGlobals_SetRgb(0, 0, 0);
    for (i = 0; i < 2; i++) {
        ViewportRect_InitDefault(&map->sound_rects[i]);
    }

    map->flag_state_addr = val_c;
    map->frame_counter = 0;
    map->map_stage_id = flag_state->stage_id;

    switch (map->map_stage_id) {
        case 1:
            map->player_map_x = (f32)(0.011825 * (f64)flag_state->world_x + 449.0);
            map->player_map_y = (f32)(0.011825 * (f64)flag_state->world_z + 221.0);
            break;
        case 2:
            map->player_map_x = (f32)(0.0071125 * (f64)flag_state->world_x + 294.0);
            map->player_map_y = (f32)(0.0071125 * (f64)flag_state->world_z + 250.0);
            break;
        case 3:
            map->player_map_x = (f32)(0.00457692 * (f64)flag_state->world_x + 305.0);
            map->player_map_y = (f32)(0.00457692 * (f64)flag_state->world_z + 222.0);
            break;
        case 4:
            map->player_map_x = (f32)(0.0031526 * (f64)flag_state->world_x + 329.0);
            map->player_map_y = (f32)(0.0031526 * (f64)flag_state->world_z + 348.0);
            break;
        case 5:
            map->player_map_x = (f32)(0.00378125 * (f64)flag_state->world_x + 228.0);
            map->player_map_y = (f32)(0.00378125 * (f64)flag_state->world_z + 46.0);
            break;
        case 6:
            map->player_map_x = (f32)(0.00173333 * (f64)flag_state->world_x + 530.0);
            map->player_map_y = (f32)(0.00173333 * (f64)flag_state->world_z + 311.0);
            break;
        case 7:
            map->player_map_x = (f32)(0.0066125 * (f64)flag_state->world_x + 254.0);
            map->player_map_y = (f32)(0.0066125 * (f64)flag_state->world_z + 219.0);
            break;
        default:
            map->player_map_x = 288.0f;
            map->player_map_y = 192.0f;
            break;
    }

    map->player_yaw_deg = flag_state->yaw_deg;
    map->archive = NULL;

    if (map->map_stage_id >= 1 && map->map_stage_id <= 7) {
        archive_idx = map->map_stage_id + 6;
    } else {
        printf("Multi-texture stage ID out of range\n");
        archive_idx = (rand() % 7) + 7;
    }

    do {
        handle = Core_ProcessStep_063(archive_path, archive_idx, map, 0);
    } while (handle < 0);

    while (Core_UpdateHelper_016(handle) == 0) {
    }

    map->ui_slots_addr = Boot_ProcessStep_007(0x9860);
    ui_slots = zone_triggers_unpack_ptr(map->ui_slots_addr);

    for (i = 0; i < 23; i++) {
        f32 pos_x = 0.0f;
        f32 pos_y = 0.0f;
        f32 width = 0.0f;
        f32 height = 0.0f;
        s32 entry_idx = 7;

        switch (i) {
            case 0:
                width = 512.0f;
                height = 256.0f;
                break;
            case 1:
                pos_x = 512.0f;
                width = 128.0f;
                height = 256.0f;
                break;
            case 2:
                pos_y = 256.0f;
                width = 512.0f;
                height = 128.0f;
                break;
            case 3:
                pos_x = 512.0f;
                pos_y = 256.0f;
                width = 128.0f;
                height = 128.0f;
                break;
            case 4:
                pos_y = 384.0f;
                width = 512.0f;
                height = 64.0f;
                break;
            case 5:
                pos_x = 512.0f;
                pos_y = 384.0f;
                width = 128.0f;
                height = 64.0f;
                break;
            case 6:
                width = 64.0f;
                height = 64.0f;
                break;
            default:
                width = 64.0f;
                height = 64.0f;
                break;
        }

        if (i == 7) {
            Math_ProcessStep_026(&ui_slots[i], 0, width, height);
        } else {
            Math_ProcessStep_026(&ui_slots[i], 1, width, height);
        }

        if (i < 7) {
            entry_idx = i;
        }
        ui_slots[i].entry_offset = Archive_GetEntryOffset(map->archive, entry_idx);
        ui_slots[i].entry_handle = Core_UpdateHelper_032(zone_triggers_unpack_ptr((s32)ui_slots[i].entry_offset));
        Math_ProcessStep_027(zone_triggers_pack_ptr(&ui_slots[i]));
        Math_ProcessStep_025(zone_triggers_pack_ptr(&ui_slots[i]), 1, 0.0f);
        (void)pos_x;
        (void)pos_y;
    }

    yaw = map->player_yaw_deg;
    if (-180.0f <= yaw && yaw <= -90.0f) {
        map->player_yaw_deg = yaw - 2.0f * (90.0f + yaw);
    } else if (-90.0f <= yaw && yaw <= 0.0f) {
        map->player_yaw_deg = yaw - 2.0f * (90.0f + yaw);
    } else if (0.0f <= yaw && yaw <= 90.0f) {
        map->player_yaw_deg = yaw + 2.0f * (90.0f - yaw);
    } else if (90.0f <= yaw && yaw <= 180.0f) {
        map->player_yaw_deg = yaw - 2.0f * (yaw - 90.0f);
    }

    /* Note: Math_ProcessStep_032 omits $f12 (player_yaw_deg) and $f13 (0.0f) in game_protos.h. */
    Math_ProcessStep_032(&ui_slots[6], 0x80, 0);
    return 0;
}

s32 Field_ProcessStep_016(void *obj_a) {
    MichFieldOverlayCtrl *ctrl = obj_a;

    switch (ctrl->mode) {
        case 0:
            ctrl->cdvd_ctx_addr = Boot_ProcessStep_007(0x40);
            Math_ProcessStep_010(ctrl->cdvd_ctx_addr, ctrl->archive_handle,
                                 zone_triggers_pack_ptr(ctrl->work_04),
                                 zone_triggers_pack_ptr(&ctrl->result_414));
            Audio_UpdateHelper_019(g_ActorEventPool, 0x80, 0, 0x1E);
            ctrl->mode = 10;
            return 0;

        case 10:
            if (Field_GetOrSetField_002(g_ActorEventPool) == 0) {
                s32 status = Math_CdvdStreamOp_001(ctrl->cdvd_ctx_addr);
                if (status == 1 || status == 2) {
                    ctrl->result_414 = (u8)status;
                    ctrl->mode = 11;
                    Audio_UpdateHelper_019(g_ActorEventPool, 0, 0x80, 0x1E);
                }
            }
            Field_ProcessStep_001(ctrl->cdvd_ctx_addr);
            return 0;

        case 11:
            if (Field_GetOrSetField_002(g_ActorEventPool) != 0) {
                Field_ProcessStep_001(ctrl->cdvd_ctx_addr);
                return 0;
            }
            ctrl->mode = 20;
            /* fall through */

        case 20:
            Field_ProcessStep_002(ctrl->cdvd_ctx_addr);
            Boot_ProcessStep_009(ctrl->cdvd_ctx_addr);
            ctrl->cdvd_ctx_addr = 0;
            ctrl->mode = 0;
            return 1;

        default:
            return 0;
    }
}

s32 Field_ProcessStep_017(void *obj_a) {
    MichFieldOverlayCtrl *ctrl = obj_a;
    void *tint_raw = g_ActorEventPool;
    MichTintChannel *tint = tint_raw;

    switch (ctrl->mode) {
        case 0:
            AmbientGlobals_SetRgb(0, 0, 0);
            TintChannel_SetRgb(tint, 0, 0, 0);
            Audio_UpdateHelper_019(g_ActorEventPool, 0, 0x80, 0);
            ctrl->mode = 1;
            return 1;

        case 1:
            ctrl->prompt_panel_addr = Boot_ProcessStep_007(0x430);
            Field_GetOrSetField_001(zone_triggers_unpack_ptr(ctrl->prompt_panel_addr));
            ctrl->mode = 2;
            return 1;

        case 2:
            if (Field_ProcessStep_003(zone_triggers_unpack_ptr(ctrl->prompt_panel_addr)) != 0) {
                Audio_UpdateHelper_019(g_ActorEventPool, 0x80, 0, 0x1E);
                ctrl->mode = 10;
            }
            return 1;

        case 10:
            if (Field_ProcessStep_004(ctrl->prompt_panel_addr) == 0) {
                ctrl->mode = 11;
                TintChannel_SetRgb(tint, 0, 0, 0);
                Audio_UpdateHelper_019(g_ActorEventPool, 0, 0x80, 0x1E);
                Menu_UpdateHelper_025();
            }
            Field_ProcessStep_005(ctrl->prompt_panel_addr);
            return 1;

        case 11:
            if (Field_GetOrSetField_002(g_ActorEventPool) == 0) {
                ctrl->mode = 20;
            } else {
                Field_ProcessStep_005(ctrl->prompt_panel_addr);
            }
            return 1;

        case 20:
            AmbientGlobals_SetRgb(0, 0, 0);
            ctrl->sub_result_195f8 = Field_GetOrSetField_009(zone_triggers_unpack_ptr(ctrl->prompt_panel_addr));
            ctrl->mode = 21;
            return 1;

        case 21:
            if (Field_UpdateHelper_001(ctrl->prompt_panel_addr) != 0) {
                ctrl->mode = 0;
                Field_UpdateHelper_002(ctrl->prompt_panel_addr);
                Boot_ProcessStep_009(ctrl->prompt_panel_addr);
                ctrl->prompt_panel_addr = 0;
                return 0;
            }
            return 1;

        default:
            return 1;
    }
}

s32 Field_GetOrSetField_009(void *obj_a) {
    MichFieldPromptResult *prompt = obj_a;
    return prompt->cursor_choice;
}

s32 Field_ProcessStep_018(void *obj_a) {
    MichFieldOverlayCtrl *ctrl = obj_a;
    void *tint_raw = g_ActorEventPool;
    MichTintChannel *tint = tint_raw;

    switch (ctrl->mode) {
        case 0: {
            MichFieldStageContext *stage_ctx = zone_triggers_unpack_ptr(ctrl->stage_ctx_addr);
            s32 *max_hp_ptr = zone_triggers_unpack_ptr(stage_ctx->max_hp_ptr_addr);
            Field_ProcessStep_009(zone_triggers_pack_ptr(ctrl->inv_menu),
                                  zone_triggers_pack_ptr(ctrl->work_04),
                                  *max_hp_ptr,
                                  ctrl->cur_hp,
                                  ctrl->inv_result_195fc,
                                  ctrl->pos_x,
                                  ctrl->pos_y,
                                  ctrl->target_x,
                                  ctrl->target_y);
            ctrl->mode = 10;
            return 1;
        }

        case 10:
            if (Field_ProcessStep_012() == 0) {
                TintChannel_SetRgb(tint, 0, 0, 0);
                Audio_UpdateHelper_019(g_ActorEventPool, 0, 0x80, 10);
                ctrl->mode = 11;
            }
            Field_ProcessStep_007(ctrl->inv_menu);
            return 1;

        case 11:
            if (Field_GetOrSetField_002(g_ActorEventPool) != 0) {
                Field_ProcessStep_007(ctrl->inv_menu);
            } else {
                Audio_UpdateHelper_019(g_ActorEventPool, 0, 0, 0);
                ctrl->mode = 20;
            }
            return 1;

        case 20:
            if (Field_GetOrSetField_002(g_ActorEventPool) == 0) {
                Audio_UpdateHelper_019(g_ActorEventPool, 0, 0, 0);
                ctrl->cur_hp = Field_GetOrSetField_008(ctrl->inv_menu);
                Field_GetOrSetField_010(ctrl);
                ctrl->inv_result_195fc = Field_GetOrSetField_006(ctrl->inv_menu);
                Field_ProcessStep_006(zone_triggers_pack_ptr(ctrl->inv_menu));
                ctrl->mode = 0;
                return 0;
            }
            return 1;

        default:
            return 1;
    }
}

s32 Field_ProcessStep_019(void *obj_a) {
    MichFieldOverlayCtrl *ctrl = obj_a;
    void *tint_raw = g_ActorEventPool;
    MichTintChannel *tint = tint_raw;

    switch (ctrl->mode) {
        case 0:
            ctrl->minimap_ctrl_addr = Boot_ProcessStep_007(0x48);
            Field_ProcessStep_015(ctrl->minimap_ctrl_addr,
                                  zone_triggers_pack_ptr(ctrl->work_04),
                                  zone_triggers_pack_ptr(&ctrl->result_414));
            ctrl->mode = 10;
            return 1;

        case 10:
            if (Input_ProcessStep_001(ctrl->minimap_ctrl_addr) == 0) {
                TintChannel_SetRgb(tint, 0, 0, 0);
                Audio_UpdateHelper_019(g_ActorEventPool, 0, 0x80, 10);
                ctrl->mode = 11;
            }
            Field_ProcessStep_014(zone_triggers_unpack_ptr(ctrl->minimap_ctrl_addr));
            return 1;

        case 11:
            if (Field_GetOrSetField_002(g_ActorEventPool) != 0) {
                Field_ProcessStep_014(zone_triggers_unpack_ptr(ctrl->minimap_ctrl_addr));
            } else {
                Audio_UpdateHelper_019(g_ActorEventPool, 0, 0, 0);
                ctrl->mode = 20;
            }
            return 1;

        case 20:
            if (Field_GetOrSetField_002(g_ActorEventPool) == 0) {
                Audio_UpdateHelper_019(g_ActorEventPool, 0, 0, 0);
                Input_UpdateHelper_001(zone_triggers_unpack_ptr(ctrl->minimap_ctrl_addr));
                Boot_ProcessStep_009(ctrl->minimap_ctrl_addr);
                ctrl->minimap_ctrl_addr = 0;
                ctrl->mode = 0;
                return 0;
            }
            return 1;

        default:
            return 1;
    }
}

s32 Field_ProcessStep_020(void *obj_a) {
    MichFieldOverlayCtrl *ctrl = obj_a;
    void *tint_raw = g_ActorEventPool;
    MichTintChannel *tint = tint_raw;

    switch (ctrl->mode) {
        case 0:
            ctrl->movie_ctx_addr = Boot_ProcessStep_007(0x600);
            Math_ProcessStep_033(ctrl->movie_ctx_addr, ctrl->archive_handle,
                                 zone_triggers_pack_ptr(ctrl->work_04));
            Audio_UpdateHelper_019(g_ActorEventPool, 0x80, 0, 0x1E);
            ctrl->mode = 10;
            return 0;

        case 10:
            if (Field_GetOrSetField_002(g_ActorEventPool) == 0) {
                ctrl->movie_result_19628 = Math_ProcessStep_034(zone_triggers_unpack_ptr(ctrl->movie_ctx_addr));
                if (ctrl->movie_result_19628 != 0) {
                    TintChannel_SetRgb(tint, 0, 0, 0);
                    Audio_UpdateHelper_019(g_ActorEventPool, 0, 0x80, 10);
                    ctrl->mode = 11;
                }
            }
            Movie_ProcessStep_001(zone_triggers_unpack_ptr(ctrl->movie_ctx_addr));
            return 0;

        case 11:
            if (Field_GetOrSetField_002(g_ActorEventPool) != 0) {
                Movie_ProcessStep_001(zone_triggers_unpack_ptr(ctrl->movie_ctx_addr));
                return 0;
            }
            ctrl->mode = 20;
            /* fall through */

        case 20:
            Movie_ProcessStep_002(ctrl->movie_ctx_addr);
            Boot_ProcessStep_009(ctrl->movie_ctx_addr);
            ctrl->movie_ctx_addr = 0;
            ctrl->mode = 0;
            return ctrl->movie_result_19628;

        default:
            return 0;
    }
}

s32 Field_GetOrSetField_010(void *obj_a) {
    MichFieldOverlayCtrl *ctrl = obj_a;
    /* Note: binary passes ($a0 = stage_ctx, $a1 = ctrl->cur_hp); game_protos.h takes 1 arg. */
    return Audio_ProcessStep_054(zone_triggers_unpack_ptr(ctrl->stage_ctx_addr));
}

s32 Field_ProcessStep_021(void *obj_a) {
    MichFieldOverlayCtrl *ctrl = obj_a;

    switch (ctrl->mode) {
        case 0:
            ctrl->sub_result_195f8 = 0;
            ctrl->render_ctx_addr = Boot_ProcessStep_007(0xF0);
            Render_ProcessStep_001(ctrl->render_ctx_addr,
                                   zone_triggers_pack_ptr(ctrl->work_04),
                                   zone_triggers_pack_ptr(ctrl->block_19600));
            ctrl->mode = 10;
            return 1;

        case 10: {
            s32 poll = Render_ProcessStep_002(zone_triggers_unpack_ptr(ctrl->render_ctx_addr));
            if (poll == 0) {
                ctrl->sub_result_195f8 = 0;
                ctrl->mode = 11;
            } else if (poll == 2) {
                ctrl->sub_result_195f8 = 1;
                ctrl->mode = 11;
            } else {
                return 1;
            }
            Render_ProcessStep_003(zone_triggers_unpack_ptr(ctrl->render_ctx_addr));
            return 1;
        }

        case 11:
            Render_ProcessStep_003(zone_triggers_unpack_ptr(ctrl->render_ctx_addr));
            return 1;

        case 20:
            Render_UpdateHelper_001(zone_triggers_unpack_ptr(ctrl->render_ctx_addr));
            Boot_ProcessStep_009(ctrl->render_ctx_addr);
            ctrl->render_ctx_addr = 0;
            ctrl->mode = 0;
            return 0;

        default:
            return 1;
    }
}

s32 Field_ProcessStep_022(s32 val_a, void *obj_b) {
    MichTriggerEulerOut *out_angles = zone_triggers_unpack_ptr(val_a);
    MichTriggerMatrixIn *mat = obj_b;
    f32 pitch = asinf(mat->m12);

    out_angles->pitch = pitch;
    if (pitch < 1.5707964f && pitch > -1.5707964f) {
        out_angles->roll = atan2f(-mat->m10, mat->m11);
        out_angles->yaw = atan2f(-mat->m02, mat->m22);
    } else {
        out_angles->roll = -atan2f(-mat->m20, mat->m00);
        out_angles->yaw = 0.0f;
    }
    return 0;
}

void Field_GetOrSetField_011(void) {
    /* Tail-calls adjacent font-color setter entry at Core_ProcessStep_068 + 0x30 with (0xFF, 0xFF, 0xFF). */
    Core_ProcessStep_068(0xFF, 0xFF, 0xFF);
}

s32 Field_UpdateHelper_006(s32 val_a) {
    void *ctx = zone_triggers_unpack_ptr(val_a);
    void *state_raw = g_StageEntityState;

    while (1) {
        if (g_ActiveBufferPrimary == 3U) {
            Render_ProcessStep_104(zone_triggers_pack_ptr(state_raw));
        }
        Core_ProcessStep_088(ctx, 0, 0, 0);
    }
}

s32 Field_ProcessStep_023(s32 val_a, s32 val_b) {
    MichFieldRunner *runner = zone_triggers_unpack_ptr(val_a);
    void *hdr_raw = runner;
    MichFieldRunnerHeader *hdr = hdr_raw;
    void *ctx = zone_triggers_unpack_ptr(val_b);
    s32 i;

    Audio_ProcessStep_040(val_b);
    hdr->ctx_ptr = val_b;
    hdr->boot_ctx_04 = Boot_ProcessStep_010();
    hdr->step_state_08 = 0;
    hdr->sub_state_0c = 0;
    hdr->frame_count_10 = 0;
    hdr->result_code_14 = 0;
    hdr->is_active_18 = 0;

    for (i = 0; i < 26; i++) {
        runner->state_handlers_1c[i] = k_ZoneTriggerRunnerHandlers[i];
    }

    while (Audio_GetOrSetField_002(0x4E) == 0) {
        Core_ProcessStep_088(ctx, 0, 0, 0);
    }

    while (Audio_UpdateHelper_002(0x4E) != 0) {
        Core_ProcessStep_088(ctx, 0, 0, 0);
    }

    /* Core_UpdateHelper_039 is declared (void) in game_protos.h; forwards task entry to Core_ThreadSemaManage_005. */
    Core_ThreadSemaManage_005(zone_triggers_pack_fn(Field_UpdateHelper_006), 0, 5, 0, 0, 0, 0, 0);
    Field_ProcessStep_032(zone_triggers_pack_ptr(&runner->stage),
                          hdr->ctx_ptr,
                          zone_triggers_pack_ptr(runner->save_27dec));

    runner->field_27de0 = 0;
    runner->field_27de4 = 0;
    runner->field_27de8 = 0;
    return 0;
}
