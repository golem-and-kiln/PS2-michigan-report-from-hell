#ifndef CORE_SYSTEM_DISPATCH_C_H
#define CORE_SYSTEM_DISPATCH_C_H

#include <stdint.h>
#include <string.h>

#include "common.h"
#include "types/all_types.h"
#include "boot/system_main.h"

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

#define CORE_MC_PATH_CLEAR_BYTES 22
#define CORE_MC_HEADER_CLEAR_BYTES 0x3C4
#define CORE_THREAD_STACK_SIZE 0x4000
#define CORE_THREAD_STACK_STRIDE 0x4000
#define CORE_THREAD_STACK_BASE_OFF 0xC90
#define CORE_THREAD_PRIO_BIAS 0x20
#define CORE_THREAD_PRIO_MIN 2
#define CORE_THREAD_PRIO_MAX 0x40

#define CORE_SLOT_FLAG_WAIT 0x0001U
#define CORE_SLOT_FLAG_COUNTED 0x0004U
#define CORE_SLOT_FLAG_SUSPEND 0x0008U
#define CORE_SLOT_FLAG_BREAK 0x0010U
#define CORE_SLOT_FLAG_PAUSE_SEMA 0x0020U
#define CORE_SLOT_FLAG_TASK_ACTIVE 0x0040U

typedef s32 (*CoreThreadTaskFn)(s32 arg_a, s32 arg_b);

typedef struct MichGsTest2Packet {
    u64 dma_tag;
    u64 dma_pad;
    u64 gif_tag_lo;
    u64 gif_tag_hi;
    u64 test2_val;
    u64 test2_reg;
} MichGsTest2Packet;

typedef struct MichCoreSemaParam {
    s32 count;
    s32 max_count;
    s32 init_count;
    s32 wait_threads;
    u32 attr;
    u32 option;
} MichCoreSemaParam;

typedef struct MichCoreThreadSlot {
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
    s32 reserved_20;
    u32 tick_fn;
    u32 done_fn;
    s32 cb_arg_a;
    s32 cb_arg_b;
    s32 thread_status;
    u32 thread_entry;
    u32 thread_stack;
    s32 thread_stack_size;
    u32 thread_gp;
    s32 thread_prio;
    u8 reserved_4c[0x18];
} MichCoreThreadSlot;

typedef union CoreTaskFnAddr {
    u32 raw;
    CoreThreadTaskFn fn;
} CoreTaskFnAddr;

typedef union CoreSlotEntryFnAddr {
    u32 raw;
    void (*fn)(s32 *slot_index_ptr);
} CoreSlotEntryFnAddr;

STATIC_ASSERT(sizeof(MichGsTest2Packet) == 0x30, "MichGsTest2Packet size mismatch");
STATIC_ASSERT(sizeof(MichCoreSemaParam) == 0x18, "MichCoreSemaParam size mismatch");
STATIC_ASSERT(offsetof(MichCoreThreadSlot, flags) == 0x12, "MichCoreThreadSlot flags mismatch");
STATIC_ASSERT(offsetof(MichCoreThreadSlot, slot_index) == 0x14, "MichCoreThreadSlot slot_index mismatch");
STATIC_ASSERT(offsetof(MichCoreThreadSlot, tick_fn) == 0x24, "MichCoreThreadSlot tick_fn mismatch");
STATIC_ASSERT(offsetof(MichCoreThreadSlot, done_fn) == 0x28, "MichCoreThreadSlot done_fn mismatch");
STATIC_ASSERT(offsetof(MichCoreThreadSlot, thread_status) == 0x34, "MichCoreThreadSlot thread_status mismatch");
STATIC_ASSERT(offsetof(MichCoreThreadSlot, thread_prio) == 0x48, "MichCoreThreadSlot thread_prio mismatch");
STATIC_ASSERT(sizeof(MichCoreThreadSlot) == 0x64, "MichCoreThreadSlot size mismatch");

static inline void *core_disp_unpack_ptr(s32 addr_val) {
    void *ptr = NULL;
    uintptr_t raw = (uintptr_t)(u32)addr_val;
    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static inline s32 core_disp_pack_ptr(const void *ptr) {
    uintptr_t raw = 0;
    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)(u32)raw;
}

#endif /* CORE_SYSTEM_DISPATCH_C_H */
