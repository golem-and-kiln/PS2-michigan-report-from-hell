#ifndef ACTOR_ENTITY_MOTION_C_H
#define ACTOR_ENTITY_MOTION_C_H

#include "common.h"
#include "types/math.h"

#define ACTOR_EMC_TEX0_TCC_SHIFT        34U
#define ACTOR_EMC_TEX0_CLD_SHIFT        61U
#define ACTOR_EMC_TEX0_TBP0_MASK        0x3FFFULL
#define ACTOR_EMC_TEX0_TBW_MASK         0x3FULL
#define ACTOR_EMC_TEX0_PSM_MASK         0x3FULL
#define ACTOR_EMC_TEX0_TW_TH_MASK       0xFULL
#define ACTOR_EMC_TEX0_CBP_MASK         0x3FFFULL
#define ACTOR_EMC_TEX0_CPSM_MASK        0xFULL

#define ACTOR_EMC_SE_BANK_SCENE         0x27
#define ACTOR_EMC_SE_BANK_ALERT         0x22
#define ACTOR_EMC_PACKET_CASE_COUNT     23U

#define ACTOR_EMC_GIF_TAG_3             0x0000000020000003ULL
#define ACTOR_EMC_GIF_TAG_4             0x0000000020000004ULL
#define ACTOR_EMC_GIF_TAG_5             0x0000000020000005ULL
#define ACTOR_EMC_GIF_TAG_6             0x0000000020000006ULL
#define ACTOR_EMC_GIF_TAG_7             0x0000000020000007ULL
#define ACTOR_EMC_GIF_TAG_8             0x0000000020000008ULL
#define ACTOR_EMC_GIF_TAG_9             0x0000000020000009ULL
#define ACTOR_EMC_GIF_TAG_11            0x000000002000000BULL
#define ACTOR_EMC_GIF_TAG_13            0x000000002000000DULL

#define ACTOR_EMC_GIF_NREG_3            0x3400000000008001ULL
#define ACTOR_EMC_GIF_NREG_4            0x4400000000008001ULL
#define ACTOR_EMC_GIF_NREG_5            0x5400000000008001ULL
#define ACTOR_EMC_GIF_NREG_6            0x6400000000008001ULL
#define ACTOR_EMC_GIF_NREG_7            0x7400000000008001ULL
#define ACTOR_EMC_GIF_NREG_8            0x8400000000008001ULL
#define ACTOR_EMC_GIF_NREG_9            0x9400000000008001ULL
#define ACTOR_EMC_GIF_NREG_10           0xA400000000008001ULL
#define ACTOR_EMC_GIF_NREG_11           0xB400000000008001ULL
#define ACTOR_EMC_GIF_NREG_13           0xD400000000008001ULL
#define ACTOR_EMC_GIF_NREG_14           0xE400000000008001ULL

#define ACTOR_EMC_GIF_HDR_TEST          0x2000000000000001ULL
#define ACTOR_EMC_GIF_HDR_ALPHA         0x1000000000000001ULL
#define ACTOR_EMC_GIF_REGS_ST_XYZ2      0xFFFFFFFFFFFFFF0EULL
#define ACTOR_EMC_GIF_REGS_RGBAQ_2      0xFFFFFFFFFFFFF510ULL
#define ACTOR_EMC_GIF_REGS_RGBAQ_3      0xFFFFFFFFFFFF5510ULL
#define ACTOR_EMC_GIF_REGS_RGBAQ_4      0xFFFFFFFFFFF55510ULL
#define ACTOR_EMC_GIF_REGS_RGBAQ_5      0xFFFFFFFFFF555510ULL
#define ACTOR_EMC_GIF_REGS_ST_4         0xFFFFFFFFFFF51510ULL
#define ACTOR_EMC_GIF_REGS_ST_6         0xFFFFFFFFF5151510ULL
#define ACTOR_EMC_GIF_REGS_ST_8         0xFFFFFFF515151510ULL
#define ACTOR_EMC_GIF_REGS_TEX_5        0xFFFFFFFFF5351370ULL
#define ACTOR_EMC_GIF_REGS_TEX_7        0xFFFFFFF535351370ULL
#define ACTOR_EMC_GIF_REGS_TEX_9        0xFFFFF53535351370ULL
#define ACTOR_EMC_GIF_REGS_TEX_5B       0xFFFFFFFF51351370ULL
#define ACTOR_EMC_GIF_REGS_TEX_7B       0xFFFFF51351351370ULL
#define ACTOR_EMC_GIF_REGS_TEX_9B       0xFF51351351351370ULL
#define ACTOR_EMC_GIF_REGS_SPRITE_A     0xFFF5135135135137ULL
#define ACTOR_EMC_GIF_REGS_SPRITE_B     0xFFFFFF5315315317ULL
#define ACTOR_EMC_GIF_REGS_SPRITE_C     0xFFF5315315315317ULL
#define ACTOR_EMC_GIF_REGS_SPRITE_D     0xFFFFFFFFFF535317ULL
#define ACTOR_EMC_GIF_REGS_STQ_UV       0xFFFFFFFFFFFFFFF2ULL
#define ACTOR_EMC_GIF_REGS_ALPHA_AD     0xFFFFFFFFFFFFFFFEULL
#define ACTOR_EMC_GIF_REG_TEX0_1        0x06ULL
#define ACTOR_EMC_GIF_REG_ALPHA_1       0x42ULL
#define ACTOR_EMC_GIF_REG_TEX1_1        0x15ULL
#define ACTOR_EMC_GIF_REG_CLAMP_1       0x08ULL
#define ACTOR_EMC_GIF_REG_AD_COUNT_1    0x01ULL
#define ACTOR_EMC_GIF_REG_AD_COUNT_2    0x02ULL
#define ACTOR_EMC_GIF_TEST_CONST        0x000000000000003FULL
#define ACTOR_EMC_GIF_ALPHA_CONST       0x0000000000000015ULL
#define ACTOR_EMC_GIF_AD_NOP            0x0000000000000000ULL
#define ACTOR_EMC_GIF_REG_ST_XYZ2_MASK  0xFFFFFFFFFFFFFF0EULL
#define ACTOR_EMC_GIF_REG_PRIM_1        0xFFFFFFFFFFFFFFF2ULL
#define ACTOR_EMC_GIF_REG_PRIM_MASK     0xFFFFFFFFFFFFF0F2ULL
#define ACTOR_EMC_GIF_REG_ALPHA_MASK    0xFFFFFFFFFFFFFFFEULL

typedef struct MichEmcSimplePktSpec {
    s32 alloc_size;
    u64 gif_tag;
    u64 reg_10;
    u64 reg_18;
    u64 reg_20;
    s32 copy_tex0;
} MichEmcSimplePktSpec;

typedef struct MichEmcSpritePktSpec {
    s32 alloc_size;
    u64 gif_tag;
    u64 reg_30;
    u64 reg_60;
    u64 reg_68;
    s32 uv_mode;
} MichEmcSpritePktSpec;

typedef struct MichEmcSceneCtx {
    u8 scene_prefix[0x2520];
    s32 actor_table_ptr;
    s32 flag_bitset_ptr;
    u8 scene_mid[0x08];
    s32 se_bank_id_2530;
} MichEmcSceneCtx;

typedef struct MichEmcTargetActor {
    u8 target_prefix[0x311C];
    s32 phase_active_flag;
} MichEmcTargetActor;

typedef struct MichEmcActorEntry {
    u8 entry_bytes[0x1460];
} MichEmcActorEntry;

typedef struct MichEmcManager {
    u8 header_bytes[0x10];
    MichEmcActorEntry entries[6];
    s32 active_flags[7];
    s32 count_ptr;
} MichEmcManager;

typedef struct MichEmcActor {
    u8 actor_prefix[0xDB0];
    s32 config_ptr;
    u8 pad_0db4[0x04];
    s32 target_actor;
    u8 pad_0dbc[0x0C];
    s32 scene_ctx;
    u8 pad_0dcc[0x5B4];
    MichVec3 pos;
    u8 pad_138c[0x0C];
    MichVec3 knockback_vel;
    MichVec3 knockback_origin;
    u8 pad_13b0[0x34];
    f32 yaw;
    u8 pad_13e8[0x14];
    s32 ai_state;
    u8 pad_1400[0x1C];
    s32 anim_id;
} MichEmcActor;

typedef struct MichEmcActorConfig {
    u8 config_prefix[0x0C];
    s32 actor_type;
    u8 config_mid[0x24];
    s32 render_param_34;
} MichEmcActorConfig;

typedef struct MichEmcTexClut {
    u8 clut_prefix[0x10];
    u64 clut_10;
} MichEmcTexClut;

typedef struct MichEmcTexDesc {
    u8 desc_prefix[0x20];
    u64 tex_20;
    u8 desc_mid[0x08];
    u64 info_30;
    u8 desc_gap[0x08];
    u64 size_40;
} MichEmcTexDesc;

typedef struct MichEmcSpriteObj {
    u8 sprite_prefix[0x20];
    u8 sprite_sub[0x20];
    s32 pkt_slots[2];
    u8 pad_48[0x04];
    s32 width_4c;
    s32 height_50;
    u8 pad_54[0x04];
    s32 draw_state_58;
    u8 pad_5c[0x08];
    s32 clear_64;
    s32 clear_68;
    s32 clear_6c;
    s32 clear_70;
    s32 clear_74;
    s32 clear_78;
    s32 clear_7c;
    s32 clear_80;
    u8 pad_84[0x20];
    s32 tex_desc_a4;
    u8 pad_a8[0x18];
    s32 mode_c0;
} MichEmcSpriteObj;

typedef struct MichEmcGifPacket {
    u64 gif_tag;
    u64 pad_08;
    u64 reg_10;
    u64 reg_18;
    u64 reg_20;
    u64 reg_28;
    u64 reg_30;
    u64 reg_38;
    u64 reg_40;
    u64 reg_48;
    u64 reg_50;
    u64 reg_58;
    u64 reg_60;
    u64 reg_68;
    u64 reg_70;
} MichEmcGifPacket;

STATIC_ASSERT(offsetof(MichEmcSceneCtx, actor_table_ptr) == 0x2520, "actor_table_ptr mismatch");
STATIC_ASSERT(offsetof(MichEmcSceneCtx, se_bank_id_2530) == 0x2530, "se_bank_id_2530 mismatch");
STATIC_ASSERT(offsetof(MichEmcTargetActor, phase_active_flag) == 0x311C, "phase_active_flag mismatch");
STATIC_ASSERT(offsetof(MichEmcManager, active_flags) == 0x7A50, "active_flags mismatch");
STATIC_ASSERT(offsetof(MichEmcManager, count_ptr) == 0x7A6C, "count_ptr mismatch");
STATIC_ASSERT(offsetof(MichEmcActor, config_ptr) == 0xDB0, "config_ptr mismatch");
STATIC_ASSERT(offsetof(MichEmcActor, target_actor) == 0xDB8, "target_actor mismatch");
STATIC_ASSERT(offsetof(MichEmcActor, scene_ctx) == 0xDC8, "scene_ctx mismatch");
STATIC_ASSERT(offsetof(MichEmcActor, pos) == 0x1380, "pos mismatch");
STATIC_ASSERT(offsetof(MichEmcActor, knockback_vel) == 0x1398, "knockback_vel mismatch");
STATIC_ASSERT(offsetof(MichEmcActor, knockback_origin) == 0x13A4, "knockback_origin mismatch");
STATIC_ASSERT(offsetof(MichEmcActor, yaw) == 0x13E4, "yaw mismatch");
STATIC_ASSERT(offsetof(MichEmcActor, ai_state) == 0x13FC, "ai_state mismatch");
STATIC_ASSERT(offsetof(MichEmcActor, anim_id) == 0x141C, "anim_id mismatch");
STATIC_ASSERT(offsetof(MichEmcActorConfig, actor_type) == 0x0C, "actor_type mismatch");
STATIC_ASSERT(offsetof(MichEmcActorConfig, render_param_34) == 0x34, "render_param_34 mismatch");
STATIC_ASSERT(offsetof(MichEmcTexClut, clut_10) == 0x10, "clut_10 mismatch");
STATIC_ASSERT(offsetof(MichEmcTexDesc, tex_20) == 0x20, "tex_20 mismatch");
STATIC_ASSERT(offsetof(MichEmcTexDesc, info_30) == 0x30, "info_30 mismatch");
STATIC_ASSERT(offsetof(MichEmcTexDesc, size_40) == 0x40, "size_40 mismatch");
STATIC_ASSERT(offsetof(MichEmcSpriteObj, pkt_slots) == 0x40, "pkt_slots mismatch");
STATIC_ASSERT(offsetof(MichEmcSpriteObj, width_4c) == 0x4C, "width_4c mismatch");
STATIC_ASSERT(offsetof(MichEmcSpriteObj, height_50) == 0x50, "height_50 mismatch");
STATIC_ASSERT(offsetof(MichEmcSpriteObj, tex_desc_a4) == 0xA4, "tex_desc_a4 mismatch");
STATIC_ASSERT(offsetof(MichEmcSpriteObj, mode_c0) == 0xC0, "mode_c0 mismatch");

#endif /* ACTOR_ENTITY_MOTION_C_H */
