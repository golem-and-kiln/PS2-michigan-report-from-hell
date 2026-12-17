#ifndef AUDIO_VOICE_ADPCM_C_H
#define AUDIO_VOICE_ADPCM_C_H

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

#define VOICE_ADPCM_MAX_CHANNELS      6
#define VOICE_ADPCM_SECTOR_BYTES      0x800
#define VOICE_ADPCM_SIF_RPC_SID       0x00037564
#define VOICE_ADPCM_WAIT_ITERS        0x2710

#define VOICE_ADPCM_INIT_READY        0x00000001U
#define VOICE_ADPCM_INIT_STREAM       0x00000008U

#define VOICE_ADPCM_CH_STATE_IDLE     (-2)
#define VOICE_ADPCM_CH_STATE_ACTIVE   0
#define VOICE_ADPCM_CH_STATE_EOF      1
#define VOICE_ADPCM_CH_STATE_STOP     3

#define VOICE_ADPCM_CMD_IDLE          0U
#define VOICE_ADPCM_CMD_SET_ATTR      1U
#define VOICE_ADPCM_CMD_PRELOAD       2U
#define VOICE_ADPCM_CMD_START         3U
#define VOICE_ADPCM_CMD_STOP          4U
#define VOICE_ADPCM_CMD_PAUSE_TOGGLE  5U

typedef struct VoiceAdpcmSemaParam {
    s32 status;
    s32 max_count;
    s32 init_count;
    s32 num_wait_threads;
    u32 attr;
    u32 option;
} VoiceAdpcmSemaParam;

typedef struct VoiceAdpcmSifDmaData {
    u32 src;
    u32 dest;
    u32 size;
    u32 attr;
} VoiceAdpcmSifDmaData;

typedef struct VoiceAdpcmRpcState {
    s32 rpc_val;
    u8 reserved_04[0x3C];
    u8 client_data[0x24];
    s32 serve_func;
    s32 rpc_sema_id;
} VoiceAdpcmRpcState;

typedef struct VoiceAdpcmChanEnv {
    s8 spu2_core;
    s8 voice_num;
    s8 stereo_flag;
    u8 reserved_03;
    s16 vol_l;
    s16 vol_r;
    s16 pitch;
    u8 reserved_0a[2];
    s16 adsr1;
    s16 adsr2;
    s32 spu2_addr;
    s32 spu2_size;
    s32 spu2_pos;
    s32 iop_ring_buf;
    s32 iop_ring_size;
    s32 iop_ring_pos;
    s32 iop_trans_buf;
    s32 iop_trans_size;
    s32 iop_trans_pos;
    u8 reserved_34[0x40];
} VoiceAdpcmChanEnv;

typedef struct VoiceAdpcmStrEnv {
    u8 reserved_00[0x18];
    s32 status_18;
    s32 init_1c;
    u8 reserved_20[4];
    VoiceAdpcmChanEnv chan_env[VOICE_ADPCM_MAX_CHANNELS];
    u8 reserved_2dc[0xE8];
} VoiceAdpcmStrEnv;

typedef struct VoiceAdpcmCdBuf {
    s32 base_offset;
    s32 buf_size;
    s32 free_bytes;
    s32 reserved_0c;
} VoiceAdpcmCdBuf;

typedef struct VoiceAdpcmChannel {
    s32 entry_id;
    s32 cd_task_id;
    s32 total_bytes;
    s32 bytes_read;
    s32 cur_sector;
    s32 chunk_bytes;
    u8 reserved_18[0xC];
    s8 loop_flag;
    s8 state;
    u8 reserved_26;
    s8 err_count;
    u8 transfer_chunks;
    u8 reserved_29[3];
    s32 transfer_count;
    u16 spu2_vol_status;
    u16 reserved_32;
} VoiceAdpcmChannel;

typedef struct VoiceAdpcmSubSlot {
    u8 active_00;
    u8 reserved_01[3];
    s32 handle_04;
    u8 active_08;
    u8 reserved_09[0x13];
} VoiceAdpcmSubSlot;

typedef struct VoiceAdpcmDriver {
    u8 reserved_00[0x40];
    s32 spu2_mem_param_0;
    s32 spu2_mem_param_1;
    s16 spu2_mem_id;
    s16 spu2_mem_flag;
    u8 reserved_4c[0x234];
    VoiceAdpcmRpcState rpc;
    u8 reserved_2ec[0x14];
    s16 core0_vol_l;
    s16 core0_vol_r;
    s16 core1_vol_l;
    s16 core1_vol_r;
    u8 reserved_308[4];
    s32 archive_handle;
    s8 reverb_enable[2];
    s16 reverb_depth[2];
    u8 reserved_316[2];
    s32 core_mem_0[2];
    s32 core_mem_1[2];
    u32 init_flags;
    s32 sd_sema_id;
    u8 reserved_330[0x190];
    VoiceAdpcmStrEnv str_env;
    VoiceAdpcmCdBuf cd_bufs[VOICE_ADPCM_MAX_CHANNELS];
    u8 reserved_8e4[0x1C];
    VoiceAdpcmChannel channels[VOICE_ADPCM_MAX_CHANNELS];
    s32 str_adpcm_handle;
    s32 str_track_handle;
    u8 stream_cmd;
    u8 reserved_a41[3];
    u32 cmd_ch_mask;
    u8 reserved_a48[8];
    u32 active_mask_a50;
    u32 active_mask_a54;
    u32 playing_mask;
    u32 running_mask;
    u32 stop_req_mask;
    u32 pause_mask;
    u32 reserved_a68;
    u32 setup_status;
    u32 preload_mask;
    u32 ready_mask;
    u8 reserved_a78[0x18];
    VoiceAdpcmSubSlot sub_slots[31];
    u8 last_sub_flag;
    u8 reserved_df5[3];
    s32 last_sub_handle;
    u8 last_sub_active;
    u8 reserved_dfd[3];
    s32 stream_thread_running;
    u8 stream_pause_flag;
    u8 reserved_e05[3];
} VoiceAdpcmDriver;

typedef struct VoiceAdpcmThreadArg {
    s32 reserved_00;
    void *drv_ptr;
} VoiceAdpcmThreadArg;

#endif /* AUDIO_VOICE_ADPCM_C_H */
