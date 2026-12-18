#ifndef RENDER_SHADOW_CLIP_H
#define RENDER_SHADOW_CLIP_H

#include "common.h"
#include "types/all_types.h"
#include "render/tex_palette.h"

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

#define SHADOW_CLIP_SCREEN_CX    32768.0f
#define SHADOW_CLIP_U32_SIGN_BIT 0x80000000U
#define SHADOW_CLIP_DEFAULT_Z    0xFFFFFFFFU
#define SHADOW_CLIP_BAR_W        48.0f
#define SHADOW_CLIP_BAR_HALF_H   24.0
#define SHADOW_CLIP_HORIZ_LEN    192.0f
#define SHADOW_CLIP_VERT_LEN     96.0f
#define SHADOW_CLIP_BRACKET_CNT  8

typedef struct MichShadowDisplayEntry {
    u8 reserved_00[0x130];
    u8 queue_130[0xED0];
} MichShadowDisplayEntry;

typedef struct MichShadowDisplayList {
    MichShadowDisplayEntry entries[2];
} MichShadowDisplayList;

STATIC_ASSERT(sizeof(MichShadowDisplayEntry) == 0x1000, "MichShadowDisplayEntry size mismatch");
STATIC_ASSERT(offsetof(MichShadowDisplayEntry, queue_130) == 0x130, "MichShadowDisplayEntry queue_130 mismatch");

#endif /* RENDER_SHADOW_CLIP_H */
