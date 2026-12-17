#ifndef CORE_SYSTEM_DISPATCH_H
#define CORE_SYSTEM_DISPATCH_H

#include "common.h"

typedef struct CoreSubEntryA {
    u32 count_00;
    s32 vec_ptr_04;
    s32 uv_ptr_08;
    s32 prev_ptr_0C;
    s32 next_ptr_10;
} CoreSubEntryA;

typedef struct CoreSubGroupB {
    u8 prefix_00[0x60];
    s16 count_60;
    u16 pad_62;
    s32 list_b_ptr_64;
    s16 count_68;
    u16 pad_6A;
    s32 list_a_ptr_6C;
} CoreSubGroupB;

typedef struct CoreAssetHeader {
    u8 prefix_00[0x08];
    s16 entry_count_08;
    u16 pad_0A;
    u32 pad_0C;
    u32 flags_10;
} CoreAssetHeader;

typedef struct CoreQueueNode {
    s32 prev_ptr;
    s32 next_ptr;
    s32 data_buf_ptr;
    s32 file_id;
    s32 end_ptr;
    u8 pad_14[0x0C];
    u8 pkt_20[0x20];
    s32 header_ptr;
    s32 sub_a_ptr;
    s32 sub_b_ptr;
    s32 override_hdr_4c;
    s32 sub_c_ptr;
    s32 state;
    s32 load_param;
    s32 async_id;
} CoreQueueNode;

typedef struct CoreTaskObj {
    s32 obj_ptr;
    s32 sub_a_ptr;
    s32 sub_b_ptr;
    s32 eff_head_0c;
    s32 eff_tail_10;
    s32 hdr_ptr;
    s32 prev_ptr;
    s32 next_ptr;
    s32 aux_data_20;
    f32 floats_24[6];
    s32 timer_3C;
    s32 task_state;
    s16 frame_44;
    s16 loop_46;
    s16 pause_state_48;
    u16 pad_4A;
} CoreTaskObj;

typedef struct CoreEffectLink {
    u8 prefix_00[0x50];
    s32 prev_ptr;
    s32 next_ptr;
} CoreEffectLink;

typedef struct CoreTexDesc {
    u8 prefix_00[0x08];
    u32 tex_dims_08;
    u8 prefix_0C[0x14];
    u64 tex0_base_20;
} CoreTexDesc;

typedef struct CoreClutInfo {
    u8 prefix_00[0x10];
    u64 cbp_val_10;
} CoreClutInfo;

STATIC_ASSERT(offsetof(CoreSubEntryA, next_ptr_10) == 0x10, "CoreSubEntryA next_ptr_10 mismatch");
STATIC_ASSERT(offsetof(CoreSubGroupB, list_a_ptr_6C) == 0x6C, "CoreSubGroupB list_a_ptr_6C mismatch");
STATIC_ASSERT(offsetof(CoreAssetHeader, flags_10) == 0x10, "CoreAssetHeader flags_10 mismatch");
STATIC_ASSERT(sizeof(CoreQueueNode) == 0x60, "CoreQueueNode size mismatch");
STATIC_ASSERT(offsetof(CoreQueueNode, state) == 0x54, "CoreQueueNode state mismatch");
STATIC_ASSERT(offsetof(CoreTaskObj, task_state) == 0x40, "CoreTaskObj task_state mismatch");
STATIC_ASSERT(offsetof(CoreTaskObj, pause_state_48) == 0x48, "CoreTaskObj pause_state_48 mismatch");
STATIC_ASSERT(offsetof(CoreEffectLink, prev_ptr) == 0x50, "CoreEffectLink prev_ptr mismatch");
STATIC_ASSERT(offsetof(CoreTexDesc, tex0_base_20) == 0x20, "CoreTexDesc tex0_base_20 mismatch");
STATIC_ASSERT(offsetof(CoreClutInfo, cbp_val_10) == 0x10, "CoreClutInfo cbp_val_10 mismatch");

#endif /* CORE_SYSTEM_DISPATCH_H */
