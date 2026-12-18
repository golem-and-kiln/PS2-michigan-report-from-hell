/* EE hardware, IOP module, GS double-buffer, VBlank interrupt, and DMA display packet scheduler. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "sdk/ee_sdk.h"
#include "game_protos.h"
#include "boot/thread_sched.h"

/* Thread ID of the main EE thread (at 0x29C8DC); used only by init and VBlank handler. */
static s32 s_main_thread_id = 0;

static s32 boot_sched_pack_arg(void *ptr) {
    uintptr_t raw = 0;

    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)(u32)raw;
}

static s32 boot_sched_cstr_to_s32(const char *str) {
    uintptr_t raw = 0;

    memcpy(&raw, &str, sizeof(raw));
    return (s32)(u32)raw;
}

static BootVifFlushPacket *boot_vif_packets(void) {
    void *raw = g_BootBuffer_018;
    BootVifFlushPacket *packets = raw;

    return packets;
}

static BootPacketRing *boot_display_ring(void) {
    void *raw = g_DisplayBufferState;
    BootPacketRing *ring = raw;

    return ring;
}

static BootPacketRing *boot_render_ring(void) {
    void *raw = g_RenderBuffer_008;
    BootPacketRing *ring = raw;

    return ring;
}

s32 Boot_InitSystemAndIop_001(void) {
    SCE__RegisterAtExit();
    Boot_ThreadSemaManage_003();
    s_main_thread_id = GetThreadId();
    Boot_ThreadSemaManage_005();
    Boot_ThreadSemaManage_001();
    sceSifInitRpc(0);
    Core_CdvdStreamOp_001();
    Core_GetOrSetField_019();

    while (sceSifRebootIop("cdrom0:\\IOPRP300.IMG;1") == 0) {
    }
    while (SCE__sceSifSyncIop() == 0) {
    }

    sceSifInitRpc(0);
    while (sceSifInitIopHeap() < 0) {
    }
    sceSifLoadFileReset();

    while (SCE__sceCdInit(0) != 1) {
    }
    SCE__sceCdMmode(2);
    sceFsReset();

    while (sceSifLoadModule("cdrom0:\\SIO2MAN.IRX;1", 0, 0) < 0) {
    }
    while (sceSifLoadModule("cdrom0:\\PADMAN.IRX;1", 0, 0) < 0) {
    }
    while (sceSifLoadModule("cdrom0:\\MCMAN.IRX;1", 0, 0) < 0) {
    }
    while (sceSifLoadModule("cdrom0:\\MCSERV.IRX;1", 0, 0) < 0) {
    }
    while (sceSifLoadModule("cdrom0:\\CDVDSTM.IRX;1", 0, 0) < 0) {
    }

    sceGsResetPath();
    sceDmaReset(1);
    sceVpu0Reset();

    while (SCE__sceCdDiskReady(0) != 2) {
        /* ee_sdk.h declares sceGsSyncV returning void; zero g_BootState_062 until final sync. */
        sceGsSyncV(0);
        g_BootState_062 = 0U;
    }

    SCE__sceGsResetGraph(0, 1, 3, 1);
    Core_GetOrSetField_020();
    Core_ThreadSemaManage_002();
    Core_ThreadSemaManage_003();
    Input_ThreadSemaManage_001();
    Boot_GsDisplaySetup_002();
    Core_UpdateHelper_014();
    FlushCache(0);
    sceGsSyncV(0);
    g_BootState_062 = 0U;

    g_BootState_059 = 0;
    g_BootState_060 = 0U;
    g_BootState_058 = 0U;
    g_BootState_061 = 1U;
    g_BootState_063 = 0U;
    g_BootState_064 = 0U;
    g_BootState_065 = 0U;
    g_BootState_066 = 0U;
    g_BootState_067 = 0U;
    g_BootState_068 = 0U;
    g_BootState_073 = 0U;
    g_BootState_074 = 0U;
    g_BootState_077 = 1U;
    g_BootState_069 = 0;
    g_InputState_010 = 2U;
    g_BootState_078 = (s32)g_InputState_010;

    /* game_protos.h declares Core_GetOrSetField_022(void); binary passes g_BootBuffer_019 and "SYSTEM\\SYSTEM.BIN". */
    while (Core_GetOrSetField_022() < 0) {
        Boot_GsDisplaySetup_004();
    }

    Core_ThreadSemaManage_004();
    EE_T0_MODE = BOOT_EE_T0_MODE_INIT;
    EE_T1_MODE = BOOT_EE_T1_MODE_INIT;
    EE_T0_COUNT = 0U;
    EE_T1_COUNT = 0U;
    Boot_ThreadSemaManage_004();
    Core_ThreadSemaManage_007();
    return 0;
}

s32 Boot_ThreadSemaManage_003(void) {
    BootSchedSemaParam sema;
    BootVifFlushPacket *vif_packets = boot_vif_packets();
    BootPacketRing *display_ring = boot_display_ring();
    BootPacketRing *render_ring = boot_render_ring();
    void *raw_vblank = &g_BootState_081;
    BootVblankTableEntry *vblank_entries = raw_vblank;
    s32 i;
    s32 j;

    g_MathBuffer_001 = 0x100;

    for (i = 0; i < BOOT_VIF_FLUSH_COUNT; i++) {
        vif_packets[i].qwc = 2U;
        vif_packets[i].tag_flags = 0x2000U;
        vif_packets[i].addr = 0U;
        for (j = 0; j < 5; j++) {
            vif_packets[i].vif_words[j * 2] = 0x11000000U;
            vif_packets[i].vif_words[j * 2 + 1] = 0x10000000U;
        }
    }

    g_BootGpState_001 = (u32)-1;
    g_BootGpState_002 = (u32)-1;
    g_BootGpState_003 = (u32)-1;
    g_RenderViewContext = 0;

    Core_ProcessStep_074(&display_ring->frames[0][0], 0x100);
    Core_ProcessStep_074(&display_ring->frames[1][0], 0x100);
    Core_ProcessStep_074(&render_ring->frames[0][0], 0x100);
    Core_ProcessStep_074(&render_ring->frames[1][0], 0x100);

    for (i = 0; i < 8; i++) {
        vblank_entries[i].fn = 0U;
        vblank_entries[i].cb_param_a = 0U;
        vblank_entries[i].cb_param_b = 0U;
        vblank_entries[i].reserved = 0U;
    }

    g_BootState_079 = 1U;

    memset(&sema, 0, sizeof(sema));
    sema.count = 1;
    sema.max_count = 1;
    sema.init_count = 1;
    sema.option = 0U;
    g_BootState_076 = CreateSema(&sema);
    return 0;
}

s32 Boot_GetOrSetField_002(void) {
    return DeleteSema(g_BootState_076);
}

s32 Boot_ThreadSemaManage_004(void) {
    BootSchedSemaParam sema;

    memset(&sema, 0, sizeof(sema));
    sema.count = 1;
    sema.max_count = 1;
    sema.init_count = 1;
    sema.option = 0U;
    g_BootState_075 = CreateSema(&sema);
    return 0;
}

s32 Boot_GetOrSetField_003(void) {
    return DeleteSema(g_BootState_075);
}

s32 Boot_GetOrSetField_004(void) {
    return WaitSema(g_BootState_076);
}

s32 Boot_GetOrSetField_005(void) {
    return SignalSema(g_BootState_076);
}

s32 Boot_ProcessStep_013(void) {
    if (g_BootState_078 != 0) {
        g_BootState_078--;
    } else {
        g_BootState_078 = (s32)g_InputState_010 - 1;
        if (g_BootState_078 < 0) {
            g_BootState_078 = 0;
        }
    }

    g_BootState_063++;
    Core_ProcessStep_043(0, 0);
    g_BootState_077 = (u32)Boot_ProcessStep_019((s32)EE_T0_COUNT);
    g_BootState_062 = (u32)((GS_PRIV_CSR >> 13) & 1U);

    if (g_BootState_070 == 0) {
        g_BootState_068 = 0U;
    } else {
        g_BootState_068 += EE_T0_COUNT;
    }

    if (g_BootState_077 != 0U && g_BootState_070 == 0 && g_BootState_078 == 0) {
        g_BootState_074 = (u32)(EE_T1_COUNT & 0xFFFFU);
        EE_T1_COUNT = 0U;
        g_BootState_073 = g_BootState_066 + EE_T0_COUNT;
        EE_T0_COUNT = 0U;
        g_BootState_066 = 0U;
        g_BootState_064 = g_BootState_065;
        g_BootState_065 = 0U;
        Core_ProcessStep_057(1);
        Input_UpdateHelper_006();
    } else {
        g_BootState_066 += EE_T0_COUNT;
        EE_T0_COUNT = 0U;
        Core_ProcessStep_057(0);
    }

    if (g_BootState_070 == 0) {
        g_BootState_070 = 1;
        iWakeupThread(s_main_thread_id);
    }

    /* Original EE INTC handler executes sync + ei before returning 1. */
    return 1;
}

s32 Boot_GsDisplaySetup_001(s32 val_a, s32 val_b, s32 val_c, s32 val_d) {
    BootVramClearPacket pkt;
    u64 psm = (u64)(g_AudioSystemState[0] & 0x3F);
    s32 block;
    s32 i;

    (void)val_b;
    (void)val_c;
    (void)val_d;

    memset(&pkt, 0, sizeof(pkt));
    pkt.gif_setup_lo = BOOT_GS_GIFTAG_AD4;
    pkt.gif_setup_hi = BOOT_GS_REGS_AD_ONLY;
    pkt.bitbltbuf_val = (psm << 24) | (1ULL << 48) | (psm << 56);
    pkt.bitbltbuf_reg = 0x50ULL;
    pkt.trxpos_val = 0ULL;
    pkt.trxpos_reg = 0x51ULL;
    pkt.trxreg_val = 8ULL | (8ULL << 32);
    pkt.trxreg_reg = 0x52ULL;
    pkt.trxdir_val = 0ULL;
    pkt.trxdir_reg = 0x53ULL;
    pkt.gif_image_lo = BOOT_GS_GIFTAG_IMG16;
    pkt.gif_image_hi = 0xFFFFFFFFFFFFFFFFULL;

    for (i = 0; i < 64; i++) {
        pkt.tile_pixels[i] = (u32)val_a;
    }

    sceDmaGetChan(BOOT_DMA_CHAN_GIF);
    BOOT_EE_D2_CHCR &= ~BOOT_D2_CHCR_CLEAR_BIT;

    for (block = 0; block < BOOT_VRAM_CLEAR_BLOCKS; block++) {
        u64 dbp = (((pkt.bitbltbuf_val >> 32) + 1ULL) & 0x3FFFULL);

        pkt.bitbltbuf_val = (pkt.bitbltbuf_val & ~(0x3FFFULL << 32)) | (dbp << 32);
        FlushCache(0);
        SCE__sceDmaSendN(&BOOT_EE_D2_CHCR, &pkt, BOOT_GIF_CLEAR_QWORDS);
        SCE__sceGsSyncPath(0, 0);
    }

    return 0;
}

s32 Boot_GsDisplaySetup_002(void) {
    s32 env_tag;

    SCE__sceGsResetGraph(0, 1, 3, 1);
    GS_PRIV_BGCOLOR = 0ULL;
    g_AudioSystemState[0] = 0;

    sceGsSetDefDBuffDc(g_BootBuffer_009, (s16)g_AudioSystemState[0], 0x280, g_MathBuffer_001, 2, 0x30, 1);

    g_AmbientColorR = 0U;
    g_AmbientColorG = 0U;
    g_AmbientColorB = 0U;
    g_BootState_080 = 0U;
    g_BootState_071 = (u32)(g_BootState_026 & 0x1FF);
    g_BootState_072 = (u32)(g_BootState_027 & 0x1FF);

    g_BootState_030 = BOOT_GS_RGBAQ_DEFAULT;
    g_BootState_034 = BOOT_GS_RGBAQ_DEFAULT;
    g_BootState_028 = (g_BootState_028 & ~BOOT_GS_PRMODE_MASK) | BOOT_GS_PRMODE_INIT;
    g_BootState_029 = (g_BootState_029 & ~BOOT_GS_PRMODE_MASK) | BOOT_GS_PRMODE_INIT;
    g_BootState_031 = (g_BootState_031 & ~BOOT_GS_PRMODE_MASK) | BOOT_GS_PRMODE_INIT;
    g_BootState_032 = (g_BootState_032 & ~BOOT_GS_PRMODE_MASK) | BOOT_GS_PRMODE_INIT;
    g_BootState_033 = (g_BootState_033 & ~BOOT_GS_PRMODE_MASK) | BOOT_GS_PRMODE_INIT;
    g_BootState_035 = (g_BootState_035 & ~BOOT_GS_PRMODE_MASK) | BOOT_GS_PRMODE_INIT;

    g_BootState_047 = 5U;
    g_BootState_048 = 0U;
    g_BootState_049 = 0U;
    sceGsSetDefAlphaEnv(g_BootBuffer_016, 0);
    g_BootState_050 = BOOT_GS_GIFTAG_AD4_EOP;
    g_CoreState_038 = 0xE;
    g_BootState_051 = (g_BootState_051 & ~BOOT_GS_ALPHA_INIT_CLR) | BOOT_GS_ALPHA_INIT_SET;

    g_BootState_052 = 5U;
    g_BootState_053 = 0U;
    g_BootState_054 = 0U;
    SCE__sceGsSetDefAlphaEnv2(g_BootBuffer_017, 0);
    g_BootState_055 = BOOT_GS_GIFTAG_AD4_EOP;
    g_BootState_056 = 0xEULL;
    g_BootState_057 = (g_BootState_057 & ~BOOT_GS_ALPHA_INIT_CLR) | BOOT_GS_ALPHA_INIT_SET;

    FlushCache(0);
    env_tag = Core_ProcessStep_075(boot_sched_pack_arg(&g_BootState_047));
    Core_ProcessStep_060(env_tag);
    env_tag = Core_ProcessStep_075(boot_sched_pack_arg(&g_BootState_052));
    Core_ProcessStep_060(env_tag);

    g_BootState_036 = 9U;
    g_BootState_037 = 0U;
    g_BootState_038 = 0U;
    g_BootState_039 = 0U;
    g_BootState_040 = BOOT_GS_GIFTAG_AD8_EOP;
    g_BootState_041 = BOOT_GS_REGS_AD_ONLY;

    g_BootState_042 = 9U;
    g_BootState_043 = 0U;
    g_BootState_044 = 0U;
    g_BootState_045 = BOOT_GS_GIFTAG_AD8_EOP;
    g_BootState_046 = BOOT_GS_REGS_AD_ONLY;

    Boot_GsDisplaySetup_001(0, 0, 0, 0);

    g_BootState_070 = 1;
    g_MovieState_010 = AddIntcHandler(BOOT_INTC_VBLANK_START, Boot_ProcessStep_013, 0);
    SCE__SignalSemaSafe(BOOT_INTC_VBLANK_START);
    return 0;
}

s32 Boot_GsDisplaySetup_003(void) {
    while (Core_GsDisplaySetup_001(boot_sched_pack_arg(g_BootBuffer_019), 0) < 0) {
        FlushCache(0);
        SCE__sceGsSyncPath(0, 0);
        sceGsSyncV(0);
        g_BootState_062 = 0U;
    }

    Core_UpdateHelper_043();
    Core_GetOrSetField_026();
    Boot_GetOrSetField_003();
    Boot_ProcessStep_020();
    Input_ProcessStep_006();
    SCE__PollSemaSafe(BOOT_INTC_VBLANK_START);
    RemoveIntcHandler(BOOT_INTC_VBLANK_START, g_MovieState_010);
    Core_ProcessStep_055();
    Core_UpdateHelper_022();
    Core_GetOrSetField_021();
    Core_CdvdStreamOp_004();
    Boot_UpdateHelper_012();
    Boot_GetOrSetField_002();
    SCE__InitCrtHeap();
    return 0;
}

s32 Boot_GsDisplaySetup_004(void) {
    BootPacketRing *display_ring = boot_display_ring();
    BootPacketRing *render_ring = boot_render_ring();
    BootVifFlushPacket *vif_packets = boot_vif_packets();

    if (g_BootState_079 == 1U) {
        g_RenderViewContext ^= 1;
        Core_ProcessStep_074(&display_ring->frames[g_RenderViewContext][0], 0x100);
        Core_ProcessStep_074(&render_ring->frames[g_RenderViewContext][0], 0x100);
        Core_ProcessStep_076(
            boot_sched_pack_arg(&render_ring->frames[g_RenderViewContext][BOOT_PACKET_TAIL_OFF]),
            boot_sched_pack_arg(&vif_packets[g_RenderViewContext]),
            g_RenderViewContext);
        /* Core_ProcessStep_068 takes 0 args in binary; game_protos.h declares 3 s32 args. */
        Core_ProcessStep_068(0, 0, 0);
        Boot_ProcessStep_018();
    }

    if ((s32)g_BootGpState_003 >= 0) {
        Core_ProcessStep_060((s32)g_BootGpState_003);
        g_BootGpState_003 = (u32)-1;
    }

    WaitSema(g_BootState_075);
    g_BootGpState_002 = (u32)Core_ProcessStep_092(
        boot_sched_pack_arg(&render_ring->frames[g_RenderViewContext ^ 1][0]));
    if ((s32)g_BootGpState_002 >= 0) {
        Core_ProcessStep_060((s32)g_BootGpState_002);
        g_BootGpState_002 = (u32)-1;
    }
    SignalSema(g_BootState_075);

    g_BootGpState_001 = (u32)Core_ProcessStep_075(
        boot_sched_pack_arg(&display_ring->frames[g_RenderViewContext ^ 1][0]));
    if ((s32)g_BootGpState_001 >= 0) {
        Core_ProcessStep_060((s32)g_BootGpState_001);
        g_BootGpState_001 = (u32)-1;
    }

    g_BootState_067 = g_BootState_068 + EE_T0_COUNT;
    g_BootState_070 = 0;
    SleepThread();

    if (g_BootState_061 != 0U) {
        SCE__sceGsSyncPath(0, 0);
    }

    g_BootState_079 = (g_BootState_077 != 0U && g_BootState_078 == 0) ? 1U : 0U;

    if (g_BootState_079 == 1U) {
        g_BootState_058 ^= 1U;
    }

    g_BootState_059 ^= 1;

    if (g_BootState_079 == 1U) {
        u64 rgb = (u64)g_AmbientColorR |
                  ((u64)g_AmbientColorG << 8) |
                  ((u64)g_AmbientColorB << 16);

        g_BootState_030 = (g_BootState_030 & ~0x00FFFFFFULL) | rgb;
        g_BootState_034 = (g_BootState_034 & ~0x00FFFFFFULL) | rgb;
    }

    if (g_BootState_059 != 0) {
        Boot_ProcessStep_015(g_BootBuffer_014, g_BootBuffer_012);
        Boot_ProcessStep_014(g_BootBuffer_015, g_BootBuffer_013);
        SCE__GsSetDrawEnvRaw(g_BootBuffer_012, 0x800, 0x800, (g_BootState_062 == 0U) ? 1 : 0);
        SCE__GsSetDispEnvRaw(g_BootBuffer_013, 0x800, 0x800, (g_BootState_062 == 0U) ? 1 : 0);
    } else {
        Boot_ProcessStep_015(g_BootBuffer_014, g_BootBuffer_010);
        Boot_ProcessStep_014(g_BootBuffer_015, g_BootBuffer_011);
        SCE__GsSetDrawEnvRaw(g_BootBuffer_010, 0x800, 0x800, (g_BootState_062 == 0U) ? 1 : 0);
        SCE__GsSetDispEnvRaw(g_BootBuffer_011, 0x800, 0x800, (g_BootState_062 == 0U) ? 1 : 0);
    }

    g_BootState_060 = g_BootState_062;
    FlushCache(0);
    Boot_UpdateHelper_013();
    Boot_ProcessStep_017();
    return 0;
}

s32 Boot_ProcessStep_014(void *obj_a, void *obj_b) {
    memcpy(obj_a, obj_b, 0x80U);
    return boot_sched_pack_arg(obj_a);
}

s32 Boot_ProcessStep_015(void *obj_a, void *obj_b) {
    memcpy(obj_a, obj_b, 0x80U);
    return boot_sched_pack_arg(obj_a);
}

s32 Boot_UpdateHelper_013(void) {
    s32 res = Core_ProcessStep_059(2, boot_sched_cstr_to_s32("*"), 0, 0);

    g_BootGpState_003 = (u32)res;
    return res;
}

s32 Boot_GsDisplaySetup_005(void) {
    sceGsSwapDBuffDc(g_BootBuffer_009, g_BootState_059);
    return 0;
}
