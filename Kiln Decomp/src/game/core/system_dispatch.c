/* Render queue node state machine, task/effect linked-list dispatch, and TEX0 packet setup. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif
#include "game_protos.h"
#include "core/system_dispatch.h"

static void *sys_unpack_ptr(s32 addr) {
    uintptr_t raw = (uintptr_t)(u32)addr;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static s32 sys_pack_ptr(void *ptr) {
    uintptr_t raw = 0;

    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)(u32)raw;
}

static s32 sys_queue_push_back(CoreQueueNode *node) {
    s32 node_addr = sys_pack_ptr(node);
    void *node_raw = node;

    if (g_QueueLinkHead != NULL) {
        void *tail_raw = g_QueueLinkTail;
        CoreQueueNode *tail = tail_raw;

        tail->next_ptr = node_addr;
        node->prev_ptr = sys_pack_ptr(tail);
        g_QueueLinkTail = node_raw;
    } else {
        g_QueueLinkHead = node_raw;
        g_QueueLinkTail = node_raw;
    }
    return 0;
}

static void sys_align_and_submit_packet(CoreQueueNode *node, s32 end_addr) {
    s32 diff = end_addr - node->data_buf_ptr;
    s32 aligned_rem = diff % 16;

    node->end_ptr = end_addr + (16 - aligned_rem);
    Core_UpdateHelper_010(node);
}

static void sys_setup_loaded_node(CoreQueueNode *node) {
    s32 hdr_addr = node->data_buf_ptr;
    CoreAssetHeader *hdr = sys_unpack_ptr(hdr_addr);
    u32 flags = hdr->flags_10;
    u32 mode = (flags >> 8) & 3U;

    node->header_ptr = hdr_addr;
    if (mode == 2U) {
        s32 grp_addr = hdr_addr + 0x44;
        CoreSubGroupB *grp = sys_unpack_ptr(grp_addr);
        s32 list_a_base = grp_addr + 0x70;
        s32 list_b_base;
        s32 count_a;
        s32 count_b;
        s32 i;

        node->sub_c_ptr = grp_addr;
        grp->list_a_ptr_6C = list_a_base;
        count_a = grp->count_68;
        for (i = 0; i < count_a - 1; i++) {
            s32 entry_addr = list_a_base + (i * 0x18);
            s32 *next_slot = sys_unpack_ptr(entry_addr + 0x14);
            s32 *after_next_slot = sys_unpack_ptr(entry_addr + 0x2C);

            *next_slot = entry_addr + 0x18;
            *after_next_slot = 0;
        }

        list_b_base = list_a_base + (count_a * 0x18);
        grp->list_b_ptr_64 = list_b_base;
        count_b = grp->count_60;
        for (i = 0; i < count_b - 1; i++) {
            s32 entry_addr = list_b_base + (i * 0x1C);
            s32 *next_slot = sys_unpack_ptr(entry_addr + 0x18);
            s32 *after_next_slot = sys_unpack_ptr(entry_addr + 0x34);

            *next_slot = entry_addr + 0x1C;
            *after_next_slot = 0;
        }

        if (((hdr->flags_10 >> 14) & 1U) == 1U) {
            sys_align_and_submit_packet(node, list_b_base + (count_b * 0x1C));
        }
    } else {
        s32 cur_addr = hdr_addr + 0x44;
        CoreSubEntryA *cur = sys_unpack_ptr(cur_addr);
        s32 count = hdr->entry_count_08;
        s32 i;

        node->sub_a_ptr = cur_addr;
        cur->prev_ptr_0C = 0;
        cur->next_ptr_10 = 0;

        for (i = 0; i < count - 1; i++) {
            s32 vec_addr = cur_addr + 0x14;
            s32 next_addr;
            CoreSubEntryA *next;

            cur->vec_ptr_04 = vec_addr;
            if (((hdr->flags_10 >> 15) & 1U) == 1U) {
                cur->uv_ptr_08 = vec_addr + (s32)(cur->count_00 * 12U);
                next_addr = cur->uv_ptr_08 + (s32)(cur->count_00 * 8U);
            } else {
                cur->uv_ptr_08 = 0;
                next_addr = vec_addr + (s32)(cur->count_00 * 12U);
            }
            cur->next_ptr_10 = next_addr;
            next = sys_unpack_ptr(next_addr);
            next->prev_ptr_0C = cur_addr;
            cur_addr = next_addr;
            cur = next;
            cur->next_ptr_10 = 0;
        }

        cur->vec_ptr_04 = cur_addr + 0x14;
        if (((hdr->flags_10 >> 15) & 1U) == 1U) {
            cur->uv_ptr_08 = cur->vec_ptr_04 + (s32)(cur->count_00 * 12U);
        } else {
            cur->uv_ptr_08 = 0;
        }
        node->sub_b_ptr = cur_addr;

        if (((hdr->flags_10 >> 14) & 1U) == 1U) {
            s32 end_addr;

            if (((hdr->flags_10 >> 15) & 1U) == 1U) {
                end_addr = cur->uv_ptr_08 + (s32)(cur->count_00 * 8U);
            } else {
                end_addr = cur->vec_ptr_04 + (s32)(cur->count_00 * 12U);
            }
            sys_align_and_submit_packet(node, end_addr);
        }
    }
}

static s32 sys_finish_or_loop_task(s32 *cur_ref, CoreTaskObj *task, s32 list_kind) {
    CoreAssetHeader *hdr = sys_unpack_ptr(task->hdr_ptr);

    if (((hdr->flags_10 >> 13) & 1U) == 1U) {
        if (list_kind == 1) {
            CoreQueueNode *owner = sys_unpack_ptr(task->obj_ptr);

            if (task->task_state == 4) {
                task->sub_a_ptr = owner->sub_a_ptr;
            } else {
                task->sub_a_ptr = owner->sub_b_ptr;
            }
            if (task->sub_a_ptr != 0) {
                return 1;
            }
        } else {
            task->timer_3C = 0;
            return 1;
        }
    }

    *cur_ref = task->next_ptr;
    if (list_kind == 2) {
        Core_ProcessStep_027(task);
    } else {
        Core_ProcessStep_026(task);
    }
    return 0;
}

static s32 sys_unlink_and_recycle_task(void *obj_a, s32 is_deferred) {
    CoreTaskObj *task = obj_a;
    s32 eff_addr;

    g_CoreGpState_006--;
    if (task->prev_ptr != 0) {
        CoreTaskObj *prev = sys_unpack_ptr(task->prev_ptr);

        if (task->next_ptr != 0) {
            CoreTaskObj *next = sys_unpack_ptr(task->next_ptr);

            next->prev_ptr = task->prev_ptr;
            prev->next_ptr = task->next_ptr;
        } else {
            prev->next_ptr = 0;
            if (is_deferred != 0) {
                g_CoreGpState_004 = task->prev_ptr;
            } else {
                g_CoreGpState_003 = task->prev_ptr;
            }
        }
    } else {
        void *next_raw = sys_unpack_ptr(task->next_ptr);
        CoreTaskObj *next = next_raw;

        if (is_deferred != 0) {
            g_TaskDeferredListHead = next_raw;
            if (next != NULL) {
                next->prev_ptr = 0;
            } else {
                g_CoreGpState_004 = 0;
            }
        } else {
            g_TaskActiveListHead = next_raw;
            if (next != NULL) {
                next->prev_ptr = 0;
            } else {
                g_CoreGpState_003 = 0;
            }
        }
    }

    eff_addr = task->eff_head_0c;
    while (eff_addr != 0) {
        CoreEffectLink *eff = sys_unpack_ptr(eff_addr);
        s32 next_eff = eff->next_ptr;

        if (eff->prev_ptr == 0) {
            task->eff_head_0c = next_eff;
        }
        if (next_eff == 0) {
            task->eff_tail_10 = 0;
        }
        Core_UpdateHelper_012(eff);
        task->loop_46--;
        eff_addr = next_eff;
    }

    task->sub_a_ptr = 0;
    task->obj_ptr = 0;
    task->hdr_ptr = 0;
    task->sub_b_ptr = 0;
    task->task_state = 3;
    task->timer_3C = 0;
    TaskList_PushFront(obj_a);
    return 0;
}

s32 Core_GetOrSetField_006(void *obj_a, s32 val_b, s32 val_c) {
    CoreQueueNode *node = obj_a;

    node->state = 1;
    node->file_id = val_b;
    node->load_param = val_c;
    return sys_queue_push_back(node);
}

s32 Core_GetOrSetField_007(void *obj_a, s32 val_b) {
    CoreQueueNode *node = obj_a;

    node->state = 9;
    node->data_buf_ptr = val_b;
    return sys_queue_push_back(node);
}

s32 Core_ProcessStep_021(void) {
    CoreQueueNode *node;
    s32 slot_addr;
    s32 ctx_idx;

    WaitSema(g_CoreBuffer_003);
    ctx_idx = g_RenderViewContext;
    g_CoreBuffer_002 = 0;
    g_CoreGpState_007 = (ctx_idx == 0) ? g_CoreGpState_008 : g_CoreGpState_009;

    {
        void *head_raw = g_QueueLinkHead;
        node = head_raw;
    }
    while (node != NULL) {
        CoreQueueNode *next_node = sys_unpack_ptr(node->next_ptr);

        switch (node->state) {
            case 1:
                node->data_buf_ptr = 0;
                node->async_id = Core_ProcessStep_063(
                    sys_unpack_ptr(node->file_id),
                    node->load_param,
                    &node->data_buf_ptr,
                    0
                );
                if (node->async_id >= 0) {
                    node->state = 2;
                }
                break;

            case 2:
                if (Core_UpdateHelper_016(node->async_id) != 0) {
                    node->state = 3;
                    sys_setup_loaded_node(node);
                }
                break;

            case 8:
                if (node->data_buf_ptr != 0) {
                    Boot_ProcessStep_009(node->data_buf_ptr);
                }
                Core_UpdateHelper_011(node);
                Core_UpdateHelper_009(node);
                break;

            case 9:
                node->state = 3;
                sys_setup_loaded_node(node);
                break;

            case 10:
                Core_UpdateHelper_011(node);
                Core_UpdateHelper_009(node);
                break;

            default:
                break;
        }
        node = next_node;
    }

    slot_addr = sys_pack_ptr(&g_DisplayBufferState[g_RenderViewContext << 10]);
    Core_ProcessStep_022(g_TaskActiveListHead, 1);
    Core_ProcessStep_076(slot_addr, sys_pack_ptr(&g_CoreBuffer_017[g_RenderViewContext * 0x18]), 0);
    Core_ProcessStep_022(g_TaskDeferredListHead, 2);
    Core_ProcessStep_076(slot_addr, sys_pack_ptr(&g_CoreBuffer_018[g_RenderViewContext * 0x18]), 0);
    Core_ProcessStep_076(slot_addr, sys_pack_ptr(&g_CoreBuffer_015[g_RenderViewContext * 0x0C]), 0);
    Core_ProcessStep_076(slot_addr, sys_pack_ptr(&g_CoreBuffer_016[g_RenderViewContext * 0x0C]), 0);
    SignalSema(g_CoreBuffer_003);
    return 0;
}

s32 Core_UpdateHelper_009(void *obj_a) {
    CoreQueueNode *node = obj_a;

    node->prev_ptr = 0;
    node->next_ptr = 0;
    node->data_buf_ptr = 0;
    node->file_id = 0;
    node->end_ptr = 0;
    node->header_ptr = 0;
    node->sub_a_ptr = 0;
    node->sub_b_ptr = 0;
    node->override_hdr_4c = 0;
    node->sub_c_ptr = 0;
    node->state = 0;
    node->load_param = 0;
    node->async_id = -1;
    return 0;
}

s32 Core_UpdateHelper_010(void *obj_a) {
    CoreQueueNode *node = obj_a;

    if (node->end_ptr != 0) {
        Core_ProcessStep_080(node->pkt_20, sys_unpack_ptr(node->end_ptr));
        Core_ProcessStep_077(
            sys_pack_ptr(&g_DisplayBufferState[g_RenderViewContext << 10]),
            sys_pack_ptr(node->pkt_20),
            0
        );
    }
    return 0;
}

s32 Core_ProcessStep_022(void *obj_a, s32 val_b) {
    s32 cur_addr;

    if (g_TaskQueueActiveFlag == 0) {
        return 0;
    }

    cur_addr = sys_pack_ptr(obj_a);
    while (cur_addr != 0) {
        CoreTaskObj *task = sys_unpack_ptr(cur_addr);
        CoreAssetHeader *hdr;
        u32 mode;

        if (task->task_state < 4) {
            cur_addr = task->next_ptr;
            continue;
        }

        Core_ProcessStep_028(task);
        hdr = sys_unpack_ptr(task->hdr_ptr);
        mode = (hdr->flags_10 >> 8) & 3U;
        if (mode == 2U) {
            if (Core_ProcessStep_024(&cur_addr, val_b) != 0) {
                cur_addr = task->next_ptr;
            }
        } else if (mode == 0U || mode == 1U) {
            if (Core_ProcessStep_023(&cur_addr) != 0) {
                cur_addr = task->next_ptr;
            }
        } else {
            cur_addr = task->next_ptr;
        }
    }
    return 0;
}

s32 Core_ProcessStep_023(void *obj_a) {
    s32 *cur_ref = obj_a;
    CoreTaskObj *task = sys_unpack_ptr(*cur_ref);
    CoreSubEntryA *sub;
    CoreAssetHeader *hdr;
    s16 limit;

    switch (task->task_state) {
        case 5:
            return sys_finish_or_loop_task(cur_ref, task, 1);

        case 7:
            *cur_ref = task->next_ptr;
            Core_ProcessStep_026(task);
            return 0;

        case 6: {
            s16 *limit_ptr = sys_unpack_ptr(task->hdr_ptr + 0x30);
            sub = sys_unpack_ptr(task->sub_a_ptr);
            hdr = sys_unpack_ptr(task->hdr_ptr);
            limit = *limit_ptr;
            (void)hdr;
            if (task->frame_44 == limit) {
                task->sub_a_ptr = sub->prev_ptr_0C;
            } else {
                task->frame_44++;
            }
            break;
        }

        case 4: {
            s16 *limit_ptr = sys_unpack_ptr(task->hdr_ptr + 0x30);
            sub = sys_unpack_ptr(task->sub_a_ptr);
            limit = *limit_ptr;
            if (task->frame_44 == limit) {
                task->sub_a_ptr = sub->next_ptr_10;
                task->frame_44 = 0;
            } else {
                task->frame_44++;
            }
            break;
        }

        default:
            break;
    }

    if (task->sub_a_ptr != 0) {
        return 1;
    }
    return sys_finish_or_loop_task(cur_ref, task, 1);
}

s32 Core_ProcessStep_024(void *obj_a, s32 val_b) {
    s32 *cur_ref = obj_a;
    CoreTaskObj *task = sys_unpack_ptr(*cur_ref);

    if (task->task_state == 5) {
        CoreAssetHeader *hdr = sys_unpack_ptr(task->hdr_ptr);

        if (((hdr->flags_10 >> 13) & 1U) == 1U) {
            task->timer_3C = 0;
            return 1;
        }
        *cur_ref = task->next_ptr;
        if (val_b == 2) {
            Core_ProcessStep_027(task);
        } else {
            Core_ProcessStep_026(task);
        }
        return 0;
    }

    if (task->task_state == 7) {
        *cur_ref = task->next_ptr;
        if (val_b == 2) {
            Core_ProcessStep_027(task);
        } else {
            Core_ProcessStep_026(task);
        }
        return 0;
    }

    {
        s16 *limit_ptr = sys_unpack_ptr(task->sub_b_ptr);
        s16 limit = *limit_ptr;

        if (task->timer_3C < (s32)limit) {
            if (task->pause_state_48 >= 0) {
                task->timer_3C++;
            }
            return 1;
        }
    }

    {
        CoreAssetHeader *hdr = sys_unpack_ptr(task->hdr_ptr);

        if (((hdr->flags_10 >> 13) & 1U) == 1U) {
            task->timer_3C = 0;
            return 1;
        }
    }

    if (task->loop_46 != -1) {
        return 1;
    }

    *cur_ref = task->next_ptr;
    if (val_b == 2) {
        Core_ProcessStep_027(task);
    } else {
        Core_ProcessStep_026(task);
    }
    return 0;
}

void Core_UpdateHelper_011(void *obj_a) {
    CoreQueueNode *node = obj_a;
    CoreQueueNode *prev = sys_unpack_ptr(node->prev_ptr);
    void *next_raw = sys_unpack_ptr(node->next_ptr);
    CoreQueueNode *next = next_raw;

    if (prev != NULL) {
        if (next != NULL) {
            next->prev_ptr = node->prev_ptr;
            prev->next_ptr = node->next_ptr;
        } else {
            void *prev_raw = prev;

            prev->next_ptr = 0;
            g_QueueLinkTail = prev_raw;
        }
    } else {
        g_QueueLinkHead = next_raw;
        if (next != NULL) {
            next->prev_ptr = 0;
        } else {
            g_QueueLinkTail = next_raw;
        }
    }
}

s32 Core_ProcessStep_025(s32 val_a, s32 val_b, s32 val_c) {
    CoreQueueNode *src = sys_unpack_ptr(val_a);
    CoreTaskObj *task;
    CoreTaskObj *next_free;
    s32 hdr_addr;
    f32 *hdr_floats;
    CoreAssetHeader *asset_hdr;
    u32 list_kind;
    s32 i;

    (void)val_b;
    (void)val_c;

    WaitSema(g_CoreBuffer_003);
    if (g_TaskQueueActiveFlag == 0 ||
        (s32)g_CoreGpState_006 >= (s32)g_CoreGpState_005 ||
        g_TaskFreeListHead == NULL) {
        SignalSema(g_CoreBuffer_003);
        return 0;
    }

    {
        void *free_raw = g_TaskFreeListHead;
        void *next_raw;

        task = free_raw;
        g_CoreBuffer_001 = sys_pack_ptr(task);
        next_raw = sys_unpack_ptr(task->next_ptr);
        next_free = next_raw;
        g_TaskFreeListHead = next_raw;
        if (next_free != NULL) {
            next_free->prev_ptr = 0;
        }
    }

    task->obj_ptr = val_a;
    task->sub_a_ptr = src->sub_a_ptr;
    task->sub_b_ptr = src->sub_c_ptr;
    task->timer_3C = 0;
    task->task_state = 4;
    task->frame_44 = 0;
    task->loop_46 = 0;
    task->pause_state_48 = 0;
    task->eff_head_0c = 0;
    task->eff_tail_10 = 0;
    task->aux_data_20 = 0;

    hdr_addr = (src->override_hdr_4c != 0) ? src->override_hdr_4c : (src->header_ptr + 0x10);
    task->hdr_ptr = hdr_addr;
    hdr_floats = sys_unpack_ptr(hdr_addr + 4);
    for (i = 0; i < 6; i++) {
        task->floats_24[i] = hdr_floats[i];
    }

    g_CoreGpState_006++;
    asset_hdr = sys_unpack_ptr(src->header_ptr);
    list_kind = (asset_hdr->flags_10 >> 4) & 0xFU;
    if (list_kind == 2U) {
        if (g_TaskDeferredListHead != NULL) {
            CoreTaskObj *tail = sys_unpack_ptr((s32)g_CoreGpState_004);

            tail->next_ptr = g_CoreBuffer_001;
            task->prev_ptr = g_CoreGpState_004;
            g_CoreGpState_004 = g_CoreBuffer_001;
            task->next_ptr = 0;
        } else {
            void *task_raw = task;

            g_TaskDeferredListHead = task_raw;
            g_CoreGpState_004 = g_CoreBuffer_001;
            task->prev_ptr = 0;
            task->next_ptr = 0;
        }
        SignalSema(g_CoreBuffer_003);
        return g_CoreGpState_004;
    }

    if (g_TaskActiveListHead != NULL) {
        CoreTaskObj *tail = sys_unpack_ptr((s32)g_CoreGpState_003);

        tail->next_ptr = g_CoreBuffer_001;
        task->prev_ptr = (s32)g_CoreGpState_003;
        g_CoreGpState_003 = (u32)g_CoreBuffer_001;
        task->next_ptr = 0;
    } else {
        void *task_raw = task;

        g_TaskActiveListHead = task_raw;
        g_CoreGpState_003 = (u32)g_CoreBuffer_001;
        task->prev_ptr = 0;
        task->next_ptr = 0;
    }
    SignalSema(g_CoreBuffer_003);
    return (s32)g_CoreGpState_003;
}

s32 Core_ProcessStep_026(void *obj_a) {
    return sys_unlink_and_recycle_task(obj_a, 0);
}

s32 Core_ProcessStep_027(void *obj_a) {
    return sys_unlink_and_recycle_task(obj_a, 1);
}

s32 Core_UpdateHelper_012(void *obj_a) {
    CoreEffectLink *eff = obj_a;

    if (eff->prev_ptr != 0) {
        CoreEffectLink *prev = sys_unpack_ptr(eff->prev_ptr);

        if (eff->next_ptr != 0) {
            CoreEffectLink *next = sys_unpack_ptr(eff->next_ptr);

            next->prev_ptr = eff->prev_ptr;
            prev->next_ptr = eff->next_ptr;
        } else {
            prev->next_ptr = 0;
        }
    } else if (eff->next_ptr != 0) {
        CoreEffectLink *next = sys_unpack_ptr(eff->next_ptr);

        next->prev_ptr = 0;
    }

    EffectList_PushFront(obj_a);
    return 0;
}

void Core_ProcessStep_028(void *obj_a) {
    CoreTaskObj *task = obj_a;
    CoreAssetHeader *hdr = sys_unpack_ptr(task->hdr_ptr);
    u32 hi_mode = (hdr->flags_10 >> 8) & 3U;

    if (hi_mode == 0U) {
        u32 lo_mode = hdr->flags_10 & 0xFU;

        switch (lo_mode) {
            case 0U:
                Render_Vu0Transform_004(obj_a);
                break;
            case 1U:
                Render_Vu0Transform_005(obj_a);
                break;
            case 2U:
                Core_Vu0Transform_002(obj_a);
                break;
            default:
                break;
        }
    } else if (hi_mode == 1U) {
        Core_Vu0Transform_002(obj_a);
    } else if (hi_mode == 2U) {
        Render_Vu0Transform_006(obj_a);
    }
}

s32 Core_ProcessStep_029(s32 val_a) {
    CoreTaskObj *task = sys_unpack_ptr(val_a);
    CoreQueueNode *owner = sys_unpack_ptr(task->obj_ptr);
    CoreTexDesc *tex = sys_unpack_ptr(owner->end_ptr);
    s32 pkt_addr = (s32)g_CoreGpState_007;
    u64 *tex0_slot = sys_unpack_ptr(pkt_addr + 0x20);
    s32 clut_addr;
    CoreClutInfo *clut;
    u64 tex0_val;

    g_CoreGpState_007 = (u32)(pkt_addr + 0x30);
    g_CoreBuffer_002 += 0x30;

    Audio_ProcessStep_044(sys_unpack_ptr(pkt_addr), 3);
    clut_addr = Core_UpdateHelper_032(tex);
    clut = sys_unpack_ptr(clut_addr);

    tex0_val = *tex0_slot;
    tex0_val = (tex0_val & ~0x0000000000003FFFULL) | (tex->tex0_base_20 & 0x3FFFULL);
    tex0_val = (tex0_val & ~0x00000000000FC000ULL) | (((tex->tex0_base_20 >> 48) & 0x3FULL) << 14);
    tex0_val = (tex0_val & ~0x0000000003F00000ULL) | (((tex->tex0_base_20 >> 56) & 0x3FULL) << 20);
    tex0_val = (tex0_val & ~0x000000003C000000ULL) | ((u64)((tex->tex_dims_08 >> 16) & 0xFU) << 26);
    tex0_val = (tex0_val & ~0x00000003C0000000ULL) | ((u64)((tex->tex_dims_08 >> 24) & 0xFU) << 30);
    tex0_val = (tex0_val & ~0x0000000C00000000ULL) | (1ULL << 34);
    tex0_val = (tex0_val & ~0x0000001800000000ULL);
    tex0_val = (tex0_val & ~0x0007FFE000000000ULL) | ((clut->cbp_val_10 & 0x3FFFULL) << 37);
    tex0_val = (tex0_val & ~0x0078000000000000ULL) | ((u64)((u32)g_AudioSystemState[0] & 0xFU) << 51);
    tex0_val = (tex0_val & ~0x0080000000000000ULL);
    tex0_val = (tex0_val & ~0x1F00000000000000ULL);
    tex0_val = (tex0_val & ~0xE000000000000000ULL) | (1ULL << 61);
    *tex0_slot = tex0_val;

    Core_ProcessStep_076(
        sys_pack_ptr(&g_DisplayBufferState[g_RenderViewContext << 10]),
        pkt_addr,
        0
    );
    return 0;
}
