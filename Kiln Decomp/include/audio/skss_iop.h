#ifndef AUDIO_SKSS_IOP_H
#define AUDIO_SKSS_IOP_H

#include "common.h"

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

typedef struct MichSkssVec3 {
    f32 x;
    f32 y;
    f32 z;
} MichSkssVec3;

typedef struct MichSkssUvVertex {
    u8 prefix_bytes[0x20];
    f32 u;
    f32 v;
    f32 q;
    u8 tail_bytes[4];
} MichSkssUvVertex;

typedef struct MichSkssQuadPacket {
    MichSkssUvVertex verts[4];
} MichSkssQuadPacket;

typedef struct MichSkssVoiceSlot {
    s16 is_active;
    u16 slot_padding;
    s32 secondary_param;
    s32 primary_param;
    s32 val_0c;
    s32 val_10;
    s32 th_bits_14;
    s32 tw_bits_18;
    s32 tbp0_1c;
    s32 cbp_20;
    s32 psm_24;
    s32 cpsm_28;
} MichSkssVoiceSlot;

typedef struct MichSkssTexInfo {
    u8 prefix_bytes[0x08];
    u32 flags_08;
    u8 mid_bytes[0x14];
    u64 tex0_20;
} MichSkssTexInfo;

typedef struct MichSkssGifPacket {
    u16 qwc;
    u8 dma_bytes[14];
    u64 gif_lo;
    u64 gif_hi;
} MichSkssGifPacket;

typedef struct MichSkssSoundObj {
    u8 pad_0000[0xF4];
    s16 bank_status_00f4;
    u8 pad_00f6[0x2F9E];
    f32 cam_blend_3094;
    u8 pad_3098[0x20];
    s32 mode_30b8;
    u8 pad_30bc[0x44];
    MichSkssVec3 vec_3100;
    u8 pad_310c[0x774C];
    s32 sfx_active_a858;
    s32 sfx_param_a85c;
    u8 pad_a860[0x8];
    s32 sfx_mode_a868;
    u8 pad_a86c[0xB8];
    u8 sfx_slot_a924[0x14];
} MichSkssSoundObj;

typedef struct MichSkssNodeEntry {
    s32 slot_id;
    u8 pad_0004[0xC];
    MichSkssTexInfo tex_a;
    u8 pad_0038[0x8];
    MichSkssTexInfo tex_b;
} MichSkssNodeEntry;

STATIC_ASSERT(sizeof(MichSkssVoiceSlot) == 0x2C, "MichSkssVoiceSlot size mismatch");
STATIC_ASSERT(offsetof(MichSkssVoiceSlot, th_bits_14) == 0x14, "MichSkssVoiceSlot th_bits_14 mismatch");
STATIC_ASSERT(offsetof(MichSkssVoiceSlot, tw_bits_18) == 0x18, "MichSkssVoiceSlot tw_bits_18 mismatch");
STATIC_ASSERT(offsetof(MichSkssVoiceSlot, tbp0_1c) == 0x1C, "MichSkssVoiceSlot tbp0_1c mismatch");
STATIC_ASSERT(offsetof(MichSkssVoiceSlot, cbp_20) == 0x20, "MichSkssVoiceSlot cbp_20 mismatch");
STATIC_ASSERT(offsetof(MichSkssVoiceSlot, psm_24) == 0x24, "MichSkssVoiceSlot psm_24 mismatch");
STATIC_ASSERT(offsetof(MichSkssVoiceSlot, cpsm_28) == 0x28, "MichSkssVoiceSlot cpsm_28 mismatch");
STATIC_ASSERT(offsetof(MichSkssGifPacket, gif_lo) == 0x10, "MichSkssGifPacket gif_lo mismatch");
STATIC_ASSERT(offsetof(MichSkssGifPacket, gif_hi) == 0x18, "MichSkssGifPacket gif_hi mismatch");
STATIC_ASSERT(offsetof(MichSkssSoundObj, vec_3100) == 0x3100, "MichSkssSoundObj vec_3100 mismatch");
STATIC_ASSERT(offsetof(MichSkssSoundObj, sfx_active_a858) == 0xA858, "MichSkssSoundObj sfx_active_a858 mismatch");
STATIC_ASSERT(offsetof(MichSkssSoundObj, sfx_slot_a924) == 0xA924, "MichSkssSoundObj sfx_slot_a924 mismatch");

#endif /* AUDIO_SKSS_IOP_H */
