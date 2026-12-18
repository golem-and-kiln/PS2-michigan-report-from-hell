#ifndef RENDER_FOG_OVERLAY_H
#define RENDER_FOG_OVERLAY_H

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

#define FOG_U32_SIGN_BIT      0x80000000U
#define FOG_ADC_CLEAR_MASK    0xFFFF7FFFU
#define FOG_ADC_ENABLE_BIT    0x00008000U
#define FOG_Z_PRESERVE_MASK   0xF000000FU
#define FOG_Z_VALUE_MASK      0x00FFFFFFU
#define FOG_VAL_FIELD_MASK    0x00000FF0U
#define FOG_MAT_FLAG_SHIFT    14U
#define FOG_ITEM_STRIDE       12

typedef struct MichFogIndexData {
    s32 count;
    s32 items_addr;
} MichFogIndexData;

typedef struct MichFogMaterial {
    u32 flags;
    u8 reserved_04[0x18];
    f32 color_r;
    f32 color_g;
    f32 color_b;
    f32 color_a;
} MichFogMaterial;

typedef struct MichFogDrawObj {
    s32 reserved_00;
    s32 index_data_addr;
    u8 reserved_08[0x0C];
    s32 mat_addr;
    u8 reserved_18[0x0C];
    f32 pos_x;
    f32 pos_y;
    f32 pos_z;
    f32 rot_x;
    f32 rot_y;
    f32 rot_z;
} MichFogDrawObj;

typedef struct MichFogVertex {
    f32 s;
    f32 t;
    f32 q;
    u32 pad_0c;
    u32 r;
    u32 g;
    u32 b;
    u32 a;
    u16 x;
    u16 pad_22;
    u16 y;
    u16 pad_26;
    u32 z_packed;
    u32 fog_adc;
} MichFogVertex;

typedef struct MichFogTriPacket {
    MichFogVertex verts[3];
} MichFogTriPacket;

typedef struct MichFogQuadPacket {
    MichFogVertex verts[4];
} MichFogQuadPacket;

STATIC_ASSERT(sizeof(MichFogVertex) == 0x30, "MichFogVertex size mismatch");
STATIC_ASSERT(offsetof(MichFogVertex, z_packed) == 0x28, "MichFogVertex z_packed mismatch");
STATIC_ASSERT(offsetof(MichFogVertex, fog_adc) == 0x2C, "MichFogVertex fog_adc mismatch");
STATIC_ASSERT(sizeof(MichFogTriPacket) == 0x90, "MichFogTriPacket size mismatch");
STATIC_ASSERT(sizeof(MichFogQuadPacket) == 0xC0, "MichFogQuadPacket size mismatch");
STATIC_ASSERT(offsetof(MichFogMaterial, color_r) == 0x1C, "MichFogMaterial color_r mismatch");
STATIC_ASSERT(offsetof(MichFogDrawObj, mat_addr) == 0x14, "MichFogDrawObj mat_addr mismatch");
STATIC_ASSERT(offsetof(MichFogDrawObj, pos_x) == 0x24, "MichFogDrawObj pos_x mismatch");
STATIC_ASSERT(offsetof(MichFogDrawObj, rot_x) == 0x30, "MichFogDrawObj rot_x mismatch");

#endif /* RENDER_FOG_OVERLAY_H */
