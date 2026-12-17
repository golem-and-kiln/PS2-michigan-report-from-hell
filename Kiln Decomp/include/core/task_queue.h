#ifndef CORE_TASK_QUEUE_H
#define CORE_TASK_QUEUE_H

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

#define TASKQ_SWAP_SLOT_COUNT 40
#define TASKQ_SWAP_POOL_BYTES 0x280
#define TASKQ_NODE_STRIDE 0x30
#define TASKQ_TEX_ENTRY_STRIDE 0x60
#define TASKQ_SUB_OBJ_STRIDE 0x100
#define TASKQ_PI_F 3.1415927f
#define TASKQ_TWO_PI_F 6.2831855f

typedef struct MichViewClipNode {
    f32 vec_a[4];
    f32 vec_b[4];
    s32 list_ptr;
    u8 list_len;
    u8 visible_flag;
    u8 reserved_26[0x0A];
} MichViewClipNode;

typedef struct MichTexSwapSlot {
    u8 tex_id;
    u8 active_flag;
    u16 src_x;
    u16 src_y;
    u16 src_tbp;
    u16 dst_x;
    u16 dst_y;
    u16 dst_tbp;
    u8 lru_age;
    u8 reserved_0f;
} MichTexSwapSlot;

typedef struct MichViewClipTexEntry {
    u8 header_bytes[0x40];
    s32 pkt_buf0;
    s32 pkt_buf1;
    u8 reserved_48[0x08];
    s8 entry_type;
    s8 visible_flag;
    s8 swapped_flag;
    u8 reserved_53[0x0D];
} MichViewClipTexEntry;

typedef struct MichViewClip {
    f32 pos[4];
    f32 rot[4];
    u8 frustum_data[0x1C0];
    s32 state;
    u32 node_count;
    u32 tex_count;
    u32 sub_count;
    u32 clip_type;
    u8 has_tex_swap;
    u8 has_obj_swap;
    u8 tex_swap_dirty;
    u8 reserved_1f7;
    s32 nodes_ptr;
    s32 tex_entries_ptr;
    s32 swap_slots_ptr;
    s32 sub_objs_ptr;
    s32 gmf_target;
    u8 reserved_20c[0x94];
    u8 sub_block_2a0[0xC0];
    u8 sub_block_360[0x60];
    u8 sub_block_3c0[0x60];
    s32 win_state;
    s32 win_mode;
    s32 target_a;
    s32 target_b;
    s32 anim_handle;
    s32 win_cfg_ptr;
    u8 reserved_438[0x08];
    f32 base_pos[4];
    f32 rot_a[4];
    f32 rot_b[4];
    f32 world_pt_0[4];
    f32 world_pt_1[4];
    f32 world_pt_2[4];
    f32 world_pt_3[4];
} MichViewClip;

typedef struct MichViewWinCfg {
    u8 header_bytes[0x2C];
    u16 win_type;
    u16 reserved_2e;
    u8 mid_bytes[0x10];
    f32 tan_angle_rad;
    u8 pad_44[0x1C];
    f32 flip_sign;
    u8 pad_64[0x0C];
    f32 base_pos[4];
} MichViewWinCfg;

typedef struct MichQueueSemaParam {
    s32 count;
    s32 max_count;
    s32 init_count;
    s32 wait_threads;
    u32 attr;
    u32 option;
} MichQueueSemaParam;

STATIC_ASSERT(sizeof(MichViewClipNode) == TASKQ_NODE_STRIDE, "MichViewClipNode size mismatch");
STATIC_ASSERT(sizeof(MichTexSwapSlot) == 0x10, "MichTexSwapSlot size mismatch");
STATIC_ASSERT(sizeof(MichViewClipTexEntry) == TASKQ_TEX_ENTRY_STRIDE, "MichViewClipTexEntry size mismatch");
STATIC_ASSERT(offsetof(MichViewClip, frustum_data) == 0x20, "MichViewClip frustum_data mismatch");
STATIC_ASSERT(offsetof(MichViewClip, state) == 0x1E0, "MichViewClip state mismatch");
STATIC_ASSERT(offsetof(MichViewClip, gmf_target) == 0x208, "MichViewClip gmf_target mismatch");
STATIC_ASSERT(offsetof(MichViewClip, win_state) == 0x420, "MichViewClip win_state mismatch");
STATIC_ASSERT(offsetof(MichViewClip, win_cfg_ptr) == 0x434, "MichViewClip win_cfg_ptr mismatch");
STATIC_ASSERT(offsetof(MichViewClip, base_pos) == 0x440, "MichViewClip base_pos mismatch");
STATIC_ASSERT(offsetof(MichViewClip, world_pt_3) == 0x4A0, "MichViewClip world_pt_3 mismatch");
STATIC_ASSERT(sizeof(MichViewClip) == 0x4B0, "MichViewClip size mismatch");

static inline void *taskq_unpack_ptr(s32 addr_val) {
    void *ptr = NULL;
    uintptr_t raw = (uintptr_t)(u32)addr_val;
    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static inline s32 taskq_pack_ptr(const void *ptr) {
    uintptr_t raw = 0;
    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)(u32)raw;
}

#endif /* CORE_TASK_QUEUE_H */
