/* Rig/IK channel management, animation bank bitmask tracking, and actor spacing adjustment. */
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
#include "render/fog_overlay_c.h"

static void *fogc_unpack_addr(s32 addr) {
    uintptr_t raw = (uintptr_t)(u32)addr;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static s32 fogc_pack_addr(void *ptr) {
    uintptr_t raw = 0;

    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)(u32)raw;
}

static void fogc_set_mask_bit(s32 base_addr, s32 bit_index) {
    u8 *bytes = fogc_unpack_addr(base_addr);
    s32 byte_idx = bit_index / 8;
    s32 bit_off = bit_index % 8;

    if (bit_off >= 0) {
        bytes[byte_idx] |= (u8)(1U << bit_off);
    }
}

static void fogc_clear_mask_bit(s32 base_addr, s32 bit_index) {
    u8 *bytes = fogc_unpack_addr(base_addr);
    s32 byte_idx = bit_index / 8;
    s32 bit_off = bit_index % 8;

    if (bit_off >= 0) {
        bytes[byte_idx] &= (u8)(~(1U << bit_off));
    }
}

static s32 fogc_eval_slot_state(s32 mgr_addr, s32 slot_a, s32 slot_b) {
    if (Render_TrigCalc_003(mgr_addr, slot_a, slot_b, 0x46) != 0) {
        return Render_GetOrSetField_064(fogc_unpack_addr(slot_b));
    }
    return Render_GetOrSetField_063(fogc_unpack_addr(slot_b));
}

static s32 fogc_handle_slot_case1(s32 slot_addr) {
    /* TODO: game_protos.h declares Render_UpdateHelper_070(void), omitting slot_addr ($a0). */
    if (Render_UpdateHelper_070() != 0) {
        return 0;
    }
    switch (Actor_GetOrSetField_035(fogc_unpack_addr(slot_addr))) {
        case 0x3F:
            if (Render_GetOrSetField_066(fogc_unpack_addr(slot_addr)) == 2) {
                Render_GetOrSetField_065(fogc_unpack_addr(slot_addr), 1);
                Render_ProcessStep_118(fogc_unpack_addr(slot_addr), 8);
            }
            break;
        case 0x19:
        case 0x23:
        case 0x31:
            if (Render_GetOrSetField_066(fogc_unpack_addr(slot_addr)) == 2) {
                Render_GetOrSetField_065(fogc_unpack_addr(slot_addr), 1);
                Render_ProcessStep_118(fogc_unpack_addr(slot_addr), 1);
            }
            break;
        default:
            break;
    }
    return 0;
}

s32 Render_ProcessStep_178(s32 val_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e) {
    MichFogProbeState probe;

    Core_GetOrSetField_037();
    Actor_GetOrSetField_060(&probe);
    Anim_ProcessStep_029(val_e, val_c, val_d, 1);
    /* TODO: game_protos.h declares Anim_ProcessStep_013(void *obj_a); binary also passes val_c, val_b, &probe. */
    (void)val_b;
    if (Anim_ProcessStep_013(fogc_unpack_addr(val_a + 0x13C)) > 0) {
        Core_GetOrSetField_038();
        return probe.hit_status;
    }
    Core_GetOrSetField_038();
    return 0;
}

s32 Render_ProcessStep_179(s32 val_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e) {
    MichFogProbeState probe;

    Core_GetOrSetField_037();
    Actor_GetOrSetField_060(&probe);
    Anim_ProcessStep_029(val_e, val_c, val_d, 1);
    /* TODO: game_protos.h declares Anim_ProcessStep_013(void *obj_a); binary also passes val_c, val_b, &probe. */
    (void)val_b;
    if (Anim_ProcessStep_013(fogc_unpack_addr(val_a + 0x118)) > 0) {
        Core_GetOrSetField_038();
        return probe.hit_status;
    }
    Core_GetOrSetField_038();
    return 0;
}

s32 Render_ProcessStep_180(s32 val_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e) {
    MichFogProbeState probe;

    Core_GetOrSetField_037();
    Actor_GetOrSetField_060(&probe);
    Anim_ProcessStep_029(val_e, val_c, val_d, 1);
    /* TODO: game_protos.h declares Anim_ProcessStep_012(void *obj_a); binary also passes val_e, val_b, &probe. */
    (void)val_b;
    if (Anim_ProcessStep_012(fogc_unpack_addr(val_a + 0x160)) > 0) {
        Core_GetOrSetField_038();
        return probe.hit_status;
    }
    Core_GetOrSetField_038();
    return 0;
}

s32 Render_UpdateHelper_066(void) {
    Render_ProcessStep_054(0);
    Core_UpdateHelper_004(g_RenderBuffer_007);
    return 0;
}

s32 Render_ProcessStep_181(s32 val_a) {
    MichFogAnimMaskOwner *owner = fogc_unpack_addr(val_a);
    const MichAnimationBank *bank = fogc_unpack_addr(val_a + 0x118);
    s32 count = AnimationBank_GetRecordCount(bank);
    s32 i;

    for (i = 0; i < count; i++) {
        void *rec_raw = AnimationBank_GetRecord(bank, i);
        MichFogAnimRecord *rec = rec_raw;

        rec->flags_28 = (rec->flags_28 & FOGC_REC_GROUP_MASK) | FOGC_REC_GROUP_ACTIVE;
    }
    if (owner->mask_4ec == 0) {
        owner->mask_4ec = Boot_ProcessStep_008((count + 7) / 8);
    }
    for (i = 0; i < count; i++) {
        Render_UpdateHelper_067(owner, i);
    }
    return 0;
}

void Render_UpdateHelper_067(void *obj_a, s32 val_b) {
    MichFogAnimMaskOwner *owner = obj_a;

    fogc_set_mask_bit(owner->mask_4ec, val_b);
}

s32 Render_ProcessStep_182(s32 val_a, s32 val_b, s32 val_c) {
    const MichAnimationBank *bank = fogc_unpack_addr(val_a + 0x118);
    s32 count = AnimationBank_GetRecordCount(bank);
    s32 i;

    for (i = 0; i < count; i++) {
        void *rec_raw = AnimationBank_GetRecord(bank, i);
        MichFogAnimRecord *rec = rec_raw;
        u32 rec_id = (rec->flags_28 >> FOGC_REC_ID_SHIFT) & FOGC_REC_ID_MASK;

        if (rec_id == (u32)val_b) {
            if (val_c != 0) {
                if ((rec->flags_28 >> FOGC_REC_GROUP_SHIFT) == 0U) {
                    rec->flags_28 = (rec->flags_28 & FOGC_REC_GROUP_MASK) | FOGC_REC_GROUP_ACTIVE;
                    rec->param_2c = 0x0E;
                    rec->weight_74 = rec->weight_7c;
                    rec->weight_7c = 1.0f;
                }
            } else if ((rec->flags_28 >> FOGC_REC_GROUP_SHIFT) == 1U) {
                rec->flags_28 &= FOGC_REC_GROUP_MASK;
                rec->param_2c = 0;
                rec->weight_7c = rec->weight_74;
                rec->weight_74 = FOGC_DEFAULT_WEIGHT;
            }
        }
    }
    return 0;
}

s32 Render_ProcessStep_183(s32 val_a) {
    void *owner = fogc_unpack_addr(val_a);
    const MichAnimationBank *bank = fogc_unpack_addr(val_a + 0x118);
    s32 count = AnimationBank_GetRecordCount(bank);
    s32 i;

    for (i = 0; i < count; i++) {
        void *rec_raw = AnimationBank_GetRecord(bank, i);
        MichFogAnimRecord *rec = rec_raw;

        if ((rec->flags_28 >> FOGC_REC_GROUP_SHIFT) != 0U) {
            Render_UpdateHelper_067(owner, i);
        } else {
            Render_UpdateHelper_068(owner, i);
        }
    }
    return 0;
}

void Render_UpdateHelper_068(void *obj_a, s32 val_b) {
    MichFogAnimMaskOwner *owner = obj_a;

    fogc_clear_mask_bit(owner->mask_4ec, val_b);
}

s32 Render_ProcessStep_184(s32 val_a) {
    MichFogAnimMaskOwner *owner = fogc_unpack_addr(val_a);
    const MichAnimationBank *bank = fogc_unpack_addr(val_a + 0xD0);
    s32 count = AnimationBank_GetRecordCount(bank);
    s32 i;

    for (i = 0; i < count; i++) {
        void *rec_raw = AnimationBank_GetRecord(bank, i);
        MichFogAnimRecord *rec = rec_raw;

        rec->flags_28 = (rec->flags_28 & FOGC_REC_GROUP_MASK) | FOGC_REC_GROUP_ACTIVE;
    }
    if (owner->mask_4e8 == 0) {
        owner->mask_4e8 = Boot_ProcessStep_008((count + 7) / 8);
    }
    for (i = 0; i < count; i++) {
        Render_ProcessStep_185(owner, i);
    }
    return 0;
}

f32 Render_ProcessStep_185(void *obj_a, s32 val_b) {
    MichFogAnimMaskOwner *owner = obj_a;

    fogc_set_mask_bit(owner->mask_4e8, val_b);
    return 0.0f;
}

s32 Render_ProcessStep_186(s32 val_a) {
    void *owner = fogc_unpack_addr(val_a);
    const MichAnimationBank *bank = fogc_unpack_addr(val_a + 0xD0);
    s32 count = AnimationBank_GetRecordCount(bank);
    s32 i;

    for (i = 0; i < count; i++) {
        void *rec_raw = AnimationBank_GetRecord(bank, i);
        MichFogAnimRecord *rec = rec_raw;

        if ((rec->flags_28 >> FOGC_REC_GROUP_SHIFT) != 0U) {
            Render_ProcessStep_185(owner, i);
        } else {
            Render_UpdateHelper_069(owner, i);
        }
    }
    return 0;
}

void Render_UpdateHelper_069(void *obj_a, s32 val_b) {
    MichFogAnimMaskOwner *owner = obj_a;

    fogc_clear_mask_bit(owner->mask_4e8, val_b);
}

s32 Render_ProcessStep_187(s32 val_a, s32 val_b) {
    const MichAnimationBank *bank = fogc_unpack_addr(val_a + 0x118);
    s32 count = AnimationBank_GetRecordCount(bank);
    s32 i;

    for (i = 0; i < count; i++) {
        void *rec_raw = AnimationBank_GetRecord(bank, i);
        MichFogAnimRecord *rec = rec_raw;
        u32 rec_id = (rec->flags_28 >> FOGC_REC_ID_SHIFT) & FOGC_REC_ID_MASK;

        if (rec_id == (u32)val_b) {
            return fogc_pack_addr(rec);
        }
    }
    return 0;
}

s32 Render_ProcessStep_188(s32 val_a, void *obj_b) {
    MichFogRigManager *mgr = fogc_unpack_addr(val_a);
    MichFogSceneContext *ctx = obj_b;
    s32 ctx_addr = fogc_pack_addr(obj_b);
    s32 i;

    mgr->field_135d0 = ctx->sub_251c;
    mgr->field_135ec = -1;

    for (i = 0; i < 4; i++) {
        Render_ProcessStep_112(&mgr->chans[i], obj_b);
        Render_GetOrSetField_037(&mgr->chans[i], 0);
    }

    Render_ProcessStep_210(&mgr->primary_rig, obj_b);
    Audio_GetOrSetField_051(&mgr->primary_rig, 0);

    for (i = 0; i < 4; i++) {
        Render_ProcessStep_210(&mgr->rigs[i], obj_b);
        Audio_GetOrSetField_051(&mgr->rigs[i], 0);
    }

    mgr->scene_sub_a_3718 = ctx_addr + 0x20D8;
    Render_ProcessStep_190(val_a);
    mgr->rig_draw_state_3710 = 0;
    mgr->scene_sub_b_371c = ctx_addr + 0x1FC8;
    mgr->scene_ctx = ctx_addr;

    for (i = 0; i < 3; i++) {
        Render_ProcessStep_020(&mgr->aux[i], 0, 0, 0, 0, 0, 0);
    }
    for (i = 0; i < 3; i++) {
        Render_ProcessStep_016(fogc_unpack_addr(ctx_addr + 0x10), fogc_pack_addr(&mgr->aux[i]));
    }
    return 0;
}

s32 Render_ProcessStep_189(s32 val_a) {
    MichFogRigManager *mgr = fogc_unpack_addr(val_a);
    s32 i;

    Render_UpdateHelper_074(mgr);
    mgr->field_135da = 0;
    Render_ProcessStep_208(val_a);
    Render_GetOrSetField_027(&mgr->chans[2]);
    Render_GetOrSetField_027(&mgr->chans[0]);
    Render_GetOrSetField_027(&mgr->chans[1]);
    Render_GetOrSetField_027(&mgr->chans[3]);
    Render_ProcessStep_201(val_a);
    Render_ProcessStep_190(val_a);
    (void)i;
    return 0;
}

s32 Render_ProcessStep_190(s32 val_a) {
    MichFogRigManager *mgr = fogc_unpack_addr(val_a);
    s32 i;

    Render_ProcessStep_211(&mgr->primary_rig);
    for (i = 0; i < 4; i++) {
        Render_ProcessStep_211(&mgr->rigs[i]);
    }

    mgr->slots[0] = val_a + 0x3720;
    mgr->slots[2] = val_a + 0x6A10;
    mgr->slots[1] = val_a + 0x9D00;
    mgr->slots[3] = val_a + 0xCFF0;
    mgr->slots[4] = val_a + 0x102E0;
    mgr->field_135d6 = 4;
    mgr->field_135d8 = 0;

    Audio_GetOrSetField_042(fogc_unpack_addr(mgr->slots[2]), 0.0f, 0.0f, 0.0f);
    Audio_GetOrSetField_042(&mgr->primary_rig, 0.0f, 0.0f, 0.0f);
    return 0;
}

s32 Render_ProcessStep_191(s32 val_a, s32 val_b) {
    MichFogRigManager *mgr = fogc_unpack_addr(val_a);
    MichFogSceneContext *ctx = fogc_unpack_addr(mgr->scene_ctx);
    MichVec4 pos_a;
    MichVec4 vec_b;
    s32 range = 0x46;
    s32 i;

    switch (val_b) {
        case 1:
            /* TODO: game_protos.h declares Render_UpdateHelper_070(void), omitting slot ($a0). */
            if (Render_UpdateHelper_070() == 0 &&
                Render_GetOrSetField_066(fogc_unpack_addr(mgr->slots[1])) == 2) {
                Render_ProcessStep_118(fogc_unpack_addr(mgr->slots[1]), 0x2E);
            }
            if (Render_UpdateHelper_070() == 0 &&
                Render_GetOrSetField_066(fogc_unpack_addr(mgr->slots[2])) == 2) {
                Render_ProcessStep_118(fogc_unpack_addr(mgr->slots[2]), 0x0D);
            }
            fogc_handle_slot_case1(mgr->slots[3]);
            fogc_handle_slot_case1(mgr->slots[4]);
            break;
        case 2:
            for (i = 1; i <= 4; i++) {
                if (Render_UpdateHelper_070() != 0) {
                    Render_UpdateHelper_036(mgr->slots[i]);
                }
                Render_GetOrSetField_065(fogc_unpack_addr(mgr->slots[i]), 2);
            }
            break;
        case 3:
            for (i = 1; i <= 4; i++) {
                if (Render_UpdateHelper_070() != 0) {
                    Render_UpdateHelper_036(mgr->slots[i]);
                }
                Render_GetOrSetField_065(fogc_unpack_addr(mgr->slots[i]), 0);
            }
            break;
        default:
            break;
    }

    Audio_GetOrSetField_031();
    Render_TrigCalc_004(mgr->slots[1]);
    if (Actor_GetOrSetField_035(fogc_unpack_addr(mgr->slots[3])) != -1) {
        Render_TrigCalc_004(mgr->slots[3]);
    }
    if (Actor_GetOrSetField_035(fogc_unpack_addr(mgr->slots[4])) != -1) {
        Render_TrigCalc_004(mgr->slots[4]);
    }

    Render_TrigCalc_004(mgr->slots[0]);
    Audio_GetOrSetField_043(fogc_unpack_addr(mgr->slots[0]), &pos_a);
    Audio_GetOrSetField_045(fogc_unpack_addr(mgr->slots[0]), &vec_b);
    Render_TrigCalc_004(mgr->slots[2]);

    if (Camera_GetOrSetField_012(fogc_unpack_addr(mgr->slots[2])) == 0 &&
        g_ActorBuffer_001 == 0) {
        /* TODO: game_protos.h declares Render_TrigCalc_005(s32, void *); binary also passes Field_GetOrSetField_056(slots[0]) and vec_b.y. */
        (void)Field_GetOrSetField_056(fogc_unpack_addr(mgr->slots[0]));
        Render_TrigCalc_005(mgr->slots[2], &pos_a);
    }

    if (ctx->state_2580 == 4 && ctx->state_2584 == 1) {
        s16 actor_kind = (s16)Actor_GetOrSetField_051(fogc_unpack_addr(mgr->slots[1]));
        if (actor_kind == 0x33 || actor_kind == 0x34 ||
            actor_kind == 0x35 || actor_kind == 0x36) {
            range = 0x8C;
        }
    }

    if (Field_GetOrSetField_065(fogc_unpack_addr(mgr->slots[1])) != 0) {
        Render_TrigCalc_003(val_a, mgr->slots[0], mgr->slots[1], range);
    }

    if (Camera_GetOrSetField_012(fogc_unpack_addr(mgr->slots[2])) != 0 ||
        Field_GetOrSetField_065(fogc_unpack_addr(mgr->slots[2])) == 0) {
        Render_GetOrSetField_063(fogc_unpack_addr(mgr->slots[1]));
        fogc_eval_slot_state(val_a, mgr->slots[0], mgr->slots[2]);
    } else {
        fogc_eval_slot_state(val_a, mgr->slots[2], mgr->slots[0]);
    }
    fogc_eval_slot_state(val_a, mgr->slots[2], mgr->slots[1]);

    if (Actor_GetOrSetField_035(fogc_unpack_addr(mgr->slots[3])) != -1) {
        Render_TrigCalc_003(val_a, mgr->slots[0], mgr->slots[3], 0x46);
    }
    if (Actor_GetOrSetField_035(fogc_unpack_addr(mgr->slots[4])) != -1) {
        Render_TrigCalc_003(val_a, mgr->slots[0], mgr->slots[4], 0x46);
    }
    return 0;
}

s32 Render_GetOrSetField_063(void *obj_a) {
    MichFogRigItem *item = obj_a;

    item->active_flag_32e8 = 0;
    return 0;
}

s32 Render_GetOrSetField_064(void *obj_a) {
    MichFogRigItem *item = obj_a;

    item->active_flag_32e8 = 1;
    return 1;
}

s32 Render_GetOrSetField_065(void *obj_a, s32 val_b) {
    MichFogRigItem *item = obj_a;

    item->short_d12 = (s16)val_b;
    return 0;
}

s32 Render_GetOrSetField_066(void *obj_a) {
    MichFogRigItem *item = obj_a;

    return item->short_d12;
}

s32 Render_UpdateHelper_070(void) {
    /* TODO: game_protos.h declares (void), omitting obj_a ($a0) forwarded to Render_GetOrSetField_067. */
    return 0;
}

s32 Render_GetOrSetField_067(void *obj_a) {
    MichFogRigItem *item = obj_a;

    return item->short_d10;
}

s32 Render_TrigCalc_003(s32 val_a, s32 val_b, s32 val_c, s32 val_d) {
    MichFogRigManager *mgr = fogc_unpack_addr(val_a);
    u32 ref_b_addr = ResourceHandle_GetSlotValue(fogc_unpack_addr(Actor_GetOrSetField_037(val_b)), 0);
    u32 ref_c_addr = ResourceHandle_GetSlotValue(fogc_unpack_addr(Actor_GetOrSetField_037(val_c)), 0);
    MichFogActorPosRef *ref_b = fogc_unpack_addr((s32)ref_b_addr);
    MichFogActorPosRef *ref_c = fogc_unpack_addr((s32)ref_c_addr);
    MichFogActorPosRef *actor_info;
    MichVec4 pos_b;
    MichVec4 pos_c;
    MichVec4 target_pos;
    MichVec4 delta;
    MichVec4 probe_origin;
    MichVec4 hit_out;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 dist;
    f32 angle;
    f32 push_step;
    f32 hit_t;

    Audio_GetOrSetField_043(fogc_unpack_addr(val_b), &pos_b);
    if (ref_b != NULL) {
        f32 pos_len = sqrtf((pos_b.z * pos_b.z) + (pos_b.x * pos_b.x));
        f32 ref_len = sqrtf((ref_b->ref_z * ref_b->ref_z) + (ref_b->ref_x * ref_b->ref_x));
        if ((pos_len - ref_len) < 100.0f) {
            pos_b.x = ref_b->ref_x;
            pos_b.z = ref_b->ref_z;
        }
    }

    Audio_GetOrSetField_043(fogc_unpack_addr(val_c), &pos_c);
    if (ref_c != NULL) {
        f32 pos_len = sqrtf((pos_c.z * pos_c.z) + (pos_c.x * pos_c.x));
        f32 ref_len = sqrtf((ref_c->ref_z * ref_c->ref_z) + (ref_c->ref_x * ref_c->ref_x));
        if ((pos_len - ref_len) < 100.0f) {
            pos_c.x = ref_c->ref_x;
            pos_c.z = ref_c->ref_z;
        }
    }

    Actor_GetOrSetField_022(&target_pos, &pos_b);
    dx = pos_b.x - pos_c.x;
    dy = pos_b.y - pos_c.y;
    dz = pos_b.z - pos_c.z;
    dist = sqrtf((dy * dy) + (dx * dx) + (dz * dz));
    if (dist >= (f32)val_d) {
        return 0;
    }

    angle = atan2f(dx, dz);
    Audio_GetOrSetField_043(fogc_unpack_addr(val_b), &target_pos);
    push_step = 0.8f * ((f32)val_d - dist);
    target_pos.x += push_step * sinf(angle);
    target_pos.z += push_step * cosf(angle);

    delta.x = target_pos.x - pos_b.x;
    delta.y = target_pos.y - pos_b.y;
    delta.z = target_pos.z - pos_b.z;
    delta.w = 1.0f;

    actor_info = fogc_unpack_addr(Actor_GetOrSetField_026(val_b));
    probe_origin.x = pos_b.x;
    probe_origin.y = pos_b.y + actor_info->height_offset + 0.1f;
    probe_origin.z = pos_b.z;
    probe_origin.w = 1.0f;

    hit_out.x = 0.0f;
    hit_out.y = 0.0f;
    hit_out.z = 0.0f;
    hit_out.w = 1.0f;

    if (Render_ProcessStep_171(
            mgr->field_135d0,
            fogc_pack_addr(&delta),
            fogc_pack_addr(&probe_origin),
            fogc_pack_addr(&hit_out),
            Actor_GetOrSetField_026(val_b)) != 0.0f) {
        hit_t = Render_GetOrSetField_056(fogc_unpack_addr(mgr->field_135d0));
        if (hit_t == -1.0f) {
            return 0;
        }
        target_pos.x = pos_b.x + (delta.x * hit_t);
        target_pos.z = pos_b.z + (delta.z * hit_t);
    }

    Audio_UpdateHelper_035(fogc_unpack_addr(val_b), &target_pos);
    return 1;
}

s32 Render_ProcessStep_192(s32 val_a) {
    MichFogRigManager *mgr = fogc_unpack_addr(val_a);
    s32 active_count = 0;
    s32 i;

    for (i = 0; i < 4; i++) {
        if (Actor_GetOrSetField_035(&mgr->rigs[i]) != -1) {
            if (active_count < 4) {
                Render_ProcessStep_119(fogc_pack_addr(&mgr->rigs[i]), active_count);
                active_count++;
            }
        }
    }

    Render_GetOrSetField_068(val_a + 0x6A10);
    for (i = 0; i < 4; i++) {
        Render_ProcessStep_119(fogc_pack_addr(&mgr->chans[i]), 0);
    }
    for (i = 0; i < 3; i++) {
        Render_ProcessStep_054(fogc_pack_addr(&mgr->aux[i]));
    }
    if (active_count < 4) {
        mgr->field_135da = (s16)active_count;
    }
    return 0;
}

void Render_GetOrSetField_068(s32 val_a) {
    Render_UpdateHelper_071(val_a + 0xDD0);
}

s32 Render_UpdateHelper_071(s32 val_a) {
    Audio_UpdateHelper_029(g_RenderBuffer_006);
    Audio_UpdateHelper_030(g_RenderBuffer_006);
    Audio_ProcessStep_043(g_RenderBuffer_006, fogc_unpack_addr(val_a));
    Audio_ProcessStep_043(g_RenderBuffer_006, fogc_unpack_addr(val_a + 0x30));
    return 0;
}

s32 Render_UpdateHelper_072(s32 val_a) {
    MichFogRigManager *mgr = fogc_unpack_addr(val_a);
    s32 i;

    for (i = 0; i < 4; i++) {
        Audio_GetOrSetField_051(&mgr->rigs[i], 0);
    }
    Audio_GetOrSetField_051(fogc_unpack_addr(mgr->slots[0]), 1);
    return 0;
}

s32 Render_ProcessStep_193(s32 val_a, s32 val_b) {
    MichFogRigManager *mgr = fogc_unpack_addr(val_a);
    s32 i;

    if (mgr->field_135d8 >= 4) {
        return 0;
    }
    if (val_b < 0) {
        Render_ProcessStep_212(&mgr->primary_rig, -1);
        return 0;
    }

    for (i = 0; i < 4; i++) {
        if (Actor_GetOrSetField_035(&mgr->rigs[i]) == -1) {
            Render_ProcessStep_212(&mgr->rigs[i], val_b);
            mgr->field_135d8++;
            return 1;
        }
    }
    return 0;
}

s32 Render_ProcessStep_194(s32 val_a, s32 val_b) {
    MichFogRigManager *mgr = fogc_unpack_addr(val_a);

    if (Audio_GetOrSetField_036(&mgr->chans[0]) == -1) {
        mgr->chan_flags[0] = 0;
        Render_UpdateHelper_021(val_a + 0x20, val_b);
    }
    return 1;
}

s32 Render_ProcessStep_195(s32 val_a, s32 val_b) {
    MichFogRigManager *mgr = fogc_unpack_addr(val_a);

    if (Audio_GetOrSetField_036(&mgr->chans[1]) == -1) {
        mgr->chan_flags[1] = 0;
        Render_UpdateHelper_021(val_a + 0xD40, val_b);
    }
    return 1;
}

s32 Render_ProcessStep_196(s32 val_a, s32 val_b) {
    MichFogRigManager *mgr = fogc_unpack_addr(val_a);

    if (Audio_GetOrSetField_036(&mgr->chans[2]) == -1) {
        mgr->chan_flags[2] = 0;
        Render_UpdateHelper_021(val_a + 0x1A60, val_b);
    }
    return 1;
}

s32 Render_ProcessStep_197(s32 val_a, s32 val_b) {
    MichFogRigManager *mgr = fogc_unpack_addr(val_a);

    if (Audio_GetOrSetField_036(&mgr->chans[3]) == -1) {
        mgr->chan_flags[3] = 0;
        Render_UpdateHelper_021(val_a + 0x2780, val_b);
    }
    return 1;
}

s32 Render_UpdateHelper_073(s32 val_a, s32 val_b) {
    MichFogRigManager *mgr = fogc_unpack_addr(val_a);

    Render_UpdateHelper_047(val_a + 0x3710, val_a + 0x34A0, mgr->scene_sub_b_371c, val_b + 0x4B);
    return 1;
}
