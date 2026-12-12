/* Memory card job setup, worker thread pool management, and shared VU0 transform matrices. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "game_protos.h"
#include "core/system_dispatch_c.h"

static MichCoreThreadSlot *core_thread_slots(void) {
    void *raw = g_BootBuffer_020;
    MichCoreThreadSlot *slots = raw;

    return slots;
}

static s32 core_spawn_worker_slot(
    s32 entry_fn,
    s32 cleanup_cb,
    s32 rel_prio,
    s32 param_a,
    s32 param_b,
    s32 tick_fn,
    s32 done_fn,
    s32 cb_arg_a,
    s32 cb_arg_b,
    s32 counted_flag) {
    MichCoreThreadSlot *slots = core_thread_slots();
    s32 prio = rel_prio + CORE_THREAD_PRIO_BIAS;
    s32 i;

    WaitSema(g_CoreBuffer_040);

    if (prio <= 0 || prio >= CORE_THREAD_PRIO_MAX) {
        SignalSema(g_CoreBuffer_040);
        return -3;
    }
    if (prio < CORE_THREAD_PRIO_MIN) {
        prio = CORE_THREAD_PRIO_MIN;
    }

    for (i = 0; i < BOOT_THREAD_SLOT_COUNT; i++) {
        MichCoreThreadSlot *slot = &slots[i];

        if (slot->thread_id < 0) {
            u8 *base_pool = core_disp_unpack_ptr(core_disp_pack_ptr(&g_CoreBuffer_038));

            slot->flags = (u16)((slot->flags & ~0x7FU) | (counted_flag ? CORE_SLOT_FLAG_COUNTED : 0U));
            slot->counter_c = 0U;
            slot->counter_e = 0U;
            slot->counter_10 = 0U;
            slot->entry_fn = (u32)entry_fn;
            slot->cleanup_cb = (u32)cleanup_cb;
            slot->extra_param_18 = param_a;
            slot->param_1c = param_b;
            slot->tick_fn = (u32)tick_fn;
            slot->done_fn = (u32)done_fn;
            slot->cb_arg_a = cb_arg_a;
            slot->cb_arg_b = cb_arg_b;
            slot->thread_entry = (u32)core_disp_pack_ptr(Core_UpdateHelper_038);
            slot->thread_stack = (u32)core_disp_pack_ptr(
                base_pool + (i * CORE_THREAD_STACK_STRIDE) + CORE_THREAD_STACK_BASE_OFF);
            slot->thread_stack_size = CORE_THREAD_STACK_SIZE;
            slot->thread_gp = (u32)core_disp_pack_ptr(g_CoreBuffer_013);
            slot->thread_prio = prio;

            slot->thread_id = CreateThread(&slot->thread_status);
            if (slot->thread_id < 0) {
                SignalSema(g_CoreBuffer_040);
                return -2;
            }

            g_CoreBuffer_038++;
            if (counted_flag != 0) {
                g_CoreState_039++;
                g_CoreBuffer_039++;
            }

            SCE__StartThread(slot->thread_id, &slot->slot_index);
            SignalSema(g_CoreBuffer_040);
            return i;
        }
    }

    SignalSema(g_CoreBuffer_040);
    return -1;
}

void Core_ProcessStep_083(void *obj_a, s32 val_b, s32 val_c, s32 val_d) {
    MichGsTest2Packet *pkt = obj_a;
    (void)val_b;
    (void)val_c;
    (void)val_d;

    pkt->dma_tag = 0x0000000020000002ULL;
    pkt->dma_pad = 0ULL;
    pkt->gif_tag_lo = 0x1000000000008001ULL;
    pkt->gif_tag_hi = 0x000000000000000EULL;
    pkt->test2_val = 0x000000000005000DULL;
    pkt->test2_reg = 0x0000000000000048ULL;
}

s32 Core_UpdateHelper_033(s32 val_a, s32 val_b, s32 val_c) {
    Save_ProcessStep_001(val_a);
    Core_ProcessStep_084(val_c);
    Core_ThreadSemaManage_005(core_disp_pack_ptr(Boot_MemCardOp_001), 0, val_b, 0, 0, 0, 0, 0);
    return 1;
}

s32 Core_ProcessStep_084(s32 val_a) {
    void *path_raw = g_CoreBuffer_037;

    g_CoreState_032 = 0U;
    g_BootState_009 = (u32)-1;
    g_CoreState_033 = 0U;
    g_CoreBuffer_036 = 0;
    g_BootState_008 = (u32)-1;
    g_CoreBuffer_035 = val_a;
    g_CoreState_031 = 0U;
    g_BootBuffer_007 = 2;
    g_BootState_004 = 0U;
    g_BootState_007 = 0U;
    g_BootState_005 = 1U;
    g_BootState_010 = 0U;
    g_BootState_006 = 0U;
    g_CoreState_027 = 0U;
    g_CoreState_029 = 0U;
    g_CoreState_034 = 0U;
    g_CoreState_028 = 0U;
    g_CoreState_036 = 0U;
    g_CoreState_035 = 0U;
    g_CoreState_037 = 0U;

    memset(path_raw, 0, CORE_MC_PATH_CLEAR_BYTES);
    return SCE__bzero(g_CoreBuffer_034, CORE_MC_HEADER_CLEAR_BYTES);
}

s32 Core_UpdateHelper_034(void) {
    WaitSema(g_BootBuffer_001);
    g_CoreState_029 = 1U;
    return SignalSema(g_BootBuffer_001);
}

s32 Core_ProcessStep_085(s32 val_a) {
    WaitSema(g_BootBuffer_001);
    g_CoreBuffer_035 = val_a;
    g_CoreState_032 = 0U;
    g_CoreState_033 = 0U;
    g_CoreState_031 = 0U;
    g_BootBuffer_007 = 0;
    g_BootState_004 = 0U;
    g_BootState_005 = 1U;
    return SignalSema(g_BootBuffer_001);
}

s32 Core_UpdateHelper_035(void) {
    WaitSema(g_BootBuffer_001);
    g_CoreState_028 = (u32)core_disp_pack_ptr(g_CoreBuffer_034);
    g_CoreState_034 = CORE_MC_HEADER_CLEAR_BYTES;
    return SignalSema(g_BootBuffer_001);
}

s32 Core_UpdateHelper_036(void) {
    WaitSema(g_BootBuffer_001);
    g_CoreState_028 = g_CoreState_027;
    g_CoreState_034 = (u32)g_CoreState_030;
    return SignalSema(g_BootBuffer_001);
}

s32 Core_UpdateHelper_037(s32 val_a, s32 val_b) {
    WaitSema(g_BootBuffer_001);
    g_CoreState_028 = (u32)val_a;
    g_CoreState_034 = (u32)val_b;
    return SignalSema(g_BootBuffer_001);
}

s32 Core_ProcessStep_086(s32 val_a, s32 val_b) {
    void *path_raw = g_CoreBuffer_037;
    char *path_dst = path_raw;
    const char *path_src = core_disp_unpack_ptr(val_a);

    WaitSema(g_BootBuffer_001);
    memset(path_raw, 0, CORE_MC_PATH_CLEAR_BYTES);
    strcpy(path_dst, path_src);
    g_CoreState_037 = (u32)val_b;
    return SignalSema(g_BootBuffer_001);
}

s32 Core_UpdateHelper_038(void *obj_a) {
    s32 *slot_idx_ptr = obj_a;
    MichCoreThreadSlot *slot = &core_thread_slots()[*slot_idx_ptr];
    CoreSlotEntryFnAddr entry = {0};

    entry.raw = slot->entry_fn;
    entry.fn(&slot->slot_index);
    return Core_ProcessStep_087(obj_a);
}

s32 Core_UpdateHelper_039(void) {
    return Core_ThreadSemaManage_005(0, 0, 0, 0, 0, 0, 0, 0);
}

s32 Core_ThreadSemaManage_005(
    s32 val_a,
    s32 val_b,
    s32 val_c,
    s32 val_d,
    s32 val_e,
    s32 val_f,
    s32 val_g,
    s32 val_h) {
    return core_spawn_worker_slot(val_a, val_b, val_c, val_d, val_e, val_f, val_g, val_h, 0, 1);
}

void Core_UpdateHelper_040(void) {
    Core_ThreadSemaManage_006(0, 0, 0, 0, 0, 0, 0, 0);
}

s32 Core_ThreadSemaManage_006(
    s32 val_a,
    s32 val_b,
    s32 val_c,
    s32 val_d,
    s32 val_e,
    s32 val_f,
    s32 val_g,
    s32 val_h) {
    return core_spawn_worker_slot(val_a, val_b, val_c, val_d, val_e, val_f, val_g, val_h, 0, 0);
}

s32 Core_ProcessStep_087(void *obj_a) {
    s32 *slot_idx_ptr = obj_a;
    MichCoreThreadSlot *slot = &core_thread_slots()[*slot_idx_ptr];

    WaitSema(g_CoreBuffer_040);

    if ((slot->flags & CORE_SLOT_FLAG_PAUSE_SEMA) != 0U) {
        slot->flags &= (u16)~CORE_SLOT_FLAG_PAUSE_SEMA;
        SignalSema(g_BootState_075);
    }

    if ((slot->flags & CORE_SLOT_FLAG_TASK_ACTIVE) != 0U) {
        slot->flags &= (u16)~CORE_SLOT_FLAG_TASK_ACTIVE;
        if (slot->done_fn != 0U) {
            CoreTaskFnAddr done = {0};

            done.raw = slot->done_fn;
            done.fn(slot->cb_arg_a, slot->cb_arg_b);
        }
    }

    slot->tick_fn = 0U;
    slot->done_fn = 0U;
    slot->cb_arg_a = 0;
    slot->cb_arg_b = 0;

    if (slot->cleanup_cb != 0U) {
        CoreSlotEntryFnAddr cleanup = {0};

        cleanup.raw = slot->cleanup_cb;
        cleanup.fn(&slot->slot_index);
        slot->cleanup_cb = 0U;
    }

    slot->entry_fn = 0U;
    slot->thread_id = -1;
    slot->counter_c = 0U;
    slot->counter_e = 0U;
    slot->counter_10 = 0U;
    g_CoreBuffer_038--;

    if ((slot->flags & CORE_SLOT_FLAG_COUNTED) != 0U) {
        slot->flags &= (u16)~CORE_SLOT_FLAG_COUNTED;
        g_CoreState_039--;
        if ((slot->flags & CORE_SLOT_FLAG_WAIT) == 0U) {
            g_CoreBuffer_039--;
        }
    }

    SignalSema(g_CoreBuffer_040);
    ExitDeleteThread();
    return 0;
}

s32 Core_ProcessStep_088(void *obj_a, s32 val_b, s32 val_c, s32 val_d) {
    s32 *slot_idx_ptr = obj_a;
    MichCoreThreadSlot *slot = &core_thread_slots()[*slot_idx_ptr];
    (void)val_b;
    (void)val_c;
    (void)val_d;

    WaitSema(g_CoreBuffer_040);

    slot->flags = (u16)((slot->flags & ~CORE_SLOT_FLAG_WAIT) | CORE_SLOT_FLAG_WAIT);
    slot->counter_c = (u16)(slot->counter_c + (u16)EE_T0_COUNT);
    slot->counter_e = 0U;
    g_BootState_065 = g_BootState_066 + EE_T0_COUNT;

    if ((slot->flags & CORE_SLOT_FLAG_COUNTED) != 0U) {
        g_CoreBuffer_039--;
    }

    while (1) {
        if ((slot->flags & CORE_SLOT_FLAG_TASK_ACTIVE) != 0U) {
            slot->flags &= (u16)~CORE_SLOT_FLAG_TASK_ACTIVE;
            if (slot->done_fn != 0U) {
                CoreTaskFnAddr done = {0};

                done.raw = slot->done_fn;
                if (done.fn(slot->cb_arg_a, slot->cb_arg_b) != 0) {
                    slot->tick_fn = 0U;
                    slot->done_fn = 0U;
                    slot->cb_arg_a = 0;
                    slot->cb_arg_b = 0;
                }
            }
        }

        if ((slot->flags & CORE_SLOT_FLAG_PAUSE_SEMA) != 0U) {
            slot->flags &= (u16)~CORE_SLOT_FLAG_PAUSE_SEMA;
            SignalSema(g_BootState_075);
        }

        SignalSema(g_CoreBuffer_040);
        SleepThread();
        WaitSema(g_CoreBuffer_040);

        if ((slot->flags & CORE_SLOT_FLAG_BREAK) == 0U) {
            break;
        }

        slot->flags = (u16)((slot->flags & ~CORE_SLOT_FLAG_PAUSE_SEMA) | CORE_SLOT_FLAG_PAUSE_SEMA);
        WaitSema(g_BootState_075);
    }

    slot->counter_10 = (u16)EE_T0_COUNT;
    if (slot->tick_fn != 0U) {
        CoreTaskFnAddr tick = {0};

        slot->flags = (u16)((slot->flags & ~CORE_SLOT_FLAG_TASK_ACTIVE) | CORE_SLOT_FLAG_TASK_ACTIVE);
        tick.raw = slot->tick_fn;
        if (tick.fn(slot->cb_arg_a, slot->cb_arg_b) == 0 || slot->done_fn == 0U) {
            slot->tick_fn = 0U;
            slot->done_fn = 0U;
            slot->cb_arg_a = 0;
            slot->cb_arg_b = 0;
        }
    }

    SignalSema(g_CoreBuffer_040);
    return 0;
}

s32 Core_UpdateHelper_041(s32 val_a, s32 val_b) {
    void *slot_obj = core_disp_unpack_ptr(val_a);
    s32 count = val_b;

    while (count > 0) {
        Core_ProcessStep_088(slot_obj, 0, 0, 0);
        count--;
    }
    return 0;
}

s32 Core_ProcessStep_089(void *obj_a) {
    s32 *slot_idx_ptr = obj_a;
    MichCoreThreadSlot *slot = &core_thread_slots()[*slot_idx_ptr];

    WaitSema(g_CoreBuffer_040);

    if ((slot->flags & CORE_SLOT_FLAG_SUSPEND) != 0U) {
        SignalSema(g_CoreBuffer_040);
        return 0;
    }

    if ((slot->flags & CORE_SLOT_FLAG_COUNTED) != 0U) {
        g_CoreState_039--;
        if ((slot->flags & CORE_SLOT_FLAG_WAIT) != 0U) {
            slot->flags &= (u16)~CORE_SLOT_FLAG_WAIT;
            SignalSema(g_CoreBuffer_040);
            return 0;
        }
        g_CoreBuffer_039--;
    }

    slot->flags = (u16)((slot->flags & ~CORE_SLOT_FLAG_SUSPEND) | CORE_SLOT_FLAG_SUSPEND);
    SignalSema(g_CoreBuffer_040);
    SleepThread();
    return 1;
}

s32 Core_ProcessStep_090(s32 val_a, s32 val_b) {
    s32 *caller_idx_ptr = core_disp_unpack_ptr(val_a);
    MichCoreThreadSlot *slot;

    if (val_b < 0 || val_b >= BOOT_THREAD_SLOT_COUNT) {
        return -1;
    }

    slot = &core_thread_slots()[val_b];
    WaitSema(g_CoreBuffer_040);

    if (*caller_idx_ptr == val_b) {
        SignalSema(g_CoreBuffer_040);
        return -1;
    }
    if ((slot->flags & CORE_SLOT_FLAG_SUSPEND) == 0U) {
        SignalSema(g_CoreBuffer_040);
        return 0;
    }
    if ((slot->flags & CORE_SLOT_FLAG_COUNTED) != 0U) {
        g_CoreState_039++;
        g_CoreBuffer_039++;
    }

    slot->flags &= (u16)~CORE_SLOT_FLAG_SUSPEND;
    WakeupThread(slot->thread_id);
    SignalSema(g_CoreBuffer_040);
    return 1;
}

s32 Core_ProcessStep_091(s32 val_a) {
    MichCoreThreadSlot *slot;

    if (val_a < 0 || val_a >= BOOT_THREAD_SLOT_COUNT) {
        return -1;
    }

    slot = &core_thread_slots()[val_a];
    WaitSema(g_CoreBuffer_040);

    if ((slot->flags & CORE_SLOT_FLAG_SUSPEND) == 0U) {
        SignalSema(g_CoreBuffer_040);
        return 0;
    }
    if ((slot->flags & CORE_SLOT_FLAG_COUNTED) != 0U) {
        g_CoreState_039++;
        g_CoreBuffer_039++;
    }

    slot->flags &= (u16)~CORE_SLOT_FLAG_SUSPEND;
    WakeupThread(slot->thread_id);
    SignalSema(g_CoreBuffer_040);
    return 1;
}

s32 Core_UpdateHelper_042(s32 val_a) {
    MichCoreThreadSlot *slot;

    if (val_a < 0 || val_a >= BOOT_THREAD_SLOT_COUNT) {
        return -1;
    }

    slot = &core_thread_slots()[val_a];
    return (slot->thread_id < 0) ? 1 : 0;
}

s32 Core_ProcessStep_092(s32 val_a) {
    /* game_protos.h declares Core_GetOrSetField_017(void); original call passed (1, &disp_env). */
    u32 disp_env[16];

    memset(disp_env, 0, sizeof(disp_env));
    disp_env[0] = 0x00000045U;
    disp_env[12] = ((u32)val_a) & 0x0FFFFFFFU;
    return Core_GetOrSetField_017();
}

s32 Core_ThreadSemaManage_007(void) {
    MichCoreSemaParam sema;

    memset(&sema, 0, sizeof(sema));
    sema.max_count = 1;
    sema.init_count = 1;
    sema.option = 1U;
    g_CoreGpState_056 = CreateSema(&sema);
    g_CoreGpState_069 = (u32)CreateSema(&sema);
    return Core_ProcessStep_093();
}

s32 Core_ProcessStep_093(void) {
    u8 *pool;
    f32 screen_h;
    f32 half_y;
    MichMat44 *m;

    if (g_CoreGpState_041 == 0) {
        g_CoreGpState_041 = Boot_ProcessStep_011(0x15A0);
    }

    pool = core_disp_unpack_ptr(g_CoreGpState_041);
    g_RenderMatrixDepth = core_disp_pack_ptr(pool + 0x000);
    g_CoreBuffer_006 = core_disp_pack_ptr(pool + 0x040);
    g_CoreBuffer_007 = core_disp_pack_ptr(pool + 0x080);
    g_CoreBuffer_008 = core_disp_pack_ptr(pool + 0x0C0);
    g_CoreBuffer_009 = core_disp_pack_ptr(pool + 0x100);
    g_AnimBuffer_001 = core_disp_pack_ptr(pool + 0x140);
    g_CoreGpState_025 = core_disp_pack_ptr(pool + 0x180);
    g_CoreGpState_026 = core_disp_pack_ptr(pool + 0x1C0);
    g_CoreBuffer_010 = core_disp_pack_ptr(pool + 0x200);
    g_CoreBuffer_011 = core_disp_pack_ptr(pool + 0x240);
    g_CoreBuffer_012 = core_disp_pack_ptr(pool + 0x280);
    g_CoreGpState_027 = core_disp_pack_ptr(pool + 0x2C0);
    g_CoreGpState_028 = core_disp_pack_ptr(pool + 0xAD0);
    g_CoreGpState_029 = core_disp_pack_ptr(pool + 0xB10);
    g_CoreGpState_030 = core_disp_pack_ptr(pool + 0xB50);
    g_CoreGpState_031 = core_disp_pack_ptr(pool + 0xB90);
    g_CoreGpState_032 = (u32)core_disp_pack_ptr(pool + 0xBD0);
    g_CoreGpState_033 = core_disp_pack_ptr(pool + 0xC10);
    g_CoreGpState_034 = (u32)core_disp_pack_ptr(pool + 0xC50);
    g_CoreGpState_035 = (u32)core_disp_pack_ptr(pool + 0xC90);
    g_CoreGpState_036 = (u32)core_disp_pack_ptr(pool + 0xCD0);
    g_CoreGpState_037 = core_disp_pack_ptr(pool + 0xD10);
    g_CoreGpState_038 = (u32)core_disp_pack_ptr(pool + 0xD50);
    g_CoreGpState_039 = (u32)core_disp_pack_ptr(pool + 0xD90);
    g_CoreGpState_040 = (u32)core_disp_pack_ptr(pool + 0x15A0);

    pool[0x2C2] = 0U;
    pool[0x2C3] = 0U;
    pool[0xD92] = 0U;
    pool[0xD93] = 0U;

    Core_UpdateHelper_045(g_AnimBuffer_001);
    Core_UpdateHelper_046(g_CoreGpState_033);

    screen_h = (f32)g_MathBuffer_001;
    half_y = (4096.0f - screen_h) / 2.0f;
    Core_GetOrSetField_033(1728.0f, half_y, 640.0f, screen_h);
    Core_GetOrSetField_034(1728.0f, half_y, 640.0f, screen_h);
    Core_GetOrSetField_031(-160.0f, -(screen_h / 2.0f), 320.0f, screen_h);
    Core_GetOrSetField_032(-160.0f, -(screen_h / 2.0f), 320.0f, screen_h);
    Core_GetOrSetField_035(1.0f, 16777000.0f);
    Core_GetOrSetField_036(1.0f, 16777000.0f);

    MichMat44_SetIdentity(core_disp_unpack_ptr(g_RenderMatrixDepth));
    MichMat44_SetIdentity(core_disp_unpack_ptr(g_CoreBuffer_006));
    MichMat44_SetIdentity(core_disp_unpack_ptr(g_CoreBuffer_007));
    MichMat44_SetIdentity(core_disp_unpack_ptr(g_CoreBuffer_008));
    MichMat44_SetIdentity(core_disp_unpack_ptr(g_CoreBuffer_009));
    MichMat44_SetIdentity(core_disp_unpack_ptr(g_AnimBuffer_001));
    MichMat44_SetIdentity(core_disp_unpack_ptr(g_CoreGpState_025));
    MichMat44_SetIdentity(core_disp_unpack_ptr(g_CoreGpState_026));
    MichMat44_SetIdentity(core_disp_unpack_ptr(g_CoreBuffer_010));
    MichMat44_SetIdentity(core_disp_unpack_ptr(g_CoreBuffer_011));
    MichMat44_SetIdentity(core_disp_unpack_ptr(g_CoreBuffer_012));
    MichMat44_SetIdentity(core_disp_unpack_ptr(g_CoreGpState_028));
    MichMat44_SetIdentity(core_disp_unpack_ptr(g_CoreGpState_029));
    MichMat44_SetIdentity(core_disp_unpack_ptr(g_CoreGpState_030));
    MichMat44_SetIdentity(core_disp_unpack_ptr(g_CoreGpState_031));
    MichMat44_SetIdentity(core_disp_unpack_ptr((s32)g_CoreGpState_032));
    MichMat44_SetIdentity(core_disp_unpack_ptr(g_CoreGpState_033));
    MichMat44_SetIdentity(core_disp_unpack_ptr((s32)g_CoreGpState_034));
    MichMat44_SetIdentity(core_disp_unpack_ptr((s32)g_CoreGpState_035));
    MichMat44_SetIdentity(core_disp_unpack_ptr((s32)g_CoreGpState_036));
    MichMat44_SetIdentity(core_disp_unpack_ptr(g_CoreGpState_037));
    MichMat44_SetIdentity(core_disp_unpack_ptr((s32)g_CoreGpState_038));

    m = core_disp_unpack_ptr(g_CoreBuffer_007);
    m->cells[2][3] = 1.0f;
    m->cells[3][3] = 0.0f;

    m = core_disp_unpack_ptr(g_CoreBuffer_008);
    m->cells[2][3] = 1.0f;
    m->cells[3][3] = 0.0f;

    m = core_disp_unpack_ptr(g_CoreBuffer_011);
    m->cells[2][2] = 0.0f;
    m->cells[3][2] = 1.0f;

    m = core_disp_unpack_ptr(g_CoreGpState_030);
    m->cells[2][3] = 1.0f;
    m->cells[3][3] = 0.0f;

    m = core_disp_unpack_ptr(g_CoreGpState_031);
    m->cells[2][3] = 1.0f;
    m->cells[3][3] = 0.0f;

    m = core_disp_unpack_ptr(g_CoreGpState_037);
    m->cells[2][2] = 0.0f;
    m->cells[3][2] = 1.0f;

    return 0;
}

void Core_UpdateHelper_043(void) {
    DeleteSema(g_CoreGpState_056);
    DeleteSema((s32)g_CoreGpState_069);
    if (g_CoreGpState_041 != 0) {
        Boot_ProcessStep_012(g_CoreGpState_041);
    }
    g_CoreGpState_041 = 0;
}

s32 Core_UpdateHelper_044(void *obj_a, void *obj_b) {
    MichMat44 *dst = obj_a;
    MichMat44 *src = obj_b;

    *dst = *src;
    return 0;
}

s32 Core_UpdateHelper_045(s32 val_a) {
    void *dst = core_disp_unpack_ptr(g_RenderMatrixDepth);

    if (val_a != 0) {
        return Core_UpdateHelper_044(dst, core_disp_unpack_ptr(val_a));
    }
    MichMat44_SetIdentity(dst);
    return 0;
}

s32 Core_UpdateHelper_046(s32 val_a) {
    void *dst = core_disp_unpack_ptr(g_CoreGpState_028);

    if (val_a != 0) {
        return Core_UpdateHelper_044(dst, core_disp_unpack_ptr(val_a));
    }
    MichMat44_SetIdentity(dst);
    return 0;
}

void Core_GetOrSetField_029(void) {
    /* game_protos.h declares (void); original thunk forwards (dst, g_RenderMatrixDepth) to Core_UpdateHelper_044. */
}

s32 Core_Vu0Transform_003(void) {
    /* game_protos.h declares (void); original thunk forwards (dst, g_CoreBuffer_006, g_RenderMatrixDepth) to sceVu0MulMatrix. */
    return 0;
}

void Core_Vu0Transform_004(s32 val_a) {
    void *out_mtx = core_disp_unpack_ptr(val_a);
    void *view_mtx = core_disp_unpack_ptr(g_RenderMatrixDepth);
    void *cam_mtx = core_disp_unpack_ptr(g_CoreBuffer_006);
    void *proj_mtx = core_disp_unpack_ptr(g_CoreBuffer_007);

    sceVu0MulMatrix(out_mtx, cam_mtx, view_mtx);
    sceVu0MulMatrix(out_mtx, proj_mtx, out_mtx);
}

s32 Core_Vu0Transform_005(s32 val_a) {
    void *out_mtx = core_disp_unpack_ptr(val_a);
    MichMat44 *view_mtx = core_disp_unpack_ptr(g_RenderMatrixDepth);
    void *cam_mtx = core_disp_unpack_ptr(g_CoreBuffer_006);
    void *proj_mtx = core_disp_unpack_ptr(g_CoreBuffer_007);
    MichMat44 flip_mtx;

    MichMat44_SetIdentity(&flip_mtx);
    flip_mtx.cells[0][0] = -1.0f;
    flip_mtx.cells[1][1] = -1.0f;
    sceVu0ApplyMatrix(flip_mtx.cells[3], cam_mtx, view_mtx->cells[3]);
    sceVu0MulMatrix(out_mtx, proj_mtx, &flip_mtx);
    return 0;
}

void Core_Vu0Transform_006(void) {
    /* game_protos.h declares (void); original thunk forwards (dst, g_CoreBuffer_007, g_CoreBuffer_006) to sceVu0MulMatrix. */
}

s32 Core_Vu0Transform_007(s32 val_a) {
    void *out_mtx = core_disp_unpack_ptr(val_a);
    void *view_mtx = core_disp_unpack_ptr(g_RenderMatrixDepth);
    void *cam_mtx = core_disp_unpack_ptr(g_CoreBuffer_006);
    void *proj_mtx = core_disp_unpack_ptr(g_CoreBuffer_008);

    sceVu0MulMatrix(out_mtx, cam_mtx, view_mtx);
    sceVu0MulMatrix(out_mtx, proj_mtx, out_mtx);
    return 0;
}

s32 Core_Vu0Transform_008(s32 val_a) {
    void *out_mtx = core_disp_unpack_ptr(val_a);
    MichMat44 *view_mtx = core_disp_unpack_ptr(g_RenderMatrixDepth);
    void *cam_mtx = core_disp_unpack_ptr(g_CoreBuffer_006);
    void *proj_mtx = core_disp_unpack_ptr(g_CoreBuffer_008);
    MichMat44 flip_mtx;

    MichMat44_SetIdentity(&flip_mtx);
    flip_mtx.cells[0][0] = -1.0f;
    flip_mtx.cells[1][1] = -1.0f;
    sceVu0ApplyMatrix(flip_mtx.cells[3], cam_mtx, view_mtx->cells[3]);
    sceVu0MulMatrix(out_mtx, proj_mtx, &flip_mtx);
    return 0;
}
