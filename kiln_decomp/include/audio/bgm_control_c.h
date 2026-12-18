#ifndef AUDIO_BGM_CONTROL_C_H
#define AUDIO_BGM_CONTROL_C_H

#include "common.h"

typedef struct BgmStreamChannel {
    s32 track_id;
    u8 reserved_04[0x04];
    s32 data_size;
    s32 stream_pos_0c;
    s32 sector_count;
    s32 read_offset_14;
    u8 reserved_18[0x0C];
    u8 track_flag_24;
    s8 status_25;
    u8 reserved_26[0x01];
    s8 cur_block_27;
    s8 num_blocks_28;
    u8 reserved_29[0x07];
    s16 handle_30;
    u8 reserved_32[0x02];
} BgmStreamChannel;

typedef struct BgmTransferChannel {
    u8 reserved_00[0x6B];
    u8 state_flags;
    s16 vol_left;
    s16 vol_right;
    s16 fade_rate;
    u8 reserved_72[0x02];
} BgmTransferChannel;

typedef struct BgmCmdQueueEntry {
    s16 vol_left;
    s16 vol_right;
    s16 fade_rate;
    u8 reserved_06[0x06];
    u8 cmd;
    u8 reserved_0d[0x03];
    s32 arg;
    u8 timer;
    u8 reserved_15[0x07];
} BgmCmdQueueEntry;

typedef struct BgmStreamController {
    u8 reserved_000[0x30C];
    s32 archive_handle_30c;
    u8 reserved_310[0x18];
    u32 flags_328;
    u8 reserved_32c[0x150];
    BgmTransferChannel transfer[6];
    u8 reserved_734[0x1CC];
    BgmStreamChannel channels[6];
    u8 reserved_a38[0x04];
    s32 str_adpcm_handle;
    s8 active_cmd;
    u8 reserved_a41[0x03];
    s32 active_arg;
    s16 active_fade_rate;
    s16 active_vol_left;
    s16 active_vol_right;
    u8 reserved_a4e[0x02];
    u32 channel_mask_a50;
    u8 reserved_a54[0x30];
    BgmCmdQueueEntry queue[32];
    u8 queue_count;
    u8 reserved_e05[0x03];
} BgmStreamController;

typedef struct BgmFadePacket {
    u64 dma_tag;
    u64 dma_pad;
    u64 gif_tag;
    u64 gif_regs;
    u64 prim;
    u32 rgba;
    f32 q;
    u64 xyz0;
    u64 xyz1;
} BgmFadePacket;

typedef struct BgmTexSpriteContext {
    u64 dma_tag;
    u64 dma_pad;
    u64 gif_tag;
    u64 gif_regs;
    u64 prim;
    u64 tex0_1;
    f32 u0;
    f32 v0;
    u32 rgba;
    f32 q;
    u64 xyz0;
    f32 u1;
    f32 v1;
    u64 xyz1;
    u64 tail_pad;
} BgmTexSpriteContext;

typedef struct BgmTexSpriteEntry {
    BgmTexSpriteContext views[2];
    u64 texflush_dma_tag;
    u64 texflush_dma_pad;
    u64 texflush_gif_tag;
    u64 texflush_gif_regs;
    u64 texflush_data;
    u64 texflush_reg_val;
    u64 texflush_pad[6];
} BgmTexSpriteEntry;

typedef struct BgmTexEntryInfo {
    u8 reserved_00[0x08];
    u32 dims_08;
    u32 psm_0c;
    u64 cbp_10;
} BgmTexEntryInfo;

typedef struct BgmSoundArchiveInit {
    u8 reserved_000[0x110];
    u32 flags_110;
    s32 stage_sub_114;
    u32 viewport_val_118;
    s32 init_state_11c;
    u8 reserved_120[0x0C];
    u8 ready_flag_12c;
    u8 reserved_12d[0x03];
    s16 val_130;
    u8 reserved_132[0x0E];
    s32 val_140;
    s32 val_144;
    s32 val_148;
    s32 val_14c;
    u8 reserved_150[0x3F];
    u8 stream_active_18f;
} BgmSoundArchiveInit;

typedef struct BgmAdpcmStatusBuf {
    u8 data[0x57C];
} BgmAdpcmStatusBuf;

typedef struct BgmSplashRenderState {
    u8 reserved_000[0x8A4];
    s32 archive_addr;
    u8 reserved_8a8[0x06];
    s16 state_8ae;
} BgmSplashRenderState;

#define BGM_SPLASH_RGBA_DARK   0x80505050U
#define BGM_SPLASH_RGBA_MID    0x80606060U
#define BGM_SPLASH_RGBA_BRIGHT 0x80808080U

#endif /* AUDIO_BGM_CONTROL_C_H */
