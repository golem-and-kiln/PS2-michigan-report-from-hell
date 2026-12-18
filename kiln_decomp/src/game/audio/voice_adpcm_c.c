/* Voice ADPCM streaming driver, SIF/SD RPC initialization, and stream thread management. */

#include <stddef.h>
#include <string.h>

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "audio/voice_adpcm_c.h"
#include "sdk/ee_sdk.h"
#include "game_protos.h"

STATIC_ASSERT(offsetof(VoiceAdpcmDriver, spu2_mem_param_0) == 0x40, "voice_drv_spu2_param");
STATIC_ASSERT(offsetof(VoiceAdpcmDriver, rpc) == 0x280, "voice_drv_rpc");
STATIC_ASSERT(offsetof(VoiceAdpcmDriver, core0_vol_l) == 0x300, "voice_drv_vol");
STATIC_ASSERT(offsetof(VoiceAdpcmDriver, archive_handle) == 0x30C, "voice_drv_arch");
STATIC_ASSERT(offsetof(VoiceAdpcmDriver, init_flags) == 0x328, "voice_drv_flags");
STATIC_ASSERT(offsetof(VoiceAdpcmDriver, str_env) == 0x4C0, "voice_drv_strenv");
STATIC_ASSERT(offsetof(VoiceAdpcmStrEnv, chan_env) == 0x24, "voice_strenv_chan");
STATIC_ASSERT(sizeof(VoiceAdpcmChanEnv) == 0x74, "voice_chanenv_size");
STATIC_ASSERT(offsetof(VoiceAdpcmDriver, cd_bufs) == 0x884, "voice_drv_cdbufs");
STATIC_ASSERT(offsetof(VoiceAdpcmDriver, channels) == 0x900, "voice_drv_channels");
STATIC_ASSERT(sizeof(VoiceAdpcmChannel) == 0x34, "voice_channel_size");
STATIC_ASSERT(offsetof(VoiceAdpcmDriver, str_adpcm_handle) == 0xA38, "voice_drv_str_handle");
STATIC_ASSERT(offsetof(VoiceAdpcmDriver, stream_cmd) == 0xA40, "voice_drv_cmd");
STATIC_ASSERT(offsetof(VoiceAdpcmDriver, stream_thread_running) == 0xE00, "voice_drv_running");
STATIC_ASSERT(offsetof(VoiceAdpcmDriver, stream_pause_flag) == 0xE04, "voice_drv_pause");

static const u32 k_ChannelInitOffset[VOICE_ADPCM_MAX_CHANNELS] = {
    0U, 0U, 0U, 0U, 0U, 0U
};

static const u8 k_ChannelPreloadChunks[VOICE_ADPCM_MAX_CHANNELS] = {
    3U, 3U, 2U, 2U, 3U, 3U
};

static const s8 k_ChannelSpu2Core[VOICE_ADPCM_MAX_CHANNELS] = {
    0, 0, 1, 0, 0, 0
};

static void *voice_adpcm_ptr_from_s32(s32 addr_val) {
    uintptr_t raw_addr = (uintptr_t)(u32)addr_val;
    void *ptr = NULL;
    memcpy(&ptr, &raw_addr, sizeof(ptr));
    return ptr;
}

static s32 voice_adpcm_s32_from_ptr(const void *ptr) {
    uintptr_t raw_addr = 0U;
    memcpy(&raw_addr, &ptr, sizeof(ptr));
    return (s32)raw_addr;
}

static s32 voice_adpcm_bytes_to_sectors(s32 byte_count) {
    if (byte_count >= 0) {
        return (byte_count + 0x7FF) >> 11;
    }
    return (byte_count + 0x7FF) / VOICE_ADPCM_SECTOR_BYTES;
}

static void voice_adpcm_clear_stream_state(VoiceAdpcmDriver *drv) {
    drv->setup_status = 0U;
    drv->stop_req_mask = 0U;
    drv->pause_mask = 0U;
    drv->reserved_a68 = 0U;
    drv->running_mask = 0U;
    drv->playing_mask = 0U;
    drv->preload_mask = 0U;
    drv->ready_mask = 0U;
    drv->active_mask_a54 = 0U;
    drv->active_mask_a50 = 0U;
    drv->stream_cmd = VOICE_ADPCM_CMD_IDLE;
    drv->cmd_ch_mask = 0U;
}

s32 Audio_ProcessStep_082(s32 val_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e, s32 val_f, s32 val_g, s32 val_h) {
    VoiceAdpcmDriver *drv = voice_adpcm_ptr_from_s32(val_a);
    s32 result;

    WaitSema(drv->sd_sema_id);
    result = SCE__sceSdRemote(val_b, val_c, val_d, val_e, val_f, val_g, val_h, 0);
    SignalSema(drv->sd_sema_id);
    return result;
}

s32 Audio_SoundSystemDriver_002(s32 val_a) {
    VoiceAdpcmRpcState *rpc = voice_adpcm_ptr_from_s32(val_a);
    VoiceAdpcmSemaParam sema_param;
    s32 delay_count;

    memset(&sema_param, 0, sizeof(sema_param));
    sema_param.max_count = 1;
    sema_param.init_count = 1;
    rpc->rpc_sema_id = CreateSema(&sema_param);

    sceSifLoadModule("cdrom0:\\LIBSD.IRX;1", 0, 0);
    sceSifLoadModule("cdrom0:\\SDRDRV.IRX;1", 0, 0);
    sceSifLoadModule("cdrom0:\\MODMIDI.IRX;1", 0, 0);
    sceSifLoadModule("cdrom0:\\MODHSYN.IRX;1", 0, 0);
    sceSifLoadModule("cdrom0:\\MODSEIN.IRX;1", 0, 0);
    sceSifLoadModule("cdrom0:\\STRADPCM.IRX;1", 0, 0);
    sceSifLoadModule("cdrom0:\\SKSOUND.IRX;1", 0, 0);
    sceSifLoadModule("cdrom0:\\SKSADPCM.IRX;1", 0, 0);
    sceSifLoadModule("cdrom0:\\GHMSOUND.IRX;1", 0, 0);

    sceSifInitRpc(0);
    do {
        if (SCE__sceSifBindRpc(&rpc->client_data, VOICE_ADPCM_SIF_RPC_SID, 0) < 0) {
            while (1) {
            }
        }
        for (delay_count = VOICE_ADPCM_WAIT_ITERS; delay_count >= 0; delay_count--) {
        }
    } while (rpc->serve_func == 0);

    return 1;
}

s32 Audio_ProcessStep_083(s32 val_a, s32 val_b, s32 val_c) {
    VoiceAdpcmRpcState *rpc = voice_adpcm_ptr_from_s32(val_a);
    s32 recv_size;

    WaitSema(rpc->rpc_sema_id);
    recv_size = (((u32)val_b & 0x80000000U) != 0U) ? 0x40 : 0;
    if (((u32)val_b & 0x40000000U) != 0U) {
        SCE__sceSifCallRpc(&rpc->client_data, val_b, 0, voice_adpcm_ptr_from_s32(val_c), 0x40, rpc, recv_size, 0, 0);
    } else {
        rpc->rpc_val = val_c;
        SCE__sceSifCallRpc(&rpc->client_data, val_b, 0, rpc, 0x10, rpc, recv_size, 0, 0);
    }
    SignalSema(rpc->rpc_sema_id);
    return rpc->rpc_val;
}

s32 Audio_ProcessStep_084(s32 val_a) {
    VoiceAdpcmDriver *drv = voice_adpcm_ptr_from_s32(val_a);
    s32 spu2_mem_id;

    Audio_SoundSystemDriver_002(voice_adpcm_s32_from_ptr(&drv->rpc));
    Audio_SoundSystemDriver_001(val_a);
    Audio_ProcessStep_082(val_a, 1, 0x8000, 0, 0, 0, 0, 0);

    drv->core0_vol_l = 0x3FFF;
    drv->core0_vol_r = 0x3FFF;
    drv->core1_vol_l = 0x3FFF;
    drv->core1_vol_r = 0x3FFF;

    spu2_mem_id = SCE__sceSpu2MemInit(g_AudioBuffer_018, 0x20, 0);
    drv->spu2_mem_flag = 0;
    drv->spu2_mem_id = (s16)spu2_mem_id;
    drv->spu2_mem_param_1 = 0x100;

    Audio_ProcessStep_082(val_a, 1, 0x8130, 0, voice_adpcm_s32_from_ptr(&drv->spu2_mem_param_0), 0, 0, 0);
    Audio_ProcessStep_082(val_a, 1, 0x8130, 1, voice_adpcm_s32_from_ptr(&drv->spu2_mem_param_0), 0, 0, 0);

    drv->core_mem_0[0] = Audio_ProcessStep_082(val_a, 1, 0x8060, 0x1C00, 0, 0, 0, 0);
    drv->core_mem_1[0] = Audio_ProcessStep_082(val_a, 1, 0x8060, 0x1D00, 0, 0, 0, 0);
    drv->core_mem_0[1] = Audio_ProcessStep_082(val_a, 1, 0x8060, 0x1C01, 0, 0, 0, 0);
    drv->core_mem_1[1] = Audio_ProcessStep_082(val_a, 1, 0x8060, 0x1D01, 0, 0, 0, 0);

    Audio_ProcessStep_082(val_a, 1, 0x8070, 2, 1, 0, 0, 0);
    Audio_ProcessStep_082(val_a, 1, 0x8070, 3, 1, 0, 0, 0);
    Audio_ProcessStep_082(val_a, 1, 0x8070, 0xA, 0x880, 0, 0, 0);

    Audio_ProcessStep_082(val_a, 1, 0x8010, 0xB80, drv->core1_vol_l, 0, 0, 0);
    Audio_ProcessStep_082(val_a, 1, 0x8010, 0xC80, drv->core1_vol_r, 0, 0, 0);
    Audio_ProcessStep_082(val_a, 1, 0x8010, 0xB81, drv->core1_vol_l, 0, 0, 0);
    Audio_ProcessStep_082(val_a, 1, 0x8010, 0xC81, drv->core1_vol_r, 0, 0, 0);
    Audio_ProcessStep_082(val_a, 1, 0x8010, 0x980, drv->core0_vol_l, 0, 0, 0);
    Audio_ProcessStep_082(val_a, 1, 0x8010, 0xA80, drv->core0_vol_r, 0, 0, 0);
    Audio_ProcessStep_082(val_a, 1, 0x8010, 0x981, drv->core0_vol_l, 0, 0, 0);
    Audio_ProcessStep_082(val_a, 1, 0x8010, 0xA81, drv->core0_vol_r, 0, 0, 0);

    drv->init_flags = VOICE_ADPCM_INIT_READY;
    return 1;
}

s32 Audio_SoundSystemDriver_003(s32 val_a, s32 val_b) {
    (void)val_a;
    if ((s8)val_b != 0) {
        return SCE__sceSkSsHSYNTH_Control(0, 0x71, 0);
    }
    return SCE__sceSkSsHSYNTH_Control(0, 0x71, 1);
}

s32 Audio_SoundSystemDriver_004(s32 val_a, s32 val_b, s32 val_c, s32 val_d) {
    VoiceAdpcmDriver *drv = voice_adpcm_ptr_from_s32(val_a);
    u8 core = (u8)val_b;
    u8 enable = (u8)val_c;
    s16 depth = (s16)val_d;

    WaitSema(drv->sd_sema_id);
    if (enable == 0U) {
        SCE__sceSkSsSOUND_Control(3, 0x82, 0);
    } else {
        SCE__sceSkSsSOUND_Control(3, 0x82, 1);
    }
    SCE__sceSkSsSOUND_Control(3, 0x83, enable, 0, 0);
    SCE__sceSkSsSOUND_Control(3, 0x84, depth, depth);
    drv->reverb_enable[core] = (s8)val_c;
    drv->reverb_depth[core] = depth;
    SignalSema(drv->sd_sema_id);

    drv->core_mem_0[core] = Audio_ProcessStep_082(val_a, 1, 0x8060, 0x1C00 | core, 0, 0, 0, 0);
    drv->core_mem_1[core] = Audio_ProcessStep_082(val_a, 1, 0x8060, 0x1D00 | core, 0, 0, 0, 0);
    return 1;
}

s32 Audio_SoundSystemDriver_005(s32 val_a, s32 val_b) {
    VoiceAdpcmDriver *drv = voice_adpcm_ptr_from_s32(val_a);

    WaitSema(drv->sd_sema_id);
    if (val_b != 0) {
        SCE__sceSkSsSOUND_Control(3, 0x82, 1);
    } else {
        SCE__sceSkSsSOUND_Control(3, 0x82, 0);
    }
    return SignalSema(drv->sd_sema_id);
}

s32 Audio_ProcessStep_085(s32 val_a, s32 val_b, s32 val_c, s32 val_d) {
    VoiceAdpcmSifDmaData *dma = voice_adpcm_ptr_from_s32(val_a);
    s32 dma_id;

    dma->src = (u32)val_c;
    dma->dest = (u32)val_b;
    dma->size = (u32)val_d;
    dma->attr = 0U;
    FlushCache(0);
    dma_id = sceSifSetDma(dma, 1);
    while (sceSifDmaStat(dma_id) >= 0) {
    }
    return (dma_id == 0) ? -1 : 0;
}

s32 Audio_SoundSystemDriver_006(void *obj_a, s32 val_b) {
    VoiceAdpcmDriver *drv = obj_a;
    VoiceAdpcmSemaParam sema_param;
    s32 ch;
    s32 res;
    s32 excl0;
    s32 excl1;
    s32 th_id;

    if ((drv->init_flags & VOICE_ADPCM_INIT_READY) == 0U) {
        return 0;
    }

    scePrintf("[(START STREAM) :: IOP FREE MEMORY SIZE] -------------- 0x%x\n",
              SCE__sceSifQueryMaxFreeMemSize());
    for (ch = 0; ch < VOICE_ADPCM_MAX_CHANNELS; ch++) {
        scePrintf("[Channel %d :: IOP BUFFER SIZE] -------------- 0x%x\n",
                  ch + 1, g_AudioTable_001[ch]);
        scePrintf("[Channel %d :: IOP RING BUFFER SIZE] -------------- 0x%x\n",
                  ch + 1, g_AudioTable_002[ch]);
    }

    WaitSema(drv->sd_sema_id);
    if (SCE__sceSkSsSTRADPCM_Init() != 0) {
        scePrintf("[sceSkSsInitSTRADPCM] ERROR :: SIF RPC Initialize error!!\n");
    }
    SCE__sceSkSsSOUND_Control(0, 0x8F, 0x880);
    SCE__sceSkSsSOUND_Control(3, 0x80, 0x7F, 0x7F);

    drv->str_adpcm_handle = -1;
    drv->str_adpcm_handle = SCE__sceSkSsSTRADPCM_Bind(10, -1);
    if (drv->str_adpcm_handle == -101) {
        scePrintf("[sceSkSsBindSTRADPCM] ERROR :: ADPCM stream ID \x82\xaa\x8ew\x92\xe8\x94\xcd\x88\xcd\x8aO\n");
    }

    drv->str_track_handle = -1;
    drv->str_track_handle = SCE__sceSkSsSTRADPCM_Bind(5, drv->str_adpcm_handle);
    switch (drv->str_track_handle) {
        case 0:
            scePrintf("[sceSkSsBindTrackSTRADPCM] OK :: TrackID is %d\n", drv->str_track_handle);
            break;
        case -101:
            scePrintf("[sceSkSsBindTrackSTRADPCM] ERROR :: \216w\222\350\202\265\202\275\203g\203\211\203b\203N\202\315\212\371\202\311\223o\230^\202\263\202\352\202\304\202\242\202\351\n");
            break;
        case -201:
            scePrintf("[sceSkSsBindTrackSTRADPCM] ERROR :: \216w\222\350\202\265\202\275" "ADPCM\203X\203g\203\212\201[\203\200id\202\315\223o\230^\202\263\202\352\202\304\202\242\202\310\202\242\n");
            break;
        case -202:
            scePrintf("[sceSkSsBindTrackSTRADPCM] ERROR :: \216w\222\350\202\265\202\275" "TrackID\202\252\224\315\210\315\212O\n");
            break;
        default:
            scePrintf("[sceSkSsBindTrackSTRADPCM] UNKNOWN :: UNKNOWN\n");
            break;
    }

    res = SCE__sceSkSsSTRADPCM_Control(drv->str_track_handle, 0xE0, &drv->str_env);
    if (res == 0) {
        scePrintf("[sceSkSsInitEnvironmentSTRADPCM] OK :: StreamENV INIT\n");
    } else if (res == -102) {
        scePrintf("[sceSkSsInitEnvironmentSTRADPCM] ERROR :: \x8ew\x92\xe8\x82\xb5\x82\xbd\x88\xf8\x90\x94\x82\xaa\x95s\x90\xb3\n");
    } else {
        scePrintf("[sceSkSsInitEnvironmentSTRADPCM] UNKNOWN :: UNKNOWN\n");
    }

    drv->str_env.status_18 = 0;
    drv->str_env.init_1c = 1;
    for (ch = 0; ch < VOICE_ADPCM_MAX_CHANNELS; ch++) {
        Audio_ProcessStep_086(voice_adpcm_s32_from_ptr(drv), ch);
    }

    res = SCE__sceSkSsSTRADPCM_Control(drv->str_track_handle, 0xE1, &drv->str_env, 0x3F);
    if (res == 0) {
        scePrintf("[sceSkSsSetupSTRADPCM] OK :: \n");
    } else if (res == -102) {
        scePrintf("[sceSkSsSetupSTRADPCM] ERROR :: ADPCM\203X\203g\203\212\201[\203\200\212\302\213\253\202\252\217\211\212\372\211\273\202\263\202\352\202\304\202\242\202\310\202\242\n");
    } else if (res == -299) {
        scePrintf("[sceSkSsSetupSTRADPCM] ERROR :: \x8ew\x92\xe8\x82\xb5\x82\xbd\x88\xf8\x90\x94\x82\xaa\x95s\x90\xb3\n");
    } else {
        scePrintf("[sceSkSsSetupSTRADPCM] UNNOWN :: UNKNOWN\n");
    }

    voice_adpcm_clear_stream_state(drv);
    drv->stream_pause_flag = 0U;
    for (ch = 0; ch < 31; ch++) {
        drv->sub_slots[ch].active_00 = 0U;
        drv->sub_slots[ch].handle_04 = 0;
        drv->sub_slots[ch].active_08 = 0U;
    }
    drv->last_sub_flag = 0U;
    drv->last_sub_handle = 0;
    drv->last_sub_active = 0U;

    SCE__sceSkSsHSYNTH_Control(0, 0x70, 0x00F80000, 0x00800000);
    excl0 = SCE__sceSkSsHSYNTH_Status(0, 0x70, 0);
    if (excl0 == -102) {
        scePrintf("ExcludedVoice Core0: ERROR\n");
    } else {
        scePrintf("ExcludedVoice Core0: 0x%x\n", excl0);
    }
    excl1 = SCE__sceSkSsHSYNTH_Status(0, 0x70, 1);
    if (excl1 == -102) {
        scePrintf("ExcludedVoice Core1: ERROR\n");
    } else {
        scePrintf("ExcludedVoice Core1: 0x%x\n", excl1);
    }

    SignalSema(drv->sd_sema_id);

    memset(&sema_param, 0, sizeof(sema_param));
    sema_param.max_count = 1;
    sema_param.init_count = 1;
    g_AudioBuffer_001 = CreateSema(&sema_param);
    scePrintf("CreateSemaID :: %d\n", g_AudioBuffer_001);

    drv->archive_handle = val_b;
    drv->init_flags |= VOICE_ADPCM_INIT_STREAM;
    scePrintf("[gvgInitialize] :: START\n");

    th_id = Core_ThreadSemaManage_005(voice_adpcm_s32_from_ptr(Audio_UpdateHelper_067),
                                      0, 0x1B, voice_adpcm_s32_from_ptr(drv), 0, 0, 0, 0);
    if (th_id < 0) {
        return 0;
    }

    scePrintf("[IOP MAX MEMORY SIZE] -------------- 0x%x\n", SCE__sceSifQueryMemSize());
    scePrintf("[IOP FREE MEMORY SIZE] -------------- 0x%x\n", SCE__sceSifQueryMaxFreeMemSize());
    return 1;
}

s32 Audio_ProcessStep_086(s32 val_a, s32 val_b) {
    VoiceAdpcmDriver *drv = voice_adpcm_ptr_from_s32(val_a);
    void *voice_tbl_raw = g_AudioTable_003;
    const s8 *voice_tbl = voice_tbl_raw;
    VoiceAdpcmChannel *ch_info = &drv->channels[val_b];
    VoiceAdpcmChanEnv *ch_env = &drv->str_env.chan_env[val_b];
    VoiceAdpcmCdBuf *cd_buf = &drv->cd_bufs[val_b];
    s32 spu2_size;
    s32 ring_size;

    ch_info->cd_task_id = -1;
    ch_info->entry_id = -1;
    ch_info->state = VOICE_ADPCM_CH_STATE_IDLE;

    ch_env->spu2_core = k_ChannelSpu2Core[val_b];
    ch_env->pitch = 0x1000;
    ch_env->adsr1 = 0xFF;
    ch_env->adsr2 = (s16)0xDFCA;

    switch (val_b) {
        case 0:
            ch_env->voice_num = voice_tbl[val_b];
            ch_env->vol_l = 0x3998;
            ch_env->vol_r = 0;
            ch_env->stereo_flag = 1;
            break;
        case 1:
            ch_env->voice_num = voice_tbl[val_b];
            ch_env->vol_l = 0;
            ch_env->vol_r = 0x3998;
            ch_env->stereo_flag = 1;
            break;
        case 2:
            ch_env->voice_num = voice_tbl[val_b];
            ch_env->vol_l = 0x3998;
            ch_env->vol_r = 0x3998;
            ch_env->stereo_flag = 1;
            ch_env->pitch = 0x800;
            break;
        case 3:
            ch_env->voice_num = voice_tbl[val_b];
            ch_env->vol_l = 0x3998;
            ch_env->vol_r = 0x3998;
            ch_env->stereo_flag = 1;
            ch_env->adsr1 = 0xFF;
            ch_env->adsr2 = (s16)0xDFE2;
            break;
        case 4:
        case 5:
            ch_env->voice_num = voice_tbl[val_b];
            ch_env->vol_l = 0x3998;
            ch_env->vol_r = 0x3998;
            ch_env->stereo_flag = 0;
            break;
        default:
            break;
    }

    spu2_size = (s32)g_AudioTable_001[val_b];
    ch_env->spu2_addr = SCE__sceSpu2MemAllocate(spu2_size);
    if (ch_env->spu2_addr == -1) {
        scePrintf("SK :: SPU2 Allocate ERROR\n");
    }
    ch_env->spu2_size = spu2_size;
    ch_env->spu2_pos = 0;

    scePrintf("CH:%d [Before IOP MEMORY SIZE] ----- 0x%x\n", val_b, SCE__sceSifQueryMaxFreeMemSize());

    ring_size = (s32)g_AudioTable_002[val_b];
    ch_env->iop_ring_buf = SCE__sceSifAllocSysMemory(0, ring_size, 0);
    if (ch_env->iop_ring_buf == 0) {
        scePrintf("SK :: IOP Allocate ERROR --- RingBuffer [ch-%d]\n", val_b);
    }
    ch_env->iop_ring_size = ring_size;
    ch_env->iop_ring_pos = 0;

    ch_env->iop_trans_buf = SCE__sceSifAllocSysMemory(0, spu2_size, 0);
    ch_env->iop_trans_size = spu2_size;
    ch_env->iop_trans_pos = 0;
    if (ch_env->iop_trans_buf == 0) {
        scePrintf("SK :: IOP Allocate ERROR --- TransBuffer\n");
    }

    scePrintf("CH:%d [After IOP MEMORY SIZE] ----- 0x%x\n", val_b, SCE__sceSifQueryMaxFreeMemSize());

    cd_buf->base_offset = (s32)k_ChannelInitOffset[val_b];
    cd_buf->buf_size = spu2_size;
    cd_buf->free_bytes = 0;
    return 0;
}

s32 Audio_GetOrSetField_101(void *obj_a) {
    VoiceAdpcmDriver *drv = obj_a;

    if ((drv->init_flags & VOICE_ADPCM_INIT_STREAM) != 0U) {
        drv->stream_thread_running = 0;
        drv->stream_pause_flag = 0U;
    }
    return 0;
}

s32 Audio_SoundSystemDriver_007(void *obj_a, s32 val_b) {
    VoiceAdpcmDriver *drv = obj_a;
    s32 ch;
    s32 res;

    if ((drv->init_flags & VOICE_ADPCM_INIT_STREAM) == 0U) {
        return 0;
    }

    drv->stream_thread_running = 0;
    drv->stream_pause_flag = 0U;
    Core_ProcessStep_088(voice_adpcm_ptr_from_s32(val_b), 0, 0, 0);
    WaitSema(drv->sd_sema_id);

    if (drv->playing_mask != 0U) {
        Audio_SoundSystemDriver_009(drv);
        Core_ProcessStep_088(voice_adpcm_ptr_from_s32(val_b), 0, 0, 0);
        Audio_SoundSystemDriver_010(drv);
        SCE__sceSkSsSTRADPCM_Control(drv->str_track_handle, 0xEF, &drv->str_env, drv->playing_mask);
    }

    for (ch = 0; ch < VOICE_ADPCM_MAX_CHANNELS; ch++) {
        if (drv->channels[ch].cd_task_id != -1) {
            while (Core_UpdateHelper_016(drv->channels[ch].cd_task_id) == 0) {
                Core_ProcessStep_088(voice_adpcm_ptr_from_s32(val_b), 0, 0, 0);
            }
        }
    }

    voice_adpcm_clear_stream_state(drv);

    res = SCE__sceSkSsSTRADPCM_Control(drv->str_track_handle, 0xE2, &drv->str_env);
    if (res == 0) {
        scePrintf("[sceSkSsUnsetupSTRADPCM] OK ::   \x90\xb3\x8f\xed\x8fI\x97\xb9  \n");
    } else if (res == -102) {
        scePrintf("[sceSkSsUnsetupSTRADPCM] ERROR :: \x8ew\x92\xe8\x82\xb5\x82\xbd\x88\xf8\x90\x94\x82\xaa\x95s\x90\xb3  \n");
    }

    res = SCE__sceSkSsSTRADPCM_Unbind(5, drv->str_track_handle);
    if (res == 0) {
        scePrintf("[sceSkSsUnbindTrackSTRADPCM] OK ::  \x90\xb3\x8f\xed\x8fI\x97\xb9  \n");
    } else if (res == -101) {
        scePrintf("[sceSkSsUnbindTrackSTRADPCM] ERROR ::  \216w\222\350\202\265\202\275\203g\203\211\203b\203N" "id\202\252\224\315\210\315\212O  \n");
    } else if (res == -201) {
        scePrintf("[sceSkSsUnbindTrackSTRADPCM] ERROR :: \216w\222\350\202\265\202\275\203g\203\211\203b\203N" "id\202\315\223o\230^\202\263\202\352\202\304\202\242\202\310\202\242  \n");
    }

    res = SCE__sceSkSsSTRADPCM_Unbind(10, drv->str_adpcm_handle);
    if (res == 0) {
        scePrintf("[sceSkSsUnbindSTRADPCM] OK ::   \220\263\217\355\217I\227\271  \n");
    } else if (res == -101) {
        scePrintf("[sceSkSsUnbindSTRADPCM] ERROR ::  \216w\222\350\202\265\202\275" "ADPCM\203X\203g\203\212\201[\203\200" "id\202\252\224\315\210\315\212O  \n");
    }

    drv->str_track_handle = -1;
    drv->str_adpcm_handle = -1;

    for (ch = 0; ch < VOICE_ADPCM_MAX_CHANNELS; ch++) {
        SCE__sceSpu2MemFree(drv->str_env.chan_env[ch].spu2_addr);
        if (SCE__SifLoadElfPart(drv->str_env.chan_env[ch].iop_trans_buf) < 0) {
            scePrintf("SK :: EE FreeMemory FAILED\n");
        }
        if (SCE__SifLoadElfPart(drv->str_env.chan_env[ch].iop_ring_buf) < 0) {
            scePrintf("SK :: IOP FreeMemory FAILED\n");
        }
    }

    scePrintf("[IOP MAX MEMORY SIZE] -------------- 0x%x\n", SCE__sceSifQueryMemSize());
    scePrintf("[IOP FREE MEMORY SIZE] -------------- 0x%x\n", SCE__sceSifQueryMaxFreeMemSize());
    DeleteSema(g_AudioBuffer_001);
    SCE__sceSkSsSTRADPCM_Quit();
    SignalSema(drv->sd_sema_id);
    Core_GsDisplaySetup_001(drv->archive_handle, 0);
    drv->init_flags &= ~VOICE_ADPCM_INIT_STREAM;
    scePrintf("[gvgTerminate] :: END\n");
    return 1;
}

void Audio_UpdateHelper_067(void *obj_a) {
    VoiceAdpcmThreadArg *arg = obj_a;

    Audio_SoundSystemDriver_008(arg->drv_ptr, voice_adpcm_s32_from_ptr(arg));
    Core_ProcessStep_087(arg);
}

static void voice_adpcm_poll_spu2_voices(VoiceAdpcmDriver *drv) {
    void *voice_tbl_raw = g_AudioTable_003;
    const s8 *voice_tbl = voice_tbl_raw;
    s32 ch;

    for (ch = 0; ch < VOICE_ADPCM_MAX_CHANNELS; ch++) {
        u32 bit = 1U << ch;
        if (((drv->running_mask & bit) != 0U) && (drv->channels[ch].state == VOICE_ADPCM_CH_STATE_EOF)) {
            s32 reg_addr = 0x500 | ((s32)voice_tbl[ch] << 1) | (s32)k_ChannelSpu2Core[ch];
            drv->channels[ch].spu2_vol_status = (u16)Audio_ProcessStep_082(
                voice_adpcm_s32_from_ptr(drv), 1, 0x8020, reg_addr, 0, 0, 0, 0);
            if (drv->channels[ch].spu2_vol_status == 0U) {
                drv->channels[ch].state = VOICE_ADPCM_CH_STATE_STOP;
            }
        }
    }
}

static void voice_adpcm_process_preload(VoiceAdpcmDriver *drv) {
    u32 done_mask = 0U;
    s32 ch;
    s32 res;

    if (drv->preload_mask == 0U) {
        return;
    }

    for (ch = 0; ch < VOICE_ADPCM_MAX_CHANNELS; ch++) {
        u32 bit = 1U << ch;
        if (((drv->preload_mask & bit) != 0U) && (Core_UpdateHelper_016(drv->channels[ch].cd_task_id) != 0)) {
            done_mask |= bit;
            drv->channels[ch].cd_task_id = -1;
            drv->cd_bufs[ch].free_bytes = (s32)g_AudioTable_001[ch];
            drv->channels[ch].bytes_read += drv->channels[ch].chunk_bytes;
            drv->preload_mask &= ~done_mask;
        }
    }

    if (done_mask == 0U) {
        return;
    }

    res = SCE__sceSkSsSTRADPCM_Control(drv->str_track_handle, 0xE5, &drv->str_env, done_mask);
    if (res == 0) {
        drv->playing_mask |= done_mask;
        drv->ready_mask |= done_mask;
    } else if (res == -102) {
        scePrintf("[sceSkSsPreloadSTRADPCM] ERROR :: \203v\203\212\203\215\201[\203h\215\317\202\335\201A\202\240\202\351\202\242\202\315\211\211\221t\222\206\202\314" "ADPCM\203X\203g\203\212\201[\203\200\212\302\213\253\202\252\216w\222\350\202\263\202\352\202\275 \n");
    } else if (res == -299) {
        scePrintf("[sceSkSsPreloadSTRADPCM] ERROR :: \x8ew\x92\xe8\x82\xb5\x82\xbd\x88\xf8\x90\x94\x82\xaa\x95s\x90\xb3\n");
    } else {
        scePrintf("[sceSkSsPreloadSTRADPCM] UNKNOWN :: This command is wrong...\n");
    }
}

static void voice_adpcm_process_ready(VoiceAdpcmDriver *drv) {
    u32 send_mask = 0U;
    s32 ch;

    if (drv->ready_mask == 0U) {
        return;
    }

    for (ch = 0; ch < VOICE_ADPCM_MAX_CHANNELS; ch++) {
        u32 bit = 1U << ch;
        if (((drv->ready_mask & bit) != 0U) && ((u8)Audio_ProcessStep_100(voice_adpcm_s32_from_ptr(drv), ch) == 1U)) {
            send_mask |= bit;
            drv->ready_mask &= ~send_mask;
            if ((drv->active_mask_a50 & bit) != 0U) {
                send_mask &= ~bit;
                drv->active_mask_a54 |= bit;
            } else {
                send_mask |= drv->active_mask_a54;
                drv->active_mask_a54 = 0U;
                drv->active_mask_a50 = 0U;
            }
        }
    }

    if ((drv->active_mask_a50 != drv->active_mask_a54) && (send_mask != 0U)) {
        Audio_ProcessStep_089(voice_adpcm_s32_from_ptr(drv), 3, (s32)send_mask);
    }
}

static void voice_adpcm_handle_stop_requests(VoiceAdpcmDriver *drv) {
    s32 ch;
    s32 res;

    for (ch = 0; ch < VOICE_ADPCM_MAX_CHANNELS; ch++) {
        if (drv->channels[ch].state == VOICE_ADPCM_CH_STATE_STOP) {
            scePrintf("ch -> %d :: \x89\x89\x91t\x92\xe2\x8e~\x97v\x8b\x81\n", ch);
            drv->stop_req_mask |= 1U << ch;
            drv->channels[ch].state = VOICE_ADPCM_CH_STATE_IDLE;
        }
    }

    if (drv->stop_req_mask == 0U) {
        return;
    }

    res = SCE__sceSkSsSTRADPCM_Control(drv->str_track_handle, 0xEF, &drv->str_env);
    if (res == 0) {
        for (ch = 0; ch < VOICE_ADPCM_MAX_CHANNELS; ch++) {
            if ((drv->stop_req_mask & (1U << ch)) != 0U) {
                scePrintf("ch -> %d :: \x89\x89\x91t\x92\xe2\x8e~\n", ch);
                drv->channels[ch].state = VOICE_ADPCM_CH_STATE_IDLE;
            }
        }
    } else if (res == -102) {
        scePrintf("[sceSkSsTerminateSTRADPCM] ERROR :: \221\316\217\333\202\314" "ADPCM\203X\203g\203\212\201[\203\200\203`\203\203\203\223\203l\203\213\202\252\203v\203\212\203\215\201[\203h\202\263\202\352\202\304\202\242\202\310\202\242\n",
                  drv->stop_req_mask);
    } else if (res == -299) {
        scePrintf("[sceSkSsTerminateSTRADPCM] ERROR :: \x8ew\x92\xe8\x82\xb5\x82\xbd\x88\xf8\x90\x94\x82\xaa\x95s\x90\xb3\n");
    } else {
        scePrintf("[sceSkSsTerminateSTRADPCM] UNKNOWN :: This command is wrong...\n");
    }

    if (drv->stop_req_mask != 0U) {
        Audio_ProcessStep_091(voice_adpcm_s32_from_ptr(drv), (s32)drv->stop_req_mask);
        drv->playing_mask &= ~drv->stop_req_mask;
        drv->running_mask &= ~drv->stop_req_mask;
        drv->stop_req_mask = 0U;
    }
}

s32 Audio_SoundSystemDriver_008(void *obj_a, s32 val_b) {
    VoiceAdpcmDriver *drv = obj_a;
    s32 ch;
    s32 res;

    drv->stream_thread_running = 1;
    while (drv->stream_thread_running != 0) {
        voice_adpcm_poll_spu2_voices(drv);
        WaitSema(drv->sd_sema_id);
        Audio_SoundSystemDriver_011(voice_adpcm_s32_from_ptr(drv));
        voice_adpcm_process_preload(drv);
        voice_adpcm_process_ready(drv);

        switch (drv->stream_cmd) {
            case VOICE_ADPCM_CMD_IDLE:
                voice_adpcm_handle_stop_requests(drv);
                break;
            case VOICE_ADPCM_CMD_SET_ATTR:
                Audio_ProcessStep_092(voice_adpcm_s32_from_ptr(drv));
                SCE__sceSkSsSTRADPCM_Control(drv->str_track_handle, 7, &drv->str_env, drv->cmd_ch_mask);
                break;
            case VOICE_ADPCM_CMD_PRELOAD:
                if ((drv->playing_mask & drv->cmd_ch_mask) == 0U) {
                    Audio_ProcessStep_087(drv, (s32)drv->cmd_ch_mask);
                }
                break;
            case VOICE_ADPCM_CMD_START:
                if ((drv->cmd_ch_mask & drv->playing_mask) == drv->cmd_ch_mask) {
                    res = SCE__sceSkSsSTRADPCM_Control(drv->str_track_handle, 1, &drv->str_env);
                    if (res == 0) {
                        scePrintf("ChBit --- > 0x%x :: \x89\x89\x91t\x8aJ\x8en\n", drv->cmd_ch_mask);
                        drv->running_mask |= drv->cmd_ch_mask;
                    } else if (res == -102) {
                        scePrintf("[sceSkSsStartSTRADPCM] ERROR :: \221\316\217\333\202\314" "ADPCM\203X\203g\203\212\201[\203\200\203`\203\203\203\223\203l\203\213\202\252\203v\203\212\203\215\201[\203h\202\263\202\352\202\304\202\242\202\310\202\242\n");
                    } else if (res == -299) {
                        scePrintf("[sceSkSsStartSTRADPCM] ERROR :: \x8ew\x92\xe8\x82\xb5\x82\xbd\x88\xf8\x90\x94\x82\xaa\x95s\x90\xb3\n");
                    } else {
                        scePrintf("[sceSkSsStartSTRADPCM] UNKNOWN :: This command is wrong...\n");
                    }
                }
                break;
            case VOICE_ADPCM_CMD_STOP:
                if ((drv->cmd_ch_mask & drv->playing_mask) == drv->cmd_ch_mask) {
                    for (ch = 0; ch < VOICE_ADPCM_MAX_CHANNELS; ch++) {
                        if ((drv->cmd_ch_mask & (1U << ch)) != 0U) {
                            drv->channels[ch].state = VOICE_ADPCM_CH_STATE_STOP;
                        }
                    }
                }
                break;
            case VOICE_ADPCM_CMD_PAUSE_TOGGLE:
                if ((drv->cmd_ch_mask & drv->playing_mask) == drv->cmd_ch_mask) {
                    if ((drv->cmd_ch_mask & drv->pause_mask) == drv->cmd_ch_mask) {
                        SCE__sceSkSsSTRADPCM_Control(drv->str_track_handle, 0x89, &drv->str_env);
                        drv->pause_mask &= ~drv->cmd_ch_mask;
                    } else {
                        SCE__sceSkSsSTRADPCM_Control(drv->str_track_handle, 0x81, &drv->str_env);
                        drv->pause_mask |= drv->cmd_ch_mask;
                    }
                }
                break;
            default:
                break;
        }

        drv->stream_cmd = VOICE_ADPCM_CMD_IDLE;
        drv->cmd_ch_mask = 0U;
        Audio_SoundSystemDriver_009(drv);
        SignalSema(drv->sd_sema_id);
        Core_ProcessStep_088(voice_adpcm_ptr_from_s32(val_b), 0, 0, 0);
        WaitSema(drv->sd_sema_id);
        Audio_SoundSystemDriver_010(drv);
        SignalSema(drv->sd_sema_id);
    }

    Core_ProcessStep_088(voice_adpcm_ptr_from_s32(val_b), 0, 0, 0);
    return Audio_SoundSystemDriver_007(drv, val_b);
}

s32 Audio_ProcessStep_087(void *obj_a, s32 val_b) {
    VoiceAdpcmDriver *drv = obj_a;
    s32 ch;

    drv->preload_mask |= (u32)val_b;
    for (ch = 0; ch < VOICE_ADPCM_MAX_CHANNELS; ch++) {
        if ((val_b & (1 << ch)) != 0) {
            VoiceAdpcmChannel *ch_info = &drv->channels[ch];
            s32 buf_size = (s32)g_AudioTable_001[ch];
            s32 sectors;

            ch_info->bytes_read = 0;
            ch_info->chunk_bytes = buf_size;
            if (ch_info->total_bytes < ch_info->chunk_bytes) {
                ch_info->chunk_bytes = ch_info->total_bytes - ch_info->bytes_read;
            }
            sectors = voice_adpcm_bytes_to_sectors(ch_info->chunk_bytes);
            ch_info->cd_task_id = Core_ProcessStep_064(
                voice_adpcm_ptr_from_s32(drv->archive_handle),
                ch_info->entry_id, ch_info->cur_sector, sectors,
                &drv->cd_bufs[ch], 1, 0, 0);
            ch_info->cur_sector += sectors;
            drv->cd_bufs[ch].free_bytes = 0;
            ch_info->state = VOICE_ADPCM_CH_STATE_ACTIVE;
            ch_info->err_count = 0;
            if (ch_info->total_bytes < (s32)g_AudioTable_002[ch]) {
                s32 rem = ch_info->total_bytes % buf_size;
                s32 quot = ch_info->total_bytes / buf_size;
                ch_info->transfer_chunks = (u8)(quot + ((rem != 0) ? 1 : 0));
            } else {
                ch_info->transfer_chunks = k_ChannelPreloadChunks[ch];
            }
            ch_info->transfer_count = 0;
        }
    }
    return 0;
}

s32 Audio_SoundSystemDriver_009(void *obj_a) {
    VoiceAdpcmDriver *drv = obj_a;
    s32 ch;

    if (drv->playing_mask == 0U) {
        return 0;
    }

    for (ch = 0; ch < VOICE_ADPCM_MAX_CHANNELS; ch++) {
        if ((drv->playing_mask & (1U << ch)) != 0U) {
            Audio_ProcessStep_088(voice_adpcm_s32_from_ptr(drv), ch);
        }
    }
    return SCE__sceSkSsSTRADPCM_Control(drv->str_track_handle, 0xEC, &drv->str_env);
}

s32 Audio_ProcessStep_088(s32 val_a, s32 val_b) {
    VoiceAdpcmDriver *drv = voice_adpcm_ptr_from_s32(val_a);
    VoiceAdpcmCdBuf *cd_buf = &drv->cd_bufs[val_b];
    VoiceAdpcmChannel *ch_info = &drv->channels[val_b];
    s32 sectors;

    if (cd_buf->free_bytes != 0) {
        return 0;
    }
    if (ch_info->state != VOICE_ADPCM_CH_STATE_ACTIVE) {
        return 0;
    }

    if (ch_info->bytes_read >= ch_info->total_bytes) {
        if (ch_info->loop_flag == 1) {
            ch_info->cur_sector = 0;
            ch_info->bytes_read = 0;
        } else {
            ch_info->state = VOICE_ADPCM_CH_STATE_EOF;
            return 0;
        }
    }

    if (ch_info->cd_task_id == -1) {
        s32 buf_size = (s32)g_AudioTable_001[val_b];
        ch_info->chunk_bytes = buf_size;
        if (ch_info->total_bytes < ch_info->bytes_read + ch_info->chunk_bytes) {
            ch_info->chunk_bytes = ch_info->total_bytes - ch_info->bytes_read;
        }
        sectors = voice_adpcm_bytes_to_sectors(ch_info->chunk_bytes);
        ch_info->cd_task_id = Core_ProcessStep_064(
            voice_adpcm_ptr_from_s32(drv->archive_handle),
            ch_info->entry_id, ch_info->cur_sector, sectors,
            cd_buf, 1, 1, 0);
        ch_info->cur_sector += sectors;
    } else if (Core_UpdateHelper_016(ch_info->cd_task_id) != 0) {
        ch_info->cd_task_id = -1;
        cd_buf->free_bytes = (s32)g_AudioTable_001[val_b];
        ch_info->bytes_read += ch_info->chunk_bytes;
        if (ch_info->bytes_read >= ch_info->total_bytes) {
            if (ch_info->loop_flag == 1) {
                ch_info->cur_sector = 0;
                ch_info->bytes_read = 0;
            } else {
                ch_info->state = VOICE_ADPCM_CH_STATE_EOF;
            }
        }
    }

    return 0;
}

s32 Audio_SoundSystemDriver_010(void *obj_a) {
    VoiceAdpcmDriver *drv = obj_a;
    s32 status;
    s32 ch;

    if (drv->playing_mask == 0U) {
        return 0;
    }

    status = SCE__sceSkSsSTRADPCM_Control(drv->str_track_handle, 0xED, &drv->str_env);
    if (status == -102) {
        scePrintf("[sceSkSsSyncSTRADPCM] \223]\221\227\212m\224F\203G\203\211\201[ :: \211\322\223\255\202\265\202\304\202\242\202\351" "ADPCM\203X\203g\203\212\201[\203\200\202\252\202\320\202\306\202\302\202\340\202\310\202\242\n");
    } else if (status == -299) {
        scePrintf("[sceSkSsSyncSTRADPCM] \223]\221\227\212m\224F\203G\203\211\201[ :: \216w\222\350\202\265\202\275\210\370\220\224\202\252\225s\220\263\n");
    } else if (status > 0) {
        for (ch = 0; ch < VOICE_ADPCM_MAX_CHANNELS; ch++) {
            if ((status & (1 << ch)) != 0) {
                drv->channels[ch].err_count++;
            }
        }
    }
    return status;
}
