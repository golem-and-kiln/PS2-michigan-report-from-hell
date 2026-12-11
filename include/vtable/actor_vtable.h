#ifndef VTABLE_ACTOR_VTABLE_H
#define VTABLE_ACTOR_VTABLE_H

#include "common.h"

typedef union MichActorVtableAddr {
    uintptr_t raw_addr;
    void *raw_ptr;
} MichActorVtableAddr;

typedef struct MichActorVtableWork {
    u8 work_prefix[0x2524];
    s32 target_handle;
} MichActorVtableWork;

STATIC_ASSERT(offsetof(MichActorVtableWork, target_handle) == 0x2524,
              "MichActorVtableWork target_handle mismatch");

#endif /* VTABLE_ACTOR_VTABLE_H */
