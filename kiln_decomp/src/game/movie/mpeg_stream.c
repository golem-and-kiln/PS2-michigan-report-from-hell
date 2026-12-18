/* MPEG/PSS demux loop, ring-buffer DMA feeder, CDVD/host stream I/O, and IPU/SPU2 teardown. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "sdk/ee_sdk.h"
#include "game_protos.h"
#include "movie/mpeg_stream.h"

static void *movie_stream_unpack(u32 addr) {
    uintptr_t raw = (uintptr_t)addr;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static s32 movie_stream_pack(void *ptr) {
    uintptr_t raw = 0;

    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)(u32)raw;
}

static void movie_stream_ring_begin_write(
    MovieStreamVideoRing *ring,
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

static void movie_stream_ring_commit_write(MovieStreamVideoRing *ring, s32 bytes) {
    WaitSema(ring->sema_id);
    ring->dma_rem_bytes += bytes;
    ring->total_bytes += (s64)bytes;
    SignalSema(ring->sema_id);
}

static s32 movie_stream_floor_2k_chunks(s32 bytes) {
    if (bytes < 0) {
        bytes += 0x7FF;
    }
    return bytes >> 11;
}

static u32 movie_stream_build_chcr(u32 base_chcr, s32 has_chain) {
    u32 mode = (has_chain != 0) ? 0x30000000U : 0U;

    return (base_chcr & 0x0FFFFFFFU) | mode | 0x100U;
}

s32 Movie_MpegIpuStep_001(s32 val_a, s32 val_b, void *obj_c) {
    MovieStreamPlayer *player = movie_stream_unpack((u32)val_a);
    MovieReadBuf *rbuf = movie_stream_unpack((u32)val_b);
    MovieStreamObj *stream_obj = obj_c;
    s32 total_rem = stream_obj->total_size;
    s32 demux_rem = total_rem;
    s32 started_audio = 0;
    u32 prev_buttons = 0U;
    u8 pad_buf[0x2C];

    g_MovieGpState_001 = 1;

    while (1) {
        u32 buttons = 0U;
        u32 trigger;
        s32 write_ptr = 0;
        s32 read_ptr = 0;
        s32 avail_write;
        s32 avail_demux;

        if (demux_rem < 5) {
            if (Movie_GetOrSetField_019(player) == 3) {
                break;
            }
            while (Movie_ProcessStep_026(val_a) == 0) {
                Movie_GetOrSetField_011();
            }
            break;
        }

        if (SCE__scePadRead(0, 0, pad_buf) > 0) {
            buttons = (((u32)pad_buf[2] << 8) | (u32)pad_buf[3]) ^ 0xFFFFU;
        }
        trigger = buttons & (prev_buttons ^ buttons);
        prev_buttons = buttons;

        if (g_MovieGpState_031 == 0U && (trigger & 0x810U) != 0U && player->frame_count >= 11) {
            u32 skip_mask = trigger & 0x810U;

            if (g_MovieGpState_032 != 0U) {
                skip_mask = ((trigger & 0x10U) != 0U) ? 0x800U : 0U;
            }
            if (g_MovieGpState_033 != 0U) {
                skip_mask = 0U;
            }
            if ((skip_mask & 0x800U) != 0U) {
                Movie_GetOrSetField_018(g_MovieBuffer_007);
                g_MovieGpState_029 = 1U;
            }
        }

        avail_write = Movie_UpdateHelper_005(rbuf, &write_ptr);
        if (total_rem > 0 && avail_write >= 0x10000) {
            s32 bytes_read = Movie_CdvdStreamOp_003(&g_MovieState_003, write_ptr, avail_write);

            Movie_UpdateHelper_006(rbuf, bytes_read);
            total_rem -= bytes_read;
        }
        Movie_GetOrSetField_011();

        avail_demux = Movie_UpdateHelper_007(rbuf, &read_ptr);
        if (avail_demux > 0) {
            s32 demuxed = SCE__sceMpegDemuxPssRing(
                val_a,
                read_ptr,
                avail_demux,
                rbuf->buf_ptr,
                rbuf->buf_size
            );

            Movie_GetOrSetField_013(rbuf, demuxed);
            demux_rem -= demuxed;
        }

        Movie_PumpAudio();

        if (started_audio == 0 &&
            Actor_GetOrSetField_003(&g_MovieState_006) != 0 &&
            Movie_UpdateHelper_003() != 0) {
            Movie_GsDisplaySetup_003(1);
            if (g_MovieConst_007 != 0) {
                Movie_ProcessStep_009(g_MovieBuffer_009);
            }
            started_audio = 1;
        }
    }

    while (Movie_UpdateHelper_015(val_a) == 0 && Movie_GetOrSetField_019(player) != 3) {
        Movie_GetOrSetField_011();
    }

    Movie_GetOrSetField_007();
    if (g_MovieConst_007 != 0) {
        Movie_ProcessStep_014(g_MovieBuffer_009);
        Movie_ProcessStep_006(g_MovieBuffer_009);
    }
    return 1;
}

s32 Movie_GetOrSetField_011(void) {
    return RotateThreadReadyQueue(0x1F);
}

s32 Movie_UpdateHelper_003(void) {
    if (g_MovieConst_007 != 0) {
        return Movie_GetOrSetField_004(g_MovieBuffer_009);
    }
    return 1;
}

s32 Movie_MpegIpuStep_002(s32 val_a) {
    MovieStreamThreadParam tparam;

    EE_D_CTRL |= 3U;
    EE_D_STAT = 4U;

    Movie_UpdateHelper_004(g_MovieBuffer_004);
    SCE__sceMpegInit();

    g_MovieGpState_017 = Boot_ProcessStep_007(0x005A0000);
    g_MovieGpState_018 = Boot_ProcessStep_007(0x00223100);
    g_MovieGpState_020 = Boot_ProcessStep_007(0x00080000);
    g_MovieGpState_019 = Boot_ProcessStep_007(0x00001010);
    g_MovieGpState_021 = Boot_ProcessStep_007(0x00197800);
    g_MovieGpState_025 = Boot_ProcessStep_007(0x00003000);
    g_MovieGpState_022 = Boot_ProcessStep_007(0x0000C000);
    g_MovieGpState_023 = Boot_ProcessStep_007(0x00004000);

    FlushCache(0);

    Movie_MpegIpuStep_006(
        movie_stream_pack(g_MovieBuffer_007),
        g_MovieGpState_021,
        0x00197800,
        g_MovieGpState_020,
        g_MovieGpState_019,
        0x100,
        g_MovieGpState_025,
        0x200
    );
    Movie_UpdateHelper_001(g_MovieBuffer_009, g_MovieGpState_022, 0xC000, 0x6000);

    /* game_protos.h declares 2 args; original also passed 0, Movie_ProcessStep_018, g_MovieBuffer_004. */
    Movie_MpegIpuStep_007(movie_stream_pack(g_MovieBuffer_007), 0);
    if (g_MovieConst_007 != 0) {
        /* Binary also passes 0, Movie_ProcessStep_019, g_MovieBuffer_004. */
        Movie_MpegIpuStep_007(movie_stream_pack(g_MovieBuffer_007), 2);
    }

    Actor_ProcessStep_002(
        &g_MovieState_006,
        Movie_GetOrSetField_006(g_MovieGpState_017),
        g_MovieGpState_018,
        4
    );

    tparam.entry = (u32)movie_stream_pack(&Movie_ProcessStep_027);
    tparam.stack = (u32)g_MovieGpState_023;
    tparam.stack_size = 0x4000;
    tparam.gp_reg = (u32)movie_stream_pack(g_CoreBuffer_013);
    tparam.init_priority = 0x1F;
    tparam.option = 0U;

    g_MovieGpState_026 = CreateThread(&tparam);
    SCE__StartThread(g_MovieGpState_026, g_MovieBuffer_007);

    Movie_CdvdStreamOp_001(movie_stream_pack(&g_MovieState_003), val_a);
    Core_ProcessStep_056(0);
    SCE__PollSemaSafe(2);
    RemoveIntcHandler(2, g_MovieState_010);
    g_MovieState_005 = AddIntcHandler(2, &Movie_GsDisplaySetup_002, 0);
    SCE__SignalSemaSafe(2);

    SCE__WaitSemaSafe(2);
    g_MovieState_004 = AddDmacHandler(2, &Movie_UpdateHelper_002, 0);
    SCE__ReferSemaStatusSafe(2);
    return 0;
}

s32 Movie_ProcessStep_017(void) {
    Movie_GetOrSetField_012(g_MovieBuffer_004);
    /* game_protos.h declares Actor_GetOrSetField_001(void); binary passes &g_MovieState_006. */
    Actor_GetOrSetField_001();
    TerminateThread(g_MovieGpState_026);
    DeleteThread(g_MovieGpState_026);
    Movie_UpdateHelper_013(movie_stream_pack(g_MovieBuffer_007));
    Movie_GetOrSetField_003(g_MovieBuffer_009);

    Boot_ProcessStep_009(g_MovieGpState_020);
    Boot_ProcessStep_009(g_MovieGpState_019);
    Boot_ProcessStep_009(g_MovieGpState_021);
    Boot_ProcessStep_009(g_MovieGpState_025);
    Boot_ProcessStep_009(g_MovieGpState_022);
    Boot_ProcessStep_009(g_MovieGpState_017);
    Boot_ProcessStep_009(g_MovieGpState_018);
    Boot_ProcessStep_009(g_MovieGpState_023);

    {
        void *disp_raw = g_DisplayBufferState;
        MovieDisplayBufferBank *disp = disp_raw;

        Movie_CdvdStreamOp_002(&g_MovieState_003);
        Core_ProcessStep_074(disp->frame_buf_0, 0x100);
        Core_ProcessStep_074(disp->frame_buf_1, 0x100);
    }
    Movie_GsDisplaySetup_005(0, 0, 0);

    SCE__WaitSemaSafe(2);
    SCE__PollSemaSafe(2);
    g_MovieState_010 = AddIntcHandler(2, &Boot_ProcessStep_013, 0);
    RemoveIntcHandler(2, g_MovieState_005);
    RemoveDmacHandler(2, g_MovieState_004);
    Core_ProcessStep_056(1);
    SCE__SignalSemaSafe(2);

    Input_UpdateHelper_005(0, 0, 3);
    return 0;
}

s32 Movie_PumpAudio(void) {
    Movie_ProcessStep_010(g_MovieBuffer_009);
    return 0;
}

s32 Movie_GsDisplaySetup_005(s32 val_a, s32 val_b, s32 val_c) {
    MovieGsClearPacket pkt;
    s32 i;
    s32 block;

    (void)val_a;
    (void)val_b;
    (void)val_c;

    memset(&pkt, 0, sizeof(pkt));
    pkt.gif_setup_lo = 0x1000000000000004ULL;
    pkt.gif_setup_hi = 0xFFFFFFFFFFFFFFFEULL;
    pkt.bitbltbuf_val = 1ULL << 48;
    pkt.bitbltbuf_reg = 0x50ULL;
    pkt.trxpos_val = 0ULL;
    pkt.trxpos_reg = 0x51ULL;
    pkt.trxreg_val = 8ULL | (8ULL << 32);
    pkt.trxreg_reg = 0x52ULL;
    pkt.trxdir_val = 0ULL;
    pkt.trxdir_reg = 0x53ULL;
    pkt.gif_image_lo = 0x0800000000008010ULL;
    pkt.gif_image_hi = 0xFFFFFFFFFFFFFFFFULL;

    for (i = 0; i < 32; i++) {
        pkt.zero_qwords[i] = 0ULL;
    }

    sceDmaGetChan(2);
    MOVIE_STREAM_D2_CHCR &= ~0x40U;

    for (block = 0; block < 0x3800; block++) {
        u64 dbp = ((pkt.bitbltbuf_val >> 32) + 1ULL) & 0x3FFFULL;

        pkt.bitbltbuf_val = (pkt.bitbltbuf_val & ~(0x3FFFULL << 32)) | (dbp << 32);
        FlushCache(0);
        SCE__sceDmaSendN(&MOVIE_STREAM_D2_CHCR, &pkt, 0x16);
        SCE__sceGsSyncPath(0, 0);
    }

    return 0;
}

s32 Movie_ProcessStep_018(s32 val_a, void *obj_b, void *obj_c) {
    MovieStreamCbData *cb = obj_b;
    MovieDemuxSpan *demux = obj_c;
    void *player_raw = g_MovieBuffer_007;
    MovieStreamPlayer *player = player_raw;
    s32 p0 = 0;
    s32 len0 = 0;
    s32 p1 = 0;
    s32 len1 = 0;
    u32 src = cb->data_ptr;
    s32 len = cb->data_len;
    u32 demux_end = demux->cur_ptr + (u32)demux->total_bytes;
    s32 first_len = (s32)(demux_end - src);
    s32 copied;

    (void)val_a;

    if ((u32)len < (u32)first_len) {
        first_len = len;
    }

    movie_stream_ring_begin_write(&player->ring, &p0, &len0, &p1, &len1);
    copied = Movie_ProcessStep_020(
        Movie_GetOrSetField_006(p0),
        len0,
        Movie_GetOrSetField_006(p1),
        len1,
        (s32)src,
        first_len,
        (s32)demux->cur_ptr,
        len - first_len
    );
    if (copied > 0) {
        Movie_UpdateHelper_014(
            g_MovieBuffer_007,
            (s32)cb->pts,
            (s32)cb->dts,
            p0,
            copied
        );
        movie_stream_ring_commit_write(&player->ring, copied);
    }
    return (copied > 0) ? 1 : 0;
}

s32 Movie_ProcessStep_019(s32 val_a, void *obj_b, void *obj_c) {
    MovieStreamCbData *cb = obj_b;
    MovieDemuxSpan *demux = obj_c;
    u32 src = cb->data_ptr + 4U;
    u32 demux_end = demux->cur_ptr + (u32)demux->total_bytes;
    s32 len;
    s32 first_len;
    u32 dst0 = 0U;
    s32 dlen0 = 0;
    u32 dst1 = 0U;
    s32 dlen1 = 0;
    s32 copied;

    (void)val_a;

    if (src >= demux_end) {
        src -= (u32)demux->total_bytes;
    }
    len = cb->data_len - 4;
    first_len = (s32)(demux_end - src);
    if (len < first_len) {
        first_len = len;
    }

    Movie_ProcessStep_007(g_MovieBuffer_009, &dst0, &dlen0, &dst1, &dlen1);
    copied = Movie_ProcessStep_020(
        (s32)dst0,
        dlen0,
        (s32)dst1,
        dlen1,
        (s32)src,
        first_len,
        (s32)demux->cur_ptr,
        len - first_len
    );
    Movie_ProcessStep_008(g_MovieBuffer_009, copied);
    return (copied > 0) ? 1 : 0;
}

s32 Movie_ProcessStep_020(
    s32 val_a,
    s32 val_b,
    s32 val_c,
    s32 val_d,
    s32 val_e,
    s32 val_f,
    s32 val_g,
    s32 val_h
) {
    s32 dst0 = val_a;
    s32 dst0_len = val_b;
    s32 dst1 = val_c;
    s32 dst1_len = val_d;
    s32 src0 = val_e;
    s32 src0_len = val_f;
    s32 src1 = val_g;
    s32 src1_len = val_h;
    s32 total_src = src0_len + src1_len;

    if (dst0_len + dst1_len < total_src) {
        return 0;
    }

    if (src0_len < dst0_len) {
        s32 dst0_rem = dst0_len - src0_len;

        memcpy(movie_stream_unpack((u32)dst0), movie_stream_unpack((u32)src0), (size_t)src0_len);
        if (src1_len < dst0_rem) {
            memcpy(
                movie_stream_unpack((u32)(dst0 + src0_len)),
                movie_stream_unpack((u32)src1),
                (size_t)src1_len
            );
        } else {
            memcpy(
                movie_stream_unpack((u32)(dst0 + src0_len)),
                movie_stream_unpack((u32)src1),
                (size_t)dst0_rem
            );
            memcpy(
                movie_stream_unpack((u32)dst1),
                movie_stream_unpack((u32)(src1 + dst0_rem)),
                (size_t)(src1_len - dst0_rem)
            );
        }
    } else {
        memcpy(movie_stream_unpack((u32)dst0), movie_stream_unpack((u32)src0), (size_t)dst0_len);
        memcpy(
            movie_stream_unpack((u32)dst1),
            movie_stream_unpack((u32)(src0 + dst0_len)),
            (size_t)(src0_len - dst0_len)
        );
        memcpy(
            movie_stream_unpack((u32)(dst1 + (src0_len - dst0_len))),
            movie_stream_unpack((u32)src1),
            (size_t)src1_len
        );
    }

    return total_src;
}

s32 Movie_UpdateHelper_004(void *obj_a) {
    MovieReadBuf *rbuf = obj_a;

    rbuf->valid_bytes = 0;
    rbuf->write_pos = 0;
    rbuf->buf_size = 0x50000;
    rbuf->buf_ptr = (u32)Boot_ProcessStep_007(0x50000);
    return 0;
}

void Movie_GetOrSetField_012(void *obj_a) {
    MovieReadBuf *rbuf = obj_a;

    Boot_ProcessStep_009((s32)rbuf->buf_ptr);
}

s32 Movie_UpdateHelper_005(void *obj_a, void *obj_b) {
    MovieReadBuf *rbuf = obj_a;
    s32 *out_ptr = obj_b;
    s32 free_bytes = rbuf->buf_size - rbuf->valid_bytes;

    if (free_bytes != 0) {
        *out_ptr = (s32)rbuf->buf_ptr + rbuf->write_pos;
    }
    return free_bytes;
}

s32 Movie_UpdateHelper_006(void *obj_a, s32 val_b) {
    MovieReadBuf *rbuf = obj_a;
    s32 free_bytes = rbuf->buf_size - rbuf->valid_bytes;
    s32 added = (val_b < free_bytes) ? val_b : free_bytes;

    rbuf->write_pos = (rbuf->write_pos + added) % rbuf->buf_size;
    rbuf->valid_bytes += added;
    return added;
}

s32 Movie_UpdateHelper_007(void *obj_a, void *obj_b) {
    MovieReadBuf *rbuf = obj_a;
    s32 *out_ptr = obj_b;
    s32 valid = rbuf->valid_bytes;

    if (valid != 0) {
        s32 read_pos = (rbuf->buf_size + rbuf->write_pos - valid) % rbuf->buf_size;

        *out_ptr = (s32)rbuf->buf_ptr + read_pos;
    }
    return valid;
}

s32 Movie_GetOrSetField_013(void *obj_a, s32 val_b) {
    MovieReadBuf *rbuf = obj_a;
    s32 valid = rbuf->valid_bytes;
    s32 consumed = (val_b < valid) ? val_b : valid;

    rbuf->valid_bytes -= consumed;
    return consumed;
}

s32 Movie_CdvdStreamOp_001(s32 val_a, s32 val_b) {
    MovieStreamCdvd *stream = movie_stream_unpack((u32)val_a);
    s32 file_idx = val_b;
    u8 cd_mode[4];
    char path_buf[0x110];

    stream->start_sector = (u32)Core_UpdateHelper_024(stream->file_desc, 0);
    if (stream->use_cdvd != 0) {
        u32 iop_addr = (u32)sceSifAllocIopHeap(0x28010);

        stream->iop_buf = iop_addr;
        if (iop_addr == 0U) {
            printf("Cannot allocate IOP memory\n");
            return 0;
        }
        sceCdStInit(0x50, 5, (iop_addr + 0xFU) & ~0xFU);
        cd_mode[0] = 0U;
        cd_mode[1] = 0U;
        cd_mode[2] = 0U;
        sceCdStStart(Core_GetOrSetField_024(stream->file_desc, file_idx), cd_mode);
        return 1;
    }

    strcpy(path_buf, "host0:");
    strcat(path_buf, movie_stream_unpack((u32)movie_stream_pack(stream->filename)));
    stream->host_fd = SCE__sceOpen(path_buf, 1);
    stream->file_desc[0] = 0U;
    stream->file_desc[1] = 0U;
    stream->file_desc[2] = 0U;
    stream->file_desc[3] = 0U;
    SCE__sceLseek(
        stream->host_fd,
        Core_GetOrSetField_024(stream->file_desc, file_idx) << 11,
        0
    );
    return 1;
}

s32 Movie_CdvdStreamOp_002(void *obj_a) {
    MovieStreamCdvd *stream = obj_a;

    if (stream->use_cdvd != 0) {
        sceCdStStop();
        /* SCE__SifLoadElfPart maps to sceSifFreeIopHeap. */
        SCE__SifLoadElfPart(stream->iop_buf);
    } else {
        SCE__sceClose(stream->host_fd);
    }
    return 1;
}

s32 Movie_CdvdStreamOp_003(void *obj_a, s32 val_b, s32 val_c) {
    MovieStreamCdvd *stream = obj_a;
    u32 err = 0U;

    if (stream->use_cdvd == 0) {
        return SCE__sceRead(stream->host_fd, movie_stream_unpack((u32)val_b), val_c);
    }
    return SCE__sceCdStRead(val_c >> 11, movie_stream_unpack((u32)val_b), 1, &err) << 11;
}

s32 Movie_UpdateHelper_008(void *obj_a, s32 val_b) {
    MovieStreamVideoRing *ring = obj_a;
    u32 last_tag = (u32)Movie_GetOrSetField_005((s32)ring->tag_buf + ((ring->num_chunks + 1) << 4));

    if ((u32)val_b == last_tag) {
        return 0;
    }
    return (s32)(((u32)val_b - ring->data_buf) >> 11);
}

s32 Movie_UpdateHelper_009(s32 val_a) {
    u32 en;

    SCE__DIntr();
    en = EE_D_ENABLER;
    EE_D_ENABLEW = en | 0x00010000U;
    EE_D3_CHCR = (u32)val_a;
    en = EE_D_ENABLER;
    EE_D_ENABLEW = en & ~0x00010000U;
    EIntr();
    return 0;
}

s32 Movie_UpdateHelper_010(s32 val_a) {
    u32 en;

    SCE__DIntr();
    en = EE_D_ENABLER;
    EE_D_ENABLEW = en | 0x00010000U;
    EE_D4_CHCR = (u32)val_a;
    en = EE_D_ENABLER;
    EE_D_ENABLEW = en & ~0x00010000U;
    EIntr();
    return 0;
}

s32 Movie_UpdateHelper_011(void *obj_a, s32 val_b, s32 val_c, s32 val_d) {
    u64 *tag = obj_a;
    u64 addr = (u64)(u32)val_b;
    u64 id = (u64)(u32)val_c;
    u64 qwc = (u64)(u32)val_d;

    *tag = (addr << 32) | (id << 28) | qwc;
    return 0;
}

s32 Movie_ThreadSemaManage_002(
    void *obj_a,
    s32 val_b,
    s32 val_c,
    s32 val_d,
    s32 val_e,
    s32 val_f
) {
    MovieStreamVideoRing *ring = obj_a;
    MovieSemaParam sparam;

    ring->data_buf = (u32)val_b;
    ring->tag_buf = (u32)Movie_GetOrSetField_006(val_c);
    ring->num_chunks = val_d;
    ring->buf_byte_size = val_d << 11;
    ring->ts_ring_addr = (u32)val_e;
    ring->ts_capacity = val_f;

    sparam.init_count = 1;
    sparam.max_count = 1;
    ring->sema_id = CreateSema(&sparam);

    Movie_ProcessStep_021(ring, 0, 0, 0, 0);
    ring->total_bytes = 0;
    return 1;
}

s32 Movie_ProcessStep_021(void *obj_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e) {
    MovieStreamVideoRing *ring = obj_a;
    s32 i;

    (void)val_b;
    (void)val_c;
    (void)val_d;
    (void)val_e;

    ring->read_chunk = 0;
    ring->avail_chunks = 0;
    ring->dma_rem_bytes = 0;
    ring->active_flag = 1;
    ring->ts_count = 0;
    ring->ts_write_idx = 0;

    if (ring->ts_capacity > 0) {
        MovieStreamTimeStampEntry *ts = movie_stream_unpack(ring->ts_ring_addr);

        for (i = 0; i < ring->ts_capacity; i++) {
            ts[i].pts = -1;
            ts[i].dts = -1;
            ts[i].pos = 0;
            ts[i].len = 0;
        }
    }

    for (i = 0; i < ring->num_chunks; i++) {
        Movie_UpdateHelper_011(
            movie_stream_unpack(ring->tag_buf + ((u32)i << 4)),
            Movie_GetOrSetField_005((s32)ring->data_buf + (i << 11)),
            3,
            0x80
        );
    }

    Movie_UpdateHelper_011(
        movie_stream_unpack(ring->tag_buf + ((u32)ring->num_chunks << 4)),
        Movie_GetOrSetField_005((s32)ring->tag_buf),
        2,
        0
    );

    EE_D4_QWC = 0U;
    EE_D4_MADR = (u32)Movie_GetOrSetField_005((s32)ring->data_buf);
    EE_D4_TADR = (u32)Movie_GetOrSetField_005((s32)ring->tag_buf);
    Movie_UpdateHelper_010(5);
    return 1;
}

s32 Movie_ProcessStep_022(void *obj_a) {
    MovieStreamVideoRing *ring = obj_a;
    u32 d4_chcr;
    u32 d4_madr;
    s32 done_chunk;
    s32 consumed;
    s32 write_chunk;
    s32 full_chunks;
    s32 chain_relinked = 0;

    WaitSema(ring->sema_id);
    if (ring->active_flag == 0) {
        return 0;
    }

    Movie_UpdateHelper_010(5);
    d4_chcr = EE_D4_CHCR;
    d4_madr = EE_D4_MADR;

    done_chunk = Movie_UpdateHelper_008(ring, (s32)d4_madr);
    consumed = (done_chunk + ring->num_chunks - ring->read_chunk) % ring->num_chunks;
    ring->read_chunk = (ring->read_chunk + consumed) % ring->num_chunks;
    ring->avail_chunks -= consumed;
    write_chunk = (ring->read_chunk + ring->avail_chunks) % ring->num_chunks;
    full_chunks = movie_stream_floor_2k_chunks(ring->dma_rem_bytes);

    if (ring->dma_rem_bytes < 0) {
        s32 rem = ring->dma_rem_bytes & 0x7FF;

        ring->dma_rem_bytes = (rem != 0) ? (rem - 0x800) : 0;
    } else {
        ring->dma_rem_bytes &= 0x7FF;
    }

    if (full_chunks > 0) {
        s32 i;

        if (ring->avail_chunks != 0) {
            s32 prev_chunk = (ring->read_chunk + ring->avail_chunks - 1 + ring->num_chunks) % ring->num_chunks;

            Movie_UpdateHelper_011(
                movie_stream_unpack(ring->tag_buf + ((u32)prev_chunk << 4)),
                Movie_GetOrSetField_005((s32)ring->data_buf + (prev_chunk << 11)),
                3,
                0x80
            );
            chain_relinked = 1;
        }

        for (i = 0; i < full_chunks; i++) {
            s32 tag_id = (i == full_chunks - 1) ? 0 : 3;

            Movie_UpdateHelper_011(
                movie_stream_unpack(ring->tag_buf + ((u32)write_chunk << 4)),
                Movie_GetOrSetField_005((s32)ring->data_buf + (write_chunk << 11)),
                tag_id,
                0x80
            );
            write_chunk = (write_chunk + 1) % ring->num_chunks;
        }
        ring->avail_chunks += full_chunks;
    }

    if (ring->avail_chunks != 0) {
        if (chain_relinked != 0) {
            d4_chcr = (d4_chcr & 0x0FFFFFFFU) | 0x30000000U;
        }
        Movie_UpdateHelper_010((s32)(d4_chcr | 0x100U));
    }

    SignalSema(ring->sema_id);
    return 1;
}

s32 Movie_MpegIpuStep_003(void *obj_a) {
    MovieStreamVideoRing *ring = obj_a;

    WaitSema(ring->sema_id);
    ring->active_flag = 0;
    Movie_UpdateHelper_010(5);

    ring->d4_madr = EE_D4_MADR;
    ring->d4_tadr = EE_D4_TADR;
    ring->d4_qwc = EE_D4_QWC;
    ring->d4_chcr = EE_D4_CHCR;

    while ((EE_IPU_CTRL & 0xF0U) != 0U) {
    }
    Movie_UpdateHelper_009(0);

    ring->d3_madr = EE_D3_MADR;
    ring->d3_qwc = EE_D3_QWC;
    ring->d3_chcr = EE_D3_CHCR;
    ring->ipu_bp = EE_IPU_BP;
    ring->ipu_ctrl = EE_IPU_CTRL;

    SignalSema(ring->sema_id);
    return 1;
}

s32 Movie_MpegIpuStep_004(void *obj_a) {
    MovieStreamVideoRing *ring = obj_a;
    u32 bp = ring->ipu_bp;
    u32 bp_qwc = ((bp >> 16) & 3U) + ((bp >> 8) & 0xFU);
    u32 madr = ring->d4_madr - (bp_qwc << 4);
    u32 qwc = ring->d4_qwc + bp_qwc;
    u32 tadr = ring->d4_tadr;
    u32 chcr = ring->d4_chcr | 0x100U;
    u32 ipu_fb = bp & 0x7FU;

    WaitSema(ring->sema_id);

    if (madr < ring->data_buf) {
        s32 ring_bytes = ring->num_chunks << 11;
        s32 has_chain;
        s32 diff;

        qwc = (ring->data_buf - madr) >> 4;
        madr += (u32)ring_bytes;
        tadr = (u32)Movie_GetOrSetField_005((s32)ring->tag_buf);
        has_chain = (ring->d4_madr != ring->data_buf &&
                     ring->d4_madr != ring->data_buf + (u32)ring_bytes) ? 1 : 0;
        chcr = movie_stream_build_chcr(ring->d4_chcr, has_chain);

        diff = (ring->num_chunks - ring->read_chunk) % ring->num_chunks;
        if (diff < 0 || diff >= ring->avail_chunks) {
            ring->read_chunk = ring->num_chunks - 1;
            ring->avail_chunks++;
        }
    } else {
        s32 c1 = Movie_UpdateHelper_008(ring, (s32)ring->d4_madr);
        s32 c0 = Movie_UpdateHelper_008(ring, (s32)madr);

        if (c1 != c0) {
            u32 ring_bytes = (u32)(ring->num_chunks << 11);
            u32 wrapped_madr = ring->data_buf + ((ring->d4_madr - ring->data_buf) % ring_bytes);
            u32 tail_madr = ring->data_buf + (u32)(((ring->read_chunk + ring->avail_chunks) % ring->num_chunks) << 11);
            s32 has_chain = (wrapped_madr != tail_madr) ? 1 : 0;
            s32 diff;

            tadr = (u32)Movie_GetOrSetField_005((s32)ring->tag_buf + (c1 << 4));
            qwc = (ring->data_buf + ((u32)c1 << 11) - madr) >> 4;
            chcr = movie_stream_build_chcr(ring->d4_chcr, has_chain);

            diff = (c0 + ring->num_chunks - ring->read_chunk) % ring->num_chunks;
            if (diff < 0 || diff >= ring->avail_chunks) {
                ring->read_chunk = c0;
                ring->avail_chunks++;
            }
        }
    }

    if (ring->d3_madr != 0U && ring->d3_qwc != 0U) {
        EE_D3_MADR = ring->d3_madr;
        EE_D3_QWC = ring->d3_qwc;
        Movie_UpdateHelper_009((s32)(ring->d3_chcr | 0x100U));
    }

    if (ring->avail_chunks != 0) {
        while ((EE_IPU_CTRL & 0x80000000U) != 0U) {
        }
        EE_IPU_CMD = (u64)ipu_fb;
        while ((EE_IPU_CTRL & 0x80000000U) != 0U) {
        }
    }

    EE_D4_MADR = madr;
    EE_D4_TADR = tadr;
    EE_D4_QWC = qwc;
    Movie_UpdateHelper_010((s32)chcr);

    EE_IPU_CTRL = ring->ipu_ctrl;
    ring->active_flag = 1;
    SignalSema(ring->sema_id);
    return 1;
}

s32 Movie_ProcessStep_023(s32 val_a) {
    MovieStreamVideoRing *ring = movie_stream_unpack((u32)val_a);

    Movie_UpdateHelper_010(5);
    EE_D4_QWC = 0U;
    EE_D4_MADR = 0U;
    EE_D4_TADR = 0U;
    DeleteSema(ring->sema_id);
    return 1;
}

s32 Movie_UpdateHelper_012(void *obj_a) {
    MovieStreamVideoRing *ring = obj_a;
    s32 rounded;

    WaitSema(ring->sema_id);
    rounded = ring->dma_rem_bytes + 0x7FF;
    if (rounded < 0) {
        rounded += 0x7FF;
    }
    ring->dma_rem_bytes = (rounded >> 11) << 11;
    SignalSema(ring->sema_id);
    return 0;
}

s32 Movie_ProcessStep_024(void *obj_a, s32 val_b) {
    MovieStreamVideoRing *ring = obj_a;
    MovieStreamTimeStampEntry *entry = movie_stream_unpack((u32)val_b);
    MovieStreamTimeStampEntry *ts_ring = movie_stream_unpack(ring->ts_ring_addr);
    s32 idx = (ring->ts_capacity + ring->ts_write_idx - ring->ts_count) % ring->ts_capacity;
    s32 ring_bytes = ring->num_chunks << 11;
    s32 deleted = 0;

    while (ring->ts_count > 0) {
        MovieStreamTimeStampEntry *cur = &ts_ring[idx];

        if (cur->len == 0 || entry->len == 0) {
            break;
        }
        if (Movie_GetOrSetField_014(cur->pos, entry->pos, entry->len, ring_bytes) == 0) {
            break;
        }

        {
            s32 overlap = (entry->pos + entry->len) - cur->pos;
            s32 cut = (cur->len < overlap) ? cur->len : overlap;

            cur->pos = (cur->pos + cut) % ring_bytes;
            cur->len -= cut;
            if (cur->len == 0) {
                if (cur->pts >= 0) {
                    cur->pts = -1;
                    cur->dts = -1;
                }
                cur->pos = 0;
                cur->len = 0;
                ring->ts_count--;
                if (ring->ts_count < 0) {
                    ring->ts_count = 0;
                }
                idx = (idx + 1) % ring->ts_capacity;
                deleted = 1;
            } else {
                deleted = 0;
                break;
            }
        }
    }

    return deleted;
}

s32 Movie_GetOrSetField_014(s32 val_a, s32 val_b, s32 val_c, s32 val_d) {
    s32 rel = (val_a + val_d - val_b) % val_d;

    return (rel < val_c) ? 1 : 0;
}
