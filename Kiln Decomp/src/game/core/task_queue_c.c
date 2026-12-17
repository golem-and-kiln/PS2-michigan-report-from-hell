/* Core CD/IOP archive loading, font quad pool management, and GS/DMA packet builders. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "core/task_queue_c.h"
#include "sdk/ee_sdk.h"
#include "game_protos.h"

static void *taskqc_unpack_ptr(u32 addr) {
    void *ptr = NULL;
    uintptr_t wide = (uintptr_t)addr;

    memcpy(&ptr, &wide, sizeof(ptr));
    return ptr;
}

static u32 taskqc_pack_ptr(const void *ptr) {
    uintptr_t wide = 0;

    memcpy(&wide, &ptr, sizeof(wide));
    return (u32)wide;
}

static void taskqc_set_dma_tag_fields(TaskQueueDmaTag *tag, u16 qwc, u8 id_bits, u32 next_addr) {
    tag->qwc = qwc;
    tag->mark_lo = 0;
    tag->tag_flags = (u8)((tag->tag_flags & (u8)(~0xFDU)) | (id_bits & TASKQC_DMA_ID_MASK));
    tag->next_addr = next_addr;
    tag->data_08 = 0;
    tag->data_0c = 0;
}

static void taskqc_link_dma_tag(TaskQueueDmaTag *head, TaskQueueDmaTag *node) {
    u8 prev_id = (u8)(head->tag_flags & TASKQC_DMA_ID_MASK);

    node->next_addr = head->next_addr;
    node->tag_flags = (u8)((node->tag_flags & (u8)(~TASKQC_DMA_ID_MASK)) | prev_id);
    head->next_addr = taskqc_pack_ptr(node);
    head->tag_flags = (u8)((head->tag_flags & (u8)(~TASKQC_DMA_ID_MASK)) | TASKQC_DMA_ID_CNT);
}

s32 Core_GsDisplaySetup_002(void *obj_a, s32 val_b, void *obj_c, s32 val_d) {
    TaskQueueCdArchive *archive = obj_a;
    u32 *out_buf = obj_c;
    TaskQueueCdTableHeader *table = taskqc_unpack_ptr(archive->table_addr);
    TaskQueueCdEntry *entry = &table->entries[val_b];
    u32 buf_addr = *out_buf;
    TaskQueueCdReadMode mode;
    u32 lba;
    u32 sectors;

    if (buf_addr == 0U) {
        s32 byte_size = Core_UpdateHelper_024(obj_a, val_b);
        s32 aligned = (byte_size + 0x7FF) & -0x800;

        if (val_d != 0) {
            buf_addr = (u32)Boot_ProcessStep_008(aligned);
        } else {
            buf_addr = (u32)Boot_ProcessStep_007(aligned);
        }
        if (buf_addr == 0U) {
            return -2;
        }
    }

    lba = archive->base_lba + entry->lba_offset;
    sectors = (entry->byte_size + 0x7FFU) >> TASKQC_SECTOR_SHIFT;

    mode.trycount = 0;
    mode.spindlctrl = 1;
    mode.datapattern = 0;
    mode.pad_03 = 0;

    Core_GetOrSetField_011();
    while (sceCdRead(lba, sectors, taskqc_unpack_ptr(buf_addr), &mode) == 0) {
        sceGsSyncV(0);
    }

    SCE__sceCdSync(0);
    *out_buf = buf_addr;
    FlushCache(0);
    Core_GetOrSetField_018();
    Core_GetOrSetField_012();
    return 0x07FFFFFF;
}

s32 Core_ProcessStep_066(void *obj_a, s32 val_b, void *obj_c) {
    TaskQueueCdArchive *archive = obj_a;
    u32 *out_iop_buf = obj_c;
    TaskQueueCdTableHeader *table;
    TaskQueueCdEntry *entry;
    TaskQueueStreamTask *task;
    u32 iop_buf;
    s32 allocated_here = 0;
    s32 task_raw;

    if (archive->ready_flag == 0U) {
        return -1;
    }

    table = taskqc_unpack_ptr(archive->table_addr);
    entry = &table->entries[val_b];
    iop_buf = *out_iop_buf;

    if (iop_buf == 0U) {
        s32 byte_size = Core_UpdateHelper_024(obj_a, val_b);
        s32 aligned = (byte_size + 0x7FF) & -0x800;

        iop_buf = (u32)sceSifAllocIopHeap(aligned);
        if (iop_buf == 0U) {
            return -2;
        }
        allocated_here = 1;
    }

    /* game_protos.h declares 8 args for Core_ProcessStep_050; this call passes (cb, 4, 0). */
    task_raw = Core_ProcessStep_050(
        (s32)taskqc_pack_ptr(Core_ProcessStep_067), 4, 0, 0, 0, 0, 0, 0);
    if (task_raw == 0) {
        if (allocated_here != 0) {
            SCE__SifLoadElfPart(taskqc_unpack_ptr(iop_buf));
        }
        return -5;
    }

    task = taskqc_unpack_ptr((u32)task_raw);
    task->status_2c = 0;
    task->result_30 = -1;
    task->cur_lba = archive->base_lba + entry->lba_offset;
    task->start_lba = task->cur_lba;
    task->cur_sectors = (entry->byte_size + 0x7FFU) >> TASKQC_SECTOR_SHIFT;
    task->total_sectors = task->cur_sectors;
    task->entry_addr = taskqc_pack_ptr(entry);
    task->cur_buf = iop_buf;
    task->base_buf = iop_buf;
    task->archive_addr = taskqc_pack_ptr(archive);

    *out_iop_buf = iop_buf;
    FlushCache(0);
    Core_ProcessStep_051(task->task_id, 0);
    return task->task_id;
}

s32 Core_ProcessStep_067(s32 val_a, s32 val_b, s32 val_c) {
    TaskQueueStreamControl *ctrl = taskqc_unpack_ptr((u32)val_c);

    if ((u32)val_b >= 9U) {
        return val_b;
    }

    switch (val_b) {
    case 1:
        ctrl->state = 0;
        /* fall through */
    case 2:
        switch (ctrl->state) {
        case 0:
            if (Core_ProcessStep_044(val_a, ctrl->arg_08) >= 0) {
                ctrl->state = 1;
            }
            break;
        case 1:
            if (Core_UpdateHelper_018(val_a) > 0) {
                ctrl->state = 2;
            }
            break;
        case 2:
            if (Core_ProcessStep_048(val_a, ctrl->arg_08, ctrl->arg_1c, ctrl->arg_20) >= 0) {
                ctrl->state = 3;
            }
            break;
        case 3:
            /* game_protos.h declares Core_UpdateHelper_017/020 as (void). */
            if (Core_UpdateHelper_017() > 0) {
                Core_GetOrSetField_018();
                ctrl->state = 4;
                Core_UpdateHelper_020();
            }
            break;
        case 4:
        default:
            break;
        }
        break;
    case 5:
        switch (ctrl->state) {
        case 0:
        case 1:
            ctrl->state = 0;
            break;
        case 2:
        case 3:
            ctrl->state = 2;
            break;
        case 4:
            Core_UpdateHelper_020();
            break;
        default:
            break;
        }
        break;
    case 6:
        Core_UpdateHelper_019();
        break;
    default:
        break;
    }

    return val_b;
}

s32 Core_GetOrSetField_025(void *obj_a) {
    const s32 *val_ptr = obj_a;

    return *val_ptr;
}

s32 Core_ThreadSemaManage_004(void) {
    TaskQueueSemaParam sema_param;
    void *pool_raw = g_CoreBuffer_033;
    TaskQueueFontQuad *quads = pool_raw;
    u64 tex0_template;
    s32 i;

    Core_GsDisplaySetup_003();

    sema_param.count = 1;
    sema_param.max_count = 1;
    sema_param.init_count = 1;
    sema_param.option = 0;
    g_CoreBuffer_005 = CreateSema(&sema_param);

    tex0_template = 0x200653E621413480ULL | ((u64)(g_AudioSystemState[0] & 0xF) << 51);

    for (i = 0; i < TASKQC_FONT_QUAD_POOL_COUNT; i++) {
        TaskQueueFontQuad *q = &quads[i];

        q->dma_tag.qwc = 5;
        q->dma_tag.mark_lo = 0;
        q->dma_tag.tag_flags = TASKQC_DMA_ID_CNT;
        q->dma_tag.next_addr = 0;
        q->dma_tag.data_08 = 0;
        q->dma_tag.data_0c = 0;
        q->gif_tag_lo = 0x7400000000008001ULL;
        q->gif_tag_hi = 0xFFFFFFFFF5251270ULL;
        q->prim_val = 0x256ULL;
        q->tex0_val = tex0_template;
        q->rgba = 0x80808080U;
        q->q = 1.0f;
    }

    g_CoreGpState_015 = 0;
    g_CoreBuffer_004 = (s32)taskqc_pack_ptr(quads);
    g_CoreGpState_016 = 0;
    g_CoreGpState_019 = 0x6C00;
    g_CoreGpState_017 = 0;
    g_CoreGpState_018 = 0;
    g_CoreGpState_021 = 0x80U;
    g_CoreGpState_022 = 0x80U;
    g_CoreGpState_023 = 0x80U;
    g_CoreGpState_024 = 0x80U;
    g_CoreGpState_020 = (0x1000 - (s32)g_MathBuffer_001) << 3;
    return 0;
}

s32 Core_GsDisplaySetup_003(void) {
    u32 font_buf = 0;

    Core_GsDisplaySetup_002(g_BootBuffer_019, 5, &font_buf, 0);
    Core_UpdateHelper_031(taskqc_unpack_ptr(font_buf), (s32)TASKQC_FONT_TBP_DEFAULT);
    Core_ProcessStep_078((s32)font_buf, (s32)TASKQC_FONT_CBP_DEFAULT);
    FlushCache(0);
    Core_ProcessStep_079((s32)font_buf, 0, 0, 0, 0, 0, 0, 0);
    SCE__sceGsSyncPath(0, 0);
    Boot_ProcessStep_009((s32)font_buf);
    return 0;
}

s32 Core_ProcessStep_068(s32 val_a, s32 val_b, s32 val_c) {
    const void *pool_raw = g_CoreBuffer_033;
    u32 pool_base = taskqc_pack_ptr(pool_raw);
    u32 next_buf_idx = g_CoreGpState_015 ^ 1U;

    /* Alternate entry inside this block flips the font quad double buffer; */
    /* adjacent color-setter entry in the binary ignores val_a..val_c here. */
    (void)val_a;
    (void)val_b;
    (void)val_c;

    g_CoreGpState_016 = 0;
    g_CoreGpState_015 = next_buf_idx;
    g_CoreBuffer_004 = (s32)(pool_base + (next_buf_idx * TASKQC_FONT_DOUBLE_BUF_BYTES));
    return 0;
}

s32 Core_UpdateHelper_025(s32 val_a, s32 val_b) {
    WaitSema(g_CoreBuffer_005);
    g_CoreGpState_017 = (u32)(val_a << 4);
    g_CoreGpState_018 = (u32)(val_b << 4);
    SignalSema(g_CoreBuffer_005);
    return 0;
}

s32 Core_ProcessStep_069(s32 val_a, s32 val_b) {
    s32 scaled_h;
    s32 line_h_q4;
    u32 ch;
    u32 glyph;
    f32 u0;
    f32 v0;
    f32 u1;
    f32 v1;
    s32 x;
    s32 y;
    s32 min_y;
    s32 max_y;
    TaskQueueFontQuad *quad;

    if ((s32)g_CoreGpState_016 >= TASKQC_FONT_QUAD_LIMIT) {
        return -1;
    }

    scaled_h = (s32)g_MathBuffer_001 << 4;
    line_h_q4 = (scaled_h / 448) << 4;
    ch = (u32)val_b & 0xFFU;

    if (ch == '\t') {
        g_CoreGpState_017 += 0x400U;
        return 0;
    }
    if (ch == '\n') {
        g_CoreGpState_017 = 0;
        g_CoreGpState_018 += (u32)line_h_q4;
        return 0;
    }

    if ((ch >= 0x21U) && (ch < 0x80U)) {
        glyph = (ch - 0x20U) & 0xFFU;
    } else if ((ch >= 0xA1U) && (ch < 0xE0U)) {
        glyph = (ch - 0x40U) & 0xFFU;
    } else {
        g_CoreGpState_017 += 0x100U;
        return 0;
    }

    u0 = (f32)(glyph & 0xFU) * 0.0625f;
    v0 = (f32)(glyph & 0xF0U) * 0.00390625f;
    u1 = u0 + 0.0625f;
    v1 = v0 + 0.0625f;

    x = g_CoreGpState_019 + (s32)g_CoreGpState_017;
    if ((x < 0x6B00) || (x >= 0x9501)) {
        g_CoreGpState_017 += 0x100U;
        return 0;
    }

    y = g_CoreGpState_020 + (s32)g_CoreGpState_018;
    min_y = ((0x1000 - (s32)g_MathBuffer_001) << 3) - line_h_q4;
    max_y = ((0x1000 + (s32)g_MathBuffer_001) << 3) + line_h_q4;
    if ((y < min_y) || (y > max_y)) {
        g_CoreGpState_017 += 0x100U;
        return 0;
    }

    quad = taskqc_unpack_ptr((u32)g_CoreBuffer_004);
    quad->rgba = (u32)g_CoreGpState_021
        | ((u32)g_CoreGpState_022 << 8)
        | ((u32)g_CoreGpState_023 << 16)
        | ((u32)g_CoreGpState_024 << 24);
    quad->q = 1.0f;
    quad->xyz0 = (u64)((u32)x & 0xFFFFU)
        | ((u64)((u32)y & 0xFFFFU) << 16)
        | 0xFFFFFFFF00000000ULL;
    quad->xyz1 = (u64)((u32)(x + 0x100) & 0xFFFFU)
        | ((u64)((u32)(y + line_h_q4) & 0xFFFFU) << 16)
        | 0xFFFFFFFF00000000ULL;
    quad->s0 = u0;
    quad->t0 = v0;
    quad->s1 = u1;
    quad->t1 = v1;

    Core_UpdateHelper_030(taskqc_unpack_ptr((u32)val_a), quad, 0, 0, 0);
    g_CoreBuffer_004 += (s32)TASKQC_FONT_QUAD_STRIDE;
    g_CoreGpState_016 += 1U;
    g_CoreGpState_017 += 0x100U;
    return 0;
}

s32 Core_ProcessStep_070(s32 val_a, s32 val_b) {
    const u8 *str = taskqc_unpack_ptr((u32)val_b);

    WaitSema(g_CoreBuffer_005);
    Boot_GetOrSetField_004();
    while (*str != 0U) {
        Core_ProcessStep_069(val_a, (s32)*str);
        str++;
    }
    Boot_GetOrSetField_005();
    SignalSema(g_CoreBuffer_005);
    return 0;
}

s32 Core_UpdateHelper_026(s32 val_a, s32 val_b) {
    const void *disp_raw = g_DisplayBufferState;
    u32 head_addr;

    if ((val_b < 0) || (val_b >= 0x100)) {
        return -1;
    }

    head_addr = taskqc_pack_ptr(disp_raw)
        + (u32)(g_RenderViewContext << 12)
        + (u32)(val_b << 4);
    return Core_ProcessStep_070((s32)head_addr, val_a);
}

s32 Core_GetOrSetField_026(void) {
    return DeleteSema(g_CoreBuffer_005);
}

s32 Core_ProcessStep_071(void *obj_a) {
    TaskQueueTexAnimObject *anim = obj_a;
    u32 base_addr = taskqc_pack_ptr(anim);
    const TaskQueueTexAnimFrame *frames;
    u16 accum = 0;

    if ((anim->magic_30 != 0x30U) || (anim->magic_20 != 0x20U)) {
        return -1;
    }

    anim->frames_addr += base_addr;
    anim->tex_base_addr += base_addr;
    anim->play_state = ((anim->flags & 2U) != 0U) ? 2U : 1U;
    anim->cur_frame = 0;

    frames = taskqc_unpack_ptr(anim->frames_addr);
    while (anim->cur_frame < (s16)anim->frame_count) {
        u16 dur = frames[anim->cur_frame].duration;
        u16 next_accum = (u16)(accum + dur);

        if ((s32)next_accum >= (s32)anim->timer) {
            anim->timer = (s16)((s32)accum - (s32)anim->timer);
            break;
        }
        accum = next_accum;
        anim->cur_frame++;
    }

    if (anim->cur_frame >= (s16)anim->frame_count) {
        anim->cur_frame = 0;
        anim->timer = 0;
    }

    anim->flags = (u16)((anim->flags & ~0x8U) | 0x8U);
    anim->speed = 1;
    Core_UpdateHelper_029(anim, 0);
    Core_UpdateHelper_029(anim, 1);
    return 0;
}

void Core_UpdateHelper_027(s32 val_a) {
    TaskQueueTexAnimObject *anim = taskqc_unpack_ptr((u32)val_a);

    Core_ProcessStep_071(anim);
    anim->slots[0].reg_08 = 0x11000000U;
    anim->slots[0].reg_0c = 0x50000000U | (u32)anim->slots[0].base_tbp;
    anim->slots[1].reg_08 = 0x11000000U;
    anim->slots[1].reg_0c = 0x50000000U | (u32)anim->slots[1].base_tbp;
}

s32 Core_UpdateHelper_028(void *obj_a, s32 val_b) {
    TaskQueueTexAnimObject *anim = obj_a;

    anim->flags = (u16)((anim->flags & ~0x8U) | (u16)(((u32)val_b & 1U) << 3));
    return 0;
}

void Core_UpdateHelper_029(void *obj_a, s32 val_b) {
    TaskQueueTexAnimObject *anim = obj_a;
    const TaskQueueTexAnimFrame *frames = taskqc_unpack_ptr(anim->frames_addr);
    TaskQueueTexAnimSlot *slot = &anim->slots[val_b];
    u32 tex_byte_offset = (u32)slot->base_tbp * (u32)frames[anim->cur_frame].tex_index;

    slot->tex_addr = anim->tex_base_addr + (tex_byte_offset << 4);
}

s32 Core_ProcessStep_072(void *obj_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e) {
    TaskQueueTexAnimObject *anim = obj_a;
    const TaskQueueTexAnimFrame *frames;
    s32 cur;

    (void)val_b;
    (void)val_c;
    (void)val_d;
    (void)val_e;

    if (anim->play_state == 1U) {
        return 0;
    }
    if (anim->play_state != 2U) {
        return -1;
    }

    frames = taskqc_unpack_ptr(anim->frames_addr);
    anim->timer = (s16)(anim->timer + anim->speed);
    cur = (s32)anim->cur_frame;

    if (anim->timer > 0) {
        while ((s32)anim->timer >= (s32)frames[cur].duration) {
            anim->flags = (u16)((anim->flags & ~0x8U) | 0x8U);
            anim->timer = (s16)(anim->timer - (s16)frames[cur].duration);
            cur++;
            if (cur >= (s32)anim->frame_count) {
                if ((anim->flags & 1U) != 0U) {
                    cur = 0;
                } else {
                    cur--;
                    anim->timer = (s16)(frames[cur].duration - 1U);
                    anim->play_state = 1U;
                    break;
                }
            }
        }
        anim->cur_frame = (s16)cur;
    } else if (anim->timer < 0) {
        while (anim->timer < 0) {
            anim->flags = (u16)((anim->flags & ~0x8U) | 0x8U);
            cur--;
            if (cur < 0) {
                if ((anim->flags & 1U) != 0U) {
                    cur = (s32)anim->frame_count - 1;
                } else {
                    cur = 0;
                    anim->timer = 0;
                    anim->play_state = 1U;
                    break;
                }
            }
            anim->timer = (s16)(anim->timer + (s16)frames[cur].duration);
        }
        anim->cur_frame = (s16)cur;
    }

    Core_UpdateHelper_029(anim, g_RenderViewContext);
    return 0;
}

s32 Core_ProcessStep_073(void *obj_a, s32 val_b) {
    TaskQueueTexAnimObject *anim = obj_a;
    TaskQueueDmaTag *head = taskqc_unpack_ptr((u32)val_b);
    TaskQueueTexAnimSlot *slot;
    u8 slot_bytes[0x20];
    void *slot_raw;

    if (anim->play_state != 0U) {
        if ((anim->flags & 8U) == 0U) {
            if ((anim->flags & 4U) != 0U) {
                return -1;
            }
            return 0;
        }
    }

    slot = &anim->slots[g_RenderViewContext];
    memcpy(slot_bytes, slot, sizeof(slot_bytes));
    slot_raw = slot;

    WaitSema(g_CoreState_038);
    /* Replicates DMA tag linking at +0x10 inside the 0x20-byte slot wrapper. */
    head = taskqc_unpack_ptr((u32)val_b);
    {
        u8 *slot_bytes_ptr = slot_raw;
        void *node_raw = slot_bytes_ptr + 0x10;
        TaskQueueDmaTag *node_tag = node_raw;

        taskqc_link_dma_tag(head, node_tag);
    }
    SignalSema(g_CoreState_038);

    anim->flags = (u16)(anim->flags & ~0x8U);
    return 1;
}

s32 Core_ProcessStep_074(void *obj_a, s32 val_b) {
    TaskQueueDmaTag *tags = obj_a;
    s32 i;
    s32 count = val_b - 1;

    for (i = 0; i < count; i++) {
        taskqc_set_dma_tag_fields(
            &tags[i], 0, TASKQC_DMA_ID_CNT, taskqc_pack_ptr(&tags[i + 1]));
    }
    taskqc_set_dma_tag_fields(&tags[i], 0, TASKQC_DMA_ID_END, 0U);
    return 0;
}

s32 Core_ProcessStep_075(s32 val_a) {
    TaskQueueDispKickPacket pkt;

    memset(&pkt, 0, sizeof(pkt));
    pkt.flags_00 = 0x05U;
    pkt.reserved_20 = 0U;
    pkt.dma_addr = (u32)val_a & 0x0FFFFFFFU;

    /* game_protos.h declares Core_GetOrSetField_017(void); binary passes (2, &pkt). */
    return Core_GetOrSetField_017();
}

s32 Core_ProcessStep_076(s32 val_a, s32 val_b, s32 val_c) {
    TaskQueueDmaTag *head = taskqc_unpack_ptr((u32)val_a);
    TaskQueueDmaTag *node = taskqc_unpack_ptr((u32)val_b);

    (void)val_c;
    WaitSema(g_CoreState_038);
    taskqc_link_dma_tag(head, node);
    SignalSema(g_CoreState_038);
    return 0;
}

void Core_UpdateHelper_030(void *obj_a, void *obj_b, s32 val_c, s32 val_d, s32 val_e) {
    TaskQueueDmaTag *head = obj_a;
    TaskQueueDmaTag *node = obj_b;

    (void)val_c;
    (void)val_d;
    (void)val_e;
    taskqc_link_dma_tag(head, node);
}

s32 Core_ProcessStep_077(s32 val_a, s32 val_b, s32 val_c) {
    TaskQueueDmaTag *head = taskqc_unpack_ptr((u32)val_a);
    u8 *node_base = taskqc_unpack_ptr((u32)val_b);
    void *node_raw = node_base + 0x10;
    TaskQueueDmaTag *node_tag = node_raw;

    (void)val_c;
    WaitSema(g_CoreState_038);
    taskqc_link_dma_tag(head, node_tag);
    SignalSema(g_CoreState_038);
    return 0;
}

s32 Core_UpdateHelper_031(void *obj_a, s32 val_b) {
    TaskQueueTim2Image *tim2 = obj_a;

    tim2->bitblt_tex0 = (tim2->bitblt_tex0 & 0xFFFFC000FFFFFFFFULL)
        | (((u64)(val_b & 0x3FFF)) << 32);
    return 0;
}

s32 Core_ProcessStep_078(s32 val_a, s32 val_b) {
    s32 clut_raw = Core_UpdateHelper_032(taskqc_unpack_ptr((u32)val_a));
    TaskQueueTim2ClutHeader *clut;

    if (clut_raw == 0) {
        return -1;
    }

    clut = taskqc_unpack_ptr((u32)clut_raw);
    clut->bitblt_clut = (clut->bitblt_clut & 0xFFFFC000FFFFFFFFULL)
        | (((u64)(val_b & 0x3FFF)) << 32);
    return 0;
}

s32 Core_GetOrSetField_027(s32 val_a) {
    return val_a + 0x10;
}

s32 Core_UpdateHelper_032(void *obj_a) {
    TaskQueueTim2Image *tim2 = obj_a;
    u32 info = tim2->info_word;
    u32 width;
    u32 height;
    u8 *base = obj_a;

    if (((info >> 6) & 1U) == 0U) {
        return 0;
    }

    width = (info >> 7) & 0xFFFU;
    height = (info >> 19) & 0xFFFU;
    return (s32)taskqc_pack_ptr(base + ((width * height) << 2) + 0x70U);
}

s32 Core_GetOrSetField_028(void *obj_a) {
    const TaskQueueTim2Image *tim2 = obj_a;

    return (s32)((tim2->bitblt_tex0 >> 32) & 0x3FFFU);
}

s32 Core_ProcessStep_079(s32 val_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e, s32 val_f, s32 val_g, s32 val_h) {
    TaskQueueDmaTag *tag = taskqc_unpack_ptr((u32)val_a);
    TaskQueueDispKickPacket pkt;

    (void)val_b;
    (void)val_c;
    (void)val_d;
    (void)val_e;
    (void)val_f;
    (void)val_g;
    (void)val_h;

    tag->tag_flags = (u8)((tag->tag_flags & (u8)(~TASKQC_DMA_ID_MASK)) | TASKQC_DMA_ID_END);
    FlushCache(0);

    memset(&pkt, 0, sizeof(pkt));
    pkt.flags_00 = 0x05U;
    pkt.reserved_20 = 0U;
    pkt.dma_addr = (u32)val_a & 0x0FFFFFFFU;

    /* game_protos.h declares Core_GetOrSetField_017(void); binary passes (2, &pkt, 0). */
    return Core_GetOrSetField_017();
}

s32 Core_GsDisplaySetup_004(void *obj_a) {
    TaskQueueAlphaPacket *pkt = obj_a;

    taskqc_set_dma_tag_fields(&pkt->dma_tag, 5, TASKQC_DMA_ID_CNT, 0U);
    pkt->gif_tag_lo = 0x1000000000008004ULL;
    pkt->gif_tag_hi = 0x000000000000000EULL;
    SCE__sceGsSetDefAlphaEnv2(pkt->alpha_env_words, 0);
    pkt->alpha_env_words[4] = (pkt->alpha_env_words[4] & 0xFFFFFF00FFFF7F00ULL)
        | 0x0000008000008080ULL;
    return 0;
}

s32 Core_ProcessStep_080(void *obj_a, void *obj_b) {
    TaskQueueDmaTag *tags = obj_a;
    const u16 *src_qwc = obj_b;
    const u8 *src_bytes = obj_b;

    taskqc_set_dma_tag_fields(
        &tags[0], *src_qwc, TASKQC_DMA_ID_REF, taskqc_pack_ptr(src_bytes + 0x10));
    taskqc_set_dma_tag_fields(&tags[1], 0, TASKQC_DMA_ID_CNT, 0U);
    return 0;
}

void Core_ProcessStep_081(void *obj_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e, s32 val_f) {
    TaskQueueTestPacket *pkt = obj_a;

    (void)val_b;
    (void)val_c;
    (void)val_d;
    (void)val_e;
    (void)val_f;

    taskqc_set_dma_tag_fields(&pkt->dma_tag, 2, TASKQC_DMA_ID_CNT, 0U);
    pkt->gif_tag_lo = 0x1000000000008001ULL;
    pkt->gif_tag_hi = 0x000000000000000EULL;
    pkt->reg_val = (g_MovieGpState_038 == 0U) ? 0xA0ULL : 0x8CULL;
    pkt->reg_addr = 0x4FULL;
}

s32 Core_ProcessStep_082(void *obj_a, s32 val_b, s32 val_c, s32 val_d) {
    TaskQueueTestPacket *pkt = obj_a;

    (void)val_b;
    (void)val_c;
    (void)val_d;

    taskqc_set_dma_tag_fields(&pkt->dma_tag, 2, TASKQC_DMA_ID_CNT, 0U);
    pkt->gif_tag_lo = 0x1000000000008001ULL;
    pkt->gif_tag_hi = 0x000000000000000EULL;
    pkt->reg_val = 0x000000000005C00DULL;
    pkt->reg_addr = 0x47ULL;
    return 0;
}
