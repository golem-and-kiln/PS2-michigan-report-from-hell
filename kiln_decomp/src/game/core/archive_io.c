/* BPE archive stream decompression, DMAC channel queue scheduling, and archive file I/O. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "core/archive_io.h"
#include "game_protos.h"

#include <string.h>

#define CORE_DMA_NUM_CHANNELS 7
#define CORE_DMA_POOL_TOTAL 40
#define CORE_ARCHIVE_SECTOR_SIZE 2048

static CoreArchiveDmaReq s_core_dma_req_pool[CORE_DMA_POOL_TOTAL];
static CoreArchiveDmaHwChan s_core_dma_hw_chans[CORE_DMA_NUM_CHANNELS];
static const s32 s_core_dma_queue_capacities[CORE_DMA_NUM_CHANNELS] = {
    8, 8, 16, 2, 2, 2, 2
};

static u32 core_arch_pack_ptr(void *ptr) {
    u32 addr = 0U;
    u32 n = sizeof(addr);
    if (sizeof(ptr) < n) {
        n = sizeof(ptr);
    }
    memcpy(&addr, &ptr, n);
    return addr;
}

static void *core_arch_unpack_ptr(u32 addr) {
    void *ptr = NULL;
    u32 n = sizeof(addr);
    if (sizeof(ptr) < n) {
        n = sizeof(ptr);
    }
    memcpy(&ptr, &addr, n);
    return ptr;
}

static u32 core_arch_pack_slot_cb(s32 (*fn)(s32, s32, s32, s32)) {
    u32 addr = 0U;
    u32 n = sizeof(addr);
    if (sizeof(fn) < n) {
        n = sizeof(fn);
    }
    memcpy(&addr, &fn, n);
    return addr;
}

static CoreArchiveDmaCallback core_arch_unpack_dma_cb(u32 addr) {
    CoreArchiveDmaCallback fn = NULL;
    u32 n = sizeof(addr);
    if (sizeof(fn) < n) {
        n = sizeof(fn);
    }
    memcpy(&fn, &addr, n);
    return fn;
}

static CoreArchiveDmaChanState *core_dma_get_chan_state(s32 idx) {
    void *raw = NULL;
    switch (idx) {
        case 0:
            raw = g_CoreBuffer_026;
            break;
        case 1:
            raw = g_CoreBuffer_027;
            break;
        case 2:
            raw = g_CoreBuffer_028;
            break;
        case 3:
            raw = g_CoreBuffer_029;
            break;
        case 4:
            raw = g_CoreBuffer_030;
            break;
        case 5:
            raw = g_CoreBuffer_031;
            break;
        case 6:
            raw = g_CoreBuffer_032;
            break;
        default:
            return NULL;
    }
    return raw;
}

static void core_dma_copy_hw_regs(s32 chan_idx, CoreArchiveDmaHwChan *hw_chan, CoreArchiveDmaReq *req) {
    switch (chan_idx) {
        case 0:
            hw_chan->madr_10 = req->madr_or_arg_14;
            hw_chan->qwc_20 = req->qwc_18;
            hw_chan->tadr_30 = req->tadr_1C;
            hw_chan->asr0_40 = req->asr0_20;
            hw_chan->asr1_50 = req->asr1_24;
            EE_D_STAT = 0x1U;
            break;
        case 1:
            hw_chan->madr_10 = req->madr_or_arg_14;
            hw_chan->qwc_20 = req->qwc_18;
            hw_chan->tadr_30 = req->tadr_1C;
            hw_chan->asr0_40 = req->asr0_20;
            hw_chan->asr1_50 = req->asr1_24;
            EE_D_STAT = 0x2U;
            break;
        case 2:
            hw_chan->madr_10 = req->madr_or_arg_14;
            hw_chan->qwc_20 = req->qwc_18;
            hw_chan->tadr_30 = req->tadr_1C;
            hw_chan->asr0_40 = req->asr0_20;
            hw_chan->asr1_50 = req->asr1_24;
            EE_D_STAT = 0x4U;
            break;
        case 3:
            hw_chan->madr_10 = req->madr_or_arg_14;
            hw_chan->qwc_20 = req->qwc_18;
            EE_D_STAT = 0x8U;
            break;
        case 4:
            hw_chan->madr_10 = req->madr_or_arg_14;
            hw_chan->qwc_20 = req->qwc_18;
            hw_chan->tadr_30 = req->tadr_1C;
            EE_D_STAT = 0x10U;
            break;
        case 5:
            hw_chan->madr_10 = req->madr_or_arg_14;
            hw_chan->qwc_20 = req->qwc_18;
            hw_chan->sadr_80 = req->sadr_28;
            EE_D_STAT = 0x100U;
            break;
        case 6:
            hw_chan->madr_10 = req->madr_or_arg_14;
            hw_chan->qwc_20 = req->qwc_18;
            hw_chan->tadr_30 = req->tadr_1C;
            hw_chan->sadr_80 = req->sadr_28;
            EE_D_STAT = 0x200U;
            break;
        default:
            break;
    }
}

static void core_dma_record_start_time(CoreArchiveDmaChanState *chan_state) {
    u16 t1_val = (u16)((EE_T1_COUNT + chan_state->timer_base_2C) & 0xFFFFU);
    if (chan_state->last_time_22 == 0U) {
        chan_state->idle_time_20 = t1_val;
    }
    chan_state->last_time_22 = t1_val;
}

static void core_dma_retire_completed(CoreArchiveDmaChanState *chan_state) {
    CoreArchiveDmaReq *req = core_arch_unpack_ptr(chan_state->head_10);

    while (req != NULL) {
        if ((req->flags_04 & 0x02U) != 0U) {
            u32 next_addr = req->next_0C;
            chan_state->head_10 = next_addr;
            chan_state->pending_00--;
            req->flags_04 &= ~0x0FU;
            req->priority_06 = -1;
            req->next_0C = 0U;
            iSignalSema(chan_state->chan_sema_04);
            iSignalSema(req->req_sema_08);
            req = core_arch_unpack_ptr(next_addr);
        } else {
            if ((req->flags_04 & 0x08U) != 0U) {
                Core_ProcessStep_062((s32)core_arch_pack_ptr(chan_state), req, 0, 0, 0, 0);
            }
            break;
        }
    }
}

static s32 core_dma_submit_transfer(s32 chan_idx, CoreArchiveDmaParamBlock *param_block, s32 priority) {
    CoreArchiveDmaChanState *chan_state = core_dma_get_chan_state(chan_idx);
    s32 hw_chan_id = (s32)g_CoreTable_001[chan_idx];
    s32 req_addr;
    CoreArchiveDmaReq *req;
    CoreArchiveDmaHwChan *hw_chan;
    s32 packed_id = -1;

    WaitSema(g_CoreState_026);
    WaitSema(chan_state->chan_sema_04);
    if (hw_chan_id == 1) {
        Core_UpdateHelper_023();
    }
    SCE__WaitSemaSafe(hw_chan_id);

    req_addr = Core_ProcessStep_058(chan_idx, priority);
    req = core_arch_unpack_ptr((u32)req_addr);
    if (req != NULL) {
        WaitSema(req->req_sema_08);
        req->chcr_or_cb_10 = param_block->chcr_00;
        req->madr_or_arg_14 = param_block->madr_10;
        req->qwc_18 = param_block->qwc_20;
        req->tadr_1C = param_block->tadr_30;
        req->asr0_20 = param_block->asr0_40;
        req->asr1_24 = param_block->asr1_50;
        req->sadr_28 = param_block->sadr_80;
        req->flags_04 &= ~0x04U;

        hw_chan = core_arch_unpack_ptr(chan_state->dma_chan_08);
        if (chan_state->head_10 != (u32)req_addr) {
            req->flags_04 |= 0x08U;
        } else {
            while ((hw_chan->chcr_00 & 0x100U) != 0U) {
                /* Wait until active hardware channel completes. */
            }
            Core_ProcessStep_061((s32)core_arch_pack_ptr(chan_state), req, 0, 0, 0, 0);
        }
        packed_id = ((s32)req->entry_idx_02 << 16) | ((s32)(u16)req->chan_idx_00);
    }

    SCE__ReferSemaStatusSafe(hw_chan_id);
    SignalSema(g_CoreState_026);
    return packed_id;
}

static s32 core_archive_open(CoreArchiveHandle *archive, s8 *filename) {
    s8 *name_buf;
    u8 *hdr_buf;
    CoreArchiveCdFileInfo file_info;
    u8 rmode[4];
    s32 num_sectors;
    s32 dir_addr;
    u8 *dir_buf;

    if ((archive == NULL) || (filename == NULL)) {
        return -1;
    }

    name_buf = core_arch_unpack_ptr((u32)Boot_ProcessStep_008(0x106));
    hdr_buf = core_arch_unpack_ptr((u32)Boot_ProcessStep_008(CORE_ARCHIVE_SECTOR_SIZE));
    if ((name_buf == NULL) || (hdr_buf == NULL)) {
        Boot_ProcessStep_009((s32)core_arch_pack_ptr(name_buf));
        Boot_ProcessStep_009((s32)core_arch_pack_ptr(hdr_buf));
        return -2;
    }

    archive->ready_08 = 0;
    FlushCache(0);
    Input_UpdateHelper_007(archive->name_path_10, "\\DATA\\");
    /* TODO: game_protos.h omits second parameter (src) from Input_UpdateHelper_008 (strcat). */
    Input_UpdateHelper_008(archive->name_path_10);
    Input_UpdateHelper_007(name_buf, archive->name_path_10);
    Input_UpdateHelper_008(name_buf);

    if ((Core_GetOrSetField_013() != 2) || (g_CoreBuffer_020 == 0)) {
        Boot_ProcessStep_009((s32)core_arch_pack_ptr(name_buf));
        Boot_ProcessStep_009((s32)core_arch_pack_ptr(hdr_buf));
        return -9;
    }

    Core_ProcessStep_041(0);
    Core_GetOrSetField_011();
    SCE__sceCdSync(0);
    SCE__sceCdDiskReady(0);

    if (SCE__CdvdWaitIdle(&file_info, name_buf) == 0) {
        SCE__sceCdInit(1);
        SCE__sceCdMmode(2);
        SCE__sceCdSync(0);
        Core_GetOrSetField_012();
        Core_ProcessStep_042(0, 0, 0, 0, 0);
        Boot_ProcessStep_009((s32)core_arch_pack_ptr(name_buf));
        Boot_ProcessStep_009((s32)core_arch_pack_ptr(hdr_buf));
        return -10;
    }

    archive->start_lba_00 = (s32)file_info.lsn;
    rmode[0] = 0U;
    rmode[1] = 1U;
    rmode[2] = 0U;
    rmode[3] = 0U;
    while (sceCdRead(file_info.lsn, 1, hdr_buf, rmode) == 0) {
        sceGsSyncV(0);
    }
    SCE__sceCdSync(0);

    if ((hdr_buf[0] != 0x4CU) || (hdr_buf[1] != 0x46U)) {
        Core_GetOrSetField_012();
        Core_ProcessStep_042(0, 0, 0, 0, 0);
        Boot_ProcessStep_009((s32)core_arch_pack_ptr(name_buf));
        Boot_ProcessStep_009((s32)core_arch_pack_ptr(hdr_buf));
        return -4;
    }

    {
        void *hdr_raw = hdr_buf;
        CoreArchiveDirHeader *hdr = hdr_raw;
        num_sectors = (s32)((((u32)hdr->file_count_02 * 8U) + 0x803U) >> 11);
    }

    dir_addr = Boot_ProcessStep_007(num_sectors << 11);
    archive->dir_buf_addr_04 = (u32)dir_addr;
    if (dir_addr == 0) {
        Core_GetOrSetField_012();
        Core_ProcessStep_042(0, 0, 0, 0, 0);
        Boot_ProcessStep_009((s32)core_arch_pack_ptr(name_buf));
        Boot_ProcessStep_009((s32)core_arch_pack_ptr(hdr_buf));
        return -2;
    }

    dir_buf = core_arch_unpack_ptr((u32)dir_addr);
    if (num_sectors >= 2) {
        s32 rem_sectors = num_sectors - 1;
        while (sceCdRead(file_info.lsn + 1U, rem_sectors, dir_buf + CORE_ARCHIVE_SECTOR_SIZE, rmode) == 0) {
            sceGsSyncV(0);
        }
    }

    memcpy(dir_buf, hdr_buf, CORE_ARCHIVE_SECTOR_SIZE);
    SCE__sceCdSync(0);
    archive->ready_08 = 1;
    FlushCache(0);
    Core_GetOrSetField_012();
    Core_ProcessStep_042(0, 0, 0, 0, 0);
    Boot_ProcessStep_009((s32)core_arch_pack_ptr(name_buf));
    Boot_ProcessStep_009((s32)core_arch_pack_ptr(hdr_buf));
    return 0;
}

s32 Core_ProcessStep_051(s32 val_a, s32 val_b) {
    void *slot_raw;
    u32 *slot_words;

    (void)val_b;
    WaitSema(g_CoreState_024);
    slot_raw = RegistrySlot_FindById((u32)val_a);
    if (slot_raw == NULL) {
        SignalSema(g_CoreState_024);
        return -1;
    }
    slot_words = slot_raw;
    slot_words[3] |= 0x04U;
    SignalSema(g_CoreState_024);
    return 0;
}

s32 Core_GetOrSetField_014(void *obj_a) {
    s32 *hdr = obj_a;
    return hdr[0];
}

s32 Core_GetOrSetField_015(void *obj_a) {
    s32 *hdr = obj_a;
    return hdr[1];
}

s32 Core_ProcessStep_052(void *obj_a) {
    CoreArchiveDecompReq *req = obj_a;

    if (req->dst_addr_04 == 0) {
        s32 size = Core_GetOrSetField_014(core_arch_unpack_ptr(req->src_addr_00));
        if ((req->flags_0C & 1) != 0) {
            req->dst_addr_04 = Boot_ProcessStep_007(size);
        } else {
            req->dst_addr_04 = Boot_ProcessStep_008(size);
        }
        if (req->dst_addr_04 == 0) {
            req->status_0E = -2;
            return -2;
        }
    }

    req->status_0E = 0;
    /* TODO: game_protos.h omits params and s32 return on Core_UpdateHelper_040 (dispatches Core_UpdateHelper_021). */
    Core_UpdateHelper_040();
    return 0;
}

s32 Core_UpdateHelper_021(void *obj_a) {
    u8 work_buf[0x300];
    CoreArchiveDecompTask *task = obj_a;
    CoreArchiveDecompReq *req = core_arch_unpack_ptr(task->req_addr_04);

    req->work_buf_addr_10 = core_arch_pack_ptr(work_buf);
    return Core_ProcessStep_053(obj_a);
}

s32 Core_ProcessStep_053(void *obj_a) {
    CoreArchiveDecompTask *task = obj_a;
    CoreArchiveDecompReq *req = core_arch_unpack_ptr(task->req_addr_04);
    u8 *work = core_arch_unpack_ptr(req->work_buf_addr_10);
    u8 *src = core_arch_unpack_ptr(req->src_addr_00);
    u8 *dst = core_arch_unpack_ptr((u32)req->dst_addr_04);
    u32 comp_size = (u32)Core_GetOrSetField_015(src);
    u32 src_pos = 8U;

    req->status_0E = 1;
    if (comp_size > 0U) {
        do {
            s32 i;
            s16 c = (s16)src[src_pos++];
            s16 idx = 0;
            s16 block_count;
            s32 sp = 0;

            for (i = 0; i < 256; i++) {
                work[i] = (u8)i;
            }

            while (idx != 256) {
                s16 j;
                if (c >= 128) {
                    idx = (s16)(idx + (c - 127));
                    c = 0;
                }
                if (idx == 256) {
                    break;
                }
                j = 0;
                if (c >= 0) {
                    do {
                        u8 sym = src[src_pos++];
                        work[idx] = sym;
                        if (idx != (s16)sym) {
                            work[0x100 + idx] = src[src_pos++];
                        }
                        idx++;
                        j++;
                    } while (j <= c);
                }
                if (idx == 256) {
                    break;
                }
                c = (s16)src[src_pos++];
            }

            block_count = (s16)(((u16)src[src_pos] << 8) | (u16)src[src_pos + 1U]);
            src_pos += 2U;

            for (;;) {
                s16 token;
                if ((sp & 0xFF) != 0) {
                    sp = (sp - 1) & 0xFF;
                    token = (s16)work[0x200 + sp];
                } else {
                    s16 prev_count = block_count;
                    block_count = (s16)(block_count - 1);
                    if (prev_count == 0) {
                        break;
                    }
                    token = (s16)src[src_pos++];
                }

                if (token == (s16)work[token]) {
                    *dst++ = (u8)token;
                } else {
                    work[0x200 + (sp & 0xFF)] = work[0x100 + token];
                    work[0x200 + ((sp + 1) & 0xFF)] = work[token];
                    sp = (sp + 2) & 0xFF;
                }
            }
        } while ((src_pos - 8U) < comp_size);
    }

    req->status_0E = 2;
    return (s32)comp_size;
}

s32 Core_ProcessStep_054(s32 val_a) {
    CoreArchiveDmaChanState *chan_state;
    CoreArchiveDmaHwChan *hw_chan;
    u32 d_stat = EE_D_STAT;
    u32 mod;
    u32 t1_now;
    u32 delta;

    if (((d_stat & 0x8000U) != 0U) || ((d_stat & 0x4000U) != 0U) || ((d_stat & 0x2000U) != 0U)) {
        return 1;
    }

    switch ((u32)val_a) {
        case 0U:
        case 1U:
        case 2U:
        case 3U:
        case 4U:
        case 5U:
        case 6U:
            chan_state = core_dma_get_chan_state(val_a);
            break;
        case 8U:
            chan_state = core_dma_get_chan_state(5);
            break;
        case 9U:
            chan_state = core_dma_get_chan_state(6);
            break;
        default:
            return 1;
    }

    hw_chan = core_arch_unpack_ptr(chan_state->dma_chan_08);
    mod = (hw_chan->chcr_00 >> 2) & 3U;
    if ((mod == 2U) || (mod == 3U)) {
        return 1;
    }
    if (mod == 1U) {
        u32 tag_id = (hw_chan->chcr_00 >> 16) & 0x7000U;
        if ((tag_id != 0U) && (tag_id != 0x7000U)) {
            return 1;
        }
    }

    t1_now = (EE_T1_COUNT + chan_state->timer_base_2C) & 0xFFFFU;
    delta = (t1_now - chan_state->last_time_22) & 0xFFFFU;
    chan_state->total_time_24 = (u16)((chan_state->total_time_24 + delta) & 0xFFFFU);
    chan_state->last_time_22 = (u16)t1_now;

    if ((hw_chan->chcr_00 & 0x100U) != 0U) {
        return 1;
    }

    core_dma_retire_completed(chan_state);
    return 1;
}

s32 Core_GetOrSetField_016(void) {
    EE_VIF1_STAT = 8U;
    return 0;
}

s32 Core_ThreadSemaManage_002(void) {
    CoreArchiveSemaParam sema1;
    CoreArchiveSemaParam sema2;
    s32 pool_offset = 0;
    s32 i;

    sema1.current_count = 0;
    sema1.max_count = 1;
    sema1.init_count = 1;
    sema1.wait_threads = 0;
    sema1.attr = 0U;
    sema1.option = 0U;
    g_CoreState_026 = CreateSema(&sema1);

    sema2.current_count = 0;
    sema2.wait_threads = 0;
    sema2.attr = 0U;
    sema2.option = 0U;

    for (i = 0; i < CORE_DMA_NUM_CHANNELS; i++) {
        CoreArchiveDmaChanState *chan_state = core_dma_get_chan_state(i);
        s32 cap = s_core_dma_queue_capacities[i];
        CoreArchiveDmaReq *pool = &s_core_dma_req_pool[pool_offset];
        s32 j;

        pool_offset += cap;
        chan_state->queue_cap_18 = cap;
        chan_state->queue_base_1C = core_arch_pack_ptr(pool);
        sema2.max_count = cap;
        sema2.init_count = cap;

        for (j = 0; j < cap; j++) {
            CoreArchiveDmaReq *req = &pool[j];
            req->chan_idx_00 = (s16)i;
            req->entry_idx_02 = (s16)j;
            req->flags_04 &= ~0x07U;
            req->req_sema_08 = CreateSema(&sema1);
            req->priority_06 = -1;
            req->next_0C = 0U;
            req->chcr_or_cb_10 = 0U;
            req->madr_or_arg_14 = 0U;
            req->qwc_18 = 0U;
            req->tadr_1C = 0U;
            req->asr0_20 = 0U;
            req->asr1_24 = 0U;
            req->sadr_28 = 0U;
            req->pad_2C = 0U;
        }

        chan_state->timer_base_2C = 0U;
        chan_state->idle_time_20 = 0U;
        chan_state->last_time_22 = 0U;
        chan_state->total_time_24 = 0U;
        chan_state->prev_idle_26 = 0U;
        chan_state->prev_last_28 = 0U;
        chan_state->prev_total_2A = 0U;
        chan_state->pending_00 = 0;
        chan_state->chan_sema_04 = CreateSema(&sema2);

        /* TODO: ee_sdk.h declares sceDmaGetChan as void. */
        sceDmaGetChan((s32)g_CoreTable_001[i]);
        chan_state->dma_chan_08 = core_arch_pack_ptr(&s_core_dma_hw_chans[i]);
        chan_state->head_10 = 0U;
        chan_state->reserved_14 = 0U;
        chan_state->handler_id_0C = AddDmacHandler((s32)g_CoreTable_001[i], Core_ProcessStep_054, -1);
        SCE__ReferSemaStatusSafe((s32)g_CoreTable_001[i]);
    }
    return 0;
}

s32 Core_ProcessStep_055(void) {
    s32 i;

    for (i = 0; i < CORE_DMA_NUM_CHANNELS; i++) {
        CoreArchiveDmaChanState *chan_state = core_dma_get_chan_state(i);
        CoreArchiveDmaReq *pool = core_arch_unpack_ptr(chan_state->queue_base_1C);
        s32 j;

        for (j = 0; j < chan_state->queue_cap_18; j++) {
            DeleteSema(pool[j].req_sema_08);
        }
        DeleteSema(chan_state->chan_sema_04);
        SCE__WaitSemaSafe((s32)g_CoreTable_001[i]);
        if (chan_state->handler_id_0C >= 0) {
            RemoveDmacHandler((s32)g_CoreTable_001[i], chan_state->handler_id_0C);
        }
    }
    DeleteSema(g_CoreState_026);
    return 0;
}

s32 Core_ProcessStep_056(s32 val_a) {
    s32 i;

    WaitSema(g_CoreState_026);
    if (val_a != 0) {
        for (i = 0; i < CORE_DMA_NUM_CHANNELS; i++) {
            CoreArchiveDmaChanState *chan_state = core_dma_get_chan_state(i);
            if (chan_state->handler_id_0C < 0) {
                chan_state->handler_id_0C = AddDmacHandler((s32)g_CoreTable_001[i], Core_ProcessStep_054, -1);
                SCE__ReferSemaStatusSafe((s32)g_CoreTable_001[i]);
            }
        }
    } else {
        for (i = 0; i < CORE_DMA_NUM_CHANNELS; i++) {
            CoreArchiveDmaChanState *chan_state = core_dma_get_chan_state(i);
            if (chan_state->handler_id_0C >= 0) {
                SCE__WaitSemaSafe((s32)g_CoreTable_001[i]);
                RemoveDmacHandler((s32)g_CoreTable_001[i], chan_state->handler_id_0C);
                chan_state->handler_id_0C = -1;
            }
        }
    }
    SignalSema(g_CoreState_026);
    return 0;
}

s32 Core_ProcessStep_057(s32 val_a) {
    s32 i;

    if (val_a != 0) {
        for (i = 0; i < CORE_DMA_NUM_CHANNELS; i++) {
            CoreArchiveDmaChanState *chan_state = core_dma_get_chan_state(i);
            chan_state->prev_idle_26 = chan_state->idle_time_20;
            chan_state->prev_last_28 = chan_state->last_time_22;
            chan_state->prev_total_2A = chan_state->total_time_24;
            chan_state->timer_base_2C = 0U;
            chan_state->idle_time_20 = 0U;
            chan_state->last_time_22 = 0U;
            chan_state->total_time_24 = 0U;
        }
    } else {
        u16 t1_now = (u16)(EE_T1_COUNT & 0xFFFFU);
        for (i = 0; i < CORE_DMA_NUM_CHANNELS; i++) {
            CoreArchiveDmaChanState *chan_state = core_dma_get_chan_state(i);
            chan_state->timer_base_2C = (u16)(chan_state->timer_base_2C + t1_now);
        }
    }
    return 0;
}

s32 Core_ProcessStep_058(s32 val_a, s32 val_b) {
    CoreArchiveDmaChanState *chan_state = core_dma_get_chan_state(val_a);
    s16 prio = (s16)val_b;
    u32 *link_ptr;
    CoreArchiveDmaReq *cur;
    CoreArchiveDmaReq *pool;
    CoreArchiveDmaReq *slot;
    s32 i;

    if (chan_state->pending_00 >= chan_state->queue_cap_18) {
        return 0;
    }

    link_ptr = &chan_state->head_10;
    cur = core_arch_unpack_ptr(*link_ptr);
    while (cur != NULL) {
        if (((cur->flags_04 & 0x02U) == 0U) && (prio < cur->priority_06)) {
            break;
        }
        link_ptr = &cur->next_0C;
        cur = core_arch_unpack_ptr(cur->next_0C);
    }

    pool = core_arch_unpack_ptr(chan_state->queue_base_1C);
    slot = pool;
    for (i = 0; i < chan_state->queue_cap_18; i++) {
        if ((slot->flags_04 & 0x01U) == 0U) {
            break;
        }
        slot++;
    }

    slot->flags_04 = (slot->flags_04 & ~0x0FU) | 0x01U;
    slot->priority_06 = prio;
    slot->next_0C = core_arch_pack_ptr(cur);
    *link_ptr = core_arch_pack_ptr(slot);
    chan_state->pending_00++;
    return (s32)core_arch_pack_ptr(slot);
}

s32 Core_GetOrSetField_017(void) {
    CoreArchiveDmaParamBlock default_params;
    /* TODO: game_protos.h omits params (chan_idx, param_block, priority) from Core_GetOrSetField_017. */
    memset(&default_params, 0, sizeof(default_params));
    return core_dma_submit_transfer(0, &default_params, 0);
}

s32 Core_ProcessStep_059(s32 val_a, s32 val_b, s32 val_c, s32 val_d) {
    CoreArchiveDmaChanState *chan_state = core_dma_get_chan_state(val_a);
    s32 hw_chan_id = (s32)g_CoreTable_001[val_a];
    s32 req_addr;
    CoreArchiveDmaReq *req;
    CoreArchiveDmaHwChan *hw_chan;
    s32 packed_id = -1;

    WaitSema(g_CoreState_026);
    WaitSema(chan_state->chan_sema_04);
    if (hw_chan_id == 1) {
        Core_UpdateHelper_023();
    }
    SCE__WaitSemaSafe(hw_chan_id);

    req_addr = Core_ProcessStep_058(val_a, val_d);
    req = core_arch_unpack_ptr((u32)req_addr);
    if (req != NULL) {
        WaitSema(req->req_sema_08);
        req->chcr_or_cb_10 = (u32)val_b;
        req->madr_or_arg_14 = (u32)val_c;
        req->flags_04 = (req->flags_04 & ~0x04U) | 0x04U;

        hw_chan = core_arch_unpack_ptr(chan_state->dma_chan_08);
        if (chan_state->head_10 != (u32)req_addr) {
            req->flags_04 |= 0x08U;
        } else {
            while ((hw_chan->chcr_00 & 0x100U) != 0U) {
                /* Wait until active hardware channel completes. */
            }
            Core_ProcessStep_061((s32)core_arch_pack_ptr(chan_state), req, 0, 0, 0, 0);
        }
        packed_id = ((s32)req->entry_idx_02 << 16) | ((s32)(u16)req->chan_idx_00);
    }

    SCE__ReferSemaStatusSafe(hw_chan_id);
    SignalSema(g_CoreState_026);
    return packed_id;
}

s32 Core_ProcessStep_060(s32 val_a) {
    s16 chan_idx = (s16)(val_a & 0xFFFF);
    s16 entry_idx = (s16)(val_a >> 16);
    CoreArchiveDmaChanState *chan_state = core_dma_get_chan_state((s32)chan_idx);
    CoreArchiveDmaReq *pool = core_arch_unpack_ptr(chan_state->queue_base_1C);
    CoreArchiveDmaReq *req = &pool[entry_idx];

    WaitSema(req->req_sema_08);
    SignalSema(req->req_sema_08);
    return 0;
}

s32 Core_ProcessStep_061(s32 val_a, void *obj_b, s32 val_c, s32 val_d, s32 val_e, s32 val_f) {
    CoreArchiveDmaChanState *chan_state = core_arch_unpack_ptr((u32)val_a);
    CoreArchiveDmaReq *req = obj_b;

    (void)val_c;
    (void)val_d;
    (void)val_e;
    (void)val_f;

    if (((req->flags_04 >> 2) & 1U) == 0U) {
        if ((u32)(s32)req->chan_idx_00 < (u32)CORE_DMA_NUM_CHANNELS) {
            CoreArchiveDmaHwChan *hw_chan = core_arch_unpack_ptr(chan_state->dma_chan_08);
            core_dma_copy_hw_regs((s32)req->chan_idx_00, hw_chan, req);
            req->flags_04 = (req->flags_04 & ~0x08U) | 0x08U;
            req->flags_04 = (req->flags_04 & ~0x02U) | 0x02U;
            req->chcr_or_cb_10 = (req->chcr_or_cb_10 & ~0x100U) | 0x100U;
            hw_chan->chcr_00 = req->chcr_or_cb_10;
        }
    } else if (((req->flags_04 >> 2) & 1U) == 1U) {
        CoreArchiveDmaCallback cb = core_arch_unpack_dma_cb(req->chcr_or_cb_10);
        req->flags_04 = (req->flags_04 & ~0x08U) | 0x08U;
        req->flags_04 = (req->flags_04 & ~0x02U) | 0x02U;
        if (cb != NULL) {
            cb((s32)req->madr_or_arg_14, 0);
        }
    }

    core_dma_record_start_time(chan_state);
    return 0;
}

s32 Core_ProcessStep_062(s32 val_a, void *obj_b, s32 val_c, s32 val_d, s32 val_e, s32 val_f) {
    return Core_ProcessStep_061(val_a, obj_b, val_c, val_d, val_e, val_f);
}

s32 Core_ThreadSemaManage_003(void) {
    CoreArchiveSemaParam sema;

    sema.current_count = 0;
    sema.max_count = 1;
    sema.init_count = 1;
    sema.wait_threads = 0;
    sema.attr = 0U;
    sema.option = 0U;
    g_CoreGpState_012 = CreateSema(&sema);
    g_CoreGpState_013 = (u32)AddIntcHandler(5, Core_GetOrSetField_016, 0);
    SCE__SignalSemaSafe(5);
    return 0;
}

void Core_UpdateHelper_022(void) {
    DeleteSema(g_CoreGpState_012);
    SCE__PollSemaSafe(5);
    RemoveIntcHandler(5, (s32)g_CoreGpState_013);
}

s32 Core_UpdateHelper_023(void) {
    WaitSema(g_CoreGpState_012);
    return SignalSema(g_CoreGpState_012);
}

s32 Core_GetOrSetField_018(void) {
    g_CoreGpState_014++;
    return g_CoreGpState_014;
}

s32 Core_GetOrSetField_019(void) {
    return 0;
}

void Core_GetOrSetField_020(void) {
}

void Core_GetOrSetField_021(void) {
}

s32 Core_GetOrSetField_022(void) {
    /* TODO: game_protos.h omits params (archive, filename) from Core_GetOrSetField_022. */
    return core_archive_open(NULL, NULL);
}

s32 Core_GsDisplaySetup_001(s32 val_a, s32 val_b) {
    CoreArchiveHandle *archive = core_arch_unpack_ptr((u32)val_a);

    (void)val_b;
    Boot_ProcessStep_009((s32)archive->dir_buf_addr_04);
    archive->dir_buf_addr_04 = 0U;
    archive->ready_08 = 0;
    return 0;
}

s32 Core_GetOrSetField_023(void *obj_a) {
    CoreArchiveHandle *archive = obj_a;
    return archive->ready_08;
}

s32 Core_GetOrSetField_024(void *obj_a, s32 val_b) {
    CoreArchiveHandle *archive = obj_a;
    CoreArchiveDirHeader *dir = core_arch_unpack_ptr(archive->dir_buf_addr_04);
    return archive->start_lba_00 + (s32)dir->entries[val_b].lba_offset_00;
}

s32 Core_UpdateHelper_024(void *obj_a, s32 val_b) {
    CoreArchiveHandle *archive = obj_a;
    CoreArchiveDirHeader *dir = core_arch_unpack_ptr(archive->dir_buf_addr_04);

    if ((archive->ready_08 == 0) || (val_b < 0) || (val_b >= (s32)dir->file_count_02)) {
        return -1;
    }
    return (s32)dir->entries[val_b].byte_size_04;
}

s32 Core_ProcessStep_063(void *obj_a, s32 val_b, void *obj_c, s32 val_d) {
    CoreArchiveHandle *archive = obj_a;
    s32 *out_buf = obj_c;
    s32 buf = *out_buf;
    s32 did_alloc = 0;
    CoreArchiveDirHeader *dir;
    CoreArchiveDirEntry *entry;
    s32 slot_addr;
    u32 *slot_words;
    CoreArchiveAsyncReadCtx *ctx;
    void *ctx_raw;
    s32 sector_count;
    s32 start_sector;

    if (archive->ready_08 == 0) {
        return -1;
    }

    dir = core_arch_unpack_ptr(archive->dir_buf_addr_04);
    entry = &dir->entries[val_b];

    if (buf == 0) {
        s32 bytes = Core_UpdateHelper_024(archive, val_b);
        s32 aligned = (bytes + 0x7FF) & ~0x7FF;
        buf = (val_d != 0) ? Boot_ProcessStep_008(aligned) : Boot_ProcessStep_007(aligned);
        if (buf == 0) {
            return -2;
        }
        did_alloc = 1;
    }

    slot_addr = Core_ProcessStep_050((s32)core_arch_pack_slot_cb(Core_ProcessStep_065), 4, 0, 0, 0, 0, 0, 0);
    if (slot_addr == 0) {
        if (did_alloc != 0) {
            Boot_ProcessStep_009(buf);
        }
        return -5;
    }

    slot_words = core_arch_unpack_ptr((u32)slot_addr);
    ctx_raw = &slot_words[0x2C / 4];
    ctx = ctx_raw;
    start_sector = archive->start_lba_00 + (s32)entry->lba_offset_00;
    sector_count = (s32)((entry->byte_size_04 + 0x7FFU) >> 11);

    ctx->state_00 = 0;
    ctx->status_04 = -1;
    ctx->cur_sector_08 = start_sector;
    ctx->cur_count_0C = sector_count;
    ctx->entry_addr_10 = core_arch_pack_ptr(entry);
    ctx->buf_addr_14 = buf;
    ctx->base_sector_18 = start_sector;
    ctx->base_count_1C = sector_count;
    ctx->base_buf_20 = buf;
    ctx->archive_addr_24 = core_arch_pack_ptr(archive);

    *out_buf = buf;
    FlushCache(0);
    Core_ProcessStep_051((s32)slot_words[0], 0);
    return (s32)slot_words[0];
}

s32 Core_ProcessStep_064(void *obj_a, s32 val_b, s32 val_c, s32 val_d, void *obj_e, s32 val_f, s32 val_g, s32 val_h) {
    CoreArchiveHandle *archive = obj_a;
    s32 *out_buf = obj_e;
    s32 buf = *out_buf;
    s32 did_alloc = 0;
    CoreArchiveDirHeader *dir;
    CoreArchiveDirEntry *entry;
    s32 slot_addr;
    u32 *slot_words;
    CoreArchiveAsyncReadCtx *ctx;
    void *ctx_raw;
    u32 total_sectors;
    s32 start_sector;

    if (archive->ready_08 == 0) {
        return -1;
    }
    if (val_c < 0) {
        return -6;
    }

    dir = core_arch_unpack_ptr(archive->dir_buf_addr_04);
    entry = &dir->entries[val_b];
    total_sectors = (entry->byte_size_04 + 0x7FFU) >> 11;
    if (total_sectors < (u32)(val_c + val_d)) {
        return -7;
    }

    if (buf == 0) {
        s32 alloc_bytes = val_d << 11;
        buf = (val_f != 0) ? Boot_ProcessStep_008(alloc_bytes) : Boot_ProcessStep_007(alloc_bytes);
        if (buf == 0) {
            return -2;
        }
        did_alloc = 1;
    }

    slot_addr = Core_ProcessStep_050((s32)core_arch_pack_slot_cb(Core_ProcessStep_065), val_g, val_h, 0, 0, 0, 0, 0);
    if (slot_addr == 0) {
        if (did_alloc != 0) {
            Boot_ProcessStep_009(buf);
        }
        return -5;
    }

    slot_words = core_arch_unpack_ptr((u32)slot_addr);
    ctx_raw = &slot_words[0x2C / 4];
    ctx = ctx_raw;
    start_sector = archive->start_lba_00 + (s32)entry->lba_offset_00 + val_c;

    ctx->state_00 = 0;
    ctx->status_04 = -1;
    ctx->cur_sector_08 = start_sector;
    ctx->cur_count_0C = val_d;
    ctx->entry_addr_10 = core_arch_pack_ptr(entry);
    ctx->buf_addr_14 = buf;
    ctx->base_sector_18 = start_sector;
    ctx->base_count_1C = val_d;
    ctx->base_buf_20 = buf;
    ctx->archive_addr_24 = core_arch_pack_ptr(archive);

    *out_buf = buf;
    FlushCache(0);
    Core_ProcessStep_051((s32)slot_words[0], 0);
    return (s32)slot_words[0];
}

s32 Core_ProcessStep_065(s32 val_a, s32 val_b, s32 val_c, s32 val_d) {
    CoreArchiveAsyncReadCtx *ctx = core_arch_unpack_ptr((u32)val_c);

    switch ((u32)val_b) {
        case 1U:
            ctx->state_00 = 0;
            /* fallthrough */
        case 2U:
            switch (ctx->state_00) {
                case 0:
                    if (Core_ProcessStep_044(val_a, ctx->cur_sector_08) >= 0) {
                        ctx->state_00 = 1;
                    }
                    break;
                case 1:
                    if (Core_UpdateHelper_018(val_a) > 0) {
                        ctx->state_00 = 2;
                    }
                    break;
                case 2:
                    if (Core_ProcessStep_046(val_a, ctx->cur_sector_08, ctx->base_count_1C, ctx->base_buf_20, val_d) >= 0) {
                        ctx->state_00 = 3;
                    }
                    break;
                case 3:
                    /* TODO: game_protos.h omits id ($a0) from Core_UpdateHelper_017 and Core_UpdateHelper_020. */
                    if (Core_UpdateHelper_017() > 0) {
                        Core_GetOrSetField_018();
                        ctx->state_00 = 4;
                        Core_UpdateHelper_020();
                    }
                    break;
                default:
                    break;
            }
            break;
        case 5U:
            switch (ctx->state_00) {
                case 0:
                    ctx->state_00 = 0;
                    break;
                case 1:
                    ctx->state_00 = 2;
                    break;
                case 2:
                    /* TODO: game_protos.h omits id ($a0) from Core_UpdateHelper_020. */
                    Core_UpdateHelper_020();
                    break;
                case 3:
                    /* TODO: game_protos.h omits id ($a0) from Core_UpdateHelper_019. */
                    Core_UpdateHelper_019();
                    break;
                default:
                    break;
            }
            break;
        default:
            break;
    }

    return val_b;
}
