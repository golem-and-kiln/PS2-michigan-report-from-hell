#ifndef VTABLE_EFFECT_VTABLE_H
#define VTABLE_EFFECT_VTABLE_H

#include "common.h"

typedef union MichEffectVtableAddr {
    uintptr_t raw_addr;
    void *raw_ptr;
} MichEffectVtableAddr;

typedef struct MichEffectVtableWork {
    u8 work_prefix[0x2524];
    s32 target_handle;
} MichEffectVtableWork;

STATIC_ASSERT(offsetof(MichEffectVtableWork, target_handle) == 0x2524,
              "MichEffectVtableWork target_handle mismatch");

#endif /* VTABLE_EFFECT_VTABLE_H */
