/* Actor state machine behaviors for secondary NPCs and collision/audio reactions. */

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
#include "actor/actor_core_c.h"

static void *actor_c_decode_ptr(s32 addr) {
    uintptr_t raw = (uintptr_t)(u32)addr;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static s32 actor_c_encode_ptr(void *obj) {
    uintptr_t raw = 0;

    memcpy(&raw, &obj, sizeof(raw));
    return (s32)(u32)raw;
}

static void actor_c_calc_pan(MichActorCoreCUnit *self, s16 *pan_left, s16 *pan_right) {
    f32 pos[3];

    pos[0] = self->pos_1380[0];
    pos[1] = self->pos_1380[1];
    pos[2] = self->pos_1380[2];
    Core_GetOrSetField_037();
    Actor_TrigCalc_001(0x3FFF, actor_c_encode_ptr(pos),
                       actor_c_encode_ptr(pan_left), actor_c_encode_ptr(pan_right),
                       7, 100.0f, 1000.0f);
    Core_GetOrSetField_038();
}

static void actor_c_play_sfx(s32 bank, s32 sfx_id, s16 pan_left, s16 pan_right) {
    MichRectConfig rect;

    ViewportRect_InitDefault(&rect);
    rect.origin_x = bank;
    rect.origin_y = sfx_id;
    Audio_ProcessStep_009(actor_c_encode_ptr(&rect), (s32)pan_left, (s32)pan_right);
}

static s32 actor_c_get_slot_state(MichActorCoreCUnit *self) {
    s32 res = Actor_GetOrSetField_037(actor_c_encode_ptr(self));
    u32 slot = ResourceHandle_GetSlotValue(actor_c_decode_ptr(res), 0);

    return Actor_GetOrSetField_036(actor_c_decode_ptr((s32)slot));
}

static u32 actor_c_run_col_step(MichActorCoreCUnit *self) {
    f32 pos_q[4];
    f32 zero_q[4];

    pos_q[0] = self->pos_1380[0];
    pos_q[1] = self->pos_1380[1];
    pos_q[2] = self->pos_1380[2];
    pos_q[3] = 1.0f;
    zero_q[0] = 0.0f;
    zero_q[1] = 0.0f;
    zero_q[2] = 0.0f;
    zero_q[3] = 1.0f;

    Core_GetOrSetField_037();
    Anim_ProcessStep_029(actor_c_encode_ptr(self->col_d20),
                         actor_c_encode_ptr(pos_q),
                         actor_c_encode_ptr(zero_q),
                         1);
    Core_GetOrSetField_038();
    return self->col_flags_d48 >> 27;
}

static f32 actor_c_dist_to_target(MichActorCoreCUnit *self) {
    f32 target_pos[3];
    f32 dx;
    f32 dz;
    f32 dist;

    Audio_GetOrSetField_043(actor_c_decode_ptr(self->target_db8), target_pos);
    dx = target_pos[0] - self->pos_1380[0];
    dz = target_pos[2] - self->pos_1380[2];
    dist = sqrtf((dz * dz) + (dx * dx));
    self->dist_13f8 = dist;
    return dist;
}

static void actor_c_state13_fall_step(MichActorCoreCUnit *self) {
    MichActorCoreCInfo *info = actor_c_decode_ptr(self->info_db0);
    f32 probe[3];
    f32 wall[3];

    if (info->mode_10 == 0xD) {
        return;
    }
    if (self->timer_140c-- > 0) {
        return;
    }

    probe[0] = self->pos_1380[0] + (8.0f * sinf(self->yaw_13e4));
    probe[1] = self->pos_1380[1] + self->vel_y_13f0;
    probe[2] = self->pos_1380[2] + (8.0f * cosf(self->yaw_13e4));
    self->vel_y_13f0 -= 4.0f;
    Actor_UpdateHelper_017(actor_c_encode_ptr(self), actor_c_encode_ptr(probe));

    if (Actor_ProcessStep_059(self) == 0) {
        return;
    }

    Render_GetOrSetField_057(actor_c_decode_ptr(self->render_dbc), wall);
    if (wall[1] > 0.0f || probe[1] < 0.0f) {
        f32 scale = Render_GetOrSetField_056(actor_c_decode_ptr(self->render_dbc));

        if (self->step_count_1420++ > 0) {
            probe[0] = self->alt_pos_138c[0] + (self->vel_13b0[0] * scale);
            probe[1] = self->alt_pos_138c[1] + (self->vel_13b0[1] * scale) + 5.0f;
            probe[2] = self->alt_pos_138c[2] + (self->vel_13b0[2] * scale);
            Actor_UpdateHelper_017(actor_c_encode_ptr(self), actor_c_encode_ptr(probe));
            self->vel_y_13f0 = 0.0f;
            Actor_UpdateHelper_019(self, 1);
            self->state_13fc = 4;
        } else {
            self->vel_y_13f0 *= -0.5f;
            probe[0] = self->alt_pos_138c[0] + (self->vel_13b0[0] * scale);
            probe[1] = (self->alt_pos_138c[1] + (self->vel_13b0[1] * scale)) + self->vel_y_13f0;
            probe[2] = self->alt_pos_138c[2] + (self->vel_13b0[2] * scale);
            Actor_UpdateHelper_017(actor_c_encode_ptr(self), actor_c_encode_ptr(probe));
        }
    } else if (wall[0] > 0.0f || wall[2] > 0.0f) {
        Actor_ProcessStep_038(actor_c_encode_ptr(self),
                              self->alt_pos_138c[0],
                              self->alt_pos_138c[1],
                              self->alt_pos_138c[2]);
    }
}

static void actor_c_state53_substate(MichActorCoreCUnit *self, s16 pan_left, s16 pan_right) {
    s32 slot_state;

    if (self->sub_state_1400 == 0) {
        self->move_speed_13ec = 1.5f;
        slot_state = actor_c_get_slot_state(self);
        if (slot_state == 0x14) {
            actor_c_play_sfx(ACTOR_C_SFX_BANK_A, 0x0A, pan_left, pan_right);
        } else if (slot_state == 0x02) {
            actor_c_play_sfx(ACTOR_C_SFX_BANK_A, 0x09, pan_left, pan_right);
        }
        if (self->timer_140c-- == 0) {
            self->sub_state_1400 = 2;
            self->anim_id_141c = 2;
            Render_ProcessStep_116(actor_c_encode_ptr(self), self->anim_id_141c, 0, 0, 0);
        }
        slot_state = actor_c_get_slot_state(self);
        if (slot_state == 0x4E || slot_state == 0x26) {
            actor_c_play_sfx(ACTOR_C_SFX_BANK_A, 0x09 + (rand() & 3), pan_left, pan_right);
        }
    } else if (self->sub_state_1400 == 1) {
        self->move_speed_13ec = 4.0f;
        slot_state = actor_c_get_slot_state(self);
        if (slot_state == 0x0A) {
            actor_c_play_sfx(ACTOR_C_SFX_BANK_A, 0x02, pan_left, pan_right);
        } else if (slot_state == 0x00) {
            actor_c_play_sfx(ACTOR_C_SFX_BANK_A, 0x01, pan_left, pan_right);
        }
        if (Actor_UpdateHelper_025(actor_c_encode_ptr(self)) != 0) {
            self->sub_state_1400 = 1;
            self->timer_140c = ((rand() % 0x64) * 2) + 0x78;
            Actor_ProcessStep_064(self);
            Actor_TrigCalc_016(self, 1);
        }
    } else if (self->sub_state_1400 == 2) {
        slot_state = actor_c_get_slot_state(self);
        if (slot_state == 0x28 || slot_state == 0x0A) {
            actor_c_play_sfx(ACTOR_C_SFX_BANK_A, 0x21, pan_left, pan_right);
        }
        if (Actor_UpdateHelper_025(actor_c_encode_ptr(self)) != 0) {
            void *target = actor_c_decode_ptr(self->target_db8);

            if (Actor_GetOrSetField_035(target) < 0) {
                Audio_ProcessStep_054(target);
            }
            self->anim_id_141c = 3;
            Render_ProcessStep_114(actor_c_encode_ptr(self), self->anim_id_141c);
            if (Actor_GetOrSetField_035(target) >= 0) {
                Audio_GetOrSetField_055(target, 0xC, 0, 0);
                Actor_UpdateHelper_022(g_VtableBuffer_001);
                Actor_GetOrSetField_047(target);
                Actor_UpdateHelper_021(target, self->yaw_13e4, 5.0f);
            }
            self->state_13fc = 7;
            if (Actor_GetOrSetField_035(target) < 0) {
                Audio_ProcessStep_054(target);
                Actor_GetOrSetField_034(target, 0);
            }
        }
    }
}

s32 Actor_ProcessStep_052(void *obj_a) {
    MichActorCoreCUnit *self = obj_a;
    s16 pan_left;
    s16 pan_right;
    s32 run_anim = 0;

    actor_c_calc_pan(self, &pan_left, &pan_right);

    switch (self->state_13fc) {
        case 0:
        case 2:
            Actor_UpdateHelper_019(self, 0);
            break;
        case 1:
            Actor_ProcessStep_055(self);
            Actor_UpdateHelper_019(self, 1);
            self->anim_id_141c = 3;
            Render_ProcessStep_116(actor_c_encode_ptr(self), self->anim_id_141c, 0, 0, 0);
            break;
        case 3:
            if (Actor_UpdateHelper_025(actor_c_encode_ptr(self)) != 0) {
                self->state_13fc = 4;
                Actor_ProcessStep_061(self);
            }
            run_anim = 1;
            break;
        case 4:
            Actor_ProcessStep_056(actor_c_encode_ptr(self));
            Actor_ProcessStep_064(self);
            Actor_GetOrSetField_009();
            run_anim = 1;
            break;
        case 5:
            Actor_TrigCalc_016(self, 1);
            Actor_GetOrSetField_009();
            run_anim = 1;
            break;
        case 6:
            if (Actor_UpdateHelper_025(actor_c_encode_ptr(self)) != 0) {
                self->state_13fc = 4;
            } else {
                Actor_GetOrSetField_009();
            }
            run_anim = 1;
            break;
        case 7:
        case 8:
            run_anim = 1;
            break;
        case 9:
            self->state_13fc = 4;
            run_anim = 1;
            break;
        default:
            break;
    }

    if (run_anim == 0) {
        return 0;
    }

    for (;;) {
        f32 pos_80[3];

        Render_UpdateHelper_035(self);
        if (actor_c_run_col_step(self) == 0U) {
            break;
        }
        Actor_ProcessStep_066(self);
        self->col_flags_d48 &= ACTOR_C_COL_MASK;
        pos_80[0] = self->pos_1380[0];
        pos_80[1] = self->pos_1380[1];
        pos_80[2] = self->pos_1380[2];
        Render_ProcessStep_124(actor_c_encode_ptr(g_ActorWorldTable), self->cam_dc0, actor_c_encode_ptr(pos_80));
        actor_c_play_sfx(ACTOR_C_SFX_BANK_A, 0x11 + (rand() % 3), pan_left, pan_right);

        if (actor_c_dist_to_target(self) > 150.0f) {
            Actor_ProcessStep_064(self);
        }
        Actor_GetOrSetField_009();
    }
    return 0;
}

s32 Actor_TrigCalc_013(void *obj_a) {
    MichActorCoreCUnit *self = obj_a;
    s16 pan_left;
    s16 pan_right;
    s32 run_anim = 0;

    actor_c_calc_pan(self, &pan_left, &pan_right);

    switch (self->state_13fc) {
        case 0:
            Actor_UpdateHelper_019(self, 0);
            self->hit_count_1418 = 0;
            break;
        case 1: {
            MichActorCoreCCtrl *ctrl = actor_c_decode_ptr(self->ctrl_dc8);

            Actor_ProcessStep_055(self);
            Actor_UpdateHelper_019(self, 1);
            self->cam_dc0 = Camera_ProcessStep_005(
                actor_c_decode_ptr(Render_UpdateHelper_034(actor_c_encode_ptr(self))),
                ACTOR_C_CAM_TAG_A);
            self->sound_1430.id_00 = Actor_GetOrSetField_050(ctrl->se_bank_id_2530);
            self->sound_1430.state_04 = 0;
            Audio_ProcessStep_007(actor_c_encode_ptr(&self->sound_1430));
            break;
        }
        case 2:
            Actor_UpdateHelper_019(self, 0);
            Audio_UpdateHelper_005(actor_c_encode_ptr(&self->sound_1430));
            break;
        case 3:
            actor_c_state13_fall_step(self);
            run_anim = 1;
            break;
        case 4: {
            MichActorCoreCCtrl *ctrl = actor_c_decode_ptr(self->ctrl_dc8);
            MichActorCoreCTargetLink *link = actor_c_decode_ptr(ctrl->target_link_2520);

            Actor_ProcessStep_056(actor_c_encode_ptr(self));
            self->target_db8 = link->target_04;
            Actor_ProcessStep_064(self);
            run_anim = 1;
            break;
        }
        case 5: {
            MichActorCoreCCtrl *ctrl = actor_c_decode_ptr(self->ctrl_dc8);
            MichActorCoreCTargetLink *link = actor_c_decode_ptr(ctrl->target_link_2520);

            Actor_ProcessStep_057(actor_c_encode_ptr(self), 3000.0f);
            self->target_db8 = link->target_04;
            Actor_TrigCalc_016(self, 0);
            run_anim = 1;
            break;
        }
        case 6:
            self->timer_140c++;
            if (Actor_UpdateHelper_025(actor_c_encode_ptr(self)) == 0) {
                if (Actor_UpdateHelper_025(actor_c_encode_ptr(self)) != 0) {
                    Audio_UpdateHelper_005(actor_c_encode_ptr(&self->sound_1430));
                    self->state_13fc = 1;
                } else {
                    self->state_13fc = 4;
                }
            } else {
                MichActorCoreCCtrl *ctrl = actor_c_decode_ptr(self->ctrl_dc8);
                f32 dist = actor_c_dist_to_target(self);

                if (dist > 100.0f) {
                    Actor_ProcessStep_064(self);
                    self->pos_1380[0] -= 100000.0f;
                } else if (self->timer_140c >= 0x12D &&
                           Actor_UpdateHelper_035(ctrl->event_host_2524) == 0) {
                    self->anim_id_141c = 0;
                    Render_ProcessStep_115(actor_c_encode_ptr(self), 0, 0, 1);
                    Actor_ProcessStep_067(self);
                    self->state_13fc = 4;
                } else {
                    if (Actor_UpdateHelper_025(actor_c_encode_ptr(self)) != 0) {
                        Audio_UpdateHelper_005(actor_c_encode_ptr(&self->sound_1430));
                    }
                    self->state_13fc = 2;
                }
            }
            run_anim = 1;
            break;
        case 7:
            run_anim = 1;
            break;
        case 8:
            if (Actor_UpdateHelper_025(actor_c_encode_ptr(self)) != 0) {
                Audio_UpdateHelper_005(actor_c_encode_ptr(&self->sound_1430));
                self->state_13fc = 2;
            } else if (Actor_UpdateHelper_025(actor_c_encode_ptr(self)) != 0) {
                Audio_UpdateHelper_005(actor_c_encode_ptr(&self->sound_1430));
                self->state_13fc = 1;
            } else {
                self->state_13fc = 4;
            }
            run_anim = 1;
            break;
        case 9:
            self->state_13fc = 4;
            run_anim = 1;
            break;
        case 10:
            if (Actor_UpdateHelper_025(actor_c_encode_ptr(self)) != 0) {
                Audio_UpdateHelper_005(actor_c_encode_ptr(&self->sound_1430));
                self->state_13fc = 1;
            } else {
                self->state_13fc = 4;
            }
            run_anim = 1;
            break;
        default:
            break;
    }

    if (run_anim == 0) {
        return 0;
    }

    Render_UpdateHelper_035(self);
    if (self->state_13fc == 10) {
        self->pos_1380[0] -= 100000.0f;
    }
    if (actor_c_run_col_step(self) != 0U) {
        MichActorCoreCCtrl *ctrl = actor_c_decode_ptr(self->ctrl_dc8);
        f32 pos_160[3];
        s32 sfx_bank;

        Actor_ProcessStep_066(self);
        pos_160[0] = self->pos_1380[0];
        pos_160[1] = self->pos_1380[1];
        pos_160[2] = self->pos_1380[2];
        Render_ProcessStep_124(actor_c_encode_ptr(g_ActorWorldTable), self->cam_dc0, actor_c_encode_ptr(pos_160));
        sfx_bank = (ctrl->stage_id_2580 == 2 && ctrl->scene_id_2584 == 5)
                       ? ACTOR_C_SFX_BANK_B
                       : ACTOR_C_SFX_BANK_A;
        actor_c_play_sfx(sfx_bank, 0x11 + (rand() % 3), pan_left, pan_right);

        if (ctrl->stage_id_2580 == 4) {
            if (ctrl->scene_id_2584 == 4) {
                self->state_13fc = (self->hit_count_1418++ < 2) ? 10 : 8;
            } else {
                self->state_13fc = 8;
            }
        } else {
            actor_c_play_sfx(ACTOR_C_SFX_BANK_A, 0x11 + (rand() % 3), pan_left, pan_right);
            self->state_13fc = 8;
        }
        self->col_flags_d48 &= ACTOR_C_COL_MASK;
    }
    return 0;
}

s32 Actor_ProcessStep_053(void *obj_a) {
    MichActorCoreCUnit *self = obj_a;
    s16 pan_left;
    s16 pan_right;
    s32 run_anim = 0;

    actor_c_calc_pan(self, &pan_left, &pan_right);

    switch (self->state_13fc) {
        case 0:
        case 2:
            Actor_UpdateHelper_019(self, 0);
            break;
        case 1:
            Actor_ProcessStep_055(self);
            self->timer_140c = 0x3C;
            self->cam_dc0 = Camera_ProcessStep_005(
                actor_c_decode_ptr(Render_UpdateHelper_034(actor_c_encode_ptr(self))),
                ACTOR_C_CAM_TAG_AGOG);
            self->sound_1430.id_00 = ACTOR_C_SFX_BANK_A;
            self->sound_1430.state_04 = 0;
            Audio_ProcessStep_007(actor_c_encode_ptr(&self->sound_1430));
            break;
        case 3:
            Audio_ProcessStep_010(actor_c_encode_ptr(&self->sound_1430), (s32)pan_left, (s32)pan_right);
            if (self->timer_140c-- == 0) {
                Audio_UpdateHelper_005(actor_c_encode_ptr(&self->sound_1430));
                Actor_UpdateHelper_019(self, 1);
                self->state_13fc = 4;
            }
            run_anim = 1;
            break;
        case 4:
            Actor_ProcessStep_056(actor_c_encode_ptr(self));
            Actor_ProcessStep_064(self);
            self->sub_state_1400 = 0;
            self->timer_140c = ((rand() % 0x3C) * 2) + 0x78;
            run_anim = 1;
            break;
        case 5:
            actor_c_state53_substate(self, pan_left, pan_right);
            run_anim = 1;
            break;
        case 6:
            if (actor_c_get_slot_state(self) == 0x0A) {
                actor_c_play_sfx(ACTOR_C_SFX_BANK_A, 0x1E + (rand() & 3), pan_left, pan_right);
            }
            run_anim = 1;
            break;
        case 7: {
            void *target = actor_c_decode_ptr(self->target_db8);

            if (Actor_GetOrSetField_035(target) < 0) {
                Audio_ProcessStep_054(target);
                Actor_GetOrSetField_034(target, 0);
            }
            run_anim = 1;
            break;
        }
        default:
            break;
    }

    if (run_anim == 0) {
        return 0;
    }

    Actor_TrigCalc_017(self);
    if (Actor_UpdateHelper_025(actor_c_encode_ptr(self)) != 0) {
        self->anim_id_141c = 4;
        Render_ProcessStep_114(actor_c_encode_ptr(self), self->anim_id_141c);
        Actor_ProcessStep_057(actor_c_encode_ptr(self), 300.0f);
        Actor_ProcessStep_064(self);
        self->sub_state_1400 = 0;
        self->timer_140c = ((rand() % 0x3C) * 2) + 0x78;
    }

    actor_c_run_col_step(self);
    Actor_GetOrSetField_009();
    Core_GetOrSetField_008(self->shadow_dcc,
                           self->pos_1380[0],
                           self->pos_1380[1] + 100.0f,
                           self->pos_1380[2],
                           self->yaw_13e4,
                           self->move_speed_13ec);
    Render_UpdateHelper_035(self);

    if ((self->col_flags_d48 >> 27) != 0U) {
        self->col_flags_d48 &= ACTOR_C_COL_MASK;
        Actor_ProcessStep_057(actor_c_encode_ptr(self), 2000.0f);
        Actor_ProcessStep_064(self);
    }
    return 0;
}
