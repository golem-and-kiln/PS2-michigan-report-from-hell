/* Stage transition state machine and field unit slot flag helpers. */
#include <stdio.h>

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
#include "field/stage_loader_c.h"

static void stage_set_both_states(FieldStageManager *self, s32 state_val) {
    self->transition_state = state_val;
    self->sub_step_state = state_val;
}

static s32 stage_map_actor_to_bit(s32 actor_id) {
    switch (actor_id) {
    case 6:
    case 0x37:
    case 0x3B:
    case 0x46:
    case 0x47:
        return 6;
    case 7:
    case 0x38:
    case 0x3C:
        return 7;
    case 8:
        return 8;
    case 9:
    case 0x39:
    case 0x3D:
        return 9;
    case 0x0A:
    case 0x44:
        return 10;
    case 0x0B:
    case 0x3A:
    case 0x3E:
        return 11;
    default:
        return actor_id;
    }
}

static s32 stage_map_actor_to_slot_offset(s32 actor_id, s32 base_idx, s32 sub_step) {
    static const s32 k_sub_step_offsets[6] = {
        0, 0x26, 0x4C, 0x72, 0x98, 0xBE
    };

    switch (actor_id) {
    case 6:
    case 0x37:
    case 0x3B:
    case 0x15:
        return base_idx;
    case 7:
    case 0x38:
    case 0x3C:
    case 0x0D:
    case 8:
        return base_idx + 0x26;
    case 9:
    case 0x39:
    case 0x3D:
    case 0x46:
    case 0x0A:
    case 0x44:
        return base_idx + 0x4C;
    case 0x0B:
    case 0x3A:
    case 0x3E:
    case 0x47:
        return base_idx + 0x72;
    case 0x36:
    case 0x42:
        return base_idx + 0x98;
    case 0x18:
        return base_idx + 0xBE;
    case 0x45:
        return base_idx + 0xE4;
    case 0x43:
        return base_idx;
    default:
        if ((u32)sub_step < 6U) {
            return base_idx + k_sub_step_offsets[sub_step];
        }
        return base_idx;
    }
}

static s32 stage_map_actor_to_scale(s32 actor_id) {
    switch (actor_id) {
    case 6:
        return 2;
    case 0x37:
    case 0x3B:
    case 0x15:
        return 3;
    case 7:
    case 0x38:
    case 0x3C:
    case 0x0D:
        return 4;
    case 8:
        return 5;
    case 9:
    case 0x39:
    case 0x3D:
    case 0x46:
        return 6;
    case 0x0A:
    case 0x44:
        return 7;
    case 0x0B:
    case 0x3A:
    case 0x3E:
    case 0x47:
        return 8;
    case 0x36:
    case 0x42:
        return 6;
    case 0x18:
    case 0x45:
        return 9;
    default:
        return 2;
    }
}

static void stage_apply_pair_step_A(FieldStageManager *self, s32 pass_val, s32 fail_fallback) {
    switch (self->transition_state) {
    case 0:
        if (Field_UpdateHelper_008(field_stage_pack_ptr(self), 6) != 0) {
            stage_set_both_states(self, pass_val);
        } else {
            stage_set_both_states(self, 0);
        }
        break;
    case 1:
        if (Field_UpdateHelper_008(field_stage_pack_ptr(self), 7) != 0) {
            stage_set_both_states(self, pass_val);
        } else {
            stage_set_both_states(self, 1);
        }
        break;
    case 3:
        if (Field_UpdateHelper_008(field_stage_pack_ptr(self), 9) != 0) {
            stage_set_both_states(self, pass_val);
        } else {
            stage_set_both_states(self, 3);
        }
        break;
    default:
        stage_set_both_states(self, fail_fallback);
        break;
    }
}

static void stage_apply_pair_step_B(FieldStageManager *self, s32 pass_val, s32 fail_fallback) {
    switch (self->transition_state) {
    case 0:
        if (Field_UpdateHelper_008(field_stage_pack_ptr(self), 6) != 0) {
            stage_set_both_states(self, pass_val);
        } else {
            stage_set_both_states(self, 0);
        }
        break;
    case 1:
        if (Field_UpdateHelper_008(field_stage_pack_ptr(self), 7) != 0) {
            stage_set_both_states(self, pass_val);
        } else {
            stage_set_both_states(self, 1);
        }
        break;
    default:
        stage_set_both_states(self, fail_fallback);
        break;
    }
}

static void stage_update_move_phase(FieldStageManager *self, const FieldStageMoveEntry *entry) {
    s32 stage_ent_ptr = field_stage_pack_ptr(g_StageEntityState);
    s32 self_ptr = field_stage_pack_ptr(self);
    s32 render_ctrl_ptr = field_stage_pack_ptr(self->render_ctrl_104c0);

    switch (entry->map_id) {
    case 0:
        self->transition_state = 2;
        Field_GetOrSetField_037(stage_ent_ptr, 3);
        return;
    case 1:
        Field_GetOrSetField_037(stage_ent_ptr, 5);
        switch (entry->sub_mode) {
        case 0:
            self->transition_state = 8;
            return;
        case 5:
        case 6:
        case 7:
            g_MenuGpState_007 = 0;
            return;
        case 4:
            Field_GetOrSetField_037(stage_ent_ptr, 4);
            break;
        default:
            break;
        }
        if (Field_UpdateHelper_008(self_ptr, 6) != 0) {
            stage_set_both_states(self, 1);
        } else {
            stage_set_both_states(self, 0);
        }
        break;
    case 2:
        Field_GetOrSetField_037(stage_ent_ptr, 3);
        if (entry->sub_mode == 0) {
            stage_apply_pair_step_A(self, 5, 5);
        } else {
            Field_GetOrSetField_037(stage_ent_ptr, 3);
            stage_apply_pair_step_B(self, 3, 3);
        }
        break;
    case 3:
        Field_GetOrSetField_037(stage_ent_ptr, 3);
        if (entry->sub_mode == 7) {
            switch (self->sub_step_state) {
            case 0:
                if (Field_UpdateHelper_008(self_ptr, 6) != 0) {
                    stage_set_both_states(self, 3);
                } else {
                    stage_set_both_states(self, 0);
                }
                break;
            case 1:
                if (Field_UpdateHelper_008(self_ptr, 7) != 0) {
                    stage_set_both_states(self, 3);
                } else {
                    stage_set_both_states(self, 1);
                }
                break;
            default:
                if (Field_UpdateHelper_008(self_ptr, 6) != 0) {
                    if (Field_UpdateHelper_008(self_ptr, 7) != 0) {
                        stage_set_both_states(self, 3);
                    } else {
                        stage_set_both_states(self, 1);
                    }
                } else {
                    stage_set_both_states(self, 0);
                }
                break;
            }
        } else if (entry->sub_mode == 4 || entry->sub_mode == 5) {
            stage_apply_pair_step_A(self, 5, 5);
        } else {
            stage_apply_pair_step_A(self, 5, 0);
        }
        break;
    case 4:
        if (entry->sub_mode == 2) {
            stage_apply_pair_step_B(self, 3, 3);
        }
        break;
    case 5:
        Field_GetOrSetField_037(stage_ent_ptr, 2);
        stage_apply_pair_step_A(self, 5, 5);
        break;
    case 6:
        Field_GetOrSetField_037(stage_ent_ptr, 1);
        if (entry->sub_mode == 2) {
            switch (self->transition_state) {
            case 0:
                if (Field_UpdateHelper_008(self_ptr, 6) != 0) {
                    stage_set_both_states(self, 4);
                } else {
                    stage_set_both_states(self, 0);
                }
                break;
            case 1:
                if (Field_UpdateHelper_008(self_ptr, 7) != 0) {
                    stage_set_both_states(self, 4);
                } else {
                    stage_set_both_states(self, 1);
                }
                break;
            case 3:
                if (Field_UpdateHelper_008(self_ptr, 9) != 0) {
                    stage_set_both_states(self, 4);
                } else {
                    stage_set_both_states(self, 3);
                }
                break;
            case 5:
                if (Field_UpdateHelper_008(self_ptr, 11) != 0) {
                    stage_set_both_states(self, 4);
                } else {
                    stage_set_both_states(self, 5);
                }
                break;
            default:
                stage_set_both_states(self, 4);
                break;
            }
        }
        Field_GetOrSetField_037(stage_ent_ptr, 0);
        self->transition_state = 6;
        if (self->sub_step_state == -1) {
            self->sub_step_state = 0;
        } else {
            Render_ProcessStep_198(render_ctrl_ptr, 6, 1);
        }
        break;
    default:
        break;
    }

    {
        void *vp_raw = self;
        void *sec_ptr = field_stage_unpack_ptr((s32)ViewportBuffer_GetSecondaryValue(vp_raw));
        Field_GetOrSetField_036(sec_ptr);
    }
}

static void stage_apply_door_transition(FieldStageManager *self) {
    void *vp_raw = self;
    void *sec_ptr = field_stage_unpack_ptr((s32)ViewportBuffer_GetSecondaryValue(vp_raw));
    s32 render_ctrl_ptr = field_stage_pack_ptr(self->render_ctrl_104c0);

    switch (self->transition_state) {
    case 0:
        if (self->door_flags[0] == 2U) {
            Render_ProcessStep_198(render_ctrl_ptr, 0x3B, 1);
        } else if (self->door_flags[0] == 1U) {
            Render_ProcessStep_198(render_ctrl_ptr, 0x37, 1);
        } else {
            Render_ProcessStep_198(render_ctrl_ptr, 6, 1);
        }
        break;
    case 1:
        if (self->door_flags[1] == 2U) {
            Render_ProcessStep_198(render_ctrl_ptr, 0x3C, 1);
        } else if (self->door_flags[1] == 1U) {
            Render_ProcessStep_198(render_ctrl_ptr, 0x38, 1);
        } else {
            Render_ProcessStep_198(render_ctrl_ptr, 7, 1);
        }
        break;
    case 2:
        Render_ProcessStep_198(render_ctrl_ptr, 8, 1);
        break;
    case 3:
        if (self->door_flags[3] == 2U) {
            Render_ProcessStep_198(render_ctrl_ptr, 0x3D, 1);
        } else if (self->door_flags[3] == 1U) {
            Render_ProcessStep_198(render_ctrl_ptr, 0x39, 1);
        } else {
            Render_ProcessStep_198(render_ctrl_ptr, 9, 1);
        }
        break;
    case 4:
        if (self->door_flags[4] == 1U) {
            Field_GetOrSetField_038(sec_ptr, 1);
            Render_ProcessStep_198(render_ctrl_ptr, 0x44, 1);
        } else {
            Render_ProcessStep_198(render_ctrl_ptr, 10, 1);
        }
        break;
    case 5:
        if (self->door_flags[5] == 2U) {
            Field_GetOrSetField_038(sec_ptr, 1);
            Render_ProcessStep_198(render_ctrl_ptr, 0x3E, 1);
        } else if (self->door_flags[5] == 1U) {
            Render_ProcessStep_198(render_ctrl_ptr, 0x3A, 1);
        } else {
            Render_ProcessStep_198(render_ctrl_ptr, 11, 1);
        }
        break;
    case 6:
        if (self->door_flags[6] == 1U) {
            Render_ProcessStep_198(render_ctrl_ptr, 0x0D, 1);
        } else {
            Render_ProcessStep_198(render_ctrl_ptr, 0x45, 1);
        }
        break;
    case 7:
        if (self->door_flags[7] != 0U) {
            Render_ProcessStep_198(render_ctrl_ptr, 0x42, 1);
        } else {
            Render_ProcessStep_198(render_ctrl_ptr, 0x36, 1);
        }
        break;
    case 8:
        Render_ProcessStep_198(render_ctrl_ptr, 0x18, 1);
        break;
    case 9:
        self->transition_state = 0;
        Render_ProcessStep_198(render_ctrl_ptr, 0x46, 1);
        break;
    case 10:
        self->transition_state = 0;
        Render_ProcessStep_198(render_ctrl_ptr, 0x47, 1);
        break;
    case 11:
        self->transition_state = 0;
        Render_ProcessStep_198(render_ctrl_ptr, 0x15, 1);
        break;
    case 12:
        self->transition_state = 1;
        Render_ProcessStep_198(render_ctrl_ptr, 0x0D, 1);
        break;
    case 13:
        self->transition_state = 3;
        Render_ProcessStep_198(render_ctrl_ptr, 0x46, 1);
        break;
    case 14:
        self->transition_state = 5;
        Render_ProcessStep_198(render_ctrl_ptr, 0x47, 1);
        break;
    default:
        break;
    }
}

s32 Field_UpdateStateMachine_002(s32 val_a, s32 val_b) {
    static const s32 k_map_scale_table[8] = { 3, 9, 6, 8, 6, 2, 3, 0 };
    FieldStageManager *self = field_stage_unpack_ptr(val_a);
    void *pad_raw = g_ActivePadState;
    FieldStagePadOverlay *pad = pad_raw;
    void *cam_raw = g_MathFieldWork;
    void *vp_raw = self;
    void *move_tbl_raw = g_FieldTable_001;
    const FieldStageMoveEntry *move_entries = move_tbl_raw;
    void *timing_tbl_raw = g_FieldTable_004;
    const FieldStageTimingRow *timing_rows = timing_tbl_raw;
    s32 render_ctrl_ptr = field_stage_pack_ptr(self->render_ctrl_104c0);
    s32 self_ptr = val_a;
    void *pri_ptr;
    void *sec_ptr;
    void *slot_40_ptr;
    void *slot_35_ptr;
    void *slot_34_ptr;
    s32 actor_id;
    s32 base_idx;
    s32 slot_offset;
    s32 audio_idx;
    s32 map_scale;
    s32 actor_scale;
    s32 raw_timing;
    const FieldStageMoveEntry *entry;

    AmbientGlobals_SetRgb(0, 0, 0);

    if ((pad->button_flags & 1U) != 0U) {
        self->pad_override_state = 1;
        if (self->queued_move_id != -1) {
            val_b = self->queued_move_id;
            self->queued_move_id = 1;
        }
    } else if (self->queued_move_id != -1) {
        val_b = self->queued_move_id;
        self->queued_move_id = -1;
    }

    self->pending_move_id = val_b;
    printf("moveprace:%d\n", val_b);
    Audio_GetOrSetField_005();
    TaskQueue_MarkCompletedLists();
    Menu_UpdateHelper_025();

    while (CameraUnit_IsFlagBit3Set(cam_raw) != 0) {
        Core_ProcessStep_088(field_stage_unpack_ptr(self->stream_slot_d230), 0, 0, 0);
    }

    Audio_UpdateHelper_071(self->stream_slot_d230);
    Audio_UpdateHelper_043(field_stage_pack_ptr(self->audio_bank_23ab0));

    if (self->current_area_id >= 0) {
        TaskQueue_MarkCompletedLists();
        Field_ProcessStep_054(self->sub_context_10);
    }

    Field_GetOrSetField_022(field_stage_unpack_ptr((s32)ViewportBuffer_GetPrimaryValue(vp_raw)));
    Render_UpdateHelper_081((s32)ViewportBuffer_GetSecondaryValue(vp_raw));
    Render_UpdateHelper_081(Field_GetOrSetField_040(self_ptr));

    if (self->pending_event_a != -1) {
        Render_UpdateHelper_058(self->pending_event_a);
        self->pending_event_a = -1;
    }
    if (self->pending_event_b != -1) {
        Render_UpdateHelper_058(self->pending_event_b);
        self->pending_event_b = -1;
    }
    if (self->pending_event_c != -1) {
        Render_UpdateHelper_058(self->pending_event_c);
        self->pending_event_c = -1;
    }

    Render_UpdateHelper_074(self->render_ctrl_104c0);

    sec_ptr = field_stage_unpack_ptr((s32)ViewportBuffer_GetSecondaryValue(vp_raw));
    if (Actor_GetOrSetField_035(sec_ptr) != -1) {
        Render_ProcessStep_208(render_ctrl_ptr);
    }

    sec_ptr = field_stage_unpack_ptr((s32)ViewportBuffer_GetSecondaryValue(vp_raw));
    actor_id = Actor_GetOrSetField_035(sec_ptr);
    if (actor_id != -1 && ScenarioProgress_IsPhaseActive(sec_ptr) != 0) {
        s32 bit_idx = stage_map_actor_to_bit(actor_id);
        Field_UpdateHelper_013(self_ptr, bit_idx);
        if (bit_idx == 6) {
            g_MenuGpState_007 = 0;
        }
    }

    sec_ptr = field_stage_unpack_ptr((s32)ViewportBuffer_GetSecondaryValue(vp_raw));
    if (Actor_GetOrSetField_035(sec_ptr) != -1) {
        if (Field_GetOrSetField_039(sec_ptr) != 0) {
            Render_UpdateHelper_058(0x6B);
        } else {
            Render_UpdateHelper_058(0x6D);
        }
        Render_GetOrSetField_069(render_ctrl_ptr, Actor_GetOrSetField_035(sec_ptr));
    }

    sec_ptr = field_stage_unpack_ptr((s32)ViewportBuffer_GetSecondaryValue(vp_raw));
    Field_GetOrSetField_038(sec_ptr, 0);

    entry = &move_entries[val_b];
    stage_update_move_phase(self, entry);
    stage_apply_door_transition(self);

    sec_ptr = field_stage_unpack_ptr((s32)ViewportBuffer_GetSecondaryValue(vp_raw));
    if (Field_GetOrSetField_039(sec_ptr) != 0) {
        Render_ProcessStep_136(0x6B);
    } else {
        Render_ProcessStep_136(0x6D);
    }

    Field_UpdateHelper_012(sec_ptr);
    Field_UpdateHelper_012(field_stage_unpack_ptr(Field_GetOrSetField_035(self_ptr)));
    Field_UpdateHelper_012(field_stage_unpack_ptr(Field_GetOrSetField_034(self_ptr)));

    base_idx = (s32)(entry->target_flags & 0x7FU);
    Render_ProcessStep_136((base_idx - 1) * 2);

    pri_ptr = field_stage_unpack_ptr((s32)ViewportBuffer_GetPrimaryValue(vp_raw));
    sec_ptr = field_stage_unpack_ptr((s32)ViewportBuffer_GetSecondaryValue(vp_raw));
    slot_40_ptr = field_stage_unpack_ptr(Field_GetOrSetField_040(self_ptr));
    slot_35_ptr = field_stage_unpack_ptr(Field_GetOrSetField_035(self_ptr));
    slot_34_ptr = field_stage_unpack_ptr(Field_GetOrSetField_034(self_ptr));

    Field_UpdateHelper_011(pri_ptr, -1);
    Field_UpdateHelper_011(sec_ptr, -1);
    Field_UpdateHelper_011(slot_40_ptr, -1);
    Field_UpdateHelper_011(slot_35_ptr, -1);
    Field_UpdateHelper_011(slot_34_ptr, -1);

    Audio_UpdateHelper_072(self->stream_slot_d230);

    actor_id = Actor_GetOrSetField_035(sec_ptr);
    slot_offset = stage_map_actor_to_slot_offset(actor_id, base_idx, self->sub_step_state);
    Audio_UpdateHelper_042(field_stage_pack_ptr(self->audio_bank_23ab0), slot_offset);

    audio_idx = Audio_GetOrSetField_037(field_stage_pack_ptr(self->audio_ctrl_f7d0), (s32)entry->map_id);
    actor_scale = stage_map_actor_to_scale(Actor_GetOrSetField_035(sec_ptr));
    map_scale = k_map_scale_table[entry->map_id];

    /* Render_GetOrSetField_071 is declared (void) in game_protos.h; its thunk jumps to Render_UpdateHelper_048. */
    Render_UpdateHelper_048(
        (s32)ViewportBuffer_GetSecondaryValue(vp_raw) + 0xCC4,
        (s32)ViewportBuffer_GetSecondaryValue(vp_raw) + 0x800,
        audio_idx,
        (s32)entry->sub_mode + (actor_scale * map_scale));
    Render_UpdateHelper_048(
        Field_GetOrSetField_040(self_ptr) + 0xCC4,
        Field_GetOrSetField_040(self_ptr) + 0x800,
        audio_idx,
        map_scale + (s32)entry->sub_mode);

    Render_UpdateHelper_073(render_ctrl_ptr, base_idx - 1);
    Field_ProcessStep_053(self->sub_context_10, (s32)entry->map_id, (s32)entry->sub_mode, base_idx + 0x4B);
    Audio_ProcessStep_037(field_stage_pack_ptr(g_StageEntityState));

    self->next_area_id = (s32)((entry->target_flags >> 8) & 0xFFU);
    self->pending_event_a = (base_idx - 1) * 2;
    self->active_move_id = val_b;
    self->current_area_id = val_b;
    self->prev_area_id = val_b;
    self->move_variant_idx = slot_offset;

    raw_timing = timing_rows[entry->map_id].cols[entry->sub_mode].duration_ntsc;
    if (g_MovieGpState_038 == 1U) {
        self->timing_duration = raw_timing;
    } else {
        self->timing_duration = (raw_timing * 5) / 6;
    }

    return Field_GetOrSetField_028(self->door_ctrl_d0c0, 1);
}

s32 Field_UpdateHelper_011(void *obj_a, s32 val_b) {
    FieldStageUnitSlot *slot = obj_a;

    if (val_b >= 0) {
        slot->anim_state = 8;
        slot->target_3158 = val_b;
    } else if (slot->active_handle == -1) {
        slot->anim_state = 2;
    } else {
        slot->anim_state = 0;
        slot->reset_flag_3140 = 0;
    }
    return 0;
}

s32 Field_GetOrSetField_034(s32 val_a) {
    FieldStageManager *self = field_stage_unpack_ptr(val_a);

    return self->unit_slot_104d0;
}

s32 Field_GetOrSetField_035(s32 val_a) {
    FieldStageManager *self = field_stage_unpack_ptr(val_a);

    return self->unit_slot_104cc;
}

s32 Field_UpdateHelper_012(void *obj_a) {
    FieldStageUnitSlot *slot = obj_a;

    if (slot->anim_state == 4) {
        if (slot->active_handle == -1) {
            slot->anim_state = 2;
            slot->clear_flag_b = 0;
        } else {
            slot->anim_state = 0;
            slot->clear_flag_b = 0;
            slot->clear_flag_a = 4;
        }
    }
    return 0;
}

s32 Field_GetOrSetField_036(void *obj_a) {
    FieldStageUnitSlot *slot = obj_a;

    slot->lock_flag_311c = 0;
    return 0;
}

s32 Field_GetOrSetField_037(s32 val_a, s32 val_b) {
    FieldStageEntityState *ent = field_stage_unpack_ptr(val_a);

    ent->stage_phase = val_b;
    return 0;
}

s32 Field_GetOrSetField_038(void *obj_a, s32 val_b) {
    FieldStageUnitSlot *slot = obj_a;

    slot->action_flag = (u8)val_b;
    return 0;
}

s32 Field_GetOrSetField_039(void *obj_a) {
    FieldStageUnitSlot *slot = obj_a;

    return (s32)slot->action_flag;
}

s32 Field_UpdateHelper_013(s32 val_a, s32 val_b) {
    FieldStageManager *self = field_stage_unpack_ptr(val_a);

    self->phase_bitmask |= (1U << (u32)(val_b - 6));
    return (s32)self->phase_bitmask;
}

s32 Field_GetOrSetField_040(s32 val_a) {
    FieldStageManager *self = field_stage_unpack_ptr(val_a);

    return self->unit_slot_104c8;
}
