/* Font glyph quad submission and event script host lifecycle helpers. */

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
#include "actor/combat_hit_c.h"

static void *actor_decode_ptr(s32 handle) {
    uintptr_t raw = (uintptr_t)(u32)handle;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static s32 actor_encode_ptr(const void *obj) {
    uintptr_t raw = 0;

    memcpy(&raw, &obj, sizeof(raw));
    return (s32)(u32)raw;
}

static u16 actor_float_to_gs_u16(f32 val) {
    u32 bits;

    if (val >= ACTOR_GS_FLOAT_TO_U16_MAX) {
        bits = ((u32)(s32)(val - ACTOR_GS_FLOAT_TO_U16_MAX)) | ACTOR_GS_U16_SIGN_BIT;
    } else {
        bits = (u32)(s32)val;
    }
    return (u16)(bits & 0xFFFFU);
}

static void actor_write_font_vertex(
    MichActorFontVertex *v,
    const u8 color[4],
    f32 u,
    f32 v_coord,
    f32 x,
    f32 y
) {
    v->r = color[0];
    v->g = color[1];
    v->b = color[2];
    v->a = color[3];
    v->u = u;
    v->v = v_coord;
    v->q = 1.0f;
    v->x = actor_float_to_gs_u16(x);
    v->y = actor_float_to_gs_u16(y);
    v->z = -1;
}

f32 Actor_ProcessStep_100(void *obj_a, s32 val_b, s32 val_c, s32 val_d) {
    MichActorFontRenderer *self = obj_a;
    MichActorFontGlyph *glyphs = actor_decode_ptr((s32)self->glyphs_addr);
    MichActorFontVertex *vbuf = actor_decode_ptr((s32)self->vbuf_addr[g_RenderViewContext]);
    s32 glyph_idx = (s16)val_b;
    MichActorFontGlyph *glyph = &glyphs[glyph_idx];
    MichActorFontVertex *tri0 = &vbuf[self->quad_count * 6];
    MichActorFontVertex *tri1 = &tri0[3];
    s32 x_off_scaled = (s32)(0.5f + self->scale_x * (f32)glyph->x_offset);
    s32 w_scaled = (s32)(0.5f + self->scale_x * (f32)(u32)glyph->width);
    s32 h_scaled = (s32)(0.5f + (f32)self->line_height * self->scale_y);
    f32 x0 = (f32)(((val_c + x_off_scaled) << 4) + ACTOR_GS_TEXT_X_ORIGIN);
    f32 x1 = x0 + (f32)(w_scaled << 4);
    f32 y0 = (f32)((val_d << 4) + ((4096 - (s32)g_MathBuffer_001) << 3));
    f32 y1 = y0 + (f32)(h_scaled << 3);

    actor_write_font_vertex(&tri0[0], self->color, glyph->u0, glyph->v0, x0, y0);
    actor_write_font_vertex(&tri0[1], self->color, glyph->u1, glyph->v0, x1, y0);
    actor_write_font_vertex(&tri0[2], self->color, glyph->u0, glyph->v1, x0, y1 - 1.0f);

    actor_write_font_vertex(&tri1[0], self->color, glyph->u1, glyph->v1, x1, y1);
    actor_write_font_vertex(&tri1[1], self->color, glyph->u0, glyph->v1, x0, y1);
    actor_write_font_vertex(&tri1[2], self->color, glyph->u1, glyph->v0, x1, y0);

    self->quad_count++;
    return glyph->v1;
}

f32 Actor_ProcessStep_101(s32 val_a, void *obj_b, s32 val_c, s32 val_d) {
    MichActorFontRenderer *atlas = actor_decode_ptr(val_a);
    MichActorFontGlyph *glyphs = actor_decode_ptr((s32)atlas->glyphs_addr);
    const s16 *text = obj_b;
    s32 cursor_x = 0;
    s32 y_pos = val_d;

    if (text == NULL) {
        return 0.0f;
    }

    if (g_MovieGpState_038 == 0U) {
        y_pos += 0x16;
    }

    while (*text != 0) {
        s32 ch = *text;
        Actor_ProcessStep_100(atlas, ch, val_c + cursor_x, y_pos);
        cursor_x += (s32)(0.5f + atlas->scale_x * (f32)(u32)glyphs[ch].advance);
        text++;
    }
    return 0.0f;
}

s32 Actor_ProcessStep_102(s32 val_a, s32 val_b, s32 val_c, s32 val_d) {
    void *text = actor_decode_ptr(val_b);

    if (text == NULL) {
        return 0;
    }

    {
        s32 total_width = Actor_ProcessStep_103(actor_decode_ptr(val_a), text);
        s32 x_start = val_c + ((-total_width) / 2);

        Actor_ProcessStep_101(val_a, text, x_start, val_d);
    }
    return 0;
}

s32 Actor_ProcessStep_103(void *obj_a, void *obj_b) {
    MichActorFontRenderer *atlas = obj_a;
    MichActorFontGlyph *glyphs = actor_decode_ptr((s32)atlas->glyphs_addr);
    const s16 *text = obj_b;
    s32 total_width = 0;

    while (*text != 0) {
        s32 ch = *text;
        total_width += (s32)(0.5f + atlas->scale_x * (f32)(u32)glyphs[ch].advance);
        text++;
    }
    return total_width;
}

s32 Actor_ProcessStep_104(void *obj_a, s32 val_b) {
    MichActorFontRenderer *self = obj_a;

    if (self->quad_count != 0) {
        Audio_UpdateHelper_015(self->pkt_hdr_90, self->quad_count * 2);
    }
    Audio_GetOrSetField_020(actor_encode_ptr(self->pkt_hdr_90), val_b);
    Audio_GetOrSetField_012(actor_encode_ptr(self->gif_tag_b0), val_b);
    self->quad_count = 0;
    Audio_GetOrSetField_016(actor_encode_ptr(self->tex0_110), val_b);
    Audio_GetOrSetField_018(actor_encode_ptr(self->clamp_170), val_b);
    return Audio_GetOrSetField_014(actor_encode_ptr(self->alpha_1d0), val_b);
}

s32 Actor_ProcessStep_105(void *obj_a) {
    MichActorScriptHost *self = obj_a;

    self->vec_00[0] = 0.0f;
    self->vec_00[1] = 0.0f;
    self->vec_00[2] = 0.0f;
    self->vec_00[3] = 1.0f;
    memset(self->reserved_10, 0, sizeof(self->reserved_10));
    Actor_UpdateHelper_037(self);

    self->timer_active = 0U;
    self->timer_target = -1;
    self->timer_seconds = 0;
    self->archive_addr = 0U;
    self->event_table_addr = 0U;
    self->script_data_addr = 0U;
    self->pending_reset_78 = 0U;
    self->current_event_id = -1;
    self->event_count = 0;
    self->default_pc = 0;
    self->load_state = 0;
    self->voice_pending_5f9 = 0U;
    self->show_window_5fa = 0U;
    self->slot_5fc = 0;
    self->regs_5cc[0] = 0;
    self->regs_5cc[1] = 0;
    self->regs_5cc[2] = 0;
    self->regs_5cc[3] = 0;
    self->regs_5cc[4] = 0;
    self->regs_5cc[5] = 0;
    self->regs_5cc[6] = 0;
    self->slot_5e8 = -1;
    self->slot_5f0 = 0;
    self->slot_5f4 = 0;
    self->stage_arg_870 = 0;

    Actor_ProcessStep_096(self->primary_flags);
    Actor_ProcessStep_096(self->secondary_flags);
    self->active_flags_addr = (u32)actor_encode_ptr(self->primary_flags);

    /* TODO: game_protos.h declares 0-arg Audio_GetOrSetField_013/015/017; binary sets $a0 to audio_slot_610/670/6d0. */
    Audio_GetOrSetField_015();
    Audio_UpdateHelper_012(actor_encode_ptr(self->audio_slot_610));
    Audio_ProcessStep_014(self->audio_slot_610, 0);

    Audio_GetOrSetField_017();
    Audio_UpdateHelper_013(actor_encode_ptr(self->audio_slot_670));
    Audio_ProcessStep_015(self->audio_slot_670, 0);

    Audio_GetOrSetField_013();
    Audio_UpdateHelper_011(actor_encode_ptr(self->audio_slot_6d0));
    Audio_ProcessStep_013(self->audio_slot_6d0, 0);

    self->is_pal_5f8 = 0U;
    self->slot_600 = 0;
    Actor_UpdateHelper_033(actor_encode_ptr(self));
    return 0;
}

s32 Actor_ProcessStep_106(void *obj_a) {
    MichActorScriptHost *self = obj_a;

    if (self->archive_addr != 0U) {
        Boot_ProcessStep_009((s32)self->archive_addr);
    }
    self->archive_addr = 0U;
    self->event_table_addr = 0U;
    self->script_data_addr = 0U;
    self->event_count = 0;
    self->default_pc = 0;
    self->load_state = 0;
    self->voice_pending_5f9 = 0U;
    self->show_window_5fa = 0U;
    self->slot_5fc = 0;

    Actor_UpdateHelper_032(self->primary_flags);
    Actor_UpdateHelper_032(self->secondary_flags);
    return 0;
}

void Actor_UpdateHelper_033(s32 val_a) {
    MichActorScriptHost *self = actor_decode_ptr(val_a);

    Actor_ProcessStep_097(self->primary_flags, 0x3840, 8, 8, 0x329E);
    Actor_ProcessStep_097(self->secondary_flags, 0x3840, 8, 8, 0x329E);
}

s32 Actor_ProcessStep_107(void *obj_a, s32 val_b, s32 val_c) {
    MichActorScriptHost *self = obj_a;

    self->stage_arg_870 = val_c;
    switch (self->load_state) {
        case 0: {
            s32 req = Core_ProcessStep_063(actor_decode_ptr(val_b), val_c, &self->archive_addr, 0);
            g_ActorGpState_005 = (u32)req;
            if (req < 0) {
                return 0;
            }
            self->load_state = 1;
            return 0;
        }
        case 1:
            if (Core_UpdateHelper_016((s32)g_ActorGpState_005) != 0) {
                self->load_state = 2;
            }
            return 0;
        case 2: {
            Actor_ProcessStep_098(self->primary_flags, (s32)self->archive_addr, 0, 0);
            if (Actor_GetOrSetField_074(self->primary_flags) != 3) {
                return 0;
            }
            {
                const MichArchiveHeader *archive = actor_decode_ptr((s32)self->archive_addr);
                u32 entry_off = Archive_GetEntryOffset(archive, 1);
                void *entry_raw = actor_decode_ptr((s32)entry_off);
                MichActorScrHeader *scr = entry_raw;

                if (scr->magic[0] == 'S' && scr->magic[1] == 'C' && scr->magic[2] == 'R') {
                    s32 i;
                    void *tail_raw = &scr->entries[scr->event_count];
                    s32 *size_word = tail_raw;

                    self->event_count = scr->event_count;
                    self->event_table_addr = (u32)actor_encode_ptr(scr->entries);
                    self->default_pc = size_word[0];
                    self->script_data_addr = (u32)actor_encode_ptr(&size_word[1]);
                    self->started_flag_858 = 0;

                    for (i = 0; i < 32; i++) {
                        self->array_7d8[i] = 0;
                    }

                    Actor_ProcessStep_108(self);
                    Actor_ProcessStep_099(self->primary_flags, 0x3840, 0x329E);
                    self->load_state = 3;
                    scePrintf("Script Ready!  EvCount %d, Size %d\n\n", self->event_count, self->default_pc);
                    return 0;
                }
            }
            break;
        }
        case 3:
            return 0;
        default:
            break;
    }

    Boot_ProcessStep_009((s32)self->archive_addr);
    self->archive_addr = 0U;
    self->load_state = 4;
    return 0;
}

s32 Actor_GetOrSetField_074(void *obj_a) {
    MichActorScriptHost *self = obj_a;

    return self->timer_target;
}

void Actor_GetOrSetField_075(void *obj_a, s32 val_b) {
    MichActorScriptHost *self = obj_a;

    self->slot_5fc = val_b;
    self->active_flags_addr = (u32)actor_encode_ptr(self->primary_flags);
}

s32 Actor_ProcessStep_108(void *obj_a) {
    MichActorScriptHost *self = obj_a;
    s32 i;

    self->script_pc = 0;
    self->slot_798 = 0;
    self->slot_79c = 0;
    self->slot_7a0 = 0;
    self->slot_7a4 = 0;
    self->float_7a8 = 128.0f;
    self->slot_85c = 0;
    self->slot_868 = 0;
    self->slot_86c = 0;
    for (i = 0; i < 8; i++) {
        self->slots_7b0[i] = 0;
        self->slots_24[i] = 0;
    }
    self->cond_flag_7d0 = 0U;
    self->choice_cursor_7d1 = 0U;
    self->choice_count_7d2 = 0U;
    self->active_flag_7d4 = 0;
    Event_ProcessStep_010(self, 0);
    Event_GetOrSetField_005(self);
    Actor_GetOrSetField_075(self, 0);
    self->show_window_5fa = 0U;
    self->script_running = 1U;
    return 0;
}

s32 Actor_ProcessStep_109(void *obj_a, s32 val_b) {
    MichActorScriptHost *self = obj_a;
    s32 event_id = (s16)val_b;
    s32 pc;

    self->enqueue_enabled = 0;
    pc = (s16)Actor_UpdateHelper_034(self, val_b);
    self->script_pc = pc;
    if (pc >= 0) {
        self->current_event_id = event_id;
    } else {
        scePrintf("Akan!!  Event_%d Not Found\n", event_id);
        self->script_pc = self->default_pc;
        self->active_flag_7d4 = 0;
    }
    return 0;
}

s32 Actor_UpdateHelper_034(void *obj_a, s32 val_b) {
    MichActorScriptHost *self = obj_a;
    MichActorEventEntry *entries = actor_decode_ptr((s32)self->event_table_addr);
    s32 target_id = (s16)val_b;
    s32 i;

    for (i = 0; i < self->event_count; i++) {
        if (entries[i].event_id == target_id) {
            return entries[i].entry_pc;
        }
    }
    return -1;
}

s32 Actor_UpdateHelper_035(s32 val_a) {
    MichActorScriptHost *self = actor_decode_ptr(val_a);

    Actor_UpdateHelper_036(self);
    return (self->active_flag_7d4 != 0) ? 1 : 0;
}

s32 Actor_UpdateHelper_036(void *obj_a) {
    MichActorScriptHost *self = obj_a;

    if (self->started_flag_858 == 0) {
        self->started_flag_858 = 1;
        self->timer_active = 0U;
        Actor_ProcessStep_109(self, 0);
        if (self->pending_reset_78 != 0U) {
            self->pending_reset_78 = 0U;
        }
        self->active_flag_7d4 = 1;
    }
    return 0;
}

void Actor_GetOrSetField_076(void *obj_a) {
    MichActorScriptHost *self = obj_a;
    (void)self;

    /* TODO: game_protos.h declares Core_UpdateHelper_039(void); binary passes (Actor_ProcessStep_110, 0, 11, self->stage_arg_870, 0). */
    Core_UpdateHelper_039();
}

s32 Actor_ProcessStep_110(s32 val_a) {
    MichActorThreadMsg *msg = actor_decode_ptr(val_a);
    void *router_raw = g_StageEntityState;
    MichAudioRouter *router = router_raw;
    s32 i;

    for (i = 0; i < 15; i++) {
        Core_ProcessStep_088(msg, 0, 0, 0);
    }

    if (msg->msg_type == ACTOR_MSG_AUDIO_A ||
        msg->msg_type == ACTOR_MSG_AUDIO_B ||
        msg->msg_type == ACTOR_MSG_AUDIO_C) {
        MichActorScriptHost *target = actor_decode_ptr((s32)msg->target_obj_addr);

        if (target->active_channel_flag != 0) {
            AudioRouter_SetActiveChannel(router, 2);
        } else {
            AudioRouter_SetActiveChannel(router, 0);
        }
    } else {
        AudioRouter_SetActiveChannel(router, 0);
    }

    Audio_UpdateHelper_028(actor_encode_ptr(g_StageEntityState));
    return Core_ProcessStep_087(msg);
}

s32 Actor_UpdateHelper_037(void *obj_a) {
    MichActorScriptHost *self = obj_a;
    s32 i;

    self->text_visible_20 = 0U;
    for (i = 0; i < 16; i++) {
        self->slots_24[i] = 0;
    }
    self->history_pad_66 = 0;
    self->history_count_64 = 0;
    return 0;
}
