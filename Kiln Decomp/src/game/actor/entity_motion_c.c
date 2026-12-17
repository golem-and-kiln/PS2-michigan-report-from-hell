/* Entity animation helpers, knockback/alert responses, and GIF packet builder. */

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
#include "actor/entity_motion_c.h"

static s32 emc_pack_ptr(const void *ptr)
{
    u32 raw = 0U;

    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)raw;
}

static void *emc_unpack_ptr(s32 raw_addr)
{
    u32 raw = (u32)raw_addr;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static u64 emc_build_tex0_reg(const MichEmcTexDesc *desc, s32 tw, s32 th, const MichEmcTexClut *clut)
{
    u64 tex0 = 0ULL;
    u64 tbp0 = (desc->tex_20 >> 32) & ACTOR_EMC_TEX0_TBP0_MASK;
    u64 tbw = (desc->tex_20 >> 48) & ACTOR_EMC_TEX0_TBW_MASK;
    u64 psm = (desc->tex_20 >> 56) & ACTOR_EMC_TEX0_PSM_MASK;
    u64 tw_bits = ((u64)(u32)tw) & ACTOR_EMC_TEX0_TW_TH_MASK;
    u64 th_bits = ((u64)(u32)th) & ACTOR_EMC_TEX0_TW_TH_MASK;

    tex0 |= tbp0;
    tex0 |= tbw << 14;
    tex0 |= psm << 20;
    tex0 |= tw_bits << 26;
    tex0 |= th_bits << 30;
    tex0 |= 1ULL << ACTOR_EMC_TEX0_TCC_SHIFT;

    if (clut != NULL) {
        u64 cbp = clut->clut_10 & ACTOR_EMC_TEX0_CBP_MASK;
        u64 cpsm = (clut->clut_10 >> 56) & ACTOR_EMC_TEX0_CPSM_MASK;

        tex0 |= cbp << 37;
        tex0 |= cpsm << 51;
        tex0 |= 1ULL << ACTOR_EMC_TEX0_CLD_SHIFT;
    }

    return tex0;
}

static s32 emc_build_slot_packet(MichEmcSpriteObj *sprite, s32 slot_idx, s32 mode_id,
                                 s32 u_max, s32 v_max, u64 *tex0_ref)
{
    static const MichEmcSimplePktSpec s_simple_specs[18] = {
        { 0x40, ACTOR_EMC_GIF_TAG_3, ACTOR_EMC_GIF_NREG_3, ACTOR_EMC_GIF_REGS_RGBAQ_2, 0x0240ULL, 0 },
        { 0x40, ACTOR_EMC_GIF_TAG_3, ACTOR_EMC_GIF_NREG_4, ACTOR_EMC_GIF_REGS_RGBAQ_3, 0x0241ULL, 0 },
        { 0x50, ACTOR_EMC_GIF_TAG_4, ACTOR_EMC_GIF_NREG_5, ACTOR_EMC_GIF_REGS_RGBAQ_4, 0x0242ULL, 0 },
        { 0x50, ACTOR_EMC_GIF_TAG_4, ACTOR_EMC_GIF_NREG_6, ACTOR_EMC_GIF_REGS_RGBAQ_5, 0x0242ULL, 0 },
        { 0x50, ACTOR_EMC_GIF_TAG_4, ACTOR_EMC_GIF_NREG_5, ACTOR_EMC_GIF_REGS_ST_4,    0x0249ULL, 0 },
        { 0x60, ACTOR_EMC_GIF_TAG_5, ACTOR_EMC_GIF_NREG_7, ACTOR_EMC_GIF_REGS_ST_6,    0x024AULL, 0 },
        { 0x70, ACTOR_EMC_GIF_TAG_6, ACTOR_EMC_GIF_NREG_9, ACTOR_EMC_GIF_REGS_ST_8,    0x024AULL, 0 },
        { 0x50, ACTOR_EMC_GIF_TAG_4, ACTOR_EMC_GIF_NREG_5, ACTOR_EMC_GIF_REGS_RGBAQ_4, 0x0243ULL, 0 },
        { 0x50, ACTOR_EMC_GIF_TAG_4, ACTOR_EMC_GIF_NREG_6, ACTOR_EMC_GIF_REGS_RGBAQ_5, 0x0244ULL, 0 },
        { 0x60, ACTOR_EMC_GIF_TAG_5, ACTOR_EMC_GIF_NREG_7, ACTOR_EMC_GIF_REGS_ST_6,    0x024BULL, 0 },
        { 0x70, ACTOR_EMC_GIF_TAG_6, ACTOR_EMC_GIF_NREG_9, ACTOR_EMC_GIF_REGS_ST_8,    0x024CULL, 0 },
        { 0x40, ACTOR_EMC_GIF_TAG_3, ACTOR_EMC_GIF_NREG_4, ACTOR_EMC_GIF_REGS_RGBAQ_3, 0x0246ULL, 0 },
        { 0x60, ACTOR_EMC_GIF_TAG_5, ACTOR_EMC_GIF_NREG_7, ACTOR_EMC_GIF_REGS_TEX_5,   0x0351ULL, 1 },
        { 0x80, ACTOR_EMC_GIF_TAG_6, ACTOR_EMC_GIF_NREG_9, ACTOR_EMC_GIF_REGS_TEX_7,   0x0352ULL, 1 },
        { 0x90, ACTOR_EMC_GIF_TAG_7, ACTOR_EMC_GIF_NREG_11, ACTOR_EMC_GIF_REGS_TEX_9,  0x0352ULL, 1 },
        { 0x60, ACTOR_EMC_GIF_TAG_5, ACTOR_EMC_GIF_NREG_8, ACTOR_EMC_GIF_REGS_TEX_5B,  0x0359ULL, 1 },
        { 0x80, ACTOR_EMC_GIF_TAG_7, ACTOR_EMC_GIF_NREG_11, ACTOR_EMC_GIF_REGS_TEX_7B, 0x035AULL, 1 },
        { 0x90, ACTOR_EMC_GIF_TAG_8, ACTOR_EMC_GIF_NREG_14, ACTOR_EMC_GIF_REGS_TEX_9B, 0x035AULL, 1 }
    };
    static const MichEmcSpritePktSpec s_sprite_specs[5] = {
        { 0xC0, ACTOR_EMC_GIF_TAG_11, 0x0353ULL, ACTOR_EMC_GIF_NREG_13, ACTOR_EMC_GIF_REGS_SPRITE_A, 0 },
        { 0xE0, ACTOR_EMC_GIF_TAG_13, 0x0354ULL, ACTOR_EMC_GIF_NREG_13, ACTOR_EMC_GIF_REGS_SPRITE_A, 1 },
        { 0xC0, ACTOR_EMC_GIF_TAG_11, 0x035BULL, ACTOR_EMC_GIF_NREG_10, ACTOR_EMC_GIF_REGS_SPRITE_B, 2 },
        { 0xE0, ACTOR_EMC_GIF_TAG_13, 0x035CULL, ACTOR_EMC_GIF_NREG_13, ACTOR_EMC_GIF_REGS_SPRITE_C, 1 },
        { 0xA0, ACTOR_EMC_GIF_TAG_9,  0x0356ULL, ACTOR_EMC_GIF_NREG_6,  ACTOR_EMC_GIF_REGS_SPRITE_D, 3 }
    };
    MichEmcGifPacket *pkt;
    s32 pkt_addr;

    if ((u32)mode_id >= ACTOR_EMC_PACKET_CASE_COUNT) {
        return 0;
    }

    if (mode_id < 18) {
        const MichEmcSimplePktSpec *spec = &s_simple_specs[mode_id];

        pkt_addr = Boot_ProcessStep_007(spec->alloc_size);
        sprite->pkt_slots[slot_idx] = pkt_addr;
        pkt = emc_unpack_ptr(pkt_addr);
        pkt->gif_tag = spec->gif_tag;
        pkt->pad_08 = 0ULL;
        pkt->reg_10 = spec->reg_10;
        pkt->reg_18 = spec->reg_18;
        pkt->reg_20 = spec->reg_20;
        if (spec->copy_tex0 != 0) {
            Actor_GetOrSetField_063(&pkt->reg_28, tex0_ref);
        }
    } else {
        const MichEmcSpritePktSpec *spec = &s_sprite_specs[mode_id - 18];

        pkt_addr = Boot_ProcessStep_007(spec->alloc_size);
        sprite->pkt_slots[slot_idx] = pkt_addr;
        pkt = emc_unpack_ptr(pkt_addr);
        pkt->gif_tag = spec->gif_tag;
        pkt->pad_08 = 0ULL;
        pkt->reg_10 = ACTOR_EMC_GIF_HDR_TEST;
        pkt->reg_18 = ACTOR_EMC_GIF_REGS_ST_XYZ2;
        pkt->reg_20 = ACTOR_EMC_GIF_REG_AD_COUNT_1;
        pkt->reg_28 = ACTOR_EMC_GIF_TEST_CONST;
        pkt->reg_30 = spec->reg_30;
        pkt->reg_40 = ACTOR_EMC_GIF_HDR_ALPHA;
        pkt->reg_48 = ACTOR_EMC_GIF_REGS_ALPHA_AD;
        pkt->reg_50 = ACTOR_EMC_GIF_AD_NOP;
        pkt->reg_58 = ACTOR_EMC_GIF_ALPHA_CONST;
        pkt->reg_60 = spec->reg_60;
        pkt->reg_68 = spec->reg_68;
        Actor_GetOrSetField_063(&pkt->reg_70, tex0_ref);

        if (spec->uv_mode == 1) {
            Actor_ProcessStep_071(sprite, 0, u_max, v_max);
            Actor_ProcessStep_071(sprite, 1, u_max + sprite->width_4c, v_max);
            Actor_ProcessStep_071(sprite, 2, u_max, v_max + sprite->height_50);
            Actor_ProcessStep_071(sprite, 3, u_max + sprite->width_4c, v_max + sprite->height_50);
        } else if (spec->uv_mode == 2) {
            Actor_ProcessStep_071(sprite, 0, u_max, v_max);
            Actor_ProcessStep_071(sprite, 1, u_max + sprite->width_4c, v_max);
            Actor_ProcessStep_071(sprite, 2, u_max, v_max + sprite->height_50);
        } else if (spec->uv_mode == 3) {
            Actor_ProcessStep_071(sprite, 0, u_max, v_max);
            Actor_ProcessStep_071(sprite, 3, u_max + sprite->width_4c, v_max + sprite->height_50);
        }
    }

    return 0;
}

s32 Actor_ProcessStep_066(void *obj_a)
{
    MichEmcActor *self = obj_a;
    MichEmcActorConfig *cfg = emc_unpack_ptr(self->config_ptr);
    s32 anim_id;

    switch (cfg->actor_type) {
    case 0:
    case 5:
    case 11:
        anim_id = 2;
        break;
    case 1:
    case 3:
    case 6:
        anim_id = 3;
        break;
    case 2:
        anim_id = 10;
        break;
    default:
        anim_id = 2;
        break;
    }

    self->anim_id = anim_id;
    Render_ProcessStep_115(emc_pack_ptr(self), anim_id, 0, 0);
    self->ai_state = 8;
    return 0;
}

s32 Actor_TrigCalc_018(void *obj_a, f32 scalar_a, f32 scalar_b)
{
    MichEmcActor *self = obj_a;

    switch (self->ai_state) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 8:
        return 0;
    default:
        break;
    }

    self->knockback_vel.x = scalar_b * (100.0f * sinf(scalar_a));
    self->knockback_vel.z = scalar_b * (100.0f * cosf(scalar_a));
    self->knockback_vel.y = 5.0f * scalar_b;
    Actor_GetOrSetField_022(&self->knockback_origin, &self->pos);
    self->ai_state = 9;
    return 0;
}

s32 Actor_GetOrSetField_061(void *obj_a)
{
    MichEmcActor *self = obj_a;

    return self->ai_state;
}

s32 Actor_UpdateHelper_025(s32 val_a)
{
    s32 current = Render_GetOrSetField_032(val_a, 0);
    s32 total = Render_GetOrSetField_033(emc_unpack_ptr(val_a));

    return (total < current) ? 0 : 1;
}

s32 Actor_ProcessStep_067(void *obj_a)
{
    MichEmcActor *self = obj_a;
    MichEmcSceneCtx *scene = emc_unpack_ptr(self->scene_ctx);
    void *target = emc_unpack_ptr(self->target_actor);

    if ((ScenarioProgress_IsPhaseActive(target) == 0) && (Actor_GetOrSetField_035(target) < 0)) {
        MichRectConfig rect;

        ViewportRect_InitDefault(&rect);
        rect.origin_x = Actor_GetOrSetField_050(scene->se_bank_id_2530);
        rect.origin_y = ACTOR_EMC_SE_BANK_SCENE;
        Audio_ProcessStep_007(emc_pack_ptr(&rect));
        /* TODO: game_protos.h omits s32 flag ($a1 = 0) */
        Audio_ProcessStep_054(target);
        Actor_GetOrSetField_034(target, 0);
        return 0;
    }

    if (ScenarioProgress_IsPhaseActive(target) == 0) {
        s32 *actor_table = emc_unpack_ptr(scene->actor_table_ptr);

        if (actor_table[1] == self->target_actor) {
            MichRectConfig rect;

            ViewportRect_InitDefault(&rect);
            rect.origin_x = Actor_GetOrSetField_050(scene->se_bank_id_2530);
            rect.origin_y = ACTOR_EMC_SE_BANK_ALERT;
            Audio_ProcessStep_007(emc_pack_ptr(&rect));
            if ((s16)Actor_GetOrSetField_051(target) != 0xC) {
                Audio_GetOrSetField_055(target, 0xC, 0, 0);
            }
            Actor_UpdateHelper_022(g_VtableBuffer_001);
            Actor_GetOrSetField_047(target);
            Actor_UpdateHelper_021(target, self->yaw, 5.0f);
        }
    }

    return 0;
}

s32 Actor_GetOrSetField_062(void *obj_a)
{
    MichEmcActor *self = obj_a;
    MichEmcActorConfig *cfg = emc_unpack_ptr(self->config_ptr);

    return Render_ProcessStep_119(emc_pack_ptr(self), cfg->render_param_34);
}

s32 Actor_ProcessStep_068(void *obj_a)
{
    MichEmcManager *mgr = obj_a;
    s32 *count_ptr = emc_unpack_ptr(mgr->count_ptr);
    s32 count = *count_ptr;
    s32 i;

    for (i = 0; i < count; i++) {
        if (mgr->active_flags[i] == 1) {
            Actor_GetOrSetField_062(&mgr->entries[i]);
        }
    }

    return 0;
}

s32 Actor_UpdateHelper_026(s32 val_a, s32 val_b)
{
    s32 msb = 0;
    s32 ones = 0;
    s32 bit;
    u32 v = (u32)val_b;

    (void)val_a;
    for (bit = 0; bit < 32; bit++) {
        if ((v & 1U) != 0U) {
            msb = bit;
            ones++;
        }
        v >>= 1;
    }

    if (ones >= 2) {
        msb++;
    }
    return msb;
}

s32 Actor_UpdateStateMachine_001(void *obj_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e)
{
    MichEmcSpriteObj *self = obj_a;
    MichEmcTexDesc *desc = emc_unpack_ptr(val_c);
    u64 tex0_reg = 0ULL;
    s32 u_max = 0;
    s32 v_max = 0;
    s32 slot;

    self->pkt_slots[0] = 0;
    self->pkt_slots[1] = 0;
    self->tex_desc_a4 = val_c;

    if (desc == NULL) {
        Anim_GetOrSetField_001(self);
    } else {
        s32 tw;
        s32 th;
        s32 clut_addr;
        MichEmcTexClut *clut = NULL;

        Anim_GetOrSetField_002(self);
        u_max = (s32)((desc->info_30 >> 32) & 0x7FFULL);
        v_max = (s32)((desc->info_30 >> 48) & 0x7FFULL);

        if (val_d == 0) {
            val_d = (s32)(desc->size_40 & 0xFFFULL);
        }
        self->width_4c = val_d;

        if (val_e == 0) {
            val_e = (s32)((desc->size_40 >> 12) & 0xFFFULL);
        }
        self->height_50 = val_e;

        tw = Actor_UpdateHelper_026(emc_pack_ptr(self), self->width_4c + u_max);
        th = Actor_UpdateHelper_026(emc_pack_ptr(self), self->height_50 + v_max);
        clut_addr = Core_UpdateHelper_032(desc);
        if (clut_addr != 0) {
            clut = emc_unpack_ptr(clut_addr);
        }

        tex0_reg = emc_build_tex0_reg(desc, tw, th, clut);
        Core_ProcessStep_080(self, desc);
        Core_ProcessStep_080(self->sprite_sub, desc);
    }

    for (slot = 0; slot < 2; slot++) {
        emc_build_slot_packet(self, slot, val_b, u_max, v_max, &tex0_reg);
    }

    self->clear_64 = 0;
    self->clear_68 = 0;
    self->clear_6c = 0;
    self->clear_70 = 0;
    self->clear_74 = 0;
    self->clear_78 = 0;
    self->clear_7c = 0;
    self->clear_80 = 0;
    Actor_UpdateHelper_028(self, 0xFE);
    self->draw_state_58 = 0;
    self->mode_c0 = val_b;
    return 0;
}

s32 Actor_GetOrSetField_063(void *obj_a, void *obj_b)
{
    u64 *dst = obj_a;
    const u64 *src = obj_b;

    *dst = *src;
    return emc_pack_ptr(dst);
}

void Actor_UpdateHelper_027(void *obj_a)
{
    MichEmcSpriteObj *self = obj_a;

    if (self->pkt_slots[0] != 0) {
        Boot_ProcessStep_009(self->pkt_slots[0]);
    }
    Boot_ProcessStep_009(self->pkt_slots[1]);
    self->mode_c0 = -1;
    self->pkt_slots[0] = 0;
    self->pkt_slots[1] = 0;
}
