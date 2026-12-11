#ifndef MOVIE_MPEG_STREAM_H
#define MOVIE_MPEG_STREAM_H

#include "common.h"

/* DMAC Channel 2 (GIF) control register for movie screen clear. */
#define MOVIE_STREAM_D2_CHCR (*(volatile u32 *)0x1000A000U)

#ifdef __clang__
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"

typedef struct MovieStreamObj {
    u32 reserved_00;
    s32 total_size;
} MovieStreamObj;

typedef struct MovieReadBuf {
    u32 buf_ptr;
    s32 write_pos;
    s32 valid_bytes;
    s32 buf_size;
} MovieReadBuf;

typedef struct MovieStreamTimeStampEntry {
    s64 pts;
    s64 dts;
    s32 pos;
    s32 len;
} MovieStreamTimeStampEntry;

typedef struct MovieStreamVideoRing {
    u32 data_buf;
    u32 tag_buf;
    s32 num_chunks;
    s32 read_chunk;
    s32 avail_chunks;
    s32 dma_rem_bytes;
    s32 buf_byte_size;
    u32 d4_madr;
    u32 d4_tadr;
    u32 d4_qwc;
    u32 d4_chcr;
    u32 d3_madr;
    u32 d3_qwc;
    u32 d3_chcr;
    u32 ipu_bp;
    u32 ipu_ctrl;
    s32 sema_id;
    s32 active_flag;
    s64 total_bytes;
    u32 ts_ring_addr;
    s32 ts_capacity;
    s32 ts_count;
    s32 ts_write_idx;
} MovieStreamVideoRing;

typedef struct MovieStreamPlayer {
    s32 width;
    s32 height;
    s32 frame_count;
    u8 mpeg_opaque[0x3C];
    MovieStreamVideoRing ring;
    s32 state;
} MovieStreamPlayer;

typedef struct MovieStreamCdvd {
    s32 use_cdvd;
    u32 start_sector;
    u8 reserved_08[0x24];
    u32 iop_buf;
    u32 reserved_30;
    u8 file_desc[0x0C];
    s32 host_fd;
    u8 filename[0x10C];
} MovieStreamCdvd;

typedef struct MovieStreamCbData {
    u32 reserved_00;
    u32 reserved_04;
    u32 data_ptr;
    s32 data_len;
    s64 pts;
    s64 dts;
} MovieStreamCbData;

typedef struct MovieDemuxSpan {
    u32 cur_ptr;
    u32 reserved_04;
    u32 reserved_08;
    s32 total_bytes;
} MovieDemuxSpan;

typedef struct MovieStreamThreadParam {
    s32 status;
    u32 entry;
    u32 stack;
    s32 stack_size;
    u32 gp_reg;
    s32 init_priority;
    s32 current_priority;
    u32 attr;
    u32 option;
} MovieStreamThreadParam;

typedef struct MovieSemaParam {
    s32 count;
    s32 max_count;
    s32 init_count;
    s32 wait_threads;
    u32 attr;
    u32 option;
} MovieSemaParam;

typedef struct MovieGsClearPacket {
    u64 gif_setup_lo;
    u64 gif_setup_hi;
    u64 bitbltbuf_val;
    u64 bitbltbuf_reg;
    u64 trxpos_val;
    u64 trxpos_reg;
    u64 trxreg_val;
    u64 trxreg_reg;
    u64 trxdir_val;
    u64 trxdir_reg;
    u64 gif_image_lo;
    u64 gif_image_hi;
    u64 zero_qwords[32];
} MovieGsClearPacket;

typedef struct MovieDisplayBufferBank {
    u32 frame_buf_0[0x400];
    u32 frame_buf_1[0x400];
} MovieDisplayBufferBank;

#endif /* MOVIE_MPEG_STREAM_H */
