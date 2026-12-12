/* Room glow marker state updates, door progress, and room transition helpers. */
#include <math.h>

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
#include "field/room_state.h"

static u8 room_lookup_marker_index(const FieldRoomManager *self, s32 use_alt) {
    void *tbl_raw = g_FieldTable_003;
    const u8 *tbl_bytes = tbl_raw;
    s32 offset;

    if (use_alt != 0) {
        offset = Menu_UpdateHelper_013(g_VtableBuffer_001);
    } else {
        offset = Actor_GetOrSetField_057(g_VtableBuffer_001);
    }
    return tbl_bytes[offset + (self->room_group_id * 0x1AE) + (self->current_area_id * 0x2B)];
}

static void room_clear_all_glow_flags(FieldRoomGlowSlot *glows, u32 state_val) {
    s32 i;

    for (i = 0; i < 4; i++) {
        glows[i].state_flags = state_val;
    }
}

static void room_update_guided_markers(FieldRoomManager *self, FieldRoomGlowSlot *glows) {
    void *vtable_raw = g_VtableBuffer_001;
    f32 pos_b[3];
    f32 pos_a[3];
    s32 idx;
    s32 i;

    if (NavGrid_GetCurrentAttribute(vtable_raw) != 0) {
        Vtable_DestroyOrDispatch_057(g_MenuBuffer_024, (s16)Field_GetOrSetField_024(g_MenuBuffer_024) - 1, pos_a);
        Vtable_DestroyOrDispatch_057(g_MenuBuffer_024, 0, pos_b);
    } else {
        Vtable_DestroyOrDispatch_057(g_MenuBuffer_024, (s16)Field_GetOrSetField_024(g_MenuBuffer_024) - 1, pos_b);
        Vtable_DestroyOrDispatch_057(g_MenuBuffer_024, 0, pos_a);
    }

    switch (g_FieldGpState_014) {
    case 0:
        idx = (s32)room_lookup_marker_index(self, 0);
        if (idx == 4) {
            room_clear_all_glow_flags(glows, 4U);
            g_FieldGpState_014 = 3U;
        } else {
            pos_a[1] += 1.0f;
            Field_GetOrSetField_025(&self->markers[idx], pos_a[0], pos_a[1], pos_a[2]);
            glows[idx].state_flags = 4U;
            g_FieldGpState_014 = 1U;
        }
        break;
    case 1:
        idx = (s32)room_lookup_marker_index(self, 0);
        if (idx == 4) {
            g_FieldGpState_014 = 2U;
        } else {
            pos_a[1] += 1.0f;
            Field_GetOrSetField_025(&self->markers[idx], pos_a[0], pos_a[1], pos_a[2]);
            if ((glows[idx].state_flags & 4U) != 0U) {
                idx = (s32)room_lookup_marker_index(self, 1);
                if (idx == 4) {
                    g_FieldGpState_014 = 3U;
                } else {
                    pos_a[1] += 1.0f;
                    glows[idx].state_flags = (glows[idx].state_flags | 3U) & ~4U;
                    glows[idx].alpha_step = 4;
                    Field_GetOrSetField_025(&self->markers[idx], pos_b[0], pos_b[1], pos_b[2]);
                    g_FieldGpState_014 = 3U;
                }
            } else if ((glows[idx].state_flags & 1U) == 0U) {
                g_FieldGpState_014 = 2U;
            }
        }
        break;
    case 2:
        idx = (s32)room_lookup_marker_index(self, 1);
        if (idx == 4) {
            g_FieldGpState_014 = 3U;
        } else {
            pos_a[1] += 1.0f;
            glows[idx].state_flags = (glows[idx].state_flags | 3U) & ~4U;
            glows[idx].alpha_step = 4;
            Field_GetOrSetField_025(&self->markers[idx], pos_b[0], pos_b[1], pos_b[2]);
            g_FieldGpState_014 = 3U;
        }
        break;
    case 3:
        idx = (s32)room_lookup_marker_index(self, 1);
        for (i = 0; i < 4; i++) {
            if (idx != i) {
                glows[i].state_flags = 4U;
            }
        }
        break;
    default:
        break;
    }
}

static void room_update_proximity_markers(FieldRoomManager *self, FieldRoomGlowSlot *glows) {
    f32 pos_b[3];
    f32 pos_a[3];
    f32 dx;
    f32 dy;
    f32 dz;
    f32 dist_a;
    f32 dist_b;
    s32 in_range;
    s32 idx;
    s32 i;
    void *sec_raw;

    idx = (s32)room_lookup_marker_index(self, 0);
    if (idx >= 4) {
        g_FieldGpState_014 = 0U;
        return;
    }

    Vtable_DestroyOrDispatch_057(g_MenuBuffer_024, (s16)Field_GetOrSetField_026(g_MenuBuffer_024), pos_a);
    Audio_GetOrSetField_044(field_room_unpack_ptr(self->slot_104c0), pos_b);
    pos_a[1] += 1.0f;
    Field_GetOrSetField_025(&self->markers[idx], pos_a[0], pos_a[1], pos_a[2]);

    dx = pos_b[0] - pos_a[0];
    dy = pos_b[1] - pos_a[1];
    dz = pos_b[2] - pos_a[2];
    dist_a = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
    in_range = (dist_a <= 300.0f) ? 0 : 1;

    Audio_GetOrSetField_044(field_room_unpack_ptr(self->slot_104c4), pos_b);
    dx = pos_b[0] - pos_a[0];
    dy = pos_b[1] - pos_a[1];
    dz = pos_b[2] - pos_a[2];
    dist_b = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
    if (in_range != 0 && !(dist_b <= 100.0f)) {
        in_range = 0;
    }

    sec_raw = field_room_unpack_ptr(self->slot_104c4);
    if (ScenarioProgress_IsPhaseActive(sec_raw) != 0) {
        in_range = 0;
    }

    if (in_range != 0 && Actor_UpdateHelper_035(field_room_pack_ptr(self->audio_bank_23ab0)) == 0) {
        if ((glows[idx].state_flags & 1U) == 0U) {
            glows[idx].state_flags = (glows[idx].state_flags | 3U) & ~4U;
            glows[idx].alpha_step = 4;
            for (i = 0; i < 4; i++) {
                if (i != idx) {
                    glows[i].state_flags = 4U;
                }
            }
        }
        g_FieldGpState_014 = 0U;
        return;
    }

    if ((glows[idx].state_flags & 2U) != 0U) {
        glows[idx].alpha_step = 4;
        glows[idx].state_flags &= ~2U;
    }
    g_FieldGpState_014 = 0U;
}

static void room_step_glow_slots(FieldRoomManager *self, FieldRoomGlowSlot *glows) {
    s32 i;
    s32 j;

    for (i = 0; i < 4; i++) {
        void *marker_raw = &self->markers[i];

        if ((glows[i].state_flags & 1U) != 0U) {
            glows[i].timer++;
            if (glows[i].alpha_step > 0) {
                if (glows[i].timer > 0) {
                    glows[i].timer = 0;
                    glows[i].alpha += glows[i].alpha_step;
                    if (glows[i].alpha >= 0x80) {
                        glows[i].alpha_step = -glows[i].alpha_step;
                    }
                }
            } else if (glows[i].timer > 0) {
                glows[i].timer = 0;
                glows[i].alpha += glows[i].alpha_step;
                if (glows[i].alpha <= 0) {
                    if ((glows[i].state_flags & 2U) != 0U) {
                        glows[i].alpha_step = -glows[i].alpha_step;
                    } else {
                        glows[i].state_flags = 4U;
                    }
                }
            }

            ModelHandle_SetActiveBit(marker_raw, 1U);
            Render_UpdateHelper_013(&self->markers[i], 1, 0);
            {
                FieldRoomAnimObj *anim_obj = field_room_unpack_ptr(glows[i].anim_obj_ptr);
                s32 scaled = glows[i].alpha * 128;
                u32 alpha_byte = (u32)((scaled < 0 ? (scaled + 0x7F) : scaled) >> 7) & 0xFFU;

                for (j = 0; j < 16; j++) {
                    anim_obj->color_words[j] = (anim_obj->color_words[j] & 0x00FFFFFFU) | (alpha_byte << 24);
                }
            }
        } else if ((glows[i].state_flags & 4U) != 0U) {
            ModelHandle_SetActiveBit(marker_raw, 0U);
            glows[i].state_flags &= ~4U;
            glows[i].alpha = 0;
            glows[i].timer = 0;
            glows[i].alpha_step = 0;
        }
    }
}

s32 Field_ProcessStep_036(s32 val_a) {
    FieldRoomManager *self = field_room_unpack_ptr(val_a);
    void *glow_raw = g_FieldBuffer_003;
    FieldRoomGlowSlot *glows = glow_raw;
    s32 i;
    s32 j;

    if (Field_ProcessStep_037(g_VtableBuffer_001) == 0) {
        return 0;
    }

    for (i = 0; i < 4; i++) {
        void *marker_raw = &self->markers[i];
        ModelHandle_SetActiveBit(marker_raw, 0U);
    }

    for (i = 0; i < 4; i++) {
        s32 cur_anim = Movie_GetOrSetField_006(
            Core_UpdateHelper_032(
                field_room_unpack_ptr(Render_UpdateHelper_015(&self->markers[i], 0))));
        if (glows[i].anim_obj_ptr != cur_anim) {
            s32 obj_addr = Core_UpdateHelper_032(
                field_room_unpack_ptr(Render_UpdateHelper_015(&self->markers[i], 0)));
            FieldRoomAnimObj *src_obj = field_room_unpack_ptr(obj_addr);

            glows[i].anim_obj_ptr = Movie_GetOrSetField_006(obj_addr);
            for (j = 0; j < 16; j++) {
                glows[i].palette_words[j] = src_obj->color_words[j];
            }
            Render_UpdateHelper_013(&self->markers[i], 0, 0x82);
            glows[i].timer = 0;
            glows[i].alpha = 0;
            glows[i].alpha_step = 0;
            glows[i].state_flags = 4U;
        }
    }

    if (Vtable_LeafAccessor_002(g_MenuBuffer_024) == 0 &&
        (Field_GetOrSetField_027(g_VtableBuffer_001) & 0xFF) != 0) {
        room_update_guided_markers(self, glows);
    } else {
        room_update_proximity_markers(self, glows);
    }

    room_step_glow_slots(self, glows);
    return 0;
}

s32 Field_GetOrSetField_024(void *obj_a) {
    const s16 *fields = obj_a;

    return (s32)fields[1];
}

s32 Field_GetOrSetField_025(void *obj_a, f32 scalar_a, f32 scalar_b, f32 scalar_c) {
    FieldRoomMarker *marker = obj_a;

    marker->pos_x = scalar_a;
    marker->pos_y = scalar_b;
    marker->pos_z = scalar_c;
    return 0;
}

s32 Field_GetOrSetField_026(void *obj_a) {
    const s16 *fields = obj_a;

    return (s32)fields[0];
}

s32 Field_GetOrSetField_027(void *obj_a) {
    FieldRoomUnitFlags *unit = obj_a;

    return (s32)((unit->bit_flags >> 2) & 1U);
}

s32 Field_ProcessStep_037(void *obj_a) {
    FieldRoomUnitFlags *unit = obj_a;

    return unit->ready_flag;
}

s32 Field_ProcessStep_038(void *obj_a) {
    FieldRoomDoorCtrl *door = obj_a;

    if (door->target_a != door->current_a) {
        door->current_a++;
        if (door->target_a < door->current_a) {
            door->current_a = door->target_a;
        }
    } else if (door->target_b != door->current_b) {
        door->current_b++;
        if (door->target_b < door->current_b) {
            door->current_b = door->target_b;
        }
    } else if (door->target_c != door->current_c) {
        door->current_c++;
        if (door->current_c != door->target_c) {
            door->current_c = door->target_c;
        }
    }

    return Field_UpdateHelper_007(
        field_room_pack_ptr(g_StageEntityState),
        door->current_a,
        door->current_b,
        door->current_c);
}

s32 Field_UpdateHelper_007(s32 val_a, s32 val_b, s32 val_c, s32 val_d) {
    FieldRoomEntityOverlay *ent = field_room_unpack_ptr(val_a);

    ent->cur_a = val_b;
    ent->cur_b = val_c;
    ent->cur_c = val_d;
    return 0;
}

s32 Field_GetOrSetField_028(void *obj_a, s32 val_b) {
    FieldRoomDoorCtrl *door = obj_a;

    door->active_byte = (s8)val_b;
    return 0;
}

s32 Field_GetOrSetField_029(void *obj_a, s32 val_b) {
    FieldRoomSubCtx *sub = obj_a;

    sub->pending_move = val_b;
    return 0;
}

s32 Field_UpdateHelper_008(s32 val_a, s32 val_b) {
    FieldRoomManager *self = field_room_unpack_ptr(val_a);

    return (self->phase_bitmask & (1U << (u32)(val_b - 6))) != 0U ? 1 : 0;
}

s32 Field_GetOrSetField_030(s32 val_a, s32 val_b) {
    FieldRoomManager *self = field_room_unpack_ptr(val_a);

    self->queued_move_id = val_b;
    return 0;
}

s32 Field_UpdateHelper_009(s32 val_a, s32 val_b, s32 val_c, s32 val_d) {
    FieldRoomEntityOverlay *ent = field_room_unpack_ptr(val_a);

    ent->start_a = val_b;
    ent->start_b = val_c;
    ent->start_c = val_d;
    return 0;
}

s32 Field_GetOrSetField_031(void *obj_a) {
    FieldRoomDoorCtrl *door = obj_a;

    return door->target_c;
}

s32 Field_GetOrSetField_032(void *obj_a) {
    FieldRoomDoorCtrl *door = obj_a;

    return door->target_b;
}

s32 Field_GetOrSetField_033(void *obj_a) {
    FieldRoomDoorCtrl *door = obj_a;

    return door->target_a;
}

s32 Field_UpdateHelper_010(s32 val_a, s32 val_b, s32 val_c, s32 val_d) {
    FieldRoomEntityOverlay *ent = field_room_unpack_ptr(val_a);

    ent->range_a = val_b;
    ent->range_b = val_c;
    ent->range_c = val_d;
    return 0;
}

s32 Field_ProcessStep_039(s32 val_a) {
    FieldRoomManager *self = field_room_unpack_ptr(val_a);
    void *pad_raw = g_ActivePadState;
    FieldRoomPadOverlay *pad = pad_raw;
    s32 evt_addr;

    if (self->pending_move_id == 0) {
        evt_addr = Audio_GetOrSetField_048(field_room_unpack_ptr(self->slot_104c0));
        if (evt_addr != 0) {
            FieldRoomEventHeader *hdr = field_room_unpack_ptr(evt_addr);
            if (hdr->kind_id == 9U) {
                u32 packed = hdr->packed_event;
                u32 sub_flag = (packed >> 19) & 0xFFU;
                s32 move_id = (s32)((packed >> 3) & 0xFFFFU);

                if (sub_flag == 1U || (pad->trigger_flags & g_RenderConst_001) != 0U) {
                    Field_UpdateStateMachine_002(val_a, move_id);
                } else if (Field_GetOrSetField_002(g_ActorEventPool) == 0) {
                    self->deferred_state_26f40 = 0x14;
                    self->deferred_move_26f44 = move_id;
                }
            }
        }
    }

    for (;;) {
        s32 next_id = Field_GetOrSetField_012(self->sub_context_10);
        if (next_id == -1) {
            break;
        }
        if (next_id == -2) {
            Field_ProcessStep_043(val_a);
        } else {
            Field_UpdateStateMachine_002(val_a, next_id);
            Field_GetOrSetField_029(self->sub_context_10, -1);
        }
    }
    return 0;
}

s32 Field_ProcessStep_040(s32 val_a, s32 val_b) {
    FieldRoomManager *self = field_room_unpack_ptr(val_a);
    void *router_raw = g_StageEntityState;
    void *move_tbl_raw = g_FieldTable_001;
    const FieldRoomMoveEntry *entries = move_tbl_raw;
    const FieldRoomMoveEntry *entry = &entries[val_b];

    AudioRouter_SetActiveChannel(router_raw, 1);
    self->active_flag_26f38 = 1;
    Audio_UpdateHelper_072(self->stream_slot_d230);

    if (self->pad_override_state == 0 && entry->effect_id != -1) {
        Render_UpdateHelper_051((s32)entry->effect_id);
    }

    Audio_UpdateHelper_042(field_room_pack_ptr(self->audio_bank_23ab0), self->move_variant_idx);
    Field_ProcessStep_053(
        self->sub_context_10,
        (s32)entry->map_id,
        (s32)entry->sub_mode,
        (s32)(entry->target_flags & 0x7FU) + 0x4B);
    Audio_ProcessStep_037(field_room_pack_ptr(g_StageEntityState));

    self->active_move_id = val_b;
    self->current_area_id = val_b;
    self->prev_area_id = val_b;
    self->next_area_id = (s32)((entry->target_flags >> 8) & 0xFFU);
    return 0;
}

s32 Field_ProcessStep_041(s32 val_a, s32 val_b) {
    FieldRoomManager *self = field_room_unpack_ptr(val_a);
    void *router_raw = g_StageEntityState;
    s32 render_ctrl_ptr = field_room_pack_ptr(&self->slot_104c0);

    AudioRouter_SetActiveChannel(router_raw, 1);
    self->active_flag_26f38 = 1;
    Render_ProcessStep_193(render_ctrl_ptr, -1);

    if (self->queued_move_id != -1) {
        val_b = self->queued_move_id;
        self->queued_move_id = -1;
    }

    if (val_b == 0x14 || val_b == 0x12) {
        Render_ProcessStep_194(render_ctrl_ptr, 0x49);
    } else {
        Render_ProcessStep_194(render_ctrl_ptr, 0x28);
    }

    Render_ProcessStep_195(render_ctrl_ptr, 0x29);
    Render_ProcessStep_196(render_ctrl_ptr, 0x2A);
    Render_ProcessStep_197(render_ctrl_ptr, 0x33);

    if (self->door_flag_6 != 0U) {
        Render_ProcessStep_193(render_ctrl_ptr, 0x43);
    } else {
        Render_ProcessStep_193(render_ctrl_ptr, 4);
    }

    self->render_item_count_26f30 = 0;
    Render_UpdateHelper_047(
        field_room_pack_ptr(&self->render_item_count_26f30),
        field_room_pack_ptr(self->markers),
        field_room_pack_ptr(self->render_items_f1f8),
        0x70);
    Render_ProcessStep_129(field_room_pack_ptr(g_ActorWorldTable));
    Render_GetOrSetField_039(g_ActorWorldTable);
    Render_ProcessStep_136(0x55);
    return Field_UpdateStateMachine_002(val_a, val_b);
}
