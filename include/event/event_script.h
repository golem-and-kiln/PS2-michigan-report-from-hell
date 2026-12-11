#ifndef EVENT_EVENT_SCRIPT_H
#define EVENT_EVENT_SCRIPT_H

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

typedef struct MichEventCmdEntry {
    s16 opcode;
    s16 cmd_id;
    s16 cmd_sub;
    u8 reserved_06[0x0A];
    f32 params[4];
} MichEventCmdEntry;

typedef struct MichEventScriptCtx {
    u8 header_bytes[0x68];
    u8 timer_active;
    u8 reserved_69[0x03];
    s32 timer_target;
    s32 timer_seconds;
    s32 timer_frames;
    u8 reserved_78[0x08];
    u8 active_flags[4];
    u8 saved_flags[4];
    u8 body_bytes[0x528];
    s32 script_data_ptr;
    u8 mid_bytes_5b4[0x0C];
    s32 enqueue_enabled;
    u8 mid_bytes_5c4[0x1D0];
    s32 script_pc;
    u8 mid_bytes_798[0xE8];
    MichEventCmdEntry cmd_queue[32];
    s32 cmd_count;
    s32 cmd_cursor;
    s16 label_stack[32];
    s32 stack_depth;
} MichEventScriptCtx;

STATIC_ASSERT(sizeof(MichEventCmdEntry) == 0x20, "MichEventCmdEntry size mismatch");
STATIC_ASSERT(offsetof(MichEventCmdEntry, params) == 0x10, "MichEventCmdEntry params mismatch");
STATIC_ASSERT(offsetof(MichEventScriptCtx, timer_active) == 0x68, "MichEventScriptCtx timer_active mismatch");
STATIC_ASSERT(offsetof(MichEventScriptCtx, active_flags) == 0x80, "MichEventScriptCtx active_flags mismatch");
STATIC_ASSERT(offsetof(MichEventScriptCtx, saved_flags) == 0x84, "MichEventScriptCtx saved_flags mismatch");
STATIC_ASSERT(offsetof(MichEventScriptCtx, script_data_ptr) == 0x5B0, "MichEventScriptCtx script_data_ptr mismatch");
STATIC_ASSERT(offsetof(MichEventScriptCtx, enqueue_enabled) == 0x5C0, "MichEventScriptCtx enqueue_enabled mismatch");
STATIC_ASSERT(offsetof(MichEventScriptCtx, script_pc) == 0x794, "MichEventScriptCtx script_pc mismatch");
STATIC_ASSERT(offsetof(MichEventScriptCtx, cmd_queue) == 0x880, "MichEventScriptCtx cmd_queue mismatch");
STATIC_ASSERT(offsetof(MichEventScriptCtx, cmd_count) == 0xC80, "MichEventScriptCtx cmd_count mismatch");
STATIC_ASSERT(offsetof(MichEventScriptCtx, cmd_cursor) == 0xC84, "MichEventScriptCtx cmd_cursor mismatch");
STATIC_ASSERT(offsetof(MichEventScriptCtx, label_stack) == 0xC88, "MichEventScriptCtx label_stack mismatch");
STATIC_ASSERT(offsetof(MichEventScriptCtx, stack_depth) == 0xCC8, "MichEventScriptCtx stack_depth mismatch");

static inline void *event_unpack_ptr(s32 addr_val) {
    void *ptr = NULL;
    uintptr_t raw = (uintptr_t)(u32)addr_val;
    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static inline s32 event_pack_ptr(const void *ptr) {
    uintptr_t raw = 0;
    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)(u32)raw;
}

#endif /* EVENT_EVENT_SCRIPT_H */
