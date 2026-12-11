#ifndef CORE_MEMORY_ARENA_C_H
#define CORE_MEMORY_ARENA_C_H

#include "common.h"

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#include "sdk/ee_sdk.h"
#pragma clang diagnostic pop

typedef void (*CoreCdvdSlotCallback)(u32 entry_id, s32 state, void *data_buf, u32 async_flag);

typedef struct CoreArenaDmaPacket {
    u64 dma_tag;
    u64 dma_pad;
    u64 gif_tag;
    u64 gif_regs;
} CoreArenaDmaPacket;

typedef struct CoreArenaTexVertex {
    f32 x;
    f32 y;
    f32 z;
    u32 w_bits;
} CoreArenaTexVertex;

typedef struct CoreArenaEntity {
    u8 reserved_00[0x40];
    u32 primary_node_addr;
    u8 reserved_44[0x08];
    u32 override_node_addr;
    u8 reserved_50[0xEC];
    f32 attrib_13C;
    f32 attrib_140;
    u32 reserved_144;
    f32 attrib_148;
    f32 attrib_14C;
    f32 attrib_150;
} CoreArenaEntity;

typedef struct CoreArenaNodeA {
    u32 header_00;
    f32 vec_x;
    f32 vec_y;
    f32 vec_z;
    u8 reserved_10[0x04];
    f32 alt_x;
    f32 alt_y;
    f32 alt_z;
} CoreArenaNodeA;

typedef struct CoreArenaSemaParam {
    s32 current_count;
    s32 max_count;
    s32 init_count;
    s32 wait_threads;
    u32 attr;
    u32 option;
} CoreArenaSemaParam;

typedef struct CoreCdvdQueueSlot {
    u32 entry_id;
    s32 priority_04;
    s32 state_08;
    u32 flags_0C;
    s32 total_sectors_10;
    s32 buf_addr_14;
    s32 start_sector_18;
    s32 cmd_1C;
    s32 remain_sectors_20;
    s32 read_sectors_24;
    u32 callback_28;
    u8 payload_2C[0x40];
} CoreCdvdQueueSlot;

STATIC_ASSERT(sizeof(CoreCdvdQueueSlot) == 0x6C, "CoreCdvdQueueSlot size mismatch");
STATIC_ASSERT(sizeof(CoreArenaSemaParam) == 0x18, "CoreArenaSemaParam size mismatch");

#endif /* CORE_MEMORY_ARENA_C_H */
