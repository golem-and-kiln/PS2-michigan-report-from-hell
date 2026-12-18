#ifndef BOOT_SYSTEM_MAIN_H
#define BOOT_SYSTEM_MAIN_H

#include "common.h"

#ifdef __clang__
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif

#define BOOT_VBLANK_CB_COUNT   8
#define BOOT_THREAD_SLOT_COUNT 32
#define BOOT_SLOT_FLAG_WAIT    0x0001U
#define BOOT_SLOT_FLAG_SUSPEND 0x0008U
#define BOOT_SLOT_FLAGS_INIT   0x007FU

typedef s32 (*BootVblankCallbackFn)(s32 active, u32 cb_param_a, u32 cb_param_b);
typedef void (*BootSlotCleanupFn)(s32 *slot_index_ptr);

typedef struct BootVblankCallback {
    u32 fn;
    u32 cb_param_a;
    u32 cb_param_b;
    u32 reserved;
} BootVblankCallback;

typedef struct BootThreadSlot {
    s32 thread_id;
    u32 entry_fn;
    u32 cleanup_cb;
    u16 counter_c;
    u16 counter_e;
    u16 counter_10;
    u16 flags;
    s32 slot_index;
    s32 extra_param_18;
    s32 param_1c;
    s32 pad_20;
    s32 tick_fn;
    s32 done_fn;
    s32 cb_arg_a;
    s32 cb_arg_b;
    u8 reserved_34[0x10];
    u32 gp_reg;
    u8 reserved_48[0x1C];
} BootThreadSlot;

typedef struct BootSysSemaParam {
    s32 count;
    s32 max_count;
    s32 init_count;
    s32 wait_threads;
    u32 attr;
    u32 option;
} BootSysSemaParam;

typedef union BootVblankFnAddr {
    u32 raw;
    BootVblankCallbackFn fn;
} BootVblankFnAddr;

typedef union BootSlotCleanupAddr {
    u32 raw;
    BootSlotCleanupFn fn;
} BootSlotCleanupAddr;

STATIC_ASSERT(sizeof(BootVblankCallback) == 0x10, "BootVblankCallback size mismatch");
STATIC_ASSERT(offsetof(BootThreadSlot, flags) == 0x12, "BootThreadSlot flags mismatch");
STATIC_ASSERT(offsetof(BootThreadSlot, slot_index) == 0x14, "BootThreadSlot slot_index mismatch");
STATIC_ASSERT(offsetof(BootThreadSlot, gp_reg) == 0x44, "BootThreadSlot gp_reg mismatch");
STATIC_ASSERT(sizeof(BootThreadSlot) == 0x64, "BootThreadSlot size mismatch");
STATIC_ASSERT(offsetof(BootSysSemaParam, max_count) == 0x04, "BootSysSemaParam max_count mismatch");
STATIC_ASSERT(offsetof(BootSysSemaParam, init_count) == 0x08, "BootSysSemaParam init_count mismatch");
STATIC_ASSERT(offsetof(BootSysSemaParam, option) == 0x14, "BootSysSemaParam option mismatch");
STATIC_ASSERT(sizeof(BootSysSemaParam) == 0x18, "BootSysSemaParam size mismatch");

#endif /* BOOT_SYSTEM_MAIN_H */
