/* Audio and scene event command dispatcher (opcodes 0x04..0xF1). */

#include <math.h>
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
#include "audio/audio_events.h"

static void *aev_unpack_ptr(s32 raw) {
    u64 wide = (u64)(u32)raw;
    void *ptr = NULL;
    memcpy(&ptr, &wide, sizeof(ptr));
    return ptr;
}

static s32 aev_pack_ptr(const void *ptr) {
    u32 raw = 0U;
    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)raw;
}

static void *aev_get_actor(const AudioEventSystem *self, s32 index) {
    const AudioEventActors *table = aev_unpack_ptr(self->actors_addr);
    return aev_unpack_ptr(table->actors[index]);
}

static AudioEventActors *aev_get_actor_table(const AudioEventSystem *self) {
    return aev_unpack_ptr(self->actors_addr);
}

static void aev_set_result(AudioEventSystem *self, s32 cond) {
    Render_GetOrSetField_084(self, (cond != 0) ? 1 : 0);
}

static void aev_handle_05(AudioEventSystem *self, s32 val_c, s32 val_d, s32 val_e) {
    const f32 *fargs = aev_unpack_ptr(val_e);
    if (val_c >= 0 && val_c <= 4) {
        /* Binary passes extra truncated fargs ints to Audio_GetOrSetField_056; omitted by game_protos.h. */
        (void)fargs;
        Audio_GetOrSetField_056(aev_get_actor(self, val_c), val_d);
    } else if (val_c == 10) {
        s32 x = (s32)fargs[0];
        s32 y = (s32)fargs[1];
        s32 z_nonzero = ((s32)fargs[2] != 0) ? 10 : 0;
        Actor_ProcessStep_036(Field_GetOrSetField_021(self->npc_mgr_cfc), 0, val_d, x, y, z_nonzero);
    }
}

static void aev_handle_1e(AudioEventSystem *self, s32 val_c, s32 val_e) {
    if (val_c >= 0 && val_c <= 4) {
        void *actor = aev_get_actor(self, val_c);
        Field_UpdateHelper_012(actor);
        Audio_UpdateHelper_034(actor, aev_unpack_ptr(val_e));
        if (val_c == 0) {
            Field_GetOrSetField_022(actor);
        } else if (val_c == 2) {
            Render_ProcessStep_214(aev_pack_ptr(actor), aev_unpack_ptr(val_e));
        }
    } else if (val_c >= 10 && val_c <= 14) {
        Actor_UpdateHelper_011(Field_GetOrSetField_021(self->npc_mgr_cfc), val_c - 10, val_e);
    }
}

static void aev_handle_1f(AudioEventSystem *self, s32 val_c, s32 val_e) {
    const f32 *fargs = aev_unpack_ptr(val_e);
    if (val_c == 0) {
        Audio_ProcessStep_071(aev_get_actor(self, 0), fargs[0], fargs[1]);
    } else if (val_c >= 1 && val_c <= 4) {
        Actor_UpdateHelper_021(aev_get_actor(self, val_c), fargs[0], fargs[1]);
    } else if (val_c >= 10 && val_c <= 14) {
        Actor_UpdateHelper_012(Field_GetOrSetField_021(self->npc_mgr_cfc), val_c - 10, fargs[0]);
    }
}

static void aev_handle_20(AudioEventSystem *self, s32 val_c, s32 val_d, s32 val_e) {
    if (val_c >= 0 && val_c <= 4) {
        Audio_UpdateHelper_055(aev_get_actor(self, val_c), aev_unpack_ptr(val_e), (f32)val_d);
    } else if (val_c >= 10 && val_c <= 14) {
        Actor_GetOrSetField_030(Field_GetOrSetField_021(self->npc_mgr_cfc), val_c - 10, val_d, val_e);
    }
}

static void aev_handle_21(AudioEventSystem *self, s32 val_c, s32 val_d) {
    if (val_c == 0) {
        Audio_GetOrSetField_051(aev_get_actor(self, 0), val_d);
    } else if (val_c >= 1 && val_c <= 4) {
        void *actor = aev_get_actor(self, val_c);
        AudioEventActors *table = aev_get_actor_table(self);
        Audio_GetOrSetField_051(actor, val_d);
        Actor_GetOrSetField_040(actor, val_d);
        if (val_c == 1) {
            Render_GetOrSetField_037(table->slot_1a60, val_d);
        } else if (val_c == 2) {
            Render_GetOrSetField_037(table->slot_2780, val_d);
        }
    }
}

static void aev_handle_2e(AudioEventSystem *self, s32 val_c, s32 val_d) {
    void *target_actor = NULL;
    f32 target_pos[4];
    f32 src_pos[4];

    if (val_c >= 0 && val_c <= 4) {
        target_actor = aev_get_actor(self, val_c);
    }

    if (val_d >= 0 && val_d <= 4) {
        Audio_GetOrSetField_044(aev_get_actor(self, val_d), src_pos);
    } else if (val_d >= 10 && val_d <= 14) {
        Actor_ProcessStep_034(Field_GetOrSetField_021(self->npc_mgr_cfc), val_d - 10, aev_pack_ptr(src_pos));
    }

    if (target_actor != NULL) {
        f32 angle;
        Audio_GetOrSetField_044(target_actor, target_pos);
        angle = atan2f(src_pos[0] - target_pos[0], src_pos[2] - target_pos[2]);
        Audio_UpdateHelper_054(target_actor, 5.0f, angle);
    } else {
        s32 npc_list = Field_GetOrSetField_021(self->npc_mgr_cfc);
        f32 angle;
        Actor_ProcessStep_034(npc_list, val_c - 10, aev_pack_ptr(target_pos));
        angle = atan2f(src_pos[0] - target_pos[0], src_pos[2] - target_pos[2]);
        Actor_UpdateHelper_014(Field_GetOrSetField_021(self->npc_mgr_cfc), val_c - 10, NULL, angle);
    }
}

static void aev_handle_30(AudioEventSystem *self, s32 val_c) {
    if (val_c == 10 || (val_c >= 11 && val_c <= 14)) {
        s32 step = Actor_ProcessStep_035(Field_GetOrSetField_021(self->npc_mgr_cfc), val_c - 10);
        Audio_UpdateHelper_053(aev_pack_ptr(aev_get_actor(self, 0)), step);
    } else {
        Audio_GetOrSetField_058(aev_get_actor(self, 0));
    }
}

static void aev_handle_4d(AudioEventSystem *self, s32 val_c, s32 val_d) {
    Audio_ProcessStep_107(g_MenuBuffer_023, (u16)val_c, (u8)val_d);
    self->state_3110 = val_d + 1;
    if (val_d == 0) {
        void *actor = aev_get_actor(self, 1);
        Render_GetOrSetField_065(actor, 1);
        Render_ProcessStep_118(actor, 0x2E);
    } else if (val_d == 1) {
        void *actor = aev_get_actor(self, 2);
        Render_GetOrSetField_065(actor, 1);
        Render_ProcessStep_118(actor, 0x0D);
    } else if (val_d == 2 || val_d == 3) {
        void *actor = aev_get_actor(self, val_d + 1);
        s32 kind = Actor_GetOrSetField_035(actor);
        if (kind == 0x19 || kind == 0x23 || kind == 0x31) {
            Render_GetOrSetField_065(actor, 1);
            Render_ProcessStep_118(actor, 1);
        } else if (kind == 0x3F) {
            Render_GetOrSetField_065(actor, 1);
            Render_ProcessStep_118(actor, 8);
        }
    }
}

static void aev_handle_98(AudioEventSystem *self, s32 val_c) {
    if (val_c == 0) {
        s32 i;
        AudioEventCdcWork *cdc = aev_unpack_ptr(Audio_GetOrSetField_086(self->zone_mgr_cdc));
        for (i = 0; i < 4; i++) {
            self->slots_30f4[i] = (FlagBitset_TestBit(aev_unpack_ptr(aev_pack_ptr(self)), 0x12 + i) != 0) ? 1 : 0;
        }
        cdc->mode_19624 = 0x0D;
        for (i = 0; i < 4; i++) {
            AudioEventCdcWork *cdc_loop = aev_unpack_ptr(Audio_GetOrSetField_086(self->zone_mgr_cdc));
            cdc_loop->slots_19600[i] = self->slots_30f4[i];
        }
        Field_ProcessStep_046(self->zone_mgr_cdc, 7);
    } else if (val_c >= 1 && val_c <= 7) {
        static const s32 kSlotIds[7] = {
            0x4D4, 0x16CF, 0x1BBD, 0x1BBE, 0x1BBF, 0x1BC0, 0x309
        };
        AudioEventCdcWork *cdc1 = aev_unpack_ptr(Audio_GetOrSetField_086(self->zone_mgr_cdc));
        AudioEventCdcWork *cdc2 = aev_unpack_ptr(Audio_GetOrSetField_086(self->zone_mgr_cdc));
        self->slots_30f4[0] = kSlotIds[val_c - 1];
        cdc1->mode_19624 = (val_c == 7) ? 0x0F : 0x0E;
        cdc2->slots_ptr_addr_195f4 = aev_pack_ptr(&self->slots_30f4[0]);
        Field_ProcessStep_046(self->zone_mgr_cdc, 7);
    }
}

static void aev_handle_b2(AudioEventSystem *self, s32 val_b, s32 val_c, s32 val_d) {
    s32 step_idx = val_d;
    s32 res = 0;
    if ((u32)step_idx >= 0x10U) {
        return;
    }
    (void)val_b;
    if (step_idx == 0) {
        res = Audio_GetOrSetField_035(self->scene_ce0);
    } else if (step_idx >= 1 && step_idx <= 5) {
        s32 v = Actor_GetOrSetField_037(aev_pack_ptr(aev_get_actor(self, step_idx - 1)));
        u32 *desc = aev_unpack_ptr(Event_GetOrSetField_003());
        res = Render_ProcessStep_051(desc, v);
    } else if (step_idx == 6) {
        s32 v = Audio_GetOrSetField_035(self->scene_ce0);
        u32 *desc = aev_unpack_ptr(Event_GetOrSetField_003());
        res = Render_ProcessStep_051(desc, v);
    } else if (step_idx >= 11 && step_idx <= 15) {
        s32 npc_list = Field_GetOrSetField_021(self->npc_mgr_cfc);
        s32 val = Actor_UpdateHelper_013(npc_list, step_idx - 10);
        s32 v = Actor_GetOrSetField_037(val);
        u32 *desc = aev_unpack_ptr(Event_GetOrSetField_003());
        res = Render_ProcessStep_051(desc, v);
    }
    Render_UpdateHelper_041(aev_pack_ptr(g_ActorWorldTable), val_c, res);
}

static void aev_handle_da(AudioEventSystem *self, s32 val_c, s32 val_d) {
    if (val_c >= 0 && val_c <= 4) {
        void *actor = aev_get_actor(self, val_c);
        Audio_GetOrSetField_069(actor, val_d, 0);
        if (val_c == 2) {
            Audio_GetOrSetField_068(actor);
        }
    }
}

static void aev_handle_dd(AudioEventSystem *self, s32 val_c, s32 val_d) {
    if (val_c >= 0 && val_c <= 4) {
        void *actor = aev_get_actor(self, val_c);
        AudioEventNodePos *node = aev_unpack_ptr(Render_ProcessStep_187(self->scene_ce0, val_d));
        f32 pos[4];
        f32 angle;

        Audio_GetOrSetField_044(actor, pos);
        angle = atan2f(node->x - pos[0], node->z - pos[2]);
        Audio_UpdateHelper_054(actor, 5.0f, angle);
    }
}

static s32 aev_mask_room_bit(s32 id) {
    if ((id >= 0x1C && id <= 0x20) || id == 5) {
        return (s32)((u32)id | 0x80000000U);
    }
    return id;
}

s32 Audio_UpdateStateMachine_001(s32 val_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e) {
    AudioEventSystem *self = aev_unpack_ptr(val_a);
    void *stage_router_raw = g_StageEntityState;
    MichAudioRouter *stage_router = stage_router_raw;
    void *self_bitset_raw = self;
    MichFlagBitset *self_bitset = self_bitset_raw;

    switch (val_b) {
        case 0x04:
            if (val_c >= 0 && val_c <= 4) {
                /* TODO: game_protos.h declares Audio_GetOrSetField_057(void); binary passes aev_get_actor(self, val_c). */
                Audio_GetOrSetField_057();
            }
            break;
        case 0x05:
            aev_handle_05(self, val_c, val_d, val_e);
            break;
        case 0x07:
            Render_ProcessStep_173(self->scene_ce0, val_c, val_d);
            break;
        case 0x08:
            Render_ProcessStep_174(self->scene_ce0, val_c, val_d, aev_unpack_ptr(Event_GetOrSetField_003()));
            break;
        case 0x09: {
            const f32 *fargs = aev_unpack_ptr(val_e);
            Render_ProcessStep_175(aev_unpack_ptr(self->scene_ce0), val_c, val_d,
                                   (s32)fargs[0], (fargs[1] == 0.0f) ? 0 : 1);
            break;
        }
        case 0x0A:
            Render_ProcessStep_176(self->scene_ce0, val_c, aev_unpack_ptr(Event_GetOrSetField_003()));
            break;
        case 0x0B:
            Render_UpdateHelper_065(self->scene_ce0, aev_unpack_ptr(Event_GetOrSetField_003()));
            break;
        case 0x1E:
            aev_handle_1e(self, val_c, val_e);
            break;
        case 0x1F:
            aev_handle_1f(self, val_c, val_e);
            break;
        case 0x20:
            aev_handle_20(self, val_c, val_d, val_e);
            break;
        case 0x21:
            aev_handle_21(self, val_c, val_d);
            break;
        case 0x22:
            Menu_UpdateHelper_016(aev_pack_ptr(g_VtableBuffer_001), (val_d != 0) ? 1 : 0);
            break;
        case 0x23:
            /* TODO: game_protos.h declares Menu_GetOrSetField_051(void); binary passes (g_VtableBuffer_001, val_d != 0). */
            Menu_GetOrSetField_051();
            break;
        case 0x24:
            Menu_ProcessStep_021(g_VtableBuffer_001, val_c, val_d);
            break;
        case 0x25:
            /* TODO: game_protos.h declares Menu_GetOrSetField_052(void); binary passes (g_VtableBuffer_001, val_d). */
            Menu_GetOrSetField_052();
            break;
        case 0x26:
            /* TODO: game_protos.h declares Menu_GetOrSetField_047(void *obj_a); binary passes val_e as 2nd arg. */
            Menu_GetOrSetField_047(g_VtableBuffer_001);
            break;
        case 0x27:
            /* TODO: game_protos.h declares Menu_GetOrSetField_048(void *obj_a); binary passes val_e as 2nd arg. */
            Menu_GetOrSetField_048(g_VtableBuffer_001);
            break;
        case 0x28:
            Menu_GetOrSetField_049(aev_pack_ptr(g_VtableBuffer_001), val_c, val_d);
            break;
        case 0x29:
            /* TODO: game_protos.h declares Menu_ProcessStep_014(void *obj_a, s32 val_b); binary passes val_d as 3rd arg. */
            Menu_ProcessStep_014(g_VtableBuffer_001, val_c);
            break;
        case 0x2A:
            /* TODO: game_protos.h declares Menu_GetOrSetField_043(void); binary passes g_VtableBuffer_001. */
            aev_set_result(self, Menu_GetOrSetField_043());
            break;
        case 0x2B:
            scePrintf("NPC_NOW_POS -> %d\n", Actor_GetOrSetField_057(g_VtableBuffer_001));
            aev_set_result(self, Menu_ProcessStep_023(aev_pack_ptr(g_VtableBuffer_001), val_c));
            break;
        case 0x2C:
        case 0x9E:
        case 0xA2:
        case 0xA5:
        case 0xAF:
            break;
        case 0x2D:
            Actor_UpdateHelper_022(g_VtableBuffer_001);
            break;
        case 0x2E:
            aev_handle_2e(self, val_c, val_d);
            break;
        case 0x2F:
            Menu_UpdateHelper_017(aev_pack_ptr(g_VtableBuffer_001), val_c, val_d);
            break;
        case 0x30:
            aev_handle_30(self, val_c);
            break;
        case 0x31:
            Menu_UpdateHelper_015(g_VtableBuffer_001, (val_c != 0) ? 1 : 0);
            break;
        case 0x32:
            aev_set_result(self, Audio_GetOrSetField_094(g_VtableBuffer_001));
            break;
        case 0x33:
            Menu_ProcessStep_022(g_VtableBuffer_001, val_c, val_d, aev_unpack_ptr(val_e));
            break;
        case 0x34:
            Audio_GetOrSetField_093(g_VtableBuffer_001, 0);
            break;
        case 0x35:
            Audio_GetOrSetField_092(g_VtableBuffer_001);
            break;
        case 0x36:
            aev_set_result(self, Audio_GetOrSetField_091(g_VtableBuffer_001));
            break;
        case 0x37:
            Menu_UpdateHelper_018(g_VtableBuffer_001, val_c);
            break;
        case 0x38:
            Menu_GetOrSetField_050(g_VtableBuffer_001, val_c);
            break;
        case 0x39:
            if (val_c >= 0 && val_c <= 4) {
                Field_UpdateHelper_011(aev_get_actor(self, val_c), val_d);
            }
            break;
        case 0x3A:
            Audio_UpdateHelper_052(g_VtableBuffer_001, 1);
            break;
        case 0x46:
            /* TODO: game_protos.h declares Audio_GetOrSetField_004(void); binary passes (val_c, val_d, 0x6FFF). */
            Audio_GetOrSetField_004();
            break;
        case 0x47:
            Audio_GetOrSetField_005();
            break;
        case 0x48:
            ViewportRect_InitDefault(&self->rect_30b4);
            self->rect_30b4.origin_x = val_c;
            self->rect_30b4.origin_y = val_d;
            Audio_ProcessStep_007(aev_pack_ptr(&self->rect_30b4));
            break;
        case 0x49:
            Audio_UpdateHelper_005(aev_pack_ptr(&self->rect_30b4));
            break;
        case 0x4A:
            ViewportRect_InitDefault(&self->rect_30c8);
            self->rect_30c8.origin_x = val_c;
            self->rect_30c8.origin_y = val_d;
            Audio_ProcessStep_007(aev_pack_ptr(&self->rect_30c8));
            break;
        case 0x4B:
            Audio_UpdateHelper_005(aev_pack_ptr(&self->rect_30c8));
            break;
        case 0x4D:
            aev_handle_4d(self, val_c, val_d);
            break;
        case 0x4F:
            Audio_ProcessStep_109(aev_pack_ptr(g_MenuBuffer_023), (s32)(u16)val_c, val_d);
            break;
        case 0x50:
            Audio_UpdateHelper_082(aev_pack_ptr(g_MenuBuffer_023));
            break;
        case 0x51:
            Audio_ProcessStep_110(g_MenuBuffer_023, (s32)(u16)val_c);
            break;
        case 0x52:
            Audio_UpdateHelper_083(g_MenuBuffer_023);
            break;
        case 0x54:
            aev_set_result(self, Audio_GetOrSetField_090(g_MenuBuffer_023));
            break;
        case 0x55: {
            const f32 *fargs = aev_unpack_ptr(val_e);
            Audio_GetOrSetField_111(g_MenuBuffer_023, fargs[0], fargs[1], fargs[2]);
            break;
        }
        case 0x56:
            Audio_GetOrSetField_113(g_MenuBuffer_023, val_c);
            break;
        case 0x5E:
            Render_GetOrSetField_061(aev_unpack_ptr(self->scene_ce0));
            break;
        case 0x60:
            Actor_GetOrSetField_034(aev_get_actor(self, 0), val_c);
            break;
        case 0x61:
            Actor_ProcessStep_079(aev_pack_ptr(aev_get_actor(self, 0)), (val_c == -1) ? -1 : 1);
            break;
        case 0x62:
            Render_UpdateHelper_087(aev_get_actor(self, 0), val_c);
            break;
        case 0x63:
            aev_set_result(self, Audio_GetOrSetField_079(aev_get_actor(self, 0)) == val_c);
            break;
        case 0x81:
            Audio_GetOrSetField_106((val_c != 0) ? 1 : 0);
            break;
        case 0x8C:
            Field_GetOrSetField_066(aev_unpack_ptr(self->npc_mgr_cfc), val_c, val_d);
            break;
        case 0x8D: {
            AudioEventStageData *sd = aev_unpack_ptr(self->stage_data_addr);
            Field_ProcessStep_008(sd->field_obj_14c, val_c - 1, val_d);
            break;
        }
        case 0x8E: {
            AudioEventStageData *sd = aev_unpack_ptr(self->stage_data_addr);
            aev_set_result(self, Field_UpdateHelper_005(sd->field_obj_14c, val_c - 1));
            break;
        }
        case 0x8F:
            Actor_UpdateHelper_023(val_a, val_c);
            break;
        case 0x90:
            aev_set_result(self, FlagBitset_TestBit(self_bitset, val_c));
            break;
        case 0x91:
            Field_ProcessStep_048(self->zone_mgr_cdc, aev_mask_room_bit(val_c));
            break;
        case 0x92:
            if (val_c < 0) {
                Audio_GetOrSetField_089(aev_unpack_ptr(self->npc_mgr_cfc));
            } else {
                Actor_ProcessStep_033(aev_unpack_ptr(Field_GetOrSetField_021(self->npc_mgr_cfc)), val_c);
            }
            break;
        case 0x93:
            Audio_GetOrSetField_088(Field_GetOrSetField_021(self->npc_mgr_cfc), val_c);
            break;
        case 0x94:
            Audio_UpdateHelper_051(val_a, val_c);
            break;
        case 0x95:
        case 0xDC:
            Render_GetOrSetField_062(aev_unpack_ptr(self->scene_ce0), val_c, val_d);
            break;
        case 0x96: {
            /* TODO: game_protos.h declares Render_GetOrSetField_058(void); binary passes (self->scene_ce0, val_c). */
            s32 ret = Render_GetOrSetField_058();
            Audio_GetOrSetField_087(aev_unpack_ptr(ret), val_d);
            break;
        }
        case 0x97: {
            s32 idx = Audio_GetOrSetField_035(self->scene_ce0);
            u32 *desc = aev_unpack_ptr(Event_GetOrSetField_003());
            Audio_GetOrSetField_087(aev_unpack_ptr(Render_ProcessStep_051(desc, idx)), val_c);
            break;
        }
        case 0x98:
            aev_handle_98(self, val_c);
            break;
        case 0x99:
            Field_GetOrSetField_029(aev_unpack_ptr(self->npc_mgr_cfc), val_c);
            break;
        case 0x9A:
            if (val_d == 0) {
                Audio_GetOrSetField_085(aev_get_actor(self, 0));
            } else {
                Audio_GetOrSetField_084(aev_get_actor(self, 0));
            }
            break;
        case 0x9B:
            aev_set_result(self, Audio_ProcessStep_055(aev_get_actor(self, 0), val_c));
            break;
        case 0x9C:
            Audio_GetOrSetField_088(Field_GetOrSetField_021(self->npc_mgr_cfc), val_c);
            break;
        case 0x9F:
            aev_set_result(self, Audio_GetOrSetField_052(aev_get_actor(self, 0)));
            break;
        case 0xA0:
            FlagBitset_ClearBit(self_bitset, val_c);
            break;
        case 0xA1:
            Audio_UpdateHelper_041(val_a, val_c);
            break;
        case 0xA3:
            Audio_ProcessStep_050(aev_pack_ptr(aev_get_actor(self, 0)), val_e, val_c);
            break;
        case 0xA4:
            Audio_ProcessStep_070(aev_pack_ptr(aev_get_actor(self, 0)), aev_unpack_ptr(val_e), 30.0f);
            break;
        case 0xA6:
            Actor_GetOrSetField_056(aev_get_actor(self, 0), val_c);
            Audio_GetOrSetField_083(aev_pack_ptr(g_StageEntityState), val_c);
            Audio_GetOrSetField_082(aev_pack_ptr(g_StageEntityState), (val_c == 1) ? 0 : 1);
            break;
        case 0xA7:
            if (Audio_GetOrSetField_081(self) == 1) {
                Audio_GetOrSetField_080(self, 0);
            }
            if (Audio_GetOrSetField_064(self) == 0) {
                AudioRouter_SetActiveChannel(stage_router, val_c);
                if (val_c == 1) {
                    Audio_UpdateHelper_027(aev_pack_ptr(g_StageEntityState));
                } else if (val_c == 0) {
                    Audio_UpdateHelper_028(aev_pack_ptr(g_StageEntityState));
                }
            }
            break;
        case 0xA8:
            if (val_c >= 0 && val_c <= 4) {
                /* TODO: game_protos.h declares Audio_GetOrSetField_053(void); binary passes (aev_get_actor(self, val_c), val_d). */
                Audio_GetOrSetField_053();
            }
            break;
        case 0xAB:
            Render_ProcessStep_182(self->scene_ce0, val_c, val_d);
            break;
        case 0xAC:
            Event_GetOrSetField_004(self, val_c, val_d);
            break;
        case 0xAD:
            Render_UpdateHelper_064(self->scene_ce0, aev_unpack_ptr(Event_GetOrSetField_003()));
            break;
        case 0xAE:
            Event_ProcessStep_008(val_a, val_c, val_d);
            break;
        case 0xB0: {
            f32 color[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
            Render_ProcessStep_121(aev_pack_ptr(g_ActorWorldTable), val_c, aev_unpack_ptr(val_e), aev_pack_ptr(color));
            break;
        }
        case 0xB1: {
            u8 *flag_ptr = aev_unpack_ptr(self->npc_mgr_cfc + 4);
            if (*flag_ptr != 0U) {
                *flag_ptr = 0U;
                Render_GetOrSetField_084(self, 1);
                Actor_GetOrSetField_034(aev_get_actor(self, 0), 0);
            } else {
                Render_GetOrSetField_084(self, 0);
            }
            break;
        }
        case 0xB2:
            aev_handle_b2(self, val_b, val_c, val_d);
            break;
        case 0xB3:
            Menu_ProcessStep_020(g_VtableBuffer_001, val_c, (val_d != 0) ? 1 : 0);
            break;
        case 0xB4:
            /* TODO: game_protos.h declares Field_GetOrSetField_067(s32 val_a); binary passes (self->npc_mgr_cfc, val_c, val_d). */
            Field_GetOrSetField_067(self->npc_mgr_cfc);
            break;
        case 0xB5:
            Audio_UpdateHelper_073((s32)(u16)val_c);
            break;
        case 0xB6:
            Audio_UpdateHelper_074(val_c, (s32)(u16)val_d);
            break;
        case 0xB7:
            Audio_GetOrSetField_107();
            break;
        case 0xB8: {
            const f32 *fargs = aev_unpack_ptr(val_e);
            AudioEventCdcWork *cdc = aev_unpack_ptr(self->zone_mgr_cdc);
            Audio_ProcessStep_068(cdc->sub_d0c0, val_c);
            (void)val_d;
            (void)fargs;
            break;
        }
        case 0xB9:
            Audio_GetOrSetField_078(aev_get_actor(self, 2), val_c);
            break;
        case 0xBA:
            Audio_GetOrSetField_034(aev_pack_ptr(g_StageEntityState), val_c);
            if (val_c == 2) {
                Audio_UpdateHelper_028(aev_pack_ptr(g_StageEntityState));
            }
            break;
        case 0xBB:
            Menu_ProcessStep_019(g_VtableBuffer_001, val_c, val_d);
            break;
        case 0xBC:
            Audio_UpdateHelper_050(aev_pack_ptr(aev_get_actor(self, 0)), val_c, aev_unpack_ptr(val_e));
            break;
        case 0xBD:
            Audio_UpdateHelper_049(aev_pack_ptr(aev_get_actor(self, 0)), val_c, aev_unpack_ptr(val_e));
            break;
        case 0xBE:
            Audio_GetOrSetField_077(aev_pack_ptr(g_StageEntityState), 0);
            Render_GetOrSetField_061(aev_unpack_ptr(self->scene_ce0));
            Audio_GetOrSetField_047(aev_get_actor(self, 0), 7);
            break;
        case 0xBF:
            aev_set_result(self, Audio_GetOrSetField_076(aev_pack_ptr(aev_get_actor(self, 0)), val_c));
            break;
        case 0xC0: {
            AudioEventStageData *sd = aev_unpack_ptr(self->stage_data_addr);
            sd->stage_mode_5e0 = (u8)val_c;
            break;
        }
        case 0xC1: {
            AudioEventStageData *sd = aev_unpack_ptr(self->stage_data_addr);
            sd->short_5e2 = (s16)val_c;
            break;
        }
        case 0xC2: {
            AudioEventStageData *sd = aev_unpack_ptr(self->stage_data_addr);
            s32 i;
            for (i = 0; i < 0x100; i++) {
                FlagBitset_ClearBit(self_bitset, i);
            }
            Actor_UpdateHelper_023(val_a, (s32)sd->short_5e2);
            break;
        }
        case 0xC3:
            Render_GetOrSetField_037(aev_get_actor_table(self)->slot_2780, val_c);
            break;
        case 0xC4:
            aev_set_result(self, Field_ProcessStep_026(self->zone_mgr_cdc) == val_c);
            break;
        case 0xC5:
            aev_set_result(self, Actor_GetOrSetField_066(g_VtableBuffer_001));
            break;
        case 0xC6:
            Render_GetOrSetField_037(aev_get_actor_table(self)->slot_1a60, val_c);
            break;
        case 0xC7:
            Audio_ProcessStep_039(aev_pack_ptr(g_StageEntityState), val_c);
            break;
        case 0xC8: {
            s32 v = Movie_GetOrSetField_008();
            s32 half = (v >= 0) ? (v >> 1) : ((v + 1) >> 1);
            aev_set_result(self, val_c < half);
            break;
        }
        case 0xC9:
            if (val_c == 0) {
                Audio_UpdateHelper_048(g_VtableBuffer_001);
            } else {
                Audio_GetOrSetField_075(g_VtableBuffer_001);
            }
            break;
        case 0xCA:
            if (val_c >= 0 && val_c <= 4) {
                Audio_GetOrSetField_074(aev_get_actor(self, val_c), (val_d != 0) ? 1 : 0);
            }
            break;
        case 0xCB:
            Audio_GetOrSetField_073(aev_get_actor(self, 0), (val_c != 0) ? 1 : 0);
            break;
        case 0xCC:
            Render_ProcessStep_207(self->actors_addr, val_c, val_d, Event_GetOrSetField_003());
            break;
        case 0xCD:
            Render_UpdateHelper_076(self->actors_addr, val_c, (val_d != 0) ? 1 : 0);
            break;
        case 0xCE:
            Render_UpdateHelper_075(self->actors_addr, val_c);
            break;
        case 0xCF:
            if (val_c == 0) {
                void *actor = aev_get_actor(self, 0);
                Actor_GetOrSetField_047(actor);
                Audio_ProcessStep_054(actor);
            } else if (val_c == 1) {
                Actor_GetOrSetField_047(aev_get_actor(self, 1));
                Actor_UpdateHelper_022(g_VtableBuffer_001);
            }
            break;
        case 0xD0:
            Field_GetOrSetField_030(self->zone_mgr_cdc, val_c);
            break;
        case 0xD1:
            /* TODO: game_protos.h declares Audio_ProcessStep_067(void *obj_a); binary passes 1 in $a1. */
            Audio_ProcessStep_067(self);
            break;
        case 0xD2:
            aev_set_result(self, Audio_GetOrSetField_072(aev_get_actor(self, 2)));
            break;
        case 0xD3:
            if (Audio_GetOrSetField_072(aev_get_actor(self, 2)) != 0) {
                aev_set_result(self, Audio_GetOrSetField_071(aev_get_actor(self, 2), val_c));
            } else {
                aev_set_result(self, Audio_GetOrSetField_071(aev_get_actor(self, 1), val_c));
            }
            break;
        case 0xD5:
            aev_set_result(self, val_c < Audio_GetOrSetField_070(aev_get_actor(self, 0)));
            break;
        case 0xD6:
            Field_GetOrSetField_030(self->zone_mgr_cdc, val_c);
            Field_ProcessStep_049(self->zone_mgr_cdc);
            break;
        case 0xD7:
            Field_ProcessStep_047(self->zone_mgr_cdc, aev_mask_room_bit(val_c));
            break;
        case 0xD8:
            Field_GetOrSetField_068(self->npc_mgr_cfc, val_c);
            break;
        case 0xDA:
            aev_handle_da(self, val_c, val_d);
            break;
        case 0xDD:
            aev_handle_dd(self, val_c, val_d);
            break;
        case 0xDE:
            Audio_UpdateHelper_003(0x4E, 0xA);
            /* TODO: game_protos.h declares Menu_GetOrSetField_005(void); binary passes val_c. */
            Menu_GetOrSetField_005();
            break;
        case 0xDF:
            RenderModeFlags_SetGroup(1);
            break;
        case 0xE0:
            aev_set_result(self, Menu_GetOrSetField_007());
            break;
        case 0xE1:
            Render_GetOrSetField_084(self, 0);
            break;
        case 0xE4:
            Audio_GetOrSetField_077(aev_pack_ptr(g_StageEntityState), 1);
            break;
        case 0xE5:
            Field_ProcessStep_027(self->zone_mgr_cdc, val_c);
            break;
        case 0xE6:
            aev_set_result(self, Menu_GetOrSetField_006(val_c));
            break;
        case 0xE7:
            /* TODO: game_protos.h declares Menu_GetOrSetField_008(void); binary passes val_c. */
            Menu_GetOrSetField_008();
            break;
        case 0xE8:
            aev_set_result(self, Menu_GetOrSetField_009());
            break;
        case 0xE9:
            Menu_GetOrSetField_010();
            break;
        case 0xEA:
            Menu_UpdateHelper_008();
            break;
        case 0xEB:
            aev_set_result(self, Menu_GetOrSetField_021(val_c));
            break;
        case 0xEC:
            Menu_GetOrSetField_011(val_c);
            break;
        case 0xED:
            aev_set_result(self, Audio_GetOrSetField_071(aev_get_actor(self, 0), val_c));
            break;
        case 0xEE:
            aev_set_result(self, Audio_UpdateHelper_075());
            break;
        case 0xEF:
            Field_UpdateHelper_013(self->zone_mgr_cdc, 9);
            break;
        case 0xF0:
            Audio_GetOrSetField_063(self, 1);
            break;
        case 0xF1:
            Audio_GetOrSetField_063(self, 0);
            break;
        default:
            break;
    }
    return 0;
}
