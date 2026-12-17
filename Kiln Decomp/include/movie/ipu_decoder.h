#ifndef MOVIE_IPU_DECODER_H
#define MOVIE_IPU_DECODER_H

#include "common.h"

#ifdef __clang__
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif

/* DMAC Channel 2 (GIF) control register for movie display packets. */
#define MOVIE_EE_D2_CHCR       (*(volatile u32 *)0x1000A000U)

#define MOVIE_SPRITE_STRIDE    0x6A0U
#define MOVIE_AUDIO_HDR_SIZE   0x28
#define MOVIE_PARTICLE_MAX     250
#define MOVIE_TIMER_STEP       5.0f
#define MOVIE_TIMER_RESET      10.0f
#define MOVIE_Y_HIDE_MIN       (-1100.0f)
#define MOVIE_Y_HIDE_MAX       (-700.0f)

typedef struct MovieSpriteSlot {
    u8 prefix_00[0x0C];
    u32 archive_entry;
    u32 tex_handle;
    u8 reserved_14[0x2B4];
    f32 pos_y;
    u8 reserved_2cc[0x104];
    u8 alpha;
    u8 reserved_3d1[0x28F];
    u32 flags;
    u8 reserved_664[0x04];
    s32 frame_timer;
    u8 reserved_66c[0x1C];
    f32 angle;
    u8 reserved_68c[0x14];
} MovieSpriteSlot;

typedef struct MovieEffectState {
    u8 active;
    u8 reserved_01[3];
    u32 aux_handle;
    u8 particle_states[MOVIE_PARTICLE_MAX];
    u8 reserved_102[2];
    s32 count;
    s32 mode;
    u8 reserved_10c[4];
    s32 fade_alpha;
    u8 reserved_114[0x0C];
    s32 variant;
    f32 timers[MOVIE_PARTICLE_MAX];
    u32 sprite_pool;
    u8 audio_slot_0[0x14];
    u8 audio_slot_1[0x1C];
    u8 render_slot_0[0x60];
    u8 render_slot_1[0x60];
} MovieEffectState;

typedef struct MovieArchiveHolder {
    u32 reserved_00;
    u32 archive_ptr;
} MovieArchiveHolder;

typedef struct MovieAudioStream {
    s32 state;
    u8 header_buf[MOVIE_AUDIO_HDR_SIZE];
    s32 header_bytes;
    u32 ee_buf_addr;
    s32 ee_write_pos;
    s32 ee_valid_bytes;
    s32 ee_buf_size;
    s32 ee_total_bytes;
    u32 iop_buf_addr;
    s32 iop_buf_size;
    s32 iop_write_pos;
    s32 spu_offset;
    s32 iop_buffered_bytes;
} MovieAudioStream;

typedef struct MovieCdvdStream {
    s32 use_cdvd;
    u32 start_sector;
    u8 reserved_08[0x24];
    u32 iop_buf;
    u32 reserved_30;
    u8 file_desc[0x0C];
    s32 host_fd;
    u8 filename[0x10C];
} MovieCdvdStream;

typedef struct MovieMpegPlayerHeader {
    s32 width;
    s32 height;
    s32 frame_count;
    u8 reserved_0c[0x9C];
    s32 state;
} MovieMpegPlayerHeader;

typedef struct MovieVoBufLayout {
    u32 vram_data_addr;
    u32 tag_addr;
    s32 reserved_08;
    s32 status;
    s32 count;
} MovieVoBufLayout;

typedef struct MovieSifDmaEntry {
    u32 src;
    u32 dest;
    u32 size;
    u32 attr;
} MovieSifDmaEntry;

typedef struct MovieThreadParam {
    s32 status;
    u32 entry;
    u32 stack;
    s32 stack_size;
    u32 gp_reg;
    s32 init_priority;
    s32 current_priority;
    u32 attr;
    u32 option;
} MovieThreadParam;

typedef struct MoviePlayerCallbackArg {
    u32 reserved_00;
    s32 start_arg;
} MoviePlayerCallbackArg;

#endif /* MOVIE_IPU_DECODER_H */
