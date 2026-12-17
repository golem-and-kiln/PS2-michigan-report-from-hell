#ifndef CORE_MEMORY_ARENA_H
#define CORE_MEMORY_ARENA_H

#include "common.h"

#define CORE_GIF_REGS_ST_RGBAQ_XYZF2 0xFFFF512512512512ULL
#define CORE_GIF_REGS_ST_RGBAQ_XYZ2  0xFFFF412412412412ULL

typedef struct CoreArenaDmaGifHeader {
    u16 qwc;
    u16 dma_flags;
    u32 dma_addr;
    u32 vif_pad[2];
    u64 gif_lo;
    u64 gif_hi;
} CoreArenaDmaGifHeader;

typedef struct CoreArenaGsVertex {
    f32 s;
    f32 t;
    f32 q;
    u32 st_pad;
    u32 r;
    u32 g;
    u32 b;
    u32 a;
    u16 x;
    u16 x_pad;
    u16 y;
    u16 y_pad;
    u32 z_packed;
    u32 fog_adc;
} CoreArenaGsVertex;

typedef struct CoreArenaTriPacket {
    CoreArenaGsVertex verts[3];
} CoreArenaTriPacket;

typedef struct CoreArenaMeshData {
    s32 vert_count;
    s32 positions_ptr;
    s32 uvs_ptr;
} CoreArenaMeshData;

typedef struct CoreArenaMaterial {
    u32 flags;
    u8 mat_pad[0x18];
    f32 color_r;
    f32 color_g;
    f32 color_b;
    f32 color_a;
} CoreArenaMaterial;

typedef struct CoreArenaDrawObj {
    u32 obj_header;
    s32 mesh_ptr;
    u8 obj_pad_08[0x0C];
    s32 mat_ptr;
    u8 obj_pad_18[0x0C];
    f32 pos_x;
    f32 pos_y;
    f32 pos_z;
    f32 rot_x;
    f32 rot_y;
    f32 rot_z;
} CoreArenaDrawObj;

STATIC_ASSERT(sizeof(CoreArenaDmaGifHeader) == 0x20, "CoreArenaDmaGifHeader size mismatch");
STATIC_ASSERT(sizeof(CoreArenaGsVertex) == 0x30, "CoreArenaGsVertex size mismatch");
STATIC_ASSERT(sizeof(CoreArenaTriPacket) == 0x90, "CoreArenaTriPacket size mismatch");
STATIC_ASSERT(offsetof(CoreArenaMeshData, positions_ptr) == 0x04, "CoreArenaMeshData positions_ptr mismatch");
STATIC_ASSERT(offsetof(CoreArenaMeshData, uvs_ptr) == 0x08, "CoreArenaMeshData uvs_ptr mismatch");
STATIC_ASSERT(offsetof(CoreArenaMaterial, color_r) == 0x1C, "CoreArenaMaterial color_r mismatch");
STATIC_ASSERT(offsetof(CoreArenaMaterial, color_a) == 0x28, "CoreArenaMaterial color_a mismatch");
STATIC_ASSERT(offsetof(CoreArenaDrawObj, mesh_ptr) == 0x04, "CoreArenaDrawObj mesh_ptr mismatch");
STATIC_ASSERT(offsetof(CoreArenaDrawObj, mat_ptr) == 0x14, "CoreArenaDrawObj mat_ptr mismatch");
STATIC_ASSERT(offsetof(CoreArenaDrawObj, pos_x) == 0x24, "CoreArenaDrawObj pos_x mismatch");
STATIC_ASSERT(offsetof(CoreArenaDrawObj, rot_x) == 0x30, "CoreArenaDrawObj rot_x mismatch");

#endif /* CORE_MEMORY_ARENA_H */
