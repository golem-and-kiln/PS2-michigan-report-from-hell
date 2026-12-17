/* MPEG video ring-buffer timestamp queue, IPU decode frame loop, and MPEG player callbacks. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "sdk/ee_sdk.h"
#include "game_protos.h"
#include "movie/movie_player.h"

static void *movie_player_unpack(u32 addr) {
    uintptr_t raw = (uintptr_t)addr;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static s32 movie_player_pack(void *ptr) {
    uintptr_t raw = 0;

    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)(u32)raw;
}

static void movie_ring_begin_write(
    MovieVideoRing *ring,
    s32 *out_p0,
    s32 *out_len0,
    s32 *out_p1,
    s32 *out_len1
) {
    s32 total_bytes;
    s32 write_off;
    s32 free_bytes;

    WaitSema(ring->sema_id);
    total_bytes = ((ring->read_chunk + ring->avail_chunks) << 11) + ring->dma_rem_bytes;
    write_off = total_bytes % ring->buf_byte_size;
    free_bytes = ((ring->num_chunks - 2 - ring->avail_chunks) << 11) - ring->dma_rem_bytes;

    if (ring->buf_byte_size - write_off < free_bytes) {
        s32 first_len = ring->buf_byte_size - write_off;

        *out_p0 = (s32)ring->data_buf + write_off;
        *out_len0 = first_len;
        *out_p1 = (s32)ring->data_buf;
        *out_len1 = free_bytes - first_len;
    } else {
        *out_p0 = (s32)ring->data_buf + write_off;
        *out_len0 = free_bytes;
        *out_p1 = 0;
        *out_len1 = 0;
    }
    SignalSema(ring->sema_id);
}

static void movie_ring_commit_write(MovieVideoRing *ring, s32 bytes) {
    WaitSema(ring->sema_id);
    ring->dma_rem_bytes += bytes;
    ring->total_bytes += (s64)bytes;
    SignalSema(ring->sema_id);
}

s32 Movie_ProcessStep_025(void *obj_a, s32 val_b) {
    MovieVideoRing *ring = obj_a;
    MovieTimeStampEntry *entry = movie_player_unpack((u32)val_b);
    MovieTimeStampEntry *ts_ring;
    s32 ok = 0;

    WaitSema(ring->sema_id);
    if (ring->ts_count < ring->ts_capacity) {
        Movie_ProcessStep_024(ring, val_b);
        if (entry->pts >= 0 || entry->dts >= 0) {
            ts_ring = movie_player_unpack(ring->ts_ring_addr);
            ts_ring[ring->ts_write_idx] = *entry;
            ring->ts_count++;
            ring->ts_write_idx = (ring->ts_write_idx + 1) % ring->ts_capacity;
            ok = 1;
        }
    }
    SignalSema(ring->sema_id);
    return ok;
}

s32 Movie_MpegIpuStep_005(void *obj_a, s32 val_b) {
    MovieVideoRing *ring = obj_a;
    MovieTimeStampEntry *out_ts = movie_player_unpack((u32)val_b);
    MovieTimeStampEntry *ts_ring;
    u32 d4_madr = EE_D4_MADR;
    u32 ipu_bp = EE_IPU_BP;
    s32 ring_bytes;
    s32 bp_qwc;
    s32 bit_bytes;
    s32 cur_pos;
    s32 ts_count;
    s32 head_base;
    s32 i;

    ring_bytes = ring->num_chunks << 11;
    WaitSema(ring->sema_id);

    out_ts->pts = -1;
    out_ts->dts = -1;

    bit_bytes = (s32)(ipu_bp & 0x7FU) >> 3;
    bp_qwc = (s32)(((ipu_bp >> 16) & 3U) + ((ipu_bp >> 8) & 0xFU));
    cur_pos = (s32)((u32)(((s32)d4_madr - (bp_qwc << 4)) + bit_bytes + ring_bytes - (s32)ring->data_buf) % (u32)ring_bytes);

    ts_count = ring->ts_count;
    head_base = ring->ts_write_idx - ts_count;
    ts_ring = movie_player_unpack(ring->ts_ring_addr);

    for (i = 0; i < ts_count; i++) {
        s32 idx = (ring->ts_capacity + head_base + i) % ring->ts_capacity;

        if (Movie_GetOrSetField_014(cur_pos, ts_ring[idx].pos, ts_ring[idx].len, ring_bytes) != 0) {
            out_ts->pts = ts_ring[idx].pts;
            out_ts->dts = ts_ring[idx].dts;
            ts_ring[idx].pts = -1;
            ts_ring[idx].dts = -1;
            if (ring->ts_count <= 0) {
                ring->ts_count = 0;
            }
            break;
        }
    }

    SignalSema(ring->sema_id);
    return 1;
}

s32 Movie_MpegIpuStep_006(
    s32 val_a,
    s32 val_b,
    s32 val_c,
    s32 val_d,
    s32 val_e,
    s32 val_f,
    s32 val_g,
    s32 val_h
) {
    MovieMpegPlayer *player = movie_player_unpack((u32)val_a);

    SCE__sceMpegCreate(val_a, val_b, val_c, val_d, val_e, val_f, val_g, val_h);
    SCE__sceMpegAddCallback(val_a, 0, &Movie_GetOrSetField_022, 0);
    SCE__sceMpegAddCallback(val_a, 1, &Movie_UpdateHelper_016, 0);
    SCE__sceMpegAddCallback(val_a, 2, &Actor_UpdateHelper_001, 0);
    SCE__sceMpegAddCallback(val_a, 3, &Actor_UpdateHelper_002, 0);
    SCE__sceMpegAddCallback(val_a, 5, &Actor_UpdateHelper_003, 0);
    Movie_GetOrSetField_017(player);
    Movie_ThreadSemaManage_002(&player->ring, val_d, val_e, val_f, val_g, val_h);
    return 1;
}

s32 Movie_MpegIpuStep_007(s32 val_a, s32 val_b) {
    SCE__sceMpegAddStrCallback(val_a, val_b & 0xFF);
    return 1;
}

s32 Movie_GetOrSetField_015(s32 val_a) {
    MovieMpegPlayer *player = movie_player_unpack((u32)val_a);
    s32 p0 = 0;
    s32 len0 = 0;
    s32 p1 = 0;
    s32 len1 = 0;

    /* game_protos.h declares 1 arg; binary passes 4 output pointers for ring write spans. */
    movie_ring_begin_write(&player->ring, &p0, &len0, &p1, &len1);
    return 0;
}

void Movie_GetOrSetField_016(s32 val_a) {
    MovieMpegPlayer *player = movie_player_unpack((u32)val_a);

    /* game_protos.h declares 1 arg; binary passes byte count to advance write cursor. */
    movie_ring_commit_write(&player->ring, 0);
}

s32 Movie_GetOrSetField_017(void *obj_a) {
    MovieMpegPlayer *player = obj_a;

    player->state = 0;
    return 0;
}

s32 Movie_UpdateHelper_013(s32 val_a) {
    MovieMpegPlayer *player = movie_player_unpack((u32)val_a);

    Movie_ProcessStep_023(movie_player_pack(&player->ring));
    SCE__MpegDelete(val_a);
    return 1;
}

s32 Movie_GetOrSetField_018(void *obj_a) {
    MovieMpegPlayer *player = obj_a;

    player->state = 1;
    return 0;
}

s32 Movie_GetOrSetField_019(void *obj_a) {
    MovieMpegPlayer *player = obj_a;

    return player->state;
}

s32 Movie_GetOrSetField_020(void *obj_a, s32 val_b) {
    MovieMpegPlayer *player = obj_a;
    s32 prev = player->state;

    player->state = val_b;
    return prev;
}

s32 Movie_UpdateHelper_014(void *obj_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e) {
    MovieMpegPlayer *player = obj_a;
    MovieTimeStampEntry ts;

    ts.pts = (s64)val_b;
    ts.dts = (s64)val_c;
    ts.pos = val_d - (s32)player->ring.data_buf;
    ts.len = val_e;
    return Movie_ProcessStep_025(g_MovieBuffer_008, movie_player_pack(&ts));
}

s32 Movie_GetOrSetField_021(s32 val_a) {
    MovieMpegPlayer *player = movie_player_unpack((u32)val_a);
    MovieVideoRing *ring = &player->ring;
    s32 avail;

    WaitSema(ring->sema_id);
    avail = (ring->avail_chunks << 11) + ring->dma_rem_bytes;
    SignalSema(ring->sema_id);
    return avail;
}

s32 Movie_ProcessStep_026(s32 val_a) {
    MovieMpegPlayer *player = movie_player_unpack((u32)val_a);
    s32 p0 = 0;
    s32 len0 = 0;
    s32 p1 = 0;
    s32 len1 = 0;
    s32 header[1];
    s32 copied;

    header[0] = (s32)(
        ((u32)g_MovieConst_008) |
        ((u32)g_MovieConst_009 << 8) |
        ((u32)g_MovieConst_010 << 16) |
        ((u32)g_MovieConst_011 << 24)
    );

    movie_ring_begin_write(&player->ring, &p0, &len0, &p1, &len1);
    if (len0 + len1 < 4) {
        return 0;
    }

    copied = Actor_ProcessStep_001(
        Movie_GetOrSetField_006(p0),
        len0,
        Movie_GetOrSetField_006(p1),
        len1,
        movie_player_pack(header),
        4,
        0,
        0
    );
    movie_ring_commit_write(&player->ring, copied);
    Movie_UpdateHelper_012(&player->ring);

    if (player->state == 0) {
        player->state = 2;
    } else {
        player->state = 1;
    }
    return 1;
}

s32 Movie_UpdateHelper_015(s32 val_a) {
    s32 bytes = Movie_GetOrSetField_021(val_a);

    if (bytes == 0) {
        return 0;
    }
    return (SCE__MpegSetImageBuff(val_a) != 0) ? 1 : 0;
}

s32 Movie_ProcessStep_027(s32 val_a) {
    MovieMpegPlayer *player = movie_player_unpack((u32)val_a);

    Movie_ProcessStep_021(&player->ring, 0, 0, 0, 0);
    Actor_GetOrSetField_002(&g_MovieState_006);
    Movie_MpegIpuStep_008(val_a);
    while (g_MovieState_008 != 0) {
    }
    Movie_GetOrSetField_020(player, 3);
    return 0;
}

s32 Movie_MpegIpuStep_008(s32 val_a) {
    MovieMpegPlayer *player = movie_player_unpack((u32)val_a);
    s32 i;
    s32 vobuf_addr;

    while (SCE__MpegIsEnd(val_a) == 0) {
        if (Movie_GetOrSetField_019(player) == 1) {
            return -1;
        }

        vobuf_addr = Actor_UpdateHelper_004(movie_player_pack(&g_MovieState_006));
        while (vobuf_addr == 0) {
            Movie_GetOrSetField_011();
            vobuf_addr = Actor_UpdateHelper_004(movie_player_pack(&g_MovieState_006));
        }

        if (g_MovieGpState_038 == 0U && ((player->frame_count + 1) % 5) == 0) {
            SCE__sceMpegGetPicture(val_a, vobuf_addr, 0x5A0);
            Movie_GetOrSetField_011();
        }

        SCE__sceMpegGetPicture(val_a, vobuf_addr, 0x5A0);

        if (player->frame_count == 0) {
            s32 vram_off = 0;
            s32 tag_off = 0;

            for (i = 0; i < g_MovieState_009; i++) {
                Movie_ProcessStep_015(
                    g_MovieState_007 + tag_off + 0x40,
                    g_MovieState_006 + vram_off,
                    0,
                    player->width,
                    player->height
                );
                Movie_ProcessStep_015(
                    g_MovieState_007 + tag_off + 0x22340,
                    g_MovieState_006 + vram_off,
                    1,
                    player->width,
                    player->height
                );
                tag_off += 0x88C40;
                vram_off += 0x168000;
            }
        }

        Actor_ProcessStep_003(movie_player_pack(&g_MovieState_006));
        Movie_GetOrSetField_011();

        if (SCE__MpegIsEnd(val_a) != 0) {
            SCE__sceMpegReset(val_a);
            return 1;
        }
    }

    return 1;
}

s32 Movie_GetOrSetField_022(void) {
    return 1;
}

s32 Movie_UpdateHelper_016(void) {
    Movie_GetOrSetField_011();
    Movie_ProcessStep_022(g_MovieBuffer_008);
    return 1;
}
