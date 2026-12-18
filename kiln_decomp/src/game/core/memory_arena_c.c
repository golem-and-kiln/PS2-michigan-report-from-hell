/* PS2 GS primitive packet builders and CDVD asynchronous command/queue manager. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "core/memory_arena_c.h"
#include "game_protos.h"

#include <string.h>

#define CORE_CDVD_MAX_SLOTS 16
#define CORE_CDVD_SECTOR_SIZE 2048

static u32 core_cdvd_pack_ptr(void *ptr) {
    u32 addr = 0U;
    u32 n = sizeof(addr);
    if (sizeof(ptr) < n) {
        n = sizeof(ptr);
    }
    memcpy(&addr, &ptr, n);
    return addr;
}

static void *core_cdvd_unpack_ptr(s32 addr) {
    void *ptr = NULL;
    u32 raw = (u32)addr;
    u32 n = sizeof(raw);
    if (sizeof(ptr) < n) {
        n = sizeof(ptr);
    }
    memcpy(&ptr, &raw, n);
    return ptr;
}

static u32 core_cdvd_pack_thread_fn(s32 (*fn)(s32, s32, s32, s32)) {
    u32 addr = 0U;
    u32 n = sizeof(addr);
    if (sizeof(fn) < n) {
        n = sizeof(fn);
    }
    memcpy(&addr, &fn, n);
    return addr;
}

static CoreCdvdSlotCallback core_cdvd_unpack_cb(u32 addr) {
    CoreCdvdSlotCallback fn = NULL;
    u32 n = sizeof(addr);
    if (sizeof(fn) < n) {
        n = sizeof(fn);
    }
    memcpy(&fn, &addr, n);
    return fn;
}

static void core_cdvd_invoke_slot_cb(CoreCdvdQueueSlot *slot, u32 async_flag) {
    CoreCdvdSlotCallback cb = core_cdvd_unpack_cb(slot->callback_28);
    if (cb != NULL) {
        cb(slot->entry_id, slot->state_08, slot->payload_2C, async_flag);
    }
}

static s32 core_cdvd_is_retry_error(s32 err_code) {
    return (err_code == 0 || err_code == 0x13) ? 1 : 0;
}

static void core_cdvd_init_slot(CoreCdvdQueueSlot *slot) {
    slot->entry_id = 0xFFFFFFFFU;
    slot->state_08 = 7;
    slot->flags_0C = (slot->flags_0C & ~0x3FU) | 0x03U;
    slot->priority_04 = -1;
    slot->callback_28 = 0U;
    slot->total_sectors_10 = 0;
    slot->buf_addr_14 = 0;
    slot->cmd_1C = 0;
    slot->remain_sectors_20 = 0;
    slot->read_sectors_24 = 0;
    memset(slot->payload_2C, 0, sizeof(slot->payload_2C));
}

static void core_cdvd_reset_tail_slot(CoreCdvdQueueSlot *slot) {
    slot->entry_id = 0xFFFFFFFFU;
    slot->state_08 = 7;
    slot->priority_04 = -1;
    slot->flags_0C = (slot->flags_0C & ~0x1FU) | 0x03U;
    slot->callback_28 = 0U;
    slot->total_sectors_10 = 0;
    slot->buf_addr_14 = 0;
    slot->cmd_1C = 0;
    slot->remain_sectors_20 = 0;
    slot->read_sectors_24 = 0;
}

static void core_cdvd_process_active_slot(CoreCdvdQueueSlot *slot) {
    g_CoreState_005 = (s32)slot->entry_id;
    switch ((u32)g_CoreBuffer_023) {
        case 0U:
            if (((u32)g_CoreState_014 & 0x02U) != 0U) {
                slot->flags_0C = (slot->flags_0C & ~0x02U) | 0x02U;
            }
            slot->flags_0C &= ~0x08U;
            slot->read_sectors_24 = slot->total_sectors_10;
            slot->remain_sectors_20 = 0;
            break;
        case 3U:
            slot->flags_0C = (slot->flags_0C & ~0x08U) | 0x08U;
            slot->read_sectors_24 = slot->total_sectors_10 - slot->remain_sectors_20;
            break;
        case 5U:
            slot->flags_0C &= ~0x08U;
            slot->read_sectors_24 = (s32)g_CoreState_006 + (slot->total_sectors_10 - slot->remain_sectors_20);
            break;
        default:
            slot->read_sectors_24 = slot->total_sectors_10 - slot->remain_sectors_20;
            slot->flags_0C &= ~0x08U;
            break;
    }
    slot->cmd_1C = g_CoreBuffer_023;
    core_cdvd_invoke_slot_cb(slot, (slot->flags_0C >> 5) & 1U);
}

s32 Core_ProcessStep_034(void *obj_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e, s32 val_f, s32 val_g) {
    CoreArenaDmaPacket *pkt = obj_a;
    u64 qwc = (u64)(u16)((val_c * 12) + 1);
    u64 prim = ((u64)(u32)val_b | 0x248ULL) & 0x7FFULL;

    (void)val_d;
    (void)val_e;
    (void)val_f;
    (void)val_g;

    pkt->dma_tag = qwc | (2ULL << 28);
    pkt->dma_pad = 0ULL;
    pkt->gif_tag = ((u64)val_c & 0x7FFFULL)
                 | (1ULL << 15)
                 | (1ULL << 46)
                 | (prim << 47)
                 | (12ULL << 60);
    pkt->gif_regs = 0xFFFF512512512512ULL;
    return 0;
}

f32 Core_ProcessStep_035(void *obj_a, void *obj_b, f32 scalar_a) {
    CoreArenaTexVertex *verts = obj_a;
    f32 *center = obj_b;

    verts[0].x = center[0] - scalar_a;
    verts[0].y = center[1] + scalar_a;
    verts[0].z = center[2];
    verts[0].w_bits = 0x3F800000U;

    verts[1].x = center[0] + scalar_a;
    verts[1].y = center[1] + scalar_a;
    verts[1].z = center[2];
    verts[1].w_bits = 0x3F800000U;

    verts[2].x = center[0] - scalar_a;
    verts[2].y = center[1] - scalar_a;
    verts[2].z = center[2];
    verts[2].w_bits = 0x3F800000U;
    return 0.0f;
}

f32 Core_ProcessStep_036(void *obj_a, void *obj_b, f32 scalar_a) {
    CoreArenaTexVertex *verts = obj_a;
    f32 *center = obj_b;

    verts[0].x = center[0] - scalar_a;
    verts[0].y = center[1] + scalar_a;
    verts[0].z = center[2];
    verts[0].w_bits = 0x3F800000U;

    verts[1].x = center[0] + scalar_a;
    verts[1].y = center[1] + scalar_a;
    verts[1].z = center[2];
    verts[1].w_bits = 0x3F800000U;

    verts[2].x = center[0] + scalar_a;
    verts[2].y = center[1] - scalar_a;
    verts[2].z = center[2];
    verts[2].w_bits = 0x3F800000U;

    verts[3].x = center[0] - scalar_a;
    verts[3].y = center[1] - scalar_a;
    verts[3].z = center[2];
    verts[3].w_bits = 0x3F800000U;
    return 0.0f;
}

f32 Core_ProcessStep_037(void *obj_a, void *obj_b, f32 scalar_a) {
    return Core_ProcessStep_036(obj_a, obj_b, scalar_a);
}

s32 Core_GetOrSetField_008(void *obj_a, f32 scalar_a, f32 scalar_b, f32 scalar_c, f32 scalar_d, f32 scalar_e) {
    CoreArenaEntity *ent = obj_a;
    ent->attrib_148 = scalar_a;
    ent->attrib_14C = scalar_b;
    ent->attrib_150 = scalar_c;
    ent->attrib_13C = scalar_d;
    ent->attrib_140 = scalar_e;
    return 0;
}

void Core_GetOrSetField_009(void) {
    /* TODO: game_protos.h omits obj_a ($a0) from Core_GetOrSetField_009. */
    Core_ProcessStep_025(0, 0, 0);
}

void Core_UpdateHelper_013(void *obj_a, f32 scalar_a, f32 scalar_b, f32 scalar_c) {
    CoreArenaEntity *ent = obj_a;
    if (ent->override_node_addr != 0U) {
        CoreArenaNodeA *node = core_cdvd_unpack_ptr((s32)ent->override_node_addr);
        node->vec_x = scalar_a;
        node->vec_y = scalar_b;
        node->vec_z = scalar_c;
    } else {
        CoreArenaNodeA *node = core_cdvd_unpack_ptr((s32)ent->primary_node_addr);
        node->alt_x = scalar_a;
        node->alt_y = scalar_b;
        node->alt_z = scalar_c;
    }
}

s32 Core_GetOrSetField_010(void) {
    /* TODO: game_protos.h omits args ($a0..$a2); stub tail-calls 0x187380 wrapper around Core_ProcessStep_025. */
    return Core_ProcessStep_025(0, 0, 0);
}

s32 Core_CdvdStreamOp_001(void) {
    CoreArenaSemaParam sema;
    s32 i;

    sema.current_count = 0;
    sema.max_count = 1;
    sema.init_count = 1;
    sema.wait_threads = 0;
    sema.attr = 0U;
    sema.option = 0U;
    g_CoreState_024 = CreateSema(&sema);

    sema.max_count = 1;
    sema.init_count = 1;
    sema.option = 0U;
    g_CoreState_025 = (u32)CreateSema(&sema);

    sema.max_count = 1;
    sema.init_count = 1;
    sema.option = 0U;
    g_CoreGpState_011 = 0U;
    g_CoreGpState_010 = CreateSema(&sema);

    while (SCE__sceCdInit(0) == 0) {
    }

    for (i = 0; i < CORE_CDVD_MAX_SLOTS; i++) {
        void *raw_slot = &g_RegistrySlots[i];
        CoreCdvdQueueSlot *slot = raw_slot;
        core_cdvd_init_slot(slot);
    }

    g_CoreBuffer_019 = 0;
    g_CoreState_001 = 2;
    g_CoreState_002 = 1U;
    g_CoreState_003 = 0U;
    g_CoreState_004 = 0U;
    g_CoreBuffer_020 = 0;
    g_CoreState_015 = 0U;
    g_CoreState_005 = -1;
    g_CoreBuffer_021 = -1;
    g_CoreBuffer_022 = 0;
    g_CoreBuffer_023 = 0;
    g_CoreState_006 = 0U;
    g_CoreState_007 = 0U;
    g_CoreState_008 = -1;
    g_CoreState_009 = 0;
    g_CoreState_010 = 0U;
    g_CoreState_011 = 1U;
    g_CoreState_012 = 0U;
    g_CoreState_013 = 0U;

    g_CoreState_016 = core_cdvd_pack_thread_fn(Core_CdvdStreamOp_002);
    g_CoreState_017 = core_cdvd_pack_ptr(g_CoreBuffer_025);
    g_CoreState_018 = 0x1000U;
    g_CoreState_020 = 3U;
    g_CoreState_019 = core_cdvd_pack_ptr(g_CoreBuffer_013);
    g_CoreState_021 = 0U;
    g_CoreState_014 &= ~0x3FU;

    g_CoreState_022 = (u32)CreateThread(g_CoreBuffer_024);
    g_CoreState_023 = 0U;
    return 0;
}

s32 Core_GetOrSetField_011(void) {
    return WaitSema(g_CoreGpState_010);
}

s32 Core_GetOrSetField_012(void) {
    return SignalSema(g_CoreGpState_010);
}

void Core_ProcessStep_038(s32 val_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e, s32 val_f, s32 val_g) {
    void *cur_raw = core_cdvd_unpack_ptr(val_a);
    CoreCdvdQueueSlot *cur = cur_raw;
    void *tail_raw;
    CoreCdvdQueueSlot *tail;

    (void)val_b;
    (void)val_c;
    (void)val_d;
    (void)val_e;
    (void)val_f;
    (void)val_g;

    g_CoreBuffer_019--;
    tail_raw = &g_RegistrySlots[g_CoreBuffer_019];
    tail = tail_raw;

    while (cur != tail) {
        CoreCdvdQueueSlot *next = cur + 1;
        Core_ProcessStep_039(cur, next);
        cur = next;
    }
    core_cdvd_reset_tail_slot(cur);
}

s32 Core_ProcessStep_039(void *obj_a, void *obj_b) {
    CoreCdvdQueueSlot *dst = obj_a;
    CoreCdvdQueueSlot *src = obj_b;
    *dst = *src;
    return (s32)core_cdvd_pack_ptr(dst);
}

s32 Core_ProcessStep_040(void) {
    s32 prev_active = g_CoreState_005;
    s32 idx = 0;
    s32 found_active = 0;

    g_CoreState_005 = -1;

    while (idx < g_CoreBuffer_019) {
        void *slot_raw = &g_RegistrySlots[idx];
        CoreCdvdQueueSlot *slot = slot_raw;

        if ((slot->flags_0C & 0x04U) != 0U) {
            s32 removed = 0;
            switch ((u32)slot->state_08) {
                case 0U:
                    slot->state_08 = 1;
                    break;
                case 1U:
                    slot->state_08 = 2;
                    break;
                case 2U:
                case 3U:
                case 4U:
                    slot->state_08 = 5;
                    if ((u32)(slot->cmd_1C - 1) < 5U) {
                        if (slot->total_sectors_10 == 0) {
                            slot->remain_sectors_20 = 0;
                            slot->read_sectors_24 = 0;
                            Core_ProcessStep_045(slot->start_sector_18, 0, 0, 0, 0);
                        } else {
                            s32 cur_buf;
                            slot->remain_sectors_20 = slot->total_sectors_10 - slot->read_sectors_24;
                            cur_buf = slot->buf_addr_14 + (slot->read_sectors_24 << 11);
                            if ((slot->flags_0C & 0x10U) != 0U) {
                                Core_ProcessStep_049(slot->start_sector_18 + slot->read_sectors_24,
                                                     slot->remain_sectors_20, cur_buf, 0, 0, 0, 0);
                            } else {
                                Core_ProcessStep_047(slot->start_sector_18 + slot->read_sectors_24,
                                                     slot->remain_sectors_20, cur_buf,
                                                     (s32)((slot->flags_0C >> 5) & 1U));
                            }
                        }
                    }
                    break;
                case 5U:
                    slot->state_08 = 2;
                    break;
                case 6U:
                case 7U:
                case 8U:
                    Core_ProcessStep_038((s32)core_cdvd_pack_ptr(slot), 0, 0, 0, 0, 0, 0);
                    removed = 1;
                    break;
                default:
                    break;
            }

            if (removed != 0) {
                continue;
            }
            if ((slot->flags_0C & 0x01U) != 0U) {
                core_cdvd_process_active_slot(slot);
                idx++;
                found_active = 1;
                break;
            }
            core_cdvd_invoke_slot_cb(slot, (slot->flags_0C >> 5) & 1U);
            if ((slot->flags_0C & 0x01U) != 0U) {
                idx++;
                break;
            }
        }
        idx++;
    }

    (void)found_active;
    if (prev_active != g_CoreState_005) {
        g_CoreState_008 = prev_active;
        g_CoreState_007 = g_CoreState_006;
    }

    while (idx < g_CoreBuffer_019) {
        void *slot_raw = &g_RegistrySlots[idx];
        CoreCdvdQueueSlot *slot = slot_raw;

        if (slot->state_08 == 2) {
            slot->state_08 = 3;
            core_cdvd_invoke_slot_cb(slot, 0U);
        } else if (slot->state_08 == 3) {
            slot->state_08 = 4;
            core_cdvd_invoke_slot_cb(slot, 0U);
        } else if ((slot->state_08 == 7) || (slot->state_08 == 8)) {
            Core_ProcessStep_038((s32)core_cdvd_pack_ptr(slot), 0, 0, 0, 0, 0, 0);
            continue;
        } else {
            core_cdvd_invoke_slot_cb(slot, 0U);
        }
        idx++;
    }
    return 0;
}

s32 Core_UpdateHelper_014(void) {
    SCE__StartThread(g_CoreState_022, NULL);
    g_CoreState_023 = 1U;
    return 0;
}

s32 Core_CdvdStreamOp_002(s32 val_a, s32 val_b, s32 val_c, s32 val_d) {
    (void)val_a;
    (void)val_b;
    (void)val_c;
    (void)val_d;

    while (1) {
        Core_GetOrSetField_011();
        g_CoreState_003 = (u32)SCE__sceCdSync(1);
        g_CoreState_001 = SCE__sceCdDiskReady(1);
        g_CoreState_002 = (u32)SCE__sceCdGetDiskType();
        g_CoreState_004 = (u32)sceCdStatus();
        g_CoreState_015 = (u32)sceCdGetError();

        switch (g_CoreState_002) {
            case 0x00U:
            case 0x01U:
            case 0x05U:
            case 0xFDU:
            case 0xFEU:
            case 0xFFU:
                g_CoreBuffer_020 = 0;
                break;
            case 0x10U:
            case 0x11U:
            case 0x12U:
            case 0x13U:
            case 0x14U:
                g_CoreBuffer_020 = 1;
                break;
            default:
                g_CoreBuffer_020 = 0;
                break;
        }

        Core_CdvdStreamOp_003(0, 0, 0, 0, 0);
        Core_UpdateHelper_015();
        Core_GetOrSetField_012();

        g_CoreState_014 = (s32)((u32)g_CoreState_014 | 0x04U);
        SleepThread();
    }
    return 0;
}

s32 Core_ProcessStep_041(s32 val_a) {
    (void)val_a;
    while (((u32)g_CoreState_014 & 0x10U) == 0U) {
        g_CoreState_014 = (s32)((u32)g_CoreState_014 | 0x10U);
        WaitSema((s32)g_CoreState_025);
    }
    return 0;
}

s32 Core_ProcessStep_042(s32 val_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e) {
    (void)val_a;
    (void)val_b;
    (void)val_c;
    (void)val_d;
    (void)val_e;

    while (((u32)g_CoreState_014 & 0x10U) != 0U) {
        SignalSema((s32)g_CoreState_025);
        g_CoreState_014 = (s32)((u32)g_CoreState_014 & ~0x10U);
    }
    return 0;
}

s32 Core_CdvdStreamOp_003(s32 val_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e) {
    (void)val_a;
    (void)val_b;
    (void)val_c;
    (void)val_d;
    (void)val_e;

    switch ((u32)g_CoreBuffer_023) {
        case 0U:
            break;
        case 1U:
            if (((u32)g_CoreState_014 & 0x01U) != 0U) {
                g_CoreState_014 = (s32)((u32)g_CoreState_014 & ~0x01U);
                sceCdBreak();
                Core_ProcessStep_042(0, 0, 0, 0, 0);
            } else if (g_CoreState_001 == 2) {
                Core_ProcessStep_041(0);
                if (sceCdSeek(g_CoreBuffer_021) != 0) {
                    g_CoreBuffer_023 = 2;
                    g_CoreState_003 = 1U;
                } else {
                    g_CoreState_015 = (u32)sceCdGetError();
                }
            }
            break;
        case 2U:
            if (g_CoreBuffer_020 == 0) {
                g_CoreBuffer_023 = 1;
            } else {
                if (g_CoreState_003 == 0U) {
                    g_CoreBuffer_023 = (g_CoreBuffer_022 != 0) ? 4 : 3;
                }
                if (core_cdvd_is_retry_error((s32)g_CoreState_015) == 0) {
                    g_CoreBuffer_023 = 1;
                }
            }
            break;
        case 3U:
            if (g_CoreBuffer_020 == 0) {
                g_CoreBuffer_023 = 1;
            } else if (g_CoreBuffer_022 != 0) {
                if (g_CoreState_001 == 2) {
                    Core_ProcessStep_041(0);
                    if (((u32)g_CoreState_014 & 0x08U) != 0U) {
                        if (sceCdReadIOPm(g_CoreBuffer_021, g_CoreBuffer_022, g_CoreState_009, &g_CoreState_010) != 0) {
                            g_CoreBuffer_023 = 5;
                            g_CoreState_006 = 0U;
                            g_CoreState_003 = 1U;
                        } else {
                            g_CoreState_015 = (u32)sceCdGetError();
                        }
                    } else {
                        g_CoreState_011 = (((u32)g_CoreState_014 & 0x20U) != 0U) ? 0U : 1U;
                        if (sceCdRead(g_CoreBuffer_021, g_CoreBuffer_022, g_CoreState_009, &g_CoreState_010) != 0) {
                            g_CoreBuffer_023 = 5;
                            g_CoreState_006 = 0U;
                            g_CoreState_003 = 1U;
                        } else {
                            g_CoreState_015 = (u32)sceCdGetError();
                        }
                    }
                }
            } else if (core_cdvd_is_retry_error((s32)g_CoreState_015) == 0) {
                g_CoreBuffer_023 = 1;
            }
            break;
        case 4U:
            if (g_CoreState_001 == 2) {
                Core_ProcessStep_041(0);
                if (((u32)g_CoreState_014 & 0x08U) != 0U) {
                    if (sceCdReadIOPm(g_CoreBuffer_021, g_CoreBuffer_022, g_CoreState_009, &g_CoreState_010) != 0) {
                        g_CoreBuffer_023 = 5;
                        g_CoreState_006 = 0U;
                        g_CoreState_003 = 1U;
                    } else {
                        g_CoreState_015 = (u32)sceCdGetError();
                    }
                } else {
                    g_CoreState_011 = (((u32)g_CoreState_014 & 0x20U) != 0U) ? 0U : 1U;
                    if (sceCdRead(g_CoreBuffer_021, g_CoreBuffer_022, g_CoreState_009, &g_CoreState_010) != 0) {
                        g_CoreBuffer_023 = 5;
                        g_CoreState_006 = 0U;
                        g_CoreState_003 = 1U;
                    } else {
                        g_CoreState_015 = (u32)sceCdGetError();
                    }
                }
            }
            break;
        case 5U:
            if (g_CoreBuffer_020 == 0) {
                g_CoreBuffer_023 = 4;
            } else if (g_CoreState_003 == 0U) {
                g_CoreState_006 = (u32)g_CoreBuffer_022;
                g_CoreBuffer_023 = 0;
                g_CoreState_014 = (s32)((u32)g_CoreState_014 | 0x02U);
                Core_ProcessStep_042(0, 0, 0, 0, 0);
            } else {
                g_CoreState_006 = (u32)SCE__sceCdGetReadPos() >> 11;
                if (core_cdvd_is_retry_error((s32)g_CoreState_015) == 0) {
                    g_CoreBuffer_023 = 4;
                }
            }
            break;
        case 6U:
            if (((u32)g_CoreState_014 & 0x01U) != 0U) {
                sceCdBreak();
                Core_ProcessStep_042(0, 0, 0, 0, 0);
            } else {
                g_CoreBuffer_023 = 0;
                g_CoreState_014 = (s32)((u32)g_CoreState_014 & ~0x01U);
            }
            break;
        default:
            break;
    }
    return 0;
}

s32 Core_ProcessStep_043(s32 val_a, s32 val_b) {
    (void)val_a;
    (void)val_b;

    if ((((u32)g_CoreState_014 & 0x04U) != 0U) && (g_CoreState_023 == 1U)) {
        g_CoreState_014 = (s32)((u32)g_CoreState_014 & ~0x04U);
        iWakeupThread((s32)g_CoreState_022);
    }
    return 0;
}

s32 Core_UpdateHelper_015(void) {
    WaitSema(g_CoreState_024);
    Core_ProcessStep_040();
    return SignalSema(g_CoreState_024);
}

s32 Core_ProcessStep_044(s32 val_a, s32 val_b) {
    s32 res;
    void *slot_raw;
    CoreCdvdQueueSlot *slot;

    if ((g_CoreBuffer_020 == 1) || (g_CoreState_005 != val_a)) {
        return -1;
    }

    res = Core_ProcessStep_045(val_b, 0, 0, 0, 0);
    slot_raw = RegistrySlot_FindById((u32)val_a);
    slot = slot_raw;
    slot->flags_0C &= ~0x02U;
    slot->total_sectors_10 = 0;
    slot->remain_sectors_20 = 0;
    slot->read_sectors_24 = 0;
    slot->buf_addr_14 = 0;
    slot->start_sector_18 = val_b;
    slot->cmd_1C = g_CoreBuffer_023;
    return res;
}

s32 Core_ProcessStep_045(s32 val_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e) {
    (void)val_b;
    (void)val_c;
    (void)val_d;
    (void)val_e;

    switch ((u32)g_CoreBuffer_023) {
        case 1U:
            g_CoreBuffer_021 = val_a;
            break;
        case 2U:
        case 3U:
            if (g_CoreBuffer_021 != val_a) {
                g_CoreBuffer_021 = val_a;
                g_CoreBuffer_023 = 1;
            }
            break;
        case 0U:
        case 4U:
        case 5U:
        case 6U:
            g_CoreBuffer_021 = val_a;
            g_CoreBuffer_023 = 1;
            break;
        default:
            break;
    }

    g_CoreBuffer_022 = 0;
    g_CoreState_014 = (s32)((u32)g_CoreState_014 & ~0x02U);
    return 0;
}

s32 Core_ProcessStep_046(s32 val_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e) {
    s32 res;
    void *slot_raw;
    CoreCdvdQueueSlot *slot;

    if ((g_CoreBuffer_020 == 1) || (g_CoreState_005 != val_a)) {
        return -1;
    }

    res = Core_ProcessStep_047(val_b, val_c, val_d, val_e);
    slot_raw = RegistrySlot_FindById((u32)val_a);
    slot = slot_raw;
    slot->flags_0C &= ~0x02U;
    slot->total_sectors_10 = val_c;
    slot->remain_sectors_20 = val_c;
    slot->read_sectors_24 = 0;
    slot->buf_addr_14 = val_d;
    slot->start_sector_18 = val_b;
    slot->cmd_1C = g_CoreBuffer_023;
    slot->flags_0C &= ~0x10U;
    slot->flags_0C = (slot->flags_0C & ~0x20U) | (((u32)val_e & 1U) << 5);
    return res;
}

s32 Core_ProcessStep_047(s32 val_a, s32 val_b, s32 val_c, s32 val_d) {
    s32 need_restart = 0;

    switch ((u32)g_CoreBuffer_023) {
        case 0U:
        case 6U:
            need_restart = 1;
            break;
        case 1U:
        case 2U:
        case 3U:
            if (g_CoreBuffer_021 != val_a) {
                g_CoreBuffer_021 = val_a;
                g_CoreBuffer_023 = 4;
            }
            break;
        case 4U:
        case 5U:
            if ((g_CoreBuffer_021 != val_a) || (g_CoreBuffer_022 != val_b) || (g_CoreState_009 != val_c)) {
                need_restart = 1;
            }
            break;
        default:
            break;
    }

    if (need_restart != 0) {
        g_CoreBuffer_021 = val_a;
        g_CoreBuffer_023 = 4;
    }

    g_CoreBuffer_022 = val_b;
    g_CoreState_009 = val_c;
    g_CoreState_014 = (s32)((u32)g_CoreState_014 & ~0x0AU);
    g_CoreState_014 = (s32)(((u32)g_CoreState_014 & ~0x20U) | (((u32)val_d & 1U) << 5));
    return 0;
}

s32 Core_ProcessStep_048(s32 val_a, s32 val_b, s32 val_c, s32 val_d) {
    s32 res;
    void *slot_raw;
    CoreCdvdQueueSlot *slot;

    if ((g_CoreBuffer_020 == 1) || (g_CoreState_005 != val_a)) {
        return -1;
    }

    res = Core_ProcessStep_049(val_b, val_c, val_d, 0, 0, 0, 0);
    slot_raw = RegistrySlot_FindById((u32)val_a);
    slot = slot_raw;
    slot->flags_0C &= ~0x02U;
    slot->total_sectors_10 = val_c;
    slot->remain_sectors_20 = val_c;
    slot->read_sectors_24 = 0;
    slot->buf_addr_14 = val_d;
    slot->start_sector_18 = val_b;
    slot->cmd_1C = g_CoreBuffer_023;
    slot->flags_0C = (slot->flags_0C & ~0x10U) | 0x10U;
    return res;
}

s32 Core_ProcessStep_049(s32 val_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e, s32 val_f, s32 val_g) {
    s32 need_restart = 0;

    (void)val_d;
    (void)val_e;
    (void)val_f;
    (void)val_g;

    switch ((u32)g_CoreBuffer_023) {
        case 0U:
        case 6U:
            need_restart = 1;
            break;
        case 1U:
        case 2U:
        case 3U:
            if (g_CoreBuffer_021 != val_a) {
                g_CoreBuffer_021 = val_a;
                g_CoreBuffer_023 = 4;
            }
            break;
        case 4U:
        case 5U:
            if ((g_CoreBuffer_021 != val_a) || (g_CoreBuffer_022 != val_b) || (g_CoreState_009 != val_c)) {
                need_restart = 1;
            }
            break;
        default:
            break;
    }

    if (need_restart != 0) {
        g_CoreBuffer_021 = val_a;
        g_CoreBuffer_023 = 4;
    }

    g_CoreBuffer_022 = val_b;
    g_CoreState_009 = val_c;
    g_CoreState_014 = (s32)(((u32)g_CoreState_014 & ~0x0AU) | 0x08U);
    return 0;
}

s32 Core_ProcessStep_050(s32 val_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e, s32 val_f, s32 val_g, s32 val_h) {
    u32 new_id;
    s32 insert_idx;
    s32 shift_idx;
    void *slot_raw;
    CoreCdvdQueueSlot *slot;

    (void)val_d;
    (void)val_e;
    (void)val_f;
    (void)val_g;
    (void)val_h;

    WaitSema(g_CoreState_024);
    if (g_CoreBuffer_019 >= CORE_CDVD_MAX_SLOTS) {
        SignalSema(g_CoreState_024);
        return 0;
    }

    new_id = g_CoreGpState_011;
    if (new_id == 0x7FFFFFFFU) {
        g_CoreGpState_011 = 0U;
    } else {
        g_CoreGpState_011 = new_id + 1U;
    }

    insert_idx = 0;
    while (insert_idx < g_CoreBuffer_019) {
        void *cur_raw = &g_RegistrySlots[insert_idx];
        CoreCdvdQueueSlot *cur = cur_raw;
        if (val_b < cur->priority_04) {
            break;
        }
        insert_idx++;
    }

    for (shift_idx = g_CoreBuffer_019; shift_idx > insert_idx; shift_idx--) {
        Core_ProcessStep_039(&g_RegistrySlots[shift_idx], &g_RegistrySlots[shift_idx - 1]);
    }

    slot_raw = &g_RegistrySlots[insert_idx];
    slot = slot_raw;
    slot->entry_id = new_id;
    slot->state_08 = 0;
    slot->callback_28 = (u32)val_a;
    slot->priority_04 = val_b;
    slot->flags_0C = (slot->flags_0C & ~0x3FU) | 0x03U | (((u32)val_c & 1U) << 5);
    slot->total_sectors_10 = 0;
    slot->buf_addr_14 = 0;
    slot->cmd_1C = 0;
    slot->remain_sectors_20 = 0;
    slot->read_sectors_24 = 0;
    memset(slot->payload_2C, 0, sizeof(slot->payload_2C));

    g_CoreBuffer_019++;
    SignalSema(g_CoreState_024);
    return (s32)core_cdvd_pack_ptr(slot);
}

s32 Core_UpdateHelper_016(s32 val_a) {
    MichRegistrySlot *slot;

    WaitSema(g_CoreState_024);
    slot = RegistrySlot_FindById((u32)val_a);
    SignalSema(g_CoreState_024);
    return (slot != NULL) ? 0 : 1;
}

s32 Core_UpdateHelper_017(void) {
    /* TODO: game_protos.h omits id ($a0) from Core_UpdateHelper_017. */
    void *slot_raw = RegistrySlot_FindById(0U);
    CoreCdvdQueueSlot *slot = slot_raw;
    if (slot == NULL) {
        return -1;
    }
    return ((slot->flags_0C & 0x02U) != 0U) ? 1 : 0;
}

s32 Core_UpdateHelper_018(s32 val_a) {
    void *slot_raw = RegistrySlot_FindById((u32)val_a);
    CoreCdvdQueueSlot *slot = slot_raw;
    if (slot == NULL) {
        return -1;
    }
    if (val_a != g_CoreState_005) {
        return 0;
    }
    return (slot->cmd_1C == 3) ? 1 : 0;
}

s32 Core_CdvdStreamOp_004(void) {
    DeleteThread((s32)g_CoreState_022);
    DeleteSema(g_CoreState_024);
    DeleteSema((s32)g_CoreState_025);
    DeleteSema(g_CoreGpState_010);
    SCE__sceCdInit(5);
    return 0;
}

s32 Core_GetOrSetField_013(void) {
    return g_CoreState_001;
}

s32 Core_UpdateHelper_019(void) {
    /* TODO: game_protos.h omits id ($a0) from Core_UpdateHelper_019. */
    void *slot_raw = RegistrySlot_FindById(0U);
    CoreCdvdQueueSlot *slot = slot_raw;
    if (slot == NULL) {
        return -1;
    }
    slot->state_08 = 8;
    return 0;
}

s32 Core_UpdateHelper_020(void) {
    /* TODO: game_protos.h omits id ($a0) from Core_UpdateHelper_020. */
    void *slot_raw = RegistrySlot_FindById(0U);
    CoreCdvdQueueSlot *slot = slot_raw;
    if (slot == NULL) {
        return -1;
    }
    slot->state_08 = 7;
    return 0;
}
