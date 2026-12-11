#ifndef MOVIE_MOVIE_PLAYER_H
#define MOVIE_MOVIE_PLAYER_H

#include "common.h"

#ifdef __clang__
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif

typedef struct MovieTimeStampEntry {
    s64 pts;
    s64 dts;
    s32 pos;
    s32 len;
} MovieTimeStampEntry;

typedef struct MovieVideoRing {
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
} MovieVideoRing;

typedef struct MovieMpegPlayer {
    s32 width;
    s32 height;
    s32 frame_count;
    u8 mpeg_opaque[0x3C];
    MovieVideoRing ring;
    s32 state;
} MovieMpegPlayer;

#endif /* MOVIE_MOVIE_PLAYER_H */
