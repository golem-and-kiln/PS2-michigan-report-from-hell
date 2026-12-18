#ifndef RENDER_FOG_OVERLAY_C_H
#define RENDER_FOG_OVERLAY_C_H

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

#define FOGC_REC_GROUP_MASK      0x07FFFFFFU
#define FOGC_REC_GROUP_ACTIVE    0x08000000U
#define FOGC_REC_GROUP_SHIFT     27U
#define FOGC_REC_ID_MASK         0xFFFFU
#define FOGC_REC_ID_SHIFT        3U
#define FOGC_DEFAULT_WEIGHT      100000.0f

typedef struct MichFogProbeState {
    u8 reserved_00[0x10];
    s32 hit_status;
} MichFogProbeState;

typedef struct MichFogActorPosRef {
    u8 reserved_00[0x34];
    f32 height_offset;
    u8 reserved_38[0x38];
    f32 ref_x;
    f32 ref_y;
    f32 ref_z;
} MichFogActorPosRef;

typedef struct MichFogAnimRecord {
    u8 reserved_00[0x28];
    u32 flags_28;
    s16 param_2c;
    u8 reserved_2e[0x46];
    f32 weight_74;
    f32 weight_78;
    f32 weight_7c;
    u8 reserved_80[0x10];
} MichFogAnimRecord;

typedef struct MichFogSceneContext {
    u8 reserved_00[0x251C];
    s32 sub_251c;
    u8 reserved_2520[0x60];
    s32 state_2580;
    s32 state_2584;
} MichFogSceneContext;

typedef struct MichFogRigChannel {
    u8 bytes[0xD20];
} MichFogRigChannel;

typedef struct MichFogRigSlot {
    u8 bytes[0x32F0];
} MichFogRigSlot;

typedef struct MichFogAuxSlot {
    u8 bytes[0xD0];
} MichFogAuxSlot;

typedef struct MichFogRigManager {
    s32 slots[5];
    u8 reserved_14[0x0C];
    MichFogRigChannel chans[4];
    MichFogAuxSlot aux[3];
    s32 rig_draw_state_3710;
    s32 scene_ctx;
    s32 scene_sub_a_3718;
    s32 scene_sub_b_371c;
    MichFogRigSlot primary_rig;
    MichFogRigSlot rigs[4];
    u8 reserved_135d0_pad[0x0];
    s32 field_135d0;
    s16 field_135d4;
    s16 field_135d6;
    s16 field_135d8;
    s16 field_135da;
    s32 chan_flags[4];
    s32 field_135ec;
} MichFogRigManager;

typedef struct MichFogAnimMaskOwner {
    u8 reserved_00[0x4E8];
    s32 mask_4e8;
    s32 mask_4ec;
} MichFogAnimMaskOwner;

typedef struct MichFogRigItem {
    u8 reserved_00[0xD10];
    s16 short_d10;
    s16 short_d12;
    u8 reserved_d14[0x25D4];
    u8 active_flag_32e8;
} MichFogRigItem;

STATIC_ASSERT(sizeof(MichFogAnimRecord) == 0x90, "MichFogAnimRecord size mismatch");
STATIC_ASSERT(offsetof(MichFogAnimRecord, flags_28) == 0x28, "MichFogAnimRecord flags_28 mismatch");
STATIC_ASSERT(offsetof(MichFogAnimRecord, weight_74) == 0x74, "MichFogAnimRecord weight_74 mismatch");
STATIC_ASSERT(offsetof(MichFogAnimRecord, weight_7c) == 0x7C, "MichFogAnimRecord weight_7c mismatch");
STATIC_ASSERT(offsetof(MichFogRigManager, chans) == 0x20, "MichFogRigManager chans mismatch");
STATIC_ASSERT(offsetof(MichFogRigManager, aux) == 0x34A0, "MichFogRigManager aux mismatch");
STATIC_ASSERT(offsetof(MichFogRigManager, primary_rig) == 0x3720, "MichFogRigManager primary_rig mismatch");
STATIC_ASSERT(offsetof(MichFogRigManager, rigs) == 0x6A10, "MichFogRigManager rigs mismatch");
STATIC_ASSERT(offsetof(MichFogRigManager, field_135d0) == 0x135D0, "MichFogRigManager field_135d0 mismatch");
STATIC_ASSERT(offsetof(MichFogRigManager, field_135ec) == 0x135EC, "MichFogRigManager field_135ec mismatch");
STATIC_ASSERT(offsetof(MichFogRigItem, active_flag_32e8) == 0x32E8, "MichFogRigItem active_flag_32e8 mismatch");

#endif /* RENDER_FOG_OVERLAY_C_H */
