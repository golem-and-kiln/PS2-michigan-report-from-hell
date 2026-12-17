/* Zone trigger transitions, scene resets, audio/fog presets, and sub-context lifecycle. */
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
#include "field/zone_triggers_c.h"

static void zone_apply_area_events(FieldZoneManager *self, s32 self_ptr, s32 render_ctrl_ptr) {
    switch (self->room_group_id) {
    case 0:
        switch (self->current_area_id) {
        case 0:
            Audio_UpdateHelper_056(self_ptr);
            break;
        case 1:
            Render_ProcessStep_136(0x71);
            self->pending_event_b = 0x71;
            break;
        default:
            break;
        }
        break;
    case 1:
        switch (self->current_area_id) {
        case 0:
            Render_ProcessStep_198(render_ctrl_ptr, 0x27, 2);
            break;
        case 1:
            Render_ProcessStep_136(0x6F);
            self->pending_event_b = 0x6F;
            Render_ProcessStep_198(render_ctrl_ptr, 0x1D, 2);
            break;
        case 2:
            Render_ProcessStep_198(render_ctrl_ptr, 0x1B, 2);
            Render_ProcessStep_136(0x5B);
            self->pending_event_b = 0x5B;
            break;
        case 3:
            Audio_UpdateHelper_057(self_ptr);
            Render_ProcessStep_136(0x5D);
            self->pending_event_b = 0x5D;
            break;
        case 4:
            Render_ProcessStep_136(0x5F);
            self->pending_event_b = 0x5F;
            break;
        case 6:
        case 7:
            Render_ProcessStep_136(0x69);
            self->pending_event_b = 0x69;
            break;
        case 8:
            Audio_UpdateHelper_058(self_ptr);
            break;
        default:
            break;
        }
        break;
    case 2:
        switch (self->current_area_id) {
        case 0:
            Render_ProcessStep_198(render_ctrl_ptr, 0x41, 2);
            Render_ProcessStep_198(render_ctrl_ptr, 0x27, 3);
            break;
        case 1:
            Render_ProcessStep_198(render_ctrl_ptr, 0x30, 2);
            Render_ProcessStep_136(0x5B);
            self->pending_event_b = 0x5B;
            break;
        case 4:
            Render_ProcessStep_198(render_ctrl_ptr, 0x24, 2);
            Render_ProcessStep_136(0x5B);
            self->pending_event_b = 0x5B;
            break;
        case 5:
            Render_ProcessStep_198(render_ctrl_ptr, 0x2E, 2);
            Render_ProcessStep_136(0x73);
            self->pending_event_b = 0x73;
            break;
        case 8:
            Audio_UpdateHelper_058(self_ptr);
            break;
        default:
            break;
        }
        break;
    case 3:
        switch (self->current_area_id) {
        case 1:
            Render_ProcessStep_198(render_ctrl_ptr, 0x41, 2);
            break;
        case 2:
            Render_ProcessStep_136(0x5B);
            self->pending_event_b = 0x5B;
            Render_ProcessStep_198(render_ctrl_ptr, 0x20, 2);
            Render_ProcessStep_198(render_ctrl_ptr, 0x25, 3);
            break;
        case 4:
            Render_ProcessStep_198(render_ctrl_ptr, 0x40, 2);
            if (self->cutscene_lock_flag == 3) {
                Render_ProcessStep_198(render_ctrl_ptr, 0x31, 3);
                self->cutscene_lock_flag = 1;
            } else {
                Render_ProcessStep_198(render_ctrl_ptr, 0x12, 3);
            }
            break;
        case 5:
            Render_ProcessStep_198(render_ctrl_ptr, 0x4A, 2);
            Render_ProcessStep_136(0x5B);
            self->pending_event_b = 0x5B;
            break;
        case 6:
            Render_ProcessStep_198(render_ctrl_ptr, 0x1E, 2);
            Render_ProcessStep_198(render_ctrl_ptr, 0x1C, 3);
            break;
        case 7:
            Render_ProcessStep_198(render_ctrl_ptr, 0x19, 2);
            Render_ProcessStep_198(render_ctrl_ptr, 0x48, 3);
            Render_ProcessStep_136(0x5B);
            self->pending_event_b = 0x5B;
            break;
        default:
            break;
        }
        break;
    case 4:
        switch (self->current_area_id) {
        case 1:
            Audio_GetOrSetField_098();
            Render_ProcessStep_198(render_ctrl_ptr, 0x22, 2);
            Render_ProcessStep_136(0x69);
            self->pending_event_b = 0x69;
            break;
        case 2:
            Render_ProcessStep_198(render_ctrl_ptr, 0x23, 2);
            Render_ProcessStep_198(render_ctrl_ptr, 0x35, 3);
            Render_ProcessStep_136(0x67);
            self->pending_event_b = 0x67;
            break;
        case 3:
            Audio_GetOrSetField_099();
            Render_ProcessStep_136(0x69);
            self->pending_event_b = 0x69;
            Render_ProcessStep_198(render_ctrl_ptr, 0x34, 2);
            break;
        case 4:
            Audio_GetOrSetField_100(self_ptr);
            Render_ProcessStep_136(0x5B);
            self->pending_event_b = 0x5B;
            break;
        case 5:
            Audio_ProcessStep_075(self_ptr);
            Render_ProcessStep_136(0x65);
            self->pending_event_c = 0x65;
            break;
        default:
            break;
        }
        break;
    case 5:
        if (self->current_area_id == 1) {
            Render_ProcessStep_198(render_ctrl_ptr, 0x23, 2);
            Render_ProcessStep_198(render_ctrl_ptr, 0x35, 3);
        } else if (self->current_area_id == 2) {
            Render_ProcessStep_136(0x69);
            self->pending_event_b = 0x69;
            Render_ProcessStep_198(render_ctrl_ptr, 0x1F, 2);
        }
        break;
    case 6:
        if (self->current_area_id == 0) {
            Render_ProcessStep_198(render_ctrl_ptr, 0x19, 2);
            Render_ProcessStep_198(render_ctrl_ptr, 0x41, 3);
            Render_ProcessStep_136(0x75);
            self->pending_event_b = 0x75;
        } else if (self->current_area_id == 1) {
            Render_ProcessStep_136(0x75);
            self->pending_event_b = 0x75;
        }
        break;
    default:
        break;
    }
}

static void zone_clear_pending_events(FieldZoneManager *self) {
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
}

static void zone_wait_camera_stream(FieldZoneManager *self) {
    void *cam_raw = g_MathFieldWork;

    while (CameraUnit_IsFlagBit3Set(cam_raw) != 0) {
        Core_ProcessStep_088(field_zt_unpack_ptr(self->stream_slot_d230), 0, 0, 0);
    }
}

static void zone_reset_unit_render(s32 unit_ptr) {
    Render_ProcessStep_113(unit_ptr);
}

static s32 zone_map_actor_to_bit(s32 actor_id) {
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

static void zone_activate_track(s32 slot_addr, s32 mode) {
    s32 model_addr = Actor_GetOrSetField_037(slot_addr);
    s32 track_addr = Render_ProcessStep_051(field_zt_unpack_ptr(model_addr), 0x45000046);
    FieldZoneTrackOverlay *track;
    void *track_raw;

    if (track_addr == 0) {
        return;
    }
    track = field_zt_unpack_ptr(track_addr);
    track_raw = track;
    Render_ProcessStep_089(track_addr, Audio_GetOrSetField_029(slot_addr, mode), 1, 0x14);
    track->track_flags_0c = (track->track_flags_0c & 0xBFFFFFFFU) | 0x40000000U;
    EventTrack_SetEnabledFlag(track_raw, 1U);
    EventTrack_SetTargetId(track_raw, 0);
}

s32 Field_ProcessStep_042(s32 val_a, s32 val_b) {
    static const FieldZoneFogPreset k_fog_presets[34] = {
        { 0, 17000, 40, 39, 32, 6 },
        { 0, 1500, 30, 27, 18, 6 },
        { 0, 3000, 60, 50, 40, 6 },
        { 0, 4000, 33, 31, 23, 6 },
        { 0, 30000, 78, 72, 50, 6 },
        { 2000, 8000, 28, 27, 20, 6 },
        { 300, 2000, 60, 62, 52, 6 },
        { 0, 2500, 64, 56, 40, 6 },
        { 0, 1400, 35, 33, 25, 6 },
        { 0, 3800, 5, 22, 28, 6 },
        { 100, 3600, 21, 8, 5, 6 },
        { 0, 6000, 33, 31, 23, 6 },
        { 100, 10000, 45, 10, 11, 6 },
        { 0, 1400, 40, 38, 32, 6 },
        { 0, 15000, 46, 36, 26, 6 },
        { 0, 10800, 30, 30, 30, 6 },
        { 100, 2100, 22, 15, 9, 6 },
        { 800, 1400, 34, 45, 47, 6 },
        { 100, 2700, 46, 35, 20, 6 },
        { 300, 3500, 1, 6, 5, 6 },
        { 3000, 5500, 90, 30, 9, 6 },
        { 4900, 5000, 95, 30, 9, 6 },
        { 0, 0, 0, 0, 0, 0 },
        { 100, 5000, 10, 15, 16, 6 },
        { 0, 0, 0, 0, 0, 0 },
        { 0, 6500, 74, 80, 60, 6 },
        { 300, 2500, 5, 8, 9, 6 },
        { 0, 0, 0, 0, 0, 0 },
        { 0, 2000, 16, 25, 22, 6 },
        { 0, 2600, 0, 20, 18, 5 },
        { 0, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0 },
        { 100, 3000, 48, 33, 20, 6 }
    };
    FieldZoneManager *self = field_zt_unpack_ptr(val_a);
    s32 render_ctrl_ptr = field_zt_pack_ptr(&self->slot_104c0);
    const FieldZoneFogPreset *preset;

    if (val_b < 0) {
        Render_ProcessStep_198(render_ctrl_ptr, 0x31, 2);
        self->cutscene_lock_flag = 1;
    } else {
        void *move_tbl_raw = g_FieldTable_001;
        const FieldZoneMoveEntry *entries = move_tbl_raw;
        const FieldZoneMoveEntry *entry = &entries[val_b];
        f32 pos_vec[3];
        FieldZoneExtData *ext;

        self->current_area_id = (s32)entry->sub_mode;
        self->room_group_id = (s32)entry->map_id;
        Field_GetOrSetField_042(self->door_ctrl_d0c0, self->room_group_id, self->current_area_id);
        Field_GetOrSetField_041((s32)entry->sub_mode);

        pos_vec[0] = entry->vec_08[0];
        pos_vec[1] = entry->vec_08[1];
        pos_vec[2] = entry->vec_08[2];
        Audio_UpdateHelper_035(field_zt_unpack_ptr(self->slot_104c0), pos_vec);
        {
            f32 rot_vec[3];
            rot_vec[0] = entry->vec_14[0];
            rot_vec[1] = entry->vec_14[1];
            rot_vec[2] = entry->vec_14[2];
            Audio_UpdateHelper_037(field_zt_unpack_ptr(self->slot_104c0), rot_vec);
        }
        Audio_UpdateHelper_035(field_zt_unpack_ptr(self->slot_104c8), pos_vec);
        Render_ProcessStep_214(self->slot_104c8, pos_vec);

        g_FieldGpState_008 = entry->vec_14[1];
        Camera_GetOrSetField_013(field_zt_unpack_ptr(self->slot_104c0));
        Anim_UpdateHelper_012(self->anim_e3b0, g_FieldGpState_003, g_FieldGpState_008, 0.0f);
        Anim_UpdateHelper_010(self->anim_e3b0, entry->vec_08[0], 178.0f + entry->vec_08[1], entry->vec_08[2]);

        ext = field_zt_unpack_ptr(self->ext_data_f748);
        ext->map_index_plus1 = self->room_group_id + 1;
        ext->area_index = self->current_area_id;

        self->prev_area_id = -1;
        self->active_move_id = -1;
        self->pending_event_b = -1;
        zone_apply_area_events(self, val_a, render_ctrl_ptr);
    }

    preset = &k_fog_presets[self->next_area_id];
    Field_UpdateHelper_015(
        &self->sub_ctx,
        preset->fog_near,
        preset->fog_far,
        preset->fog_r,
        preset->fog_g,
        preset->fog_b);
    Audio_GetOrSetField_033(field_zt_pack_ptr(g_StageEntityState), preset->audio_mode);
    return 0;
}

s32 Field_GetOrSetField_041(s32 val_a) {
    g_FieldGpState_015 = (u32)val_a;
    return 0;
}

s32 Field_GetOrSetField_042(void *obj_a, s32 val_b, s32 val_c) {
    FieldZoneDoorCtrl *door = obj_a;

    door->map_id = val_b;
    door->area_id = val_c;
    return 0;
}

s32 Field_ProcessStep_043(s32 val_a) {
    FieldZoneManager *self = field_zt_unpack_ptr(val_a);
    void *vp_raw = self;
    s32 pri_val = (s32)ViewportBuffer_GetPrimaryValue(vp_raw);
    s32 sec_val = (s32)ViewportBuffer_GetSecondaryValue(vp_raw);
    s32 slot_40_val = Field_GetOrSetField_040(val_a);
    s32 slot_35_val = Field_GetOrSetField_035(val_a);
    s32 slot_34_val = Field_GetOrSetField_034(val_a);

    self->mode_state_26f34 = 1;
    self->audio_mute_flag = 0;

    Field_UpdateHelper_014(self->slot_104c0);
    Field_GetOrSetField_020(field_zt_pack_ptr(g_StageEntityState), 0);
    Audio_GetOrSetField_005();
    Render_UpdateHelper_053(
        field_zt_pack_ptr(&self->render_item_count_26f30),
        field_zt_pack_ptr(self->markers_26bf0));
    TaskQueue_MarkCompletedLists();
    Menu_UpdateHelper_025();

    zone_wait_camera_stream(self);
    Audio_UpdateHelper_071(self->stream_slot_d230);

    zone_reset_unit_render(pri_val);
    zone_reset_unit_render(sec_val);
    zone_reset_unit_render(slot_40_val);
    if (Actor_GetOrSetField_035(field_zt_unpack_ptr(slot_35_val)) != -1) {
        zone_reset_unit_render(slot_35_val);
    }
    if (Actor_GetOrSetField_035(field_zt_unpack_ptr(slot_34_val)) != -1) {
        zone_reset_unit_render(slot_34_val);
    }

    Render_UpdateHelper_081(sec_val);
    Render_UpdateHelper_081(slot_40_val);
    if (Field_GetOrSetField_039(field_zt_unpack_ptr(sec_val)) != 0) {
        Render_UpdateHelper_058(0x6B);
    } else {
        Render_UpdateHelper_058(0x6D);
    }

    Render_ProcessStep_189(field_zt_pack_ptr(&self->slot_104c0));
    Render_UpdateHelper_058(0x55);
    Render_GetOrSetField_042(field_zt_pack_ptr(g_ActorWorldTable));

    zone_clear_pending_events(self);

    Audio_UpdateHelper_043(field_zt_pack_ptr(self->audio_bank_23ab0));
    if (self->current_area_id >= 0) {
        Field_ProcessStep_054(&self->sub_ctx);
    }
    Render_ProcessStep_190(field_zt_pack_ptr(&self->slot_104c0));
    Field_GetOrSetField_007();

    self->room_group_id = -1;
    self->current_area_id = -1;
    self->prev_area_id = -1;
    self->deferred_move_26f44 = -1;
    self->active_move_id = -1;
    self->pending_event_a = -1;
    self->pending_event_b = -1;
    self->pending_event_c = -1;
    Anim_UpdateHelper_014(self->anim_e3b0, 0);
    return 0;
}

s32 Field_UpdateHelper_014(s32 val_a) {
    FieldZoneDoorCtrl *door = field_zt_unpack_ptr(val_a);

    Audio_UpdateHelper_005(field_zt_pack_ptr(door->audio_slot_d3c));
    Audio_UpdateHelper_005(field_zt_pack_ptr(door->audio_slot_d50));
    return 0;
}

s32 Field_ProcessStep_044(s32 val_a) {
    FieldZoneManager *self = field_zt_unpack_ptr(val_a);
    void *vp_raw = self;

    Field_UpdateHelper_014(self->slot_104c0);
    Field_GetOrSetField_020(field_zt_pack_ptr(g_StageEntityState), 0);
    Field_UpdateHelper_015(&self->sub_ctx, 0, 100, 0, 0, 0);
    self->mode_state_26f34 = 1;
    Audio_GetOrSetField_005();
    TaskQueue_MarkCompletedLists();
    Menu_UpdateHelper_025();
    zone_wait_camera_stream(self);
    Audio_UpdateHelper_071(self->stream_slot_d230);

    Render_ProcessStep_113((s32)ViewportBuffer_GetPrimaryValue(vp_raw));
    Render_ProcessStep_113((s32)ViewportBuffer_GetSecondaryValue(vp_raw));
    Render_ProcessStep_113(Field_GetOrSetField_040(val_a));
    Render_ProcessStep_113(Field_GetOrSetField_035(val_a));
    Render_ProcessStep_113(Field_GetOrSetField_034(val_a));

    if (self->pending_event_b != -1) {
        Render_UpdateHelper_058(self->pending_event_b);
        self->pending_event_b = -1;
    }

    Audio_UpdateHelper_043(field_zt_pack_ptr(self->audio_bank_23ab0));
    if (self->current_area_id >= 0) {
        Field_ProcessStep_054(&self->sub_ctx);
    }

    self->room_group_id = -1;
    self->current_area_id = -1;
    self->prev_area_id = -1;
    self->deferred_move_26f44 = -1;
    self->active_move_id = -1;
    Anim_UpdateHelper_014(self->anim_e3b0, 0);
    return 0;
}

s32 Field_ProcessStep_045(s32 val_a) {
    FieldZoneManager *self = field_zt_unpack_ptr(val_a);
    void *vp_raw = self;
    s32 sec_val;
    void *sec_raw;
    s32 actor_id;

    Field_UpdateHelper_014(self->slot_104c0);
    Field_GetOrSetField_020(field_zt_pack_ptr(g_StageEntityState), 0);
    Field_UpdateHelper_015(&self->sub_ctx, 0, 100, 0, 0, 0);
    self->mode_state_26f34 = 1;
    Audio_GetOrSetField_005();
    TaskQueue_MarkCompletedLists();
    Menu_UpdateHelper_025();
    zone_wait_camera_stream(self);
    Audio_UpdateHelper_071(self->stream_slot_d230);

    Render_UpdateHelper_053(
        field_zt_pack_ptr(&self->render_item_count_26f30),
        field_zt_pack_ptr(self->markers_26bf0));

    Render_ProcessStep_113((s32)ViewportBuffer_GetPrimaryValue(vp_raw));
    Render_ProcessStep_113((s32)ViewportBuffer_GetSecondaryValue(vp_raw));
    Render_ProcessStep_113(Field_GetOrSetField_040(val_a));
    Render_ProcessStep_113(Field_GetOrSetField_035(val_a));
    Render_ProcessStep_113(Field_GetOrSetField_034(val_a));

    sec_val = (s32)ViewportBuffer_GetSecondaryValue(vp_raw);
    Render_UpdateHelper_081(sec_val);
    Render_UpdateHelper_081(Field_GetOrSetField_040(val_a));
    if (Field_GetOrSetField_039(field_zt_unpack_ptr(sec_val)) != 0) {
        Render_UpdateHelper_058(0x6B);
    } else {
        Render_UpdateHelper_058(0x6D);
    }

    sec_raw = field_zt_unpack_ptr(sec_val);
    actor_id = Actor_GetOrSetField_035(sec_raw);
    if (actor_id != -1 && ScenarioProgress_IsPhaseActive(sec_raw) != 0) {
        s32 bit_idx = zone_map_actor_to_bit(actor_id);
        Field_UpdateHelper_013(val_a, bit_idx);
        if (bit_idx == 6) {
            g_MenuGpState_007 = 0;
        }
    }

    Render_ProcessStep_189(field_zt_pack_ptr(&self->slot_104c0));
    Render_UpdateHelper_058(0x55);
    Render_GetOrSetField_042(field_zt_pack_ptr(g_ActorWorldTable));

    zone_clear_pending_events(self);

    Audio_UpdateHelper_043(field_zt_pack_ptr(self->audio_bank_23ab0));
    if (self->current_area_id >= 0) {
        Field_ProcessStep_054(&self->sub_ctx);
    }
    Render_ProcessStep_190(field_zt_pack_ptr(&self->slot_104c0));
    Field_GetOrSetField_007();

    self->room_group_id = -1;
    self->current_area_id = -1;
    self->prev_area_id = -1;
    self->deferred_move_26f44 = -1;
    self->active_move_id = -1;
    self->pending_event_a = -1;
    self->pending_event_b = -1;
    self->pending_event_c = -1;
    Anim_UpdateHelper_014(self->anim_e3b0, 0);
    return 0;
}

s32 Field_GetOrSetField_043(s32 val_a) {
    FieldZoneManager *self = field_zt_unpack_ptr(val_a);

    return self->active_flag_26f38;
}

s32 Field_ProcessStep_046(s32 val_a, s32 val_b) {
    FieldZoneManager *self = field_zt_unpack_ptr(val_a);
    s32 prev_state = self->active_flag_26f38;

    self->active_flag_26f38 = val_b;
    if (prev_state == 2 || prev_state == 3 || prev_state == 7) {
        Render_UpdateHelper_066();
        Field_UpdateHelper_004(field_zt_pack_ptr(self->audio_bank_23ab0));
    }
    return 0;
}

s32 Field_ProcessStep_047(s32 val_a, s32 val_b) {
    FieldZoneManager *self = field_zt_unpack_ptr(val_a);
    void *router_raw = g_StageEntityState;

    AudioRouter_SetActiveChannel(router_raw, 1);
    Field_ProcessStep_045(val_a);
    Audio_GetOrSetField_044(field_zt_unpack_ptr(self->slot_104c0), self->pos_buf_f770);
    Audio_GetOrSetField_046(field_zt_unpack_ptr(self->slot_104c0), self->rot_buf_f780);
    Audio_GetOrSetField_044(field_zt_unpack_ptr(self->slot_104c4), self->pos_buf_f770);
    Audio_GetOrSetField_046(field_zt_unpack_ptr(self->slot_104c4), self->rot_buf_f780);
    Field_UpdateHelper_014(self->slot_104c0);

    self->audio_mute_flag = 1;
    self->cutscene_lock_flag = 1;
    Field_GetOrSetField_045(self->audio_bank_23ab0, 0);
    Field_GetOrSetField_044(val_a, val_b);
    return 0;
}

void Field_GetOrSetField_044(s32 val_a, s32 val_b) {
    FieldZoneManager *self = field_zt_unpack_ptr(val_a);

    self->transition_mode = val_b;
}

void Field_GetOrSetField_045(void *obj_a, s32 val_b) {
    u8 *bytes = obj_a;

    bytes[0x310C] = (u8)val_b;
}

s32 Field_ProcessStep_048(s32 val_a, s32 val_b) {
    FieldZoneManager *self = field_zt_unpack_ptr(val_a);
    void *router_raw = g_StageEntityState;
    u32 uval_b = (u32)val_b;
    s32 i;

    AudioRouter_SetActiveChannel(router_raw, 1);
    Audio_GetOrSetField_044(field_zt_unpack_ptr(self->slot_104c0), self->pos_buf_f770);
    Audio_GetOrSetField_046(field_zt_unpack_ptr(self->slot_104c0), self->rot_buf_f780);
    Audio_GetOrSetField_044(field_zt_unpack_ptr(self->slot_104c4), self->pos_buf_f770);
    Audio_GetOrSetField_046(field_zt_unpack_ptr(self->slot_104c4), self->rot_buf_f780);

    Audio_UpdateHelper_033(field_zt_unpack_ptr(self->slot_104c0), 0.0f, 100000.0f, 100000.0f);
    Audio_UpdateHelper_033(field_zt_unpack_ptr(self->slot_104c4), 0.0f, 100000.0f, 100000.0f);
    Audio_UpdateHelper_033(field_zt_unpack_ptr(self->slot_104c8), 0.0f, 100000.0f, 100000.0f);
    Audio_UpdateHelper_033(field_zt_unpack_ptr(self->slot_104cc), 0.0f, 1000000.0f, 1000000.0f);
    Audio_UpdateHelper_033(field_zt_unpack_ptr(self->slot_104d0), 0.0f, 1000000.0f, 1000000.0f);

    for (i = 0; i < 4; i++) {
        Field_GetOrSetField_025(&self->markers_26bf0[i * 0xD0], 0.0f, 100000.0f, 1000000.0f);
    }

    if (uval_b == FIELD_CUTSCENE_SPECIAL_ID) {
        Field_ProcessStep_045(val_a);
        self->cutscene_lock_flag = 3;
    } else {
        Field_ProcessStep_044(val_a);
        self->cutscene_lock_flag = 2;
    }

    self->audio_mute_flag = 1;
    Field_GetOrSetField_045(self->audio_bank_23ab0, 1);
    Field_GetOrSetField_044(val_a, val_b);
    return 0;
}

s32 Field_ProcessStep_049(s32 val_a) {
    FieldZoneManager *self = field_zt_unpack_ptr(val_a);
    void *router_raw = g_StageEntityState;
    void *vp_raw = self;
    void *sec_raw;
    s32 actor_id;

    AudioRouter_SetActiveChannel(router_raw, 1);
    sec_raw = field_zt_unpack_ptr((s32)ViewportBuffer_GetSecondaryValue(vp_raw));
    actor_id = Actor_GetOrSetField_035(sec_raw);
    if (actor_id != -1 && ScenarioProgress_IsPhaseActive(sec_raw) != 0) {
        s32 bit_idx = zone_map_actor_to_bit(actor_id);
        Field_UpdateHelper_013(val_a, bit_idx);
        if (bit_idx == 6) {
            g_MenuGpState_007 = 0;
        }
    }

    Field_ProcessStep_045(val_a);
    Audio_GetOrSetField_044(field_zt_unpack_ptr(self->slot_104c0), self->pos_buf_f770);
    Audio_GetOrSetField_046(field_zt_unpack_ptr(self->slot_104c0), self->rot_buf_f780);
    Audio_GetOrSetField_044(field_zt_unpack_ptr(self->slot_104c4), self->pos_buf_f770);
    Audio_GetOrSetField_046(field_zt_unpack_ptr(self->slot_104c4), self->rot_buf_f780);

    self->cutscene_lock_flag = 1;
    self->audio_mute_flag = 2;
    Field_GetOrSetField_045(self->audio_bank_23ab0, 0);
    return 0;
}

s32 Field_ProcessStep_050(s32 val_a) {
    FieldZoneManager *self = field_zt_unpack_ptr(val_a);
    void *router_raw = g_StageEntityState;

    AudioRouter_SetActiveChannel(router_raw, 1);
    Field_ProcessStep_045(val_a);
    self->cutscene_lock_flag = 1;
    self->audio_mute_flag = 3;
    Field_GetOrSetField_045(self->audio_bank_23ab0, 0);
    return 0;
}

s32 Field_ProcessStep_051(s32 val_a) {
    FieldZoneManager *self = field_zt_unpack_ptr(val_a);
    s32 model_addr;
    s32 track_addr;
    s32 actor_id;

    zone_activate_track(self->slot_104c4, 0x2D);

    model_addr = Actor_GetOrSetField_037(self->slot_104c8);
    track_addr = Render_ProcessStep_051(field_zt_unpack_ptr(model_addr), 0x45000046);
    if (track_addr != 0) {
        FieldZoneTrackOverlay *track = field_zt_unpack_ptr(track_addr);
        void *track_raw = track;

        Render_ProcessStep_089(track_addr, Audio_GetOrSetField_029(self->slot_104c8, 0x0C), 1, 0x14);
        track->track_flags_0c = (track->track_flags_0c & 0xBFFFFFFFU) | 0x40000000U;
        EventTrack_SetEnabledFlag(track_raw, 1U);
        EventTrack_SetTargetId(track_raw, 0);
    } else {
        actor_id = Actor_GetOrSetField_035(field_zt_unpack_ptr(self->slot_104cc));
        if (actor_id == 0x3F) {
            zone_activate_track(self->slot_104cc, 7);
        } else if (actor_id == 0x31 || actor_id == 0x23 || actor_id == 0x19) {
            zone_activate_track(self->slot_104cc, 0);
        }
    }

    actor_id = Actor_GetOrSetField_035(field_zt_unpack_ptr(self->slot_104d0));
    if (actor_id == 0x3F) {
        zone_activate_track(self->slot_104d0, 7);
    } else if (actor_id == 0x31 || actor_id == 0x23 || actor_id == 0x19) {
        zone_activate_track(self->slot_104d0, 0);
    }
    return 0;
}

s32 Field_ProcessStep_052(void *obj_a, s32 val_b) {
    FieldZoneSubContext *sub = obj_a;
    u8 *ext_bytes;
    s32 i;

    sub->ext_data_5384 = val_b;
    ext_bytes = field_zt_unpack_ptr(val_b);

    for (i = 0; i < 2; i++) {
        Camera_UpdateHelper_004(&sub->cam_pairs_5390[i]);
        Camera_UpdateHelper_003(&ext_bytes[0x1FB0], &sub->cam_pairs_5390[i]);
    }

    Actor_ProcessStep_083(sub->render_ctx_0820, 0);
    Actor_ProcessStep_092(sub->actor_ctx_17B0);
    Actor_ProcessStep_081(sub->actor_ctx_44B0);
    Actor_ProcessStep_027(sub->actor_list_5490, field_zt_unpack_ptr(val_b));
    Event_GetOrSetField_006(sub->event_ctx_0010);
    Core_ProcessStep_011(sub->core_ctx_0370);
    Camera_UpdateHelper_012(sub->cam_ctx_0170);

    sub->pending_move_5408 = -1;
    sub->init_flag_0004 = 0U;
    return 0;
}

s32 Field_ProcessStep_053(void *obj_a, s32 val_b, s32 val_c, s32 val_d) {
    FieldZoneSubContext *sub = obj_a;
    FieldZoneExtData *ext;
    s32 *pair_ptr_slot;

    sub->map_id_5388 = (s16)val_b;
    g_ActorBuffer_002 = (s32)(s16)val_b;
    sub->area_id_538a = (s16)val_c;
    g_ActorBuffer_003 = (s32)(s16)val_c;
    sub->reset_flag_d0a0 = 0;

    ext = field_zt_unpack_ptr(sub->ext_data_5384);
    Render_UpdateHelper_048(
        field_zt_pack_ptr(sub->render_slot_538c),
        field_zt_pack_ptr(sub->cam_pairs_5390),
        field_zt_pack_ptr(ext->anim_bank_20d8),
        0x4B);

    ext = field_zt_unpack_ptr(sub->ext_data_5384);
    Render_UpdateHelper_052(
        field_zt_pack_ptr(sub->render_ctx_0820),
        field_zt_pack_ptr(ext->anim_bank_21e8),
        0x2F);

    ext = field_zt_unpack_ptr(sub->ext_data_5384);
    Actor_ProcessStep_031(sub->actor_list_5490, field_zt_pack_ptr(ext->anim_bank_21e8));

    Render_ProcessStep_130(field_zt_pack_ptr(g_ActorWorldTable));
    Render_UpdateHelper_039(g_ActorWorldTable, val_d - 0x4B, 0x1E);

    ext = field_zt_unpack_ptr(sub->ext_data_5384);
    Render_ProcessStep_168(field_zt_unpack_ptr(ext->handle_251c), val_b, val_c);

    sub->state_53dc = 0;
    sub->state_5434 = 0;
    sub->state_5450 = 0x1B58;
    sub->state_5454 = 0x1E78;
    sub->state_5458 = 0x1E78;
    sub->state_548c = 0;
    sub->state_5448 = 0;
    sub->state_53e4 = 0;
    sub->state_53e8 = 0;
    sub->state_53ec = 0;
    sub->state_53e0 = 0;
    sub->state_53f0 = 0;
    sub->pending_move_5408 = -1;

    ext = field_zt_unpack_ptr(sub->ext_data_5384);
    Anim_UpdateHelper_014(ext->anim_bank_1180, 0);

    sub->state_542c = -1;
    sub->state_5428 = -1;
    sub->state_5434 = 0;
    sub->state_5438 = 0;
    sub->state_53fc = 0;
    sub->state_5400 = 0;
    sub->state_5468 = 0x1E78;
    sub->state_546c = 0x50;
    sub->state_5470 = 0x50;
    sub->state_5474 = 0x50;
    sub->state_5488 = 0x3C;

    ext = field_zt_unpack_ptr(sub->ext_data_5384);
    pair_ptr_slot = field_zt_unpack_ptr(ext->ptr_slot_2520);
    Field_GetOrSetField_046(field_zt_unpack_ptr(*pair_ptr_slot));

    ext = field_zt_unpack_ptr(sub->ext_data_5384);
    pair_ptr_slot = field_zt_unpack_ptr(ext->ptr_slot_2520);
    Field_GetOrSetField_022(field_zt_unpack_ptr(*pair_ptr_slot));

    sub->state_544c = 1;
    Event_GetOrSetField_006(sub->event_ctx_0010);
    Core_ProcessStep_011(sub->core_ctx_0370);
    Camera_UpdateHelper_012(sub->cam_ctx_0170);
    Save_ProcessStep_003(g_VtableBuffer_001, val_b, val_c);

    /* Core_UpdateHelper_039 is declared (void) in game_protos.h; forwards 5 args + 3 zeros to Core_ThreadSemaManage_005. */
    Core_ThreadSemaManage_005(
        field_zt_pack_fn(Menu_ProcessStep_024),
        0,
        4,
        field_zt_pack_ptr(&sub->ext_data_5384),
        0,
        0,
        0,
        0);

    g_FieldGpState_016 = 0U;
    sub->state_5430 = 0;
    return 0;
}

void Field_GetOrSetField_046(void *obj_a) {
    FieldZoneExtPair *pair = obj_a;

    pair->active_flag_3000 = 1;
    pair->clear_flag_2ffc = 0;
}

s32 Field_ProcessStep_054(void *obj_a) {
    FieldZoneSubContext *sub = obj_a;
    FieldZoneExtData *ext = field_zt_unpack_ptr(sub->ext_data_5384);

    Anim_UpdateHelper_014(ext->anim_bank_1180, 0);
    ext = field_zt_unpack_ptr(sub->ext_data_5384);
    Render_ProcessStep_169(ext->handle_251c);
    Actor_ProcessStep_032(sub->actor_list_5490);
    Render_UpdateHelper_057(field_zt_pack_ptr(sub->render_ctx_0820));

    ext = field_zt_unpack_ptr(sub->ext_data_5384);
    Render_ProcessStep_200(ext->ptr_slot_2520);
    Render_UpdateHelper_054(
        field_zt_pack_ptr(sub->render_slot_538c),
        field_zt_pack_ptr(sub->cam_pairs_5390));
    Render_GetOrSetField_041(field_zt_pack_ptr(g_ActorWorldTable), 0x1E);
    Actor_UpdateHelper_022(g_VtableBuffer_001);
    g_FieldGpState_016 = 0U;
    return 0;
}
