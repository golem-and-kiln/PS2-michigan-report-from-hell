/* Main game entry loop, VBlank callback registry, and lightweight worker-thread slot table. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "sdk/ee_sdk.h"
#include "game_protos.h"
#include "boot/system_main.h"

static u32 boot_sys_pack_gp(void *ptr) {
    uintptr_t raw = 0;

    memcpy(&raw, &ptr, sizeof(raw));
    return (u32)raw;
}

static BootVblankCallback *boot_vblank_table(void) {
    void *raw = &g_BootState_081;
    BootVblankCallback *table = raw;

    return table;
}

static BootThreadSlot *boot_thread_slots(void) {
    void *raw = g_BootBuffer_020;
    BootThreadSlot *slots = raw;

    return slots;
}

s32 Boot_MainEntry_001(void) {
    s32 main_task;

    Boot_InitSystemAndIop_001();
    /* game_protos.h declares Core_UpdateHelper_039(void); original call passed Anim_GetOrSetField_003. */
    main_task = Core_UpdateHelper_039();

    while (1) {
        if (Core_UpdateHelper_042(main_task) > 0) {
            /* Second Core_UpdateHelper_039 call passes Render_CdvdStreamOp_001 in binary. */
            g_SoundTaskHandle = Core_UpdateHelper_039();
            while (g_BootState_069 == 0) {
                Boot_GsDisplaySetup_004();
                WaitSema(g_InputState_003);
                SignalSema(g_InputState_003);
            }
            break;
        }
        do {
            Boot_GsDisplaySetup_004();
        } while (Core_UpdateHelper_042(main_task) <= 0);
    }

    Boot_GsDisplaySetup_003();
    return 0;
}

s32 Boot_UpdateHelper_014(s32 val_a, s32 val_b, s32 val_c) {
    BootVblankCallback *table = boot_vblank_table();
    s32 i;

    for (i = 0; i < BOOT_VBLANK_CB_COUNT; i++) {
        if (table[i].fn != 0U &&
            table[i].fn == (u32)val_a &&
            table[i].cb_param_a == (u32)val_b &&
            table[i].cb_param_b == (u32)val_c) {
            return i;
        }
    }
    return -1;
}

s32 Boot_ProcessStep_016(s32 val_a, s32 val_b, s32 val_c) {
    BootVblankCallback *table = boot_vblank_table();
    s32 i;

    if (Boot_UpdateHelper_014(val_a, val_b, val_c) >= 0) {
        return -1;
    }

    for (i = 0; i < BOOT_VBLANK_CB_COUNT; i++) {
        if (table[i].fn == 0U) {
            table[i].fn = (u32)val_a;
            table[i].cb_param_a = (u32)val_b;
            table[i].cb_param_b = (u32)val_c;
            return 1;
        }
    }
    return 0;
}

s32 Boot_ProcessStep_017(void) {
    BootVblankCallback *table = boot_vblank_table();
    s32 active = (g_BootState_079 == 1U) ? 1 : 0;
    s32 i;

    for (i = 0; i < BOOT_VBLANK_CB_COUNT; i++) {
        if (table[i].fn != 0U) {
            BootVblankFnAddr cb = {0};

            cb.raw = table[i].fn;
            if (cb.fn(active, table[i].cb_param_a, table[i].cb_param_b) != 0) {
                table[i].fn = 0U;
            }
        }
    }
    return 0;
}

s32 Boot_ThreadSemaManage_005(void) {
    BootSysSemaParam sema;
    BootThreadSlot *slots = boot_thread_slots();
    u32 gp_addr = boot_sys_pack_gp(g_CoreBuffer_013);
    s32 i;

    memset(&sema, 0, sizeof(sema));
    sema.max_count = 1;
    sema.init_count = 1;
    sema.option = 0U;
    g_CoreBuffer_040 = CreateSema(&sema);

    g_CoreBuffer_038 = 0;
    g_CoreState_039 = 0U;
    g_CoreBuffer_039 = 0;

    for (i = 0; i < BOOT_THREAD_SLOT_COUNT; i++) {
        slots[i].thread_id = -1;
        slots[i].cleanup_cb = 0U;
        slots[i].entry_fn = 0U;
        slots[i].flags &= (u16)~BOOT_SLOT_FLAGS_INIT;
        slots[i].counter_c = 0U;
        slots[i].counter_e = 0U;
        slots[i].counter_10 = 0U;
        slots[i].slot_index = i;
        slots[i].extra_param_18 = 0;
        slots[i].param_1c = 0;
        slots[i].tick_fn = 0;
        slots[i].done_fn = 0;
        slots[i].cb_arg_a = 0;
        slots[i].cb_arg_b = 0;
        slots[i].gp_reg = gp_addr;
    }
    return 0;
}

s32 Boot_ProcessStep_018(void) {
    BootThreadSlot *slots = boot_thread_slots();
    s32 i;

    WaitSema(g_CoreBuffer_040);
    g_CoreBuffer_039 = (s32)g_CoreState_039;

    for (i = 0; i < BOOT_THREAD_SLOT_COUNT; i++) {
        if (slots[i].thread_id >= 0 &&
            (slots[i].flags & BOOT_SLOT_FLAG_WAIT) != 0U &&
            (slots[i].flags & BOOT_SLOT_FLAG_SUSPEND) == 0U) {
            slots[i].flags &= (u16)~BOOT_SLOT_FLAG_WAIT;
            WakeupThread(slots[i].thread_id);
        }
    }

    return SignalSema(g_CoreBuffer_040);
}

s32 Boot_ProcessStep_019(s32 val_a) {
    BootThreadSlot *slots = boot_thread_slots();
    u16 delta = (u16)(val_a & 0xFFFF);
    s32 i;

    for (i = 0; i < BOOT_THREAD_SLOT_COUNT; i++) {
        if (slots[i].thread_id >= 0 &&
            (slots[i].flags & BOOT_SLOT_FLAG_WAIT) != 0U &&
            (slots[i].flags & BOOT_SLOT_FLAG_SUSPEND) != 0U) {
            slots[i].counter_e = (u16)(slots[i].counter_e + delta);
        }
    }

    return (g_CoreBuffer_039 == 0) ? 1 : 0;
}

s32 Boot_ProcessStep_020(void) {
    BootThreadSlot *slots = boot_thread_slots();
    s32 i;

    for (i = 0; i < BOOT_THREAD_SLOT_COUNT; i++) {
        if (slots[i].thread_id >= 0) {
            if (slots[i].cleanup_cb != 0U) {
                BootSlotCleanupAddr cleanup = {0};

                cleanup.raw = slots[i].cleanup_cb;
                cleanup.fn(&slots[i].slot_index);
            }
            TerminateThread(slots[i].thread_id);
            DeleteThread(slots[i].thread_id);
            slots[i].thread_id = -1;
        }
    }

    return DeleteSema(g_CoreBuffer_040);
}
