#ifndef RENDER_GMF_MODELS_C_H
#define RENDER_GMF_MODELS_C_H

#include "common.h"
#include "types/all_types.h"

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

#define GMF_GS_COORD_CENTER_OFFSET 32768.0f
#define GMF_F32_SIGN_BOUND         2147483648.0f
#define GMF_F32_U32_MAX_BOUND      4294967296.0f
#define GMF_U32_MSB_BIT            0x80000000U
#define GMF_GS_MAX_Z               0xFFFFFFFFU
#define GMF_ANIM_SLOT_MASK         0xFFFFU

typedef struct MichGmfDisplayEntry {
    u8 prefix[0x130];
    u8 queue_130[0xED0];
} MichGmfDisplayEntry;

typedef struct MichGmfDisplayBufferList {
    MichGmfDisplayEntry entries[2];
} MichGmfDisplayBufferList;

typedef struct MichGmfSceneRef {
    u8 reserved_00[0xA910];
    s32 viewport_y_a910;
} MichGmfSceneRef;

typedef struct MichGmfQuadContext {
    u8 header_00[0x30];
    u32 v0_rgba[4];
    u16 v0_x;
    u16 v0_pad_42;
    u16 v0_y;
    u16 v0_pad_46;
    u32 v0_z;
    u8 pad_4c[0x14];
    u32 v1_rgba[4];
    u16 v1_x;
    u16 v1_pad_72;
    u16 v1_y;
    u16 v1_pad_76;
    u32 v1_z;
    u8 pad_7c[0x14];
    u32 v2_rgba[4];
    u16 v2_x;
    u16 v2_pad_a2;
    u16 v2_y;
    u16 v2_pad_a6;
    u32 v2_z;
    u8 pad_ac[0x14];
    u32 v3_rgba[4];
    u16 v3_x;
    u16 v3_pad_d2;
    u16 v3_y;
    u16 v3_pad_d6;
    u32 v3_z;
    u8 tail_dc[0x04];
} MichGmfQuadContext;

typedef struct MichGmfQuadSprite {
    MichGmfQuadContext contexts[2];
    f32 pos_x;
    f32 pos_y;
    u8 pad_1c8[0x08];
    f32 half_w;
    f32 half_h;
    u8 pad_1d8[0x08];
    f32 color[4];
} MichGmfQuadSprite;

typedef struct MichGmfSimpleNode {
    s32 pad_00;
    s32 state_04;
    s32 actor_slot_a_08;
    s32 actor_slot0_0c;
    s32 actor_slot1_10;
    u8 reserved_14[0x28];
    s32 stage_id_3c;
    s32 room_id_40;
} MichGmfSimpleNode;

typedef struct MichGmfSubCtrlA {
    s32 state_00;
    s32 actor_addr_04;
    s32 anim_sub_08;
    s32 mode_param_0c;
} MichGmfSubCtrlA;

typedef struct MichGmfSubCtrlB {
    u8 reserved_00[0x420];
    s32 state_420;
    u8 reserved_424[0x04];
    s32 actor_addr_428;
    s32 sub_state_42c;
    s32 anim_sub_430;
    s32 mode_param_434;
} MichGmfSubCtrlB;

typedef struct MichGmfAudioSlot {
    u8 reserved_00[0x28];
    u32 flags_28;
} MichGmfAudioSlot;

typedef struct MichGmfWorldRef {
    u8 reserved_00[0x1180];
    u8 sub_1180[0x139C];
    s32 sub_251c;
    s32 slots_2520;
    s32 event_host_2524;
    u8 reserved_2528[0x08];
    s32 ptr_2530_s32;
    u8 reserved_2534[0x58];
    s32 ptr_258c_s32;
} MichGmfWorldRef;

typedef struct MichGmfController {
    u8 reserved_00[0x10];
    MichGmfSubCtrlA sub_10;
    u8 reserved_20[0x350];
    MichGmfSubCtrlB sub_370;
    u8 reserved_7a8[0x4BDC];
    s32 world_5384;
    u8 reserved_5388[0x54];
    s32 active_53dc;
    s32 state_53e0;
    u8 reserved_53e4[0x18];
    s32 active_flag_53fc;
    u8 reserved_5400[0x30];
    s32 mode_param_5430;
    u8 reserved_5434[0x0C];
    s32 cur_anim_tag_5440;
    s32 prev_anim_tag_5444;
    s32 anim_tag_frames_5448;
} MichGmfController;

typedef struct MichGmfCamPair {
    MichVec4 vec_00;
    MichVec4 vec_10;
    MichVec4 vec_20;
    MichVec4 vec_30;
} MichGmfCamPair;

typedef struct MichGmfSub20 {
    u8 reserved_00[0x80];
    MichVec3 vec_80;
    u8 reserved_8c[0x04];
    MichVec3 vec_90;
    u8 reserved_9c[0x04];
} MichGmfSub20;

typedef struct MichGmfBoneItem {
    u8 data[0x24];
} MichGmfBoneItem;

typedef struct MichGmfModelData {
    s32 world_root_00;
    u8 reserved_04[0x0C];
    u8 block_10[0x1FA0];
    u8 block_1fb0[0x18];
    u8 block_1fc8[0x110];
    u8 block_20d8[0x10];
} MichGmfModelData;

typedef struct MichGmfModelState {
    s32 world_root_00;
    s32 group_obj_04;
    s32 cam_pair_buf_08;
    s32 anim_bank_0c;
    s32 aux_anim_bank_10;
    u8 reserved_14[0x0C];
    MichGmfSub20 sub_20;
    u8 reserved_c0[0x34];
    s16 cur_anim_id_f4;
    u8 reserved_f6[0x02];
    MichGmfBoneItem items_f8[80];
    u8 pad_c38[0x08];
    u8 sub_c40[0x80];
    s32 ik_state_a_cc0;
    s32 ik_state_b_cc4;
    s32 blend_state_cc8;
    u8 reserved_ccc[0x04];
    s32 bone_state_cd0;
    s32 bone_state_cd4;
    s32 bone_state_cd8;
    s32 bone_state_cdc;
    s32 bone_state_ce0;
    s32 bone_state_ce4;
    s32 bone_state_ce8;
    s32 bone_state_cec;
    u8 reserved_cf0[0x10];
    s32 active_slot_d00;
    u8 reserved_d04[0x04];
    s32 anim_flags_d08;
    s16 anim_frame_d0c;
    s16 anim_sub_mode_d0e;
    s16 anim_timer_d10;
    s16 anim_slot_d12;
    s32 anim_extra_d14;
} MichGmfModelState;

typedef struct MichGmfSpawnNode {
    s32 model_target_00;
    u8 reserved_04[0x08];
    s32 cmd_0c;
    s32 state_10;
    s32 val_14;
} MichGmfSpawnNode;

STATIC_ASSERT(sizeof(MichGmfDisplayEntry) == 0x1000, "MichGmfDisplayEntry size mismatch");
STATIC_ASSERT(offsetof(MichGmfSceneRef, viewport_y_a910) == 0xA910, "MichGmfSceneRef viewport_y_a910 mismatch");
STATIC_ASSERT(sizeof(MichGmfQuadContext) == 0xE0, "MichGmfQuadContext size mismatch");
STATIC_ASSERT(offsetof(MichGmfQuadSprite, pos_x) == 0x1C0, "MichGmfQuadSprite pos_x mismatch");
STATIC_ASSERT(offsetof(MichGmfQuadSprite, half_w) == 0x1D0, "MichGmfQuadSprite half_w mismatch");
STATIC_ASSERT(offsetof(MichGmfQuadSprite, color) == 0x1E0, "MichGmfQuadSprite color mismatch");
STATIC_ASSERT(offsetof(MichGmfWorldRef, sub_251c) == 0x251C, "MichGmfWorldRef sub_251c mismatch");
STATIC_ASSERT(offsetof(MichGmfWorldRef, ptr_258c_s32) == 0x258C, "MichGmfWorldRef ptr_258c_s32 mismatch");
STATIC_ASSERT(offsetof(MichGmfController, sub_370) == 0x370, "MichGmfController sub_370 mismatch");
STATIC_ASSERT(offsetof(MichGmfController, world_5384) == 0x5384, "MichGmfController world_5384 mismatch");
STATIC_ASSERT(offsetof(MichGmfController, anim_tag_frames_5448) == 0x5448, "MichGmfController anim_tag_frames_5448 mismatch");
STATIC_ASSERT(offsetof(MichGmfModelState, sub_20) == 0x20, "MichGmfModelState sub_20 mismatch");
STATIC_ASSERT(offsetof(MichGmfModelState, items_f8) == 0xF8, "MichGmfModelState items_f8 mismatch");
STATIC_ASSERT(offsetof(MichGmfModelState, sub_c40) == 0xC40, "MichGmfModelState sub_c40 mismatch");
STATIC_ASSERT(offsetof(MichGmfModelState, ik_state_a_cc0) == 0xCC0, "MichGmfModelState ik_state_a_cc0 mismatch");
STATIC_ASSERT(offsetof(MichGmfModelState, anim_extra_d14) == 0xD14, "MichGmfModelState anim_extra_d14 mismatch");

#endif /* RENDER_GMF_MODELS_C_H */
