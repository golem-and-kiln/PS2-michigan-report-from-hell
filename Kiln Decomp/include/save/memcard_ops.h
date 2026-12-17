#ifndef SAVE_MEMCARD_OPS_H
#define SAVE_MEMCARD_OPS_H

#include <stdint.h>
#include <string.h>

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

#define SAVE_PAD_DIR_MASK 0x5000U
#define SAVE_YOSHI_PATH_COUNT 4

typedef struct MichSaveMenuPaths {
    u8 header_bytes[0x48C];
    char dir_path[0x17];
    char data_path[0x31];
    char icon_sys_path[0x31];
} MichSaveMenuPaths;

typedef struct MichSaveTaskObj {
    u8 task_header[4];
    u8 mode_flag;
    u8 task_tail[0x1B];
} MichSaveTaskObj;

typedef struct MichSavePadButtons {
    u8 pad_header[0x132];
    u16 dir_buttons_p0;
    u16 trig_buttons_p0;
    u8 pad_gap[0x0C];
    u16 dir_buttons_p1;
    u16 trig_buttons_p1;
} MichSavePadButtons;

typedef struct MichSaveDialogSize {
    s16 width;
    s16 height;
    s16 secondary_width;
    s16 secondary_height;
} MichSaveDialogSize;

typedef struct MichSaveMenuPacketSlot {
    u8 slot_header[0x38];
    u32 rgba_word;
    u32 q_float_bits;
    u64 xy_start_z;
    u64 slot_mid_48;
    u64 xy_end_z;
    u8 slot_gap[0x140];
    u32 rgba_word_b;
    u32 q_float_bits_b;
    u64 xy_start_z_b;
    u64 slot_mid_1a8;
    u64 xy_end_z_b;
    u8 slot_gap_b[0x140];
    u32 rgba_word_c;
    u32 q_float_bits_c;
    u64 xy_start_z_c;
    u64 slot_mid_308;
    u64 xy_end_z_c;
} MichSaveMenuPacketSlot;

typedef struct MichSaveDisplayBufferBank {
    u8 bank_bytes[0x10000];
} MichSaveDisplayBufferBank;

STATIC_ASSERT(offsetof(MichSaveMenuPaths, dir_path) == 0x48C, "MichSaveMenuPaths dir_path mismatch");
STATIC_ASSERT(offsetof(MichSaveMenuPaths, data_path) == 0x4A3, "MichSaveMenuPaths data_path mismatch");
STATIC_ASSERT(offsetof(MichSaveMenuPaths, icon_sys_path) == 0x4D4, "MichSaveMenuPaths icon_sys_path mismatch");
STATIC_ASSERT(offsetof(MichSavePadButtons, dir_buttons_p0) == 0x132, "MichSavePadButtons dir_buttons_p0 mismatch");
STATIC_ASSERT(offsetof(MichSavePadButtons, trig_buttons_p1) == 0x144, "MichSavePadButtons trig_buttons_p1 mismatch");
STATIC_ASSERT(offsetof(MichSaveMenuPacketSlot, rgba_word) == 0x38, "MichSaveMenuPacketSlot rgba_word mismatch");
STATIC_ASSERT(offsetof(MichSaveMenuPacketSlot, xy_start_z) == 0x40, "MichSaveMenuPacketSlot xy_start_z mismatch");
STATIC_ASSERT(offsetof(MichSaveMenuPacketSlot, xy_end_z) == 0x50, "MichSaveMenuPacketSlot xy_end_z mismatch");
STATIC_ASSERT(offsetof(MichSaveMenuPacketSlot, rgba_word_b) == 0x198, "MichSaveMenuPacketSlot rgba_word_b mismatch");
STATIC_ASSERT(offsetof(MichSaveMenuPacketSlot, xy_start_z_b) == 0x1A0, "MichSaveMenuPacketSlot xy_start_z_b mismatch");
STATIC_ASSERT(offsetof(MichSaveMenuPacketSlot, rgba_word_c) == 0x2F8, "MichSaveMenuPacketSlot rgba_word_c mismatch");
STATIC_ASSERT(offsetof(MichSaveMenuPacketSlot, xy_start_z_c) == 0x300, "MichSaveMenuPacketSlot xy_start_z_c mismatch");

static inline void *save_unpack_ptr(s32 addr_val) {
    void *ptr = NULL;
    uintptr_t raw = (uintptr_t)(u32)addr_val;
    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static inline s32 save_pack_ptr(const void *ptr) {
    uintptr_t raw = 0;
    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)(u32)raw;
}

static inline void save_flush_cache(s32 mode) {
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
    FlushCache(mode);
#ifdef __clang__
#pragma clang diagnostic pop
#endif
}

#endif /* SAVE_MEMCARD_OPS_H */
