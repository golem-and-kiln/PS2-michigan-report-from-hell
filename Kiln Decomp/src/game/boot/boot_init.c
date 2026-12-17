/* Memory card async operations, icon formatting, and boot heap/scratchpad allocators. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "sdk/ee_sdk.h"
#include "game_protos.h"
#include "boot/boot_init.h"

static void *boot_unpack_handle(u32 addr) {
    BootAddrConv conv = { 0 };
    conv.as_u32 = addr;
    return conv.as_ptr;
}

static BootHeapBlock *boot_addr_to_block(u32 addr) {
    BootAddrConv conv = { 0 };
    conv.as_u32 = addr;
    return conv.as_block;
}

static BootPoolNode *boot_addr_to_node(u32 addr) {
    BootAddrConv conv = { 0 };
    conv.as_u32 = addr;
    return conv.as_node;
}

static u32 boot_pack_handle(void *ptr) {
    BootAddrConv conv = { 0 };
    conv.as_ptr = ptr;
    return conv.as_u32;
}

static void boot_mc_handle_error_code(s32 cmd_res) {
    g_CoreState_032 = 0;
    g_BootState_010 = 0;

    switch (cmd_res) {
    case BOOT_MC_RES_ERR_FORMAT_FAIL:
        g_BootState_009 = 9;
        g_BootState_004 = 0;
        g_BootState_005 = 0;
        g_BootBuffer_007 |= (s32)BOOT_MC_STATUS_BUSY_BIT;
        break;

    case BOOT_MC_RES_ERR_NOT_FOUND:
        g_BootState_009 = 7;
        g_BootState_004 = 0;
        g_BootState_005 = 0;
        g_BootBuffer_007 |= (s32)BOOT_MC_STATUS_BUSY_BIT;
        break;

    case BOOT_MC_RES_ERR_BAD_PARAM:
        g_BootState_004 = 0;
        g_BootState_005 = 0;
        g_BootBuffer_007 |= (s32)BOOT_MC_STATUS_BUSY_BIT;
        break;

    case BOOT_MC_RES_ERR_DENIED:
        g_BootState_004 = 0;
        g_BootState_005 = 0;
        switch (g_BootState_008) {
        case BOOT_MC_FUNC_RENAME:
            g_BootBuffer_007 |= (s32)BOOT_MC_STATUS_BUSY_BIT;
            break;
        case BOOT_MC_FUNC_FORMAT:
            g_BootState_009 = 9;
            g_BootBuffer_007 |= (s32)BOOT_MC_STATUS_BUSY_BIT;
            break;
        case BOOT_MC_FUNC_CLOSE:
            g_BootState_009 = 10;
            g_BootBuffer_007 |= (s32)BOOT_MC_STATUS_BUSY_BIT;
            break;
        case BOOT_MC_FUNC_OPEN:
            g_BootState_009 = 7;
            g_BootBuffer_007 |= (s32)BOOT_MC_STATUS_BUSY_BIT;
            break;
        default:
            break;
        }
        break;

    case BOOT_MC_RES_ERR_NO_CARD:
        switch (g_BootState_008) {
        case BOOT_MC_FUNC_DELETE:
            g_BootBuffer_007 &= ~(s32)BOOT_MC_STATUS_LOCK_BIT;
            g_BootState_004 = 0;
            g_BootState_005 = 0;
            break;
        case BOOT_MC_FUNC_MKDIR:
            g_BootState_004 = 0;
            g_BootState_005 = 0;
            g_BootBuffer_007 |= (s32)BOOT_MC_STATUS_BUSY_BIT;
            break;
        case BOOT_MC_FUNC_FORMAT:
            g_BootState_009 = 9;
            g_BootState_004 = 0;
            g_BootState_005 = 0;
            g_BootBuffer_007 |= (s32)BOOT_MC_STATUS_BUSY_BIT;
            break;
        case BOOT_MC_FUNC_CLOSE:
            g_BootState_009 = 10;
            g_BootState_004 = 0;
            g_BootState_005 = 0;
            g_BootBuffer_007 |= (s32)BOOT_MC_STATUS_BUSY_BIT;
            break;
        case BOOT_MC_FUNC_READ:
            g_BootState_009 = 8;
            g_BootState_004 = 0;
            g_BootState_005 = 0;
            g_BootBuffer_007 |= (s32)BOOT_MC_STATUS_BUSY_BIT;
            break;
        case BOOT_MC_FUNC_GET_DIR:
            g_BootState_009 = 6;
            break;
        case BOOT_MC_FUNC_OPEN:
            g_BootState_009 = 7;
            break;
        case BOOT_MC_FUNC_CHDIR:
            g_BootState_009 = 5;
            break;
        default:
            break;
        }
        break;

    case BOOT_MC_RES_ERR_FULL:
        switch (g_BootState_008) {
        case BOOT_MC_FUNC_CLOSE:
            g_BootState_009 = 10;
            break;
        case BOOT_MC_FUNC_FORMAT:
            g_BootState_009 = 9;
            g_BootBuffer_007 |= (s32)BOOT_MC_STATUS_WARN_BIT;
            break;
        case BOOT_MC_FUNC_CHDIR:
            g_BootState_009 = 5;
            g_BootBuffer_007 |= (s32)BOOT_MC_STATUS_WARN_BIT;
            break;
        case BOOT_MC_FUNC_OPEN:
            g_BootState_009 = 7;
            g_BootBuffer_007 |= (s32)BOOT_MC_STATUS_WARN_BIT;
            break;
        default:
            break;
        }
        break;

    case BOOT_MC_RES_ERR_UNFORMATTED:
        g_BootState_004 = 0;
        g_BootState_005 = 1;
        g_BootBuffer_007 = (g_BootBuffer_007 & ~(s32)BOOT_MC_STATUS_LOCK_BIT) | (s32)BOOT_MC_STATUS_UNFMT_BIT;
        break;

    case BOOT_MC_RES_ERR_CHANGED:
        g_BootState_004 = 0;
        g_BootState_005 = 1;
        g_BootBuffer_007 &= ~(s32)(BOOT_MC_STATUS_LOCK_BIT | BOOT_MC_STATUS_UNFMT_BIT);
        break;

    default:
        g_BootState_004 = 0;
        g_BootState_005 = 1;
        g_BootBuffer_007 |= (s32)BOOT_MC_STATUS_LOCK_BIT;
        break;
    }
}

static void boot_mc_handle_done(s32 sync_result, BootMcIconFiles *icon_files) {
    if (g_BootState_008 == BOOT_MC_FUNC_CHK_FORMAT) {
        if (sync_result != 0) {
            g_BootState_004 = 0;
            g_BootState_005 = 0;
            g_BootBuffer_007 |= (s32)(BOOT_MC_STATUS_UNFMT_BIT | BOOT_MC_STATUS_BUSY_BIT);
            g_BootState_009 = 3;
        } else {
            g_BootBuffer_007 &= ~(s32)BOOT_MC_STATUS_UNFMT_BIT;
            SCE__sceMcGetInfo(g_CoreBuffer_035, g_CoreBuffer_036, &g_BootState_006, &g_BootState_007, 0);
            g_BootState_009 = 3;
        }
        return;
    }

    if (sync_result < 0) {
        boot_mc_handle_error_code(sync_result);
        return;
    }

    switch (g_BootState_008) {
    case BOOT_MC_FUNC_GET_INFO:
        g_BootState_008 = (u32)-1;
        g_BootState_009 = (u32)-1;
        g_BootBuffer_007 &= ~(s32)BOOT_MC_STATUS_LOCK_BIT;
        break;
    case BOOT_MC_FUNC_OPEN:
        g_CoreState_036 = (u32)-1;
        g_BootState_009 = 7;
        break;
    case BOOT_MC_FUNC_CLOSE:
        g_CoreState_035 = (u32)-1;
        g_BootState_009 = 10;
        break;
    case BOOT_MC_FUNC_FORMAT:
        g_CoreState_035 = (u32)-1;
        g_BootState_009 = 9;
        break;
    case BOOT_MC_FUNC_DELETE:
        g_BootState_004 = (sync_result != 0) ? 1 : 0;
        g_BootState_005 = 0;
        break;
    case BOOT_MC_FUNC_READ:
        g_BootState_009 = 8;
        break;
    case BOOT_MC_FUNC_CHDIR:
        g_BootState_009 = 5;
        break;
    case BOOT_MC_FUNC_GET_DIR:
        g_BootState_009 = 6;
        break;
    default:
        break;
    }
    (void)icon_files;
}

static void boot_mc_handle_idle(BootMcIconFiles *icon_files) {
    switch (g_CoreState_032) {
    case BOOT_MC_CMD_NONE:
        if (g_CoreState_033 != 0) {
            g_CoreState_032 = g_CoreState_033;
            g_BootState_010 = 1;
        } else if (g_BootState_004 != 0 || (g_BootBuffer_007 & (s32)BOOT_MC_STATUS_LOCK_BIT) != 0) {
            SCE__sceMcGetInfo(
                g_CoreBuffer_035,
                g_CoreBuffer_036,
                &g_BootState_006,
                &g_BootState_007,
                &g_CoreState_031);
            g_BootState_010 = 0;
        } else {
            SCE__sceMcGetDir(
                g_CoreBuffer_035,
                g_CoreBuffer_036,
                g_SaveBuffer_003,
                0,
                1,
                icon_files->dir_entries);
            g_BootState_005 = 1;
            g_BootState_010 = 0;
        }
        break;

    case BOOT_MC_CMD_FORMAT:
        SCE__sceMcFormat(g_CoreBuffer_035, g_CoreBuffer_036);
        g_CoreState_033 = 0;
        g_CoreState_032 = 0;
        break;

    case BOOT_MC_CMD_DELETE:
        SCE__sceMcDelete(g_CoreBuffer_035, g_CoreBuffer_036, g_CoreBuffer_037);
        g_CoreState_033 = 0;
        g_CoreState_032 = 0;
        break;

    case BOOT_MC_CMD_MKDIR:
        sceMcMkdir(g_CoreBuffer_035, g_CoreBuffer_036, g_SaveBuffer_001);
        g_CoreState_033 = 0;
        g_CoreState_032 = 0;
        break;

    case BOOT_MC_CMD_CHDIR:
        SCE__sceMcChdir(g_CoreBuffer_035, g_CoreBuffer_036, g_SaveBuffer_001, 0);
        g_CoreState_033 = 0;
        g_CoreState_032 = 0;
        break;

    case BOOT_MC_CMD_OPEN:
        SCE__sceMcOpen(g_CoreBuffer_035, g_CoreBuffer_036, g_CoreBuffer_037, g_CoreState_037);
        g_CoreState_033 = 0;
        g_CoreState_032 = 0;
        break;

    case BOOT_MC_CMD_CLOSE:
        SCE__sceMcClose(g_CoreState_036);
        g_CoreState_033 = 0;
        g_CoreState_032 = 0;
        break;

    case BOOT_MC_CMD_WRITE:
        SCE__sceMcWrite(g_CoreState_036, g_CoreState_028, g_CoreState_034);
        g_CoreState_033 = 0;
        g_CoreState_032 = 0;
        break;

    case BOOT_MC_CMD_READ:
        SCE__sceMcRead(g_CoreState_036, g_CoreState_028, g_CoreState_034);
        g_CoreState_033 = 0;
        g_CoreState_032 = 0;
        break;

    case BOOT_MC_CMD_GET_DIR:
        SCE__sceMcGetDir(
            g_CoreBuffer_035,
            g_CoreBuffer_036,
            g_SaveBuffer_003,
            0,
            1,
            icon_files->dir_entries);
        g_CoreState_033 = 0;
        g_CoreState_032 = 0;
        break;

    case BOOT_MC_CMD_GET_INFO:
        SCE__sceMcGetInfo(g_CoreBuffer_035, g_CoreBuffer_036, &g_BootState_006, &g_BootState_007, 0);
        g_CoreState_033 = 0;
        g_CoreState_032 = 0;
        break;

    default:
        break;
    }
}

s32 Boot_UpdateHelper_001(void) {
    s32 state;

    WaitSema(g_BootBuffer_001);
    state = (s32)g_BootState_010;
    SignalSema(g_BootBuffer_001);
    return state;
}

s32 Boot_UpdateHelper_002(void) {
    s32 status_flags;

    WaitSema(g_BootBuffer_001);
    status_flags = g_BootBuffer_007;
    SignalSema(g_BootBuffer_001);
    return status_flags;
}

s32 Boot_UpdateHelper_003(s32 val_a) {
    WaitSema(g_BootBuffer_001);
    g_CoreState_033 = (u32)val_a;
    g_BootState_010 = 1;
    return SignalSema(g_BootBuffer_001);
}

s32 Boot_UpdateHelper_004(void) {
    s32 flag;

    WaitSema(g_BootBuffer_001);
    flag = (s32)g_BootState_005;
    SignalSema(g_BootBuffer_001);
    return flag;
}

s32 Boot_UpdateHelper_005(void) {
    s32 ready;

    WaitSema(g_BootBuffer_001);
    ready = (s32)g_BootState_004;
    if (g_BootState_003 != BOOT_MC_READY_MAGIC) {
        ready = 0;
    }
    SignalSema(g_BootBuffer_001);
    return ready;
}

s32 Boot_UpdateHelper_006(void) {
    s32 mc_type;

    WaitSema(g_BootBuffer_001);
    mc_type = (s32)g_BootState_006;
    SignalSema(g_BootBuffer_001);
    return mc_type;
}

s32 Boot_UpdateHelper_007(void) {
    s32 mc_free;

    WaitSema(g_BootBuffer_001);
    mc_free = (s32)g_BootState_007;
    SignalSema(g_BootBuffer_001);
    return mc_free;
}

s32 Boot_ProcessStep_001(s32 val_a, s32 val_b, s32 val_c) {
    BootAddrConv conv = { 0 };

    WaitSema(g_BootBuffer_001);
    g_CoreState_030 = val_c;
    conv.as_s32 = val_a;
    g_CoreState_027 = Archive_GetEntryOffset(conv.as_archive, val_b);
    return SignalSema(g_BootBuffer_001);
}

s32 Boot_UpdateHelper_008(void) {
    WaitSema(g_BootBuffer_001);
    g_BootState_004 = 0;
    g_BootState_005 = 0;
    g_BootState_008 = (u32)-1;
    g_BootState_009 = (u32)-1;
    g_BootBuffer_007 &= ~(s32)BOOT_MC_STATUS_LOCK_BIT;
    return SignalSema(g_BootBuffer_001);
}

s32 Boot_UpdateHelper_009(void) {
    WaitSema(g_BootBuffer_001);
    g_BootState_004 = 0;
    g_BootState_005 = 0;
    g_BootState_008 = (u32)-1;
    g_BootState_009 = (u32)-1;
    g_BootBuffer_007 &= ~(s32)BOOT_MC_STATUS_LOCK_BIT;
    return SignalSema(g_BootBuffer_001);
}

s32 Boot_UpdateHelper_010(void) {
    s32 result_code;

    WaitSema(g_BootBuffer_001);
    result_code = (s32)g_BootState_009;
    SignalSema(g_BootBuffer_001);
    return result_code;
}

s32 Boot_MemCardOp_001(s32 val_a) {
    BootSemaParam sema_param;
    void *raw_icon_files = g_BootBuffer_006;
    BootMcIconFiles *icon_files = raw_icon_files;
    void *task_obj = boot_unpack_handle((u32)val_a);
    s32 sync_result = 0;
    s32 sync_status;

    sema_param.current_count = 0;
    sema_param.max_count = 1;
    sema_param.init_count = 1;
    sema_param.num_wait_threads = 0;
    sema_param.attr = 0;
    sema_param.option = 0;

    g_BootBuffer_001 = CreateSema(&sema_param);
    WaitSema(g_BootBuffer_001);
    SCE__sceMcInit();
    SCE__sceMcGetInfo(g_CoreBuffer_035, g_CoreBuffer_036, &g_BootState_006, &g_BootState_007, 0);
    SCE__sceMcSync(0, &g_BootState_008, &sync_result);
    SignalSema(g_BootBuffer_001);
    FlushCache(0);
    Core_ProcessStep_088(task_obj, 0, 0, 0);

    while (g_CoreState_029 == 0) {
        WaitSema(g_BootBuffer_001);
        sync_status = SCE__sceMcSync(1, &g_BootState_008, &sync_result);
        if (sync_status == BOOT_MC_SYNC_BUSY) {
            g_BootState_010 = 1;
        } else if (sync_status == BOOT_MC_SYNC_DONE) {
            boot_mc_handle_done(sync_result, icon_files);
        } else if (sync_status == BOOT_MC_SYNC_IDLE) {
            boot_mc_handle_idle(icon_files);
        }
        SignalSema(g_BootBuffer_001);
        FlushCache(0);
        Core_ProcessStep_088(task_obj, 0, 0, 0);
    }

    DeleteSema(g_BootBuffer_001);
    FlushCache(0);
    Core_ProcessStep_088(task_obj, 0, 0, 0);
    return Core_ProcessStep_087(task_obj);
}

s32 Boot_ProcessStep_002(s32 val_a, s32 val_b, s32 val_c, s32 val_d) {
    void *raw_header = g_CoreBuffer_034;
    char *header_str = raw_header;

    strcpy(header_str, "PS2D");
    g_BootState_002 = 0x60U;
    memcpy(g_BootBuffer_002, boot_unpack_handle((u32)val_a), 0x40);
    memcpy(g_BootBuffer_003, boot_unpack_handle((u32)val_b), 0x30);
    memcpy(g_BootBuffer_004, boot_unpack_handle((u32)val_c), 0x30);
    memcpy(g_BootBuffer_005, boot_unpack_handle((u32)val_d), 0x10);
    return 0;
}

s32 Boot_ProcessStep_003(s32 val_a, s32 val_b) {
    void *raw_files = g_BootBuffer_006;
    BootMcIconFiles *icon_files = raw_files;

    memset(icon_files->title_name, 0, 0x44);
    strcpy(icon_files->title_name, boot_unpack_handle((u32)val_a));
    g_BootState_001 = (u16)val_b;
    return 0;
}

s32 Boot_ProcessStep_004(s32 val_a, s32 val_b) {
    void *raw_files = g_BootBuffer_006;
    BootMcIconFiles *icon_files = raw_files;
    void *src_name = boot_unpack_handle((u32)val_a);
    s32 slot_char = (s8)val_b;

    switch (slot_char) {
    case BOOT_MC_ICON_VIEW:
        strcpy(icon_files->fname_view, src_name);
        break;
    case BOOT_MC_ICON_COPY:
        strcpy(icon_files->fname_copy, src_name);
        break;
    case BOOT_MC_ICON_DEL:
        strcpy(icon_files->fname_del, src_name);
        break;
    case BOOT_MC_ICON_ALL:
        strcpy(icon_files->fname_view, src_name);
        strcpy(icon_files->fname_copy, src_name);
        strcpy(icon_files->fname_del, src_name);
        break;
    default:
        break;
    }
    return 0;
}

s32 Boot_ProcessStep_005(void *obj_a, s32 val_b) {
    u8 *cursor = obj_a;
    u64 payload_len = (u64)((s64)val_b - 8);
    u64 hash = 0;
    u64 i;

    for (i = 0; i < payload_len; i++) {
        u64 bit = (((u32)cursor[i] << 1) & 0x51U) != 0 ? 1ULL : 0ULL;
        u64 next_hash = (hash << 1) + bit;
        if ((hash & BOOT_CHECKSUM_MSB) != 0) {
            next_hash ^= BOOT_CHECKSUM_POLY;
        }
        hash = next_hash;
    }
    memcpy(cursor + payload_len, &hash, sizeof(hash));
    return 0;
}

s32 Boot_ProcessStep_006(void *obj_a, s32 val_b) {
    u8 *cursor = obj_a;
    u64 payload_len = (u64)((s64)val_b - 8);
    u64 hash = 0;
    u64 stored = 0;
    u64 i;

    for (i = 0; i < payload_len; i++) {
        u64 bit = (((u32)cursor[i] << 1) & 0x51U) != 0 ? 1ULL : 0ULL;
        u64 next_hash = (hash << 1) + bit;
        if ((hash & BOOT_CHECKSUM_MSB) != 0) {
            next_hash ^= BOOT_CHECKSUM_POLY;
        }
        hash = next_hash;
    }
    memcpy(&stored, cursor + payload_len, sizeof(stored));
    return (stored == hash) ? 1 : 0;
}

s32 Boot_UpdateHelper_011(s32 val_a, s32 val_b) {
    u32 blocks_a = ((u32)val_a + 0x3FFU) >> 10;
    u32 blocks_b = ((u32)val_b + 0x3FFU) >> 10;
    return (s32)(5U + blocks_a + blocks_b);
}

s32 Boot_ThreadSemaManage_001(void) {
    BootSemaParam sema_param;
    BootHeapBlock *head_blk = boot_addr_to_block(BOOT_HEAP_START_ADDR);
    BootHeapBlock *end_blk = boot_addr_to_block(BOOT_HEAP_END_ADDR);
    u32 sentinel_addr = boot_pack_handle(&g_BootState_011);

    head_blk->prev_phys_and_used = BOOT_HEAP_USED_BIT | (sentinel_addr & BOOT_HEAP_ADDR_MASK);
    head_blk->next_phys = BOOT_HEAP_END_ADDR;
    head_blk->next_free = sentinel_addr;
    head_blk->prev_free = sentinel_addr;

    end_blk->prev_phys_and_used = BOOT_HEAP_USED_BIT | (BOOT_HEAP_START_ADDR & BOOT_HEAP_ADDR_MASK);
    end_blk->next_phys = 0;
    end_blk->next_free = 0;
    end_blk->prev_free = BOOT_HEAP_START_ADDR;

    /* Clear used bit on the initial free block */
    head_blk->prev_phys_and_used &= ~BOOT_HEAP_USED_BIT;

    g_BootState_011 = BOOT_HEAP_END_ADDR;
    g_BootState_015 = BOOT_HEAP_BASE_ADDR;
    g_BootState_016 = BOOT_HEAP_LIMIT_SIZE;
    g_BootState_012 = BOOT_HEAP_START_ADDR;
    g_BootState_013 = BOOT_HEAP_START_ADDR;
    g_BootState_014 = (s32)BOOT_HEAP_START_ADDR;

    sema_param.current_count = 0;
    sema_param.max_count = 1;
    sema_param.init_count = 1;
    sema_param.num_wait_threads = 0;
    sema_param.attr = 0;
    sema_param.option = 0;

    g_BootState_017 = (u32)CreateSema(&sema_param);
    return Boot_ThreadSemaManage_002();
}

s32 Boot_UpdateHelper_012(void) {
    Boot_GetOrSetField_001();
    return DeleteSema(g_BootState_017);
}

s32 Boot_ProcessStep_007(s32 val_a) {
    u32 req_size = ((u32)val_a + 0x3FU) & ~0x3FU;
    u32 sentinel_addr = boot_pack_handle(&g_BootState_011);
    u32 blk_addr;

    if (req_size < BOOT_HEAP_HDR_SIZE) {
        req_size = BOOT_HEAP_HDR_SIZE;
    }

    WaitSema(g_BootState_017);
    blk_addr = (u32)g_BootState_014;
    while (blk_addr != sentinel_addr) {
        BootHeapBlock *blk = boot_addr_to_block(blk_addr);
        u32 avail = blk->next_phys - blk_addr;

        if (avail >= req_size + BOOT_HEAP_HDR_SIZE) {
            if (avail < req_size + BOOT_HEAP_SPLIT_MIN_SIZE) {
                BootHeapBlock *next_free = boot_addr_to_block(blk->next_free);
                BootHeapBlock *prev_free = boot_addr_to_block(blk->prev_free);

                next_free->prev_free = blk->prev_free;
                prev_free->next_free = blk->next_free;
            } else {
                u32 split_addr = blk_addr + req_size + BOOT_HEAP_HDR_SIZE;
                BootHeapBlock *split_blk = boot_addr_to_block(split_addr);
                BootHeapBlock *phys_next = boot_addr_to_block(blk->next_phys);
                BootHeapBlock *next_free = boot_addr_to_block(blk->next_free);
                BootHeapBlock *prev_free = boot_addr_to_block(blk->prev_free);

                split_blk->prev_phys_and_used = blk_addr & BOOT_HEAP_ADDR_MASK;
                split_blk->next_phys = blk->next_phys;
                split_blk->next_free = blk->next_free;
                split_blk->prev_free = blk->prev_free;

                phys_next->prev_phys_and_used =
                    (phys_next->prev_phys_and_used & BOOT_HEAP_USED_BIT) | (split_addr & BOOT_HEAP_ADDR_MASK);
                blk->next_phys = split_addr;
                next_free->prev_free = split_addr;
                prev_free->next_free = split_addr;
            }

            blk->prev_phys_and_used |= BOOT_HEAP_USED_BIT;
            FlushCache(0);
            SignalSema(g_BootState_017);
            return (s32)(blk_addr + BOOT_HEAP_HDR_SIZE);
        }
        blk_addr = blk->prev_free;
    }

    SignalSema(g_BootState_017);
    return 0;
}

s32 Boot_ProcessStep_008(s32 val_a) {
    u32 req_size = ((u32)val_a + 0x3FU) & ~0x3FU;
    u32 sentinel_addr = boot_pack_handle(&g_BootState_011);
    u32 blk_addr;

    if (req_size < BOOT_HEAP_HDR_SIZE) {
        req_size = BOOT_HEAP_HDR_SIZE;
    }

    WaitSema(g_BootState_017);
    blk_addr = g_BootState_013;
    while (blk_addr != sentinel_addr) {
        BootHeapBlock *blk = boot_addr_to_block(blk_addr);
        u32 avail = blk->next_phys - blk_addr;

        if (avail >= req_size + BOOT_HEAP_HDR_SIZE) {
            u32 alloc_addr;
            BootHeapBlock *alloc_blk;

            if (avail < req_size + BOOT_HEAP_SPLIT_MIN_SIZE) {
                BootHeapBlock *next_free = boot_addr_to_block(blk->next_free);
                BootHeapBlock *prev_free = boot_addr_to_block(blk->prev_free);

                next_free->prev_free = blk->prev_free;
                prev_free->next_free = blk->next_free;
                alloc_addr = blk_addr;
                alloc_blk = blk;
            } else {
                BootHeapBlock *phys_next = boot_addr_to_block(blk->next_phys);

                alloc_addr = blk->next_phys - req_size - BOOT_HEAP_HDR_SIZE;
                alloc_blk = boot_addr_to_block(alloc_addr);
                alloc_blk->prev_phys_and_used =
                    (alloc_blk->prev_phys_and_used & BOOT_HEAP_USED_BIT) | (blk_addr & BOOT_HEAP_ADDR_MASK);
                alloc_blk->next_phys = blk->next_phys;
                phys_next->prev_phys_and_used =
                    (phys_next->prev_phys_and_used & BOOT_HEAP_USED_BIT) | (alloc_addr & BOOT_HEAP_ADDR_MASK);
                blk->next_phys = alloc_addr;
            }

            alloc_blk->prev_phys_and_used |= BOOT_HEAP_USED_BIT;
            FlushCache(0);
            SignalSema(g_BootState_017);
            return (s32)(alloc_addr + BOOT_HEAP_HDR_SIZE);
        }
        blk_addr = blk->next_free;
    }

    SignalSema(g_BootState_017);
    return 0;
}

s32 Boot_ProcessStep_009(s32 val_a) {
    u32 blk_addr = (u32)val_a - BOOT_HEAP_HDR_SIZE;
    BootHeapBlock *blk = boot_addr_to_block(blk_addr);
    u32 sentinel_addr = boot_pack_handle(&g_BootState_011);
    u32 prev_addr;
    BootHeapBlock *prev_blk;
    BootHeapBlock *next_blk;

    WaitSema(g_BootState_017);
    blk->prev_phys_and_used &= ~BOOT_HEAP_USED_BIT;
    prev_addr = blk->prev_phys_and_used & BOOT_HEAP_ADDR_MASK;
    prev_blk = boot_addr_to_block(prev_addr);
    next_blk = boot_addr_to_block(blk->next_phys);

    if ((prev_blk->prev_phys_and_used & BOOT_HEAP_USED_BIT) == 0) {
        prev_blk->next_phys = blk->next_phys;
        next_blk->prev_phys_and_used =
            (next_blk->prev_phys_and_used & BOOT_HEAP_USED_BIT) | (prev_addr & BOOT_HEAP_ADDR_MASK);
        if ((next_blk->prev_phys_and_used & BOOT_HEAP_USED_BIT) == 0) {
            BootHeapBlock *next_next = boot_addr_to_block(next_blk->next_phys);
            BootHeapBlock *nf = boot_addr_to_block(next_blk->next_free);
            BootHeapBlock *pf = boot_addr_to_block(next_blk->prev_free);

            prev_blk->next_phys = next_blk->next_phys;
            next_next->prev_phys_and_used =
                (next_next->prev_phys_and_used & BOOT_HEAP_USED_BIT) | (prev_addr & BOOT_HEAP_ADDR_MASK);
            nf->prev_free = next_blk->prev_free;
            pf->next_free = next_blk->next_free;
        }
    } else if ((next_blk->prev_phys_and_used & BOOT_HEAP_USED_BIT) == 0) {
        BootHeapBlock *next_next = boot_addr_to_block(next_blk->next_phys);
        BootHeapBlock *nf = boot_addr_to_block(next_blk->next_free);
        BootHeapBlock *pf = boot_addr_to_block(next_blk->prev_free);

        blk->next_phys = next_blk->next_phys;
        next_next->prev_phys_and_used =
            (next_next->prev_phys_and_used & BOOT_HEAP_USED_BIT) | (blk_addr & BOOT_HEAP_ADDR_MASK);
        blk->next_free = next_blk->next_free;
        blk->prev_free = next_blk->prev_free;
        nf->prev_free = blk_addr;
        pf->next_free = blk_addr;
        blk->prev_phys_and_used &= ~BOOT_HEAP_USED_BIT;
    } else {
        u32 cursor_addr = prev_addr;
        BootHeapBlock *cursor = prev_blk;

        if (blk_addr == g_BootState_012) {
            blk->next_free = sentinel_addr;
            blk->prev_free = (u32)g_BootState_014;
            boot_addr_to_block((u32)g_BootState_014)->next_free = blk_addr;
            g_BootState_014 = (s32)blk_addr;
        } else {
            while (cursor_addr != g_BootState_012 && (cursor->prev_phys_and_used & BOOT_HEAP_USED_BIT) != 0) {
                cursor_addr = cursor->prev_phys_and_used & BOOT_HEAP_ADDR_MASK;
                cursor = boot_addr_to_block(cursor_addr);
            }
            if (cursor_addr == g_BootState_012 && (cursor->prev_phys_and_used & BOOT_HEAP_USED_BIT) != 0) {
                blk->next_free = sentinel_addr;
                blk->prev_free = (u32)g_BootState_014;
                boot_addr_to_block((u32)g_BootState_014)->next_free = blk_addr;
                g_BootState_014 = (s32)blk_addr;
            } else {
                blk->next_free = cursor_addr;
                blk->prev_free = cursor->prev_free;
                boot_addr_to_block(cursor->prev_free)->next_free = blk_addr;
                cursor->prev_free = blk_addr;
            }
        }
    }

    FlushCache(0);
    return SignalSema(g_BootState_017);
}

s32 Boot_ProcessStep_010(void) {
    u32 sentinel_addr = boot_pack_handle(&g_BootState_011);
    u32 total_free = 0;
    u32 blk_addr;

    WaitSema(g_BootState_017);
    blk_addr = (u32)g_BootState_014;
    while (blk_addr != sentinel_addr) {
        BootHeapBlock *blk = boot_addr_to_block(blk_addr);
        total_free += blk->next_phys - blk_addr;
        blk_addr = blk->prev_free;
    }
    SignalSema(g_BootState_017);
    return (s32)total_free;
}

s32 Boot_ThreadSemaManage_002(void) {
    BootSemaParam sema_param;
    void *raw_pool = &g_BootState_020;
    BootPoolNode *nodes = raw_pool;
    u32 head_addr = boot_pack_handle(&nodes[0]);
    s32 i;

    g_BootState_019 = head_addr;
    g_BootState_018 = head_addr;

    nodes[0].prev_phys = 0;
    nodes[0].next_phys = 0;
    nodes[0].next_free = 0;
    nodes[0].prev_free = 0;
    nodes[0].block_addr = BOOT_SPR_BASE_ADDR;
    nodes[0].flags_and_size = BOOT_POOL_ACTIVE_BIT | BOOT_SPR_TOTAL_SIZE;

    for (i = 1; i < BOOT_POOL_NODE_COUNT; i++) {
        nodes[i].prev_phys = 0;
        nodes[i].next_phys = 0;
        nodes[i].next_free = 0;
        nodes[i].prev_free = 0;
        nodes[i].block_addr = 0;
        nodes[i].flags_and_size = 0;
    }

    sema_param.current_count = 0;
    sema_param.max_count = 1;
    sema_param.init_count = 1;
    sema_param.num_wait_threads = 0;
    sema_param.attr = 0;
    sema_param.option = 0;

    g_BootState_017 = (u32)CreateSema(&sema_param);
    return 0;
}

s32 Boot_GetOrSetField_001(void) {
    return DeleteSema(g_BootState_017);
}

s32 Boot_ProcessStep_011(s32 val_a) {
    u32 req_size = ((u32)val_a + 0x3FU) & ~0x3FU;
    u32 node_addr;

    if (req_size < BOOT_HEAP_HDR_SIZE) {
        req_size = BOOT_HEAP_HDR_SIZE;
    }

    WaitSema(g_BootState_017);
    node_addr = g_BootState_019;
    while (node_addr != 0) {
        BootPoolNode *node = boot_addr_to_node(node_addr);
        u32 avail = node->flags_and_size & BOOT_POOL_SIZE_MASK;

        if (avail >= req_size) {
            node->flags_and_size = (node->flags_and_size & BOOT_POOL_SIZE_MASK) | BOOT_POOL_ACTIVE_BIT | BOOT_POOL_BUSY_BIT;
            if (avail > req_size) {
                u32 split_addr = (u32)Input_UpdateHelper_003();
                if (split_addr != 0) {
                    BootPoolNode *split = boot_addr_to_node(split_addr);

                    split->flags_and_size =
                        BOOT_POOL_ACTIVE_BIT | ((avail - req_size) & BOOT_POOL_SIZE_MASK);
                    split->block_addr = node->block_addr + req_size;
                    split->prev_phys = node_addr;
                    split->next_phys = node->next_phys;
                    if (node->next_phys != 0) {
                        boot_addr_to_node(node->next_phys)->prev_phys = split_addr;
                    }
                    split->next_free = node->next_free;
                    split->prev_free = node->prev_free;
                    node->flags_and_size = (node->flags_and_size & BOOT_POOL_FLAGS_MASK) | req_size;
                    node->next_phys = split_addr;

                    if (node_addr == g_BootState_019) {
                        g_BootState_019 = split_addr;
                    }
                    if (node_addr == g_BootState_018) {
                        g_BootState_018 = split_addr;
                    }
                    node->next_free = 0;
                    node->prev_free = 0;
                    FlushCache(0);
                    SignalSema(g_BootState_017);
                    return (s32)node->block_addr;
                }
            }

            if (node_addr == g_BootState_019) {
                g_BootState_019 = node->prev_free;
            }
            if (node_addr == g_BootState_018) {
                g_BootState_018 = node->next_free;
            }
            node->next_free = 0;
            node->prev_free = 0;
            FlushCache(0);
            SignalSema(g_BootState_017);
            return (s32)node->block_addr;
        }
        node_addr = node->prev_free;
    }

    SignalSema(g_BootState_017);
    return 0;
}

s32 Boot_ProcessStep_012(s32 val_a) {
    void *raw_pool = &g_BootState_020;
    BootPoolNode *nodes = raw_pool;
    BootPoolNode *target = NULL;
    u32 target_addr = 0;
    u32 prev_addr;
    u32 next_addr;
    s32 steps;
    s32 i;

    WaitSema(g_BootState_017);
    for (i = 0; i < BOOT_POOL_NODE_COUNT; i++) {
        if ((nodes[i].flags_and_size & BOOT_POOL_BUSY_BIT) != 0 && nodes[i].block_addr == (u32)val_a) {
            target = &nodes[i];
            target_addr = boot_pack_handle(target);
            break;
        }
    }
    if (target == NULL) {
        return 0;
    }

    target->flags_and_size &= ~BOOT_POOL_BUSY_BIT;

    steps = 0;
    prev_addr = target->prev_phys;
    while (prev_addr != 0 && (boot_addr_to_node(prev_addr)->flags_and_size & BOOT_POOL_BUSY_BIT) != 0) {
        prev_addr = boot_addr_to_node(prev_addr)->prev_phys;
        steps++;
    }

    if (prev_addr == 0) {
        target->next_free = 0;
        target->prev_free = g_BootState_019;
        if (g_BootState_019 != 0) {
            boot_addr_to_node(g_BootState_019)->next_free = target_addr;
        }
        g_BootState_019 = target_addr;
    } else if (steps == 0) {
        BootPoolNode *prev_node = boot_addr_to_node(prev_addr);
        u32 merged_size =
            (prev_node->flags_and_size & BOOT_POOL_SIZE_MASK) + (target->flags_and_size & BOOT_POOL_SIZE_MASK);

        prev_node->next_phys = target->next_phys;
        prev_node->flags_and_size =
            (prev_node->flags_and_size & BOOT_POOL_FLAGS_MASK) | (merged_size & BOOT_POOL_SIZE_MASK);
        target->flags_and_size &= ~BOOT_POOL_ACTIVE_BIT;
        target = prev_node;
        target_addr = prev_addr;
    } else {
        BootPoolNode *prev_node = boot_addr_to_node(prev_addr);
        target->next_free = prev_addr;
        prev_node->prev_free = target_addr;
    }

    steps = 0;
    next_addr = target->next_phys;
    while (next_addr != 0 && (boot_addr_to_node(next_addr)->flags_and_size & BOOT_POOL_BUSY_BIT) != 0) {
        next_addr = boot_addr_to_node(next_addr)->next_phys;
        steps++;
    }

    if (next_addr == 0) {
        target->prev_free = 0;
        target->next_free = g_BootState_018;
        if (g_BootState_018 != 0) {
            boot_addr_to_node(g_BootState_018)->prev_free = target_addr;
        }
        g_BootState_018 = target_addr;
    } else if (steps == 0) {
        BootPoolNode *next_node = boot_addr_to_node(next_addr);
        u32 merged_size =
            (target->flags_and_size & BOOT_POOL_SIZE_MASK) + (next_node->flags_and_size & BOOT_POOL_SIZE_MASK);

        target->prev_phys = next_node->prev_phys;
        target->flags_and_size =
            (target->flags_and_size & BOOT_POOL_FLAGS_MASK) | (merged_size & BOOT_POOL_SIZE_MASK);
        target->prev_free = next_node->prev_free;
        target->next_free = next_node->next_free;
        next_node->flags_and_size &= ~BOOT_POOL_ACTIVE_BIT;
    } else {
        BootPoolNode *next_node = boot_addr_to_node(next_addr);
        target->prev_free = next_addr;
        next_node->next_free = target_addr;
    }

    FlushCache(0);
    return SignalSema(g_BootState_017);
}
