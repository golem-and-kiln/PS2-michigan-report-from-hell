/* Movie overlay sprites, SPU2 audio ring-buffer feeder, GS/VIF1 uploader, and playback thread control. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "sdk/ee_sdk.h"
#include "game_protos.h"
#include "movie/ipu_decoder.h"

static const char *const k_MovieBinPaths[4] = {
    "MOVIE\\MOVIE_E.BIN",
    "MOVIE\\MOVIE_F.BIN",
    "MOVIE\\MOVIE_I.BIN",
    "MOVIE\\MOVIE_S.BIN"
};

static void *movie_unpack_ptr(u32 addr) {
    uintptr_t raw = (uintptr_t)addr;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static s32 movie_pack_ptr(void *ptr) {
    uintptr_t raw = 0;

    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)(u32)raw;
}

static MovieSpriteSlot *movie_sprite_at(u32 pool_base, s32 index) {
    return movie_unpack_ptr(pool_base + (u32)index * MOVIE_SPRITE_STRIDE);
}

static s32 movie_sector_align(s32 size) {
    if (size < 0) {
        size += 0x1FF;
    }
    return (size >> 9) << 9;
}

static void movie_init_sprite_quad(
    MovieSpriteSlot *sprite,
    const MichArchiveHeader *archive,
    s32 entry_index,
    u8 alpha,
    f32 pos_x,
    f32 pos_y
) {
    u32 entry_off;
    s32 tex_handle;

    /* game_protos.h declares 4 args for Math_ProcessStep_026; binary passes full quad bounds. */
    Math_ProcessStep_026(sprite, 1, pos_x, pos_y);
    entry_off = Archive_GetEntryOffset(archive, entry_index);
    sprite->archive_entry = entry_off;
    tex_handle = Core_UpdateHelper_032(movie_unpack_ptr(entry_off));
    sprite->tex_handle = (u32)tex_handle;
    Math_ProcessStep_027(movie_pack_ptr(sprite));
    sprite->alpha = alpha;
    Math_ProcessStep_025(movie_pack_ptr(sprite), 1, 0.0f);
    Math_UpdateHelper_008(sprite);
}

s32 Movie_ProcessStep_001(void *obj_a) {
    MovieEffectState *state = obj_a;
    u32 pool = state->sprite_pool;
    s32 i;
    s32 r_idx;
    void *disp_base = g_DisplayBufferState;
    u32 disp_off = (u32)g_RenderViewContext << 12;

    if (state->mode == 0) {
        Math_ProcessStep_029(movie_sprite_at(pool, 0), 0x60);
        Math_ProcessStep_018(movie_sprite_at(pool, 0), 1);
    } else {
        Math_ProcessStep_029(movie_sprite_at(pool, 1), 0x60);
        Math_ProcessStep_018(movie_sprite_at(pool, 1), 1);
    }

    if (state->active != 0U) {
        if (state->fade_alpha != 0x80) {
            state->fade_alpha += 0x10;
            if (state->fade_alpha > 0x80) {
                state->fade_alpha = 0x80;
            }
            Math_ProcessStep_029(movie_sprite_at(pool, 2), 0x80 - state->fade_alpha);
            Math_ProcessStep_018(movie_sprite_at(pool, 2), 0);
            Math_ProcessStep_029(movie_sprite_at(pool, 5), state->fade_alpha);
            Math_ProcessStep_029(movie_sprite_at(pool, 4), state->fade_alpha);
            Math_ProcessStep_029(movie_sprite_at(pool, 7), state->fade_alpha);
            Math_ProcessStep_029(movie_sprite_at(pool, 6), state->fade_alpha);
            Math_ProcessStep_029(movie_sprite_at(pool, 9), state->fade_alpha);
            Math_ProcessStep_029(movie_sprite_at(pool, 8), state->fade_alpha);
        }

        Math_ProcessStep_018(movie_sprite_at(pool, (state->variant == 1) ? 5 : 4), 0);
        Math_ProcessStep_018(movie_sprite_at(pool, (state->variant == 2) ? 7 : 6), 0);
        Math_ProcessStep_018(movie_sprite_at(pool, (state->variant == 3) ? 9 : 8), 0);
    } else {
        Math_ProcessStep_018(movie_sprite_at(pool, 2), 0);
    }

    if (state->count < MOVIE_PARTICLE_MAX) {
        state->count++;
    }

    for (i = 0; i < state->count; i++) {
        MovieSpriteSlot *sprite = movie_sprite_at(pool, i + 10);
        s32 skip_pos_check = 0;

        state->timers[i] += MOVIE_TIMER_STEP;
        Math_UpdateHelper_007(sprite);
        g_MovieGpState_003++;

        if (g_MovieGpState_003 < 3U) {
            Math_UpdateHelper_005(sprite, 0.0f, -1.25f);
        } else {
            s8 p_state = (s8)state->particle_states[i];

            g_MovieGpState_003 = 0U;
            if (p_state == 0) {
                f32 rx = (f32)(rand() % 1000) - 500.0f;
                f32 ry = (f32)(rand() % 1000) - 500.0f;
                f32 rz = (f32)(rand() % 500) - 2500.0f;

                (void)rz;
                /* game_protos.h declares 3 args; original also passed rz in $f14. */
                Math_GetOrSetField_001(sprite, rx, ry);
                state->timers[i] = MOVIE_TIMER_RESET;
                sprite->flags |= 0x80U;
                sprite->angle = (f32)(rand() % 360);
                Math_ProcessStep_029(sprite, 0);
                Math_UpdateHelper_006(sprite, 0x21, 0x21, 0x31);
                state->particle_states[i] = 1U;
            } else if (p_state == 1) {
                Math_ProcessStep_017(sprite, 0);
                if (sprite->frame_timer == 0x2A) {
                    state->particle_states[i] = 2U;
                }
            } else if (p_state == 2) {
                Math_ProcessStep_017(sprite, -1);
            } else {
                skip_pos_check = 1;
            }
        }

        if (skip_pos_check == 0) {
            if (sprite->pos_y > MOVIE_Y_HIDE_MIN) {
                Math_ProcessStep_017(sprite, -1);
                if (sprite->frame_timer <= 0) {
                    state->particle_states[i] = 0U;
                    continue;
                }
            }
            if (sprite->pos_y < MOVIE_Y_HIDE_MAX) {
                Math_ProcessStep_025(movie_pack_ptr(sprite), 0, 0.0f);
                Math_ProcessStep_021(sprite, 1);
            } else {
                state->particle_states[i] = 0U;
            }
        }
    }

    r_idx = movie_pack_ptr(disp_base) + (s32)disp_off;
    Audio_GetOrSetField_016(movie_pack_ptr(state->render_slot_0), r_idx);
    Audio_GetOrSetField_018(movie_pack_ptr(state->render_slot_1), r_idx);
    return 0;
}

s32 Movie_ProcessStep_002(s32 val_a) {
    MovieEffectState *state = movie_unpack_ptr((u32)val_a);
    s32 i;

    for (i = 0; i < 2; i++) {
        if (i == 0) {
            Audio_UpdateHelper_005(movie_pack_ptr(state->audio_slot_0));
        } else {
            Audio_UpdateHelper_005(movie_pack_ptr(state->audio_slot_1));
        }
    }

    Audio_GetOrSetField_003(0x50);
    Boot_ProcessStep_009((s32)state->sprite_pool);
    Boot_ProcessStep_009((s32)state->aux_handle);
    return 0;
}

void Movie_GetOrSetField_001(s32 val_a) {
    g_MovieGpState_011 = (u8)val_a;
}

s32 Movie_ProcessStep_003(void *obj_a) {
    MovieArchiveHolder *holder = obj_a;
    u32 *archive_handle_ptr = movie_unpack_ptr(holder->archive_ptr);
    const MichArchiveHeader *archive;
    u32 pool;
    s32 i;
    f32 step_x;
    s32 disp_ctx_off;

    g_MovieGpState_005 = 0x30U;
    g_MovieGpState_004 = 0U;
    g_MovieGpState_006 = 0U;
    g_MovieGpState_008 = 0x19U;
    g_MovieGpState_009 = 0U;
    g_MovieGpState_007 = *archive_handle_ptr;
    archive = movie_unpack_ptr(g_MovieGpState_007);
    g_MovieBuffer_001 = 0;
    g_MovieBuffer_001 = Boot_ProcessStep_007(0xB980);
    pool = (u32)g_MovieBuffer_001;

    for (i = 0; i < 6; i++) {
        f32 px = ((i & 1) != 0) ? 512.0f : 0.0f;
        f32 py = 0.0f;
        s32 entry_idx = i;

        if (g_MovieGpState_011 == 1U) {
            if (i >= 4) {
                py = 384.0f;
            } else if (i >= 2) {
                py = 256.0f;
            }
        } else {
            if (i >= 4) {
                py = 438.0f;
            } else if (i >= 2) {
                py = 292.0f;
            }
        }

        movie_init_sprite_quad(movie_sprite_at(pool, i), archive, entry_idx, 0x7FU, px, py);
    }

    step_x = 160.0f;
    for (i = 6; i < 26; i++) {
        MovieSpriteSlot *sprite = movie_sprite_at(pool, i);

        Math_ProcessStep_026(sprite, 1, step_x, 380.0f);
        sprite->archive_entry = Archive_GetEntryOffset(archive, 6);
        sprite->tex_handle = (u32)Core_UpdateHelper_032(movie_unpack_ptr(sprite->archive_entry));
        Math_ProcessStep_027(movie_pack_ptr(sprite));
        sprite->alpha = 0x80U;
        Math_ProcessStep_025(movie_pack_ptr(sprite), 1, 0.0f);
        step_x += 12.0f;
    }

    movie_init_sprite_quad(movie_sprite_at(pool, 26), archive, 7, 0x80U, 155.0f, 340.0f);

    Audio_GetOrSetField_017();
    Audio_UpdateHelper_013(movie_pack_ptr(g_MovieBuffer_003));
    Audio_ProcessStep_015(g_MovieBuffer_003, 0);

    disp_ctx_off = movie_pack_ptr(g_DisplayBufferState) + (g_RenderViewContext << 12) + ((s32)g_MovieGpState_008 << 4);
    Audio_GetOrSetField_018(movie_pack_ptr(g_MovieBuffer_003), disp_ctx_off);
    return 0;
}

s32 Movie_ProcessStep_004(s32 val_a) {
    u32 pool = (u32)g_MovieBuffer_001;
    s32 max_val;
    s32 clamped;
    s32 bar_count;
    MovieSpriteSlot *cursor_sprite;
    f32 step_x;
    s32 i;
    s32 disp_ctx_off;

    g_MovieGpState_005 += 2U;
    if (g_MovieGpState_006 == 1U) {
        if ((s32)g_MovieGpState_005 >= 0x30) {
            g_MovieGpState_006 = 0U;
            g_MovieGpState_004 = (g_MovieGpState_004 == 0U) ? 1U : 0U;
        }
    } else if (g_MovieGpState_006 == 0U) {
        if ((s32)g_MovieGpState_005 >= 0x130) {
            g_MovieGpState_005 = (u32)(-0xD0);
            g_MovieGpState_006++;
        }
    }

    max_val = g_MovieGpState_010;
    clamped = (val_a < max_val) ? val_a : max_val;
    bar_count = 20 - ((clamped * 20) / max_val);

    cursor_sprite = movie_sprite_at(pool, 26);
    Math_UpdateHelper_006(cursor_sprite, 0, 0x55, 0);
    cursor_sprite->alpha = g_MovieGpState_008;
    Math_ProcessStep_018(cursor_sprite, 0);

    step_x = 160.0f;
    for (i = 0; i < 20; i++) {
        MovieSpriteSlot *bar = movie_sprite_at(pool, 6 + i);
        f32 bar_y = (i < bar_count + 1) ? 380.0f : 388.0f;

        Math_ProcessStep_026(bar, 1, step_x, bar_y);
        Math_UpdateHelper_006(bar, 0, 0x55, 0);
        bar->alpha = g_MovieGpState_008;
        Math_ProcessStep_018(bar, 0);
        step_x += 16.0f;
    }

    for (i = 0; i < 6; i++) {
        MovieSpriteSlot *bg = movie_sprite_at(pool, i);

        bg->alpha = g_MovieGpState_008;
        Math_ProcessStep_018(bg, 0);
    }

    disp_ctx_off = movie_pack_ptr(g_DisplayBufferState) + (g_RenderViewContext << 12) + ((s32)g_MovieGpState_008 << 4);
    Audio_GetOrSetField_018(movie_pack_ptr(g_MovieBuffer_003), disp_ctx_off);
    return 0;
}

s32 Movie_ProcessStep_005(void) {
    u8 *base = movie_unpack_ptr((u32)movie_pack_ptr(g_MovieBuffer_003));
    s32 disp_ctx_off;

    Audio_UpdateHelper_005(movie_pack_ptr(base + 0x60));
    Audio_UpdateHelper_005(movie_pack_ptr(base + 0x74));
    g_MovieGpState_007 = 0U;
    Audio_GetOrSetField_017();
    Audio_UpdateHelper_013(movie_pack_ptr(g_MovieBuffer_002));
    Audio_ProcessStep_015(g_MovieBuffer_002, 1);

    disp_ctx_off = movie_pack_ptr(g_DisplayBufferState) + (g_RenderViewContext << 12) + ((s32)g_MovieGpState_008 << 4);
    Audio_GetOrSetField_018(movie_pack_ptr(g_MovieBuffer_002), disp_ctx_off);
    Boot_ProcessStep_009(g_MovieBuffer_001);
    return 0;
}

void Movie_GetOrSetField_002(s32 val_a) {
    g_MovieGpState_010 = val_a;
}

s32 Movie_UpdateHelper_001(void *obj_a, s32 val_b, s32 val_c, s32 val_d) {
    MovieAudioStream *audio = obj_a;

    audio->state = 0;
    audio->header_bytes = 0;
    audio->ee_buf_addr = (u32)val_b;
    audio->ee_write_pos = 0;
    audio->ee_valid_bytes = 0;
    audio->ee_buf_size = val_c;
    audio->ee_total_bytes = 0;
    audio->iop_buffered_bytes = 0;
    audio->iop_buf_size = val_d;
    audio->iop_write_pos = 0;
    audio->spu_offset = 0;
    audio->iop_buf_addr = (u32)sceSifAllocIopHeap(val_d);
    return (audio->iop_buf_addr != 0U) ? 1 : 0;
}

s32 Movie_ProcessStep_006(void *obj_a) {
    MovieAudioStream *audio = obj_a;

    audio->state = 0;
    audio->header_bytes = 0;
    audio->ee_write_pos = 0;
    audio->ee_valid_bytes = 0;
    audio->ee_total_bytes = 0;
    audio->iop_buffered_bytes = 0;
    audio->iop_write_pos = 0;
    audio->spu_offset = 0;

    SCE__sceSdRemote(1, 0x8010, 0x0F80, 0);
    SCE__sceSdRemote(1, 0x8010, 0x1080, 0);
    SCE__sceSdRemote(1, 0x8010, 0x0B80, 0);
    SCE__sceSdRemote(1, 0x8010, 0x0C80, 0);
    return 0;
}

s32 Movie_GetOrSetField_003(void *obj_a) {
    MovieAudioStream *audio = obj_a;

    /* SCE__SifLoadElfPart maps to sceSifFreeIopHeap in this SDK wrapper table. */
    SCE__SifLoadElfPart(audio->iop_buf_addr);
    return 1;
}

s32 Movie_ProcessStep_007(void *obj_a, void *obj_b, void *obj_c, void *obj_d, void *obj_e) {
    MovieAudioStream *audio = obj_a;
    u32 *out_p0 = obj_b;
    s32 *out_len0 = obj_c;
    u32 *out_p1 = obj_d;
    s32 *out_len1 = obj_e;

    if (audio->state != 0) {
        s32 free_bytes = audio->ee_buf_size - audio->ee_valid_bytes;
        s32 tail_space = audio->ee_buf_size - audio->ee_write_pos;

        if (tail_space >= free_bytes) {
            *out_p0 = audio->ee_buf_addr + (u32)audio->ee_write_pos;
            *out_len0 = free_bytes;
            *out_p1 = 0U;
            *out_len1 = 0;
        } else {
            *out_p0 = audio->ee_buf_addr + (u32)audio->ee_write_pos;
            *out_len0 = tail_space;
            *out_p1 = audio->ee_buf_addr;
            *out_len1 = free_bytes - tail_space;
        }
    } else {
        *out_p0 = (u32)movie_pack_ptr(&audio->header_buf[audio->header_bytes]);
        *out_len0 = MOVIE_AUDIO_HDR_SIZE - audio->header_bytes;
        *out_p1 = audio->ee_buf_addr;
        *out_len1 = audio->ee_buf_size;
    }

    return 0;
}

void Movie_ProcessStep_008(void *obj_a, s32 val_b) {
    MovieAudioStream *audio = obj_a;
    s32 hdr_copied = 0;
    s32 rem;

    if (audio->state == 0) {
        s32 hdr_space = MOVIE_AUDIO_HDR_SIZE - audio->header_bytes;

        hdr_copied = ((u32)hdr_space < (u32)val_b) ? hdr_space : val_b;
        audio->header_bytes += hdr_copied;
        if (audio->header_bytes >= MOVIE_AUDIO_HDR_SIZE) {
            audio->state = 1;
        }
    }

    rem = val_b - hdr_copied;
    audio->ee_write_pos = (audio->ee_write_pos + rem) % audio->ee_buf_size;
    audio->ee_valid_bytes += rem;
    audio->ee_total_bytes += rem;
}

s32 Movie_GetOrSetField_004(void *obj_a) {
    MovieAudioStream *audio = obj_a;

    return (audio->iop_buffered_bytes >= audio->iop_buf_size) ? 1 : 0;
}

s32 Movie_ProcessStep_009(void *obj_a) {
    MovieAudioStream *audio = obj_a;
    s32 half_size = movie_sector_align(audio->iop_buf_size);
    s32 ret;

    (void)half_size;
    ret = SCE__sceSdRemote(1, 0x80E0, 0, 0x13, audio->iop_buf_addr + (u32)audio->spu_offset);
    if (ret < 0) {
        printf("AutoDma Size Error\n");
        printf("\x82\xa0\x82\xa9\x82\xf1\x82\xaa\x82\xc8\x81\x60  ret = %d\n", ret);
        return -1;
    }

    SCE__sceSdRemote(1, 0x8010, 0x0F80, 0x7FFF);
    SCE__sceSdRemote(1, 0x8010, 0x1080, 0x7FFF);
    SCE__sceSdRemote(1, 0x8010, 0x0800, 0x0FC0);
    SCE__sceSdRemote(1, 0x8010, 0x0801, 0x0FCC);
    audio->state = 2;
    return 0;
}

s32 Movie_ProcessStep_010(void *obj_a) {
    MovieAudioStream *audio = obj_a;
    u32 iop_dst0 = 0U;
    s32 iop_len0 = 0;
    u32 iop_dst1 = 0U;
    s32 iop_len1 = 0;
    s32 read_pos;
    s32 ee_src0;
    s32 ee_src1;
    s32 ee_len0;
    s32 ee_len1;
    s32 avail_512;
    s32 total_iop_space;
    s32 transferred;

    if (audio->state == 0) {
        return 0;
    }

    if (audio->state == 1) {
        iop_dst0 = audio->iop_buf_addr + (u32)(audio->iop_buffered_bytes % audio->iop_buf_size);
        iop_len0 = audio->iop_buf_size - audio->iop_buffered_bytes;
        iop_dst1 = 0U;
        iop_len1 = 0;
    } else if (audio->state == 2) {
        u32 cur_addr = (u32)SCE__sceSdRemote(1, 0x8100, 0, 0) & 0x00FFFFFFU;
        s32 iop_pos = (s32)(cur_addr - audio->iop_buf_addr);

        Movie_ProcessStep_011(&iop_dst0, &iop_len0, &iop_dst1, &iop_len1, audio, iop_pos);
    } else if (audio->state != 3) {
        return 0;
    }

    read_pos = (audio->ee_buf_size + audio->ee_write_pos - audio->ee_valid_bytes) % audio->ee_buf_size;
    avail_512 = movie_sector_align(audio->ee_valid_bytes);
    ee_src0 = (s32)audio->ee_buf_addr + read_pos;
    ee_src1 = (s32)audio->ee_buf_addr;
    ee_len0 = ((s32)audio->ee_buf_addr + audio->ee_buf_size) - ee_src0;
    if (avail_512 < ee_len0) {
        ee_len0 = avail_512;
    }
    ee_len1 = avail_512 - ee_len0;

    total_iop_space = iop_len0 + iop_len1;
    if (total_iop_space < 0x200) {
        return 0;
    }
    if (ee_len0 + ee_len1 < 0x200) {
        return 0;
    }

    transferred = Movie_ProcessStep_012(
        (s32)iop_dst0, iop_len0, (s32)iop_dst1, iop_len1,
        ee_src0, ee_len0, ee_src1, ee_len1
    );
    audio->ee_valid_bytes -= transferred;
    audio->iop_buffered_bytes += transferred;
    audio->iop_write_pos = (audio->iop_write_pos + transferred) % audio->iop_buf_size;
    return transferred;
}

void Movie_ProcessStep_011(void *obj_a, void *obj_b, void *obj_c, void *obj_d, void *obj_e, s32 val_f) {
    u32 *out_p0 = obj_a;
    s32 *out_len0 = obj_b;
    u32 *out_p1 = obj_c;
    s32 *out_len1 = obj_d;
    MovieAudioStream *audio = obj_e;
    s32 buf_size = audio->iop_buf_size;
    s32 write_pos = audio->iop_write_pos;
    s32 free_bytes = movie_sector_align(((val_f + buf_size) - write_pos - 0x200) % buf_size);
    s32 tail_space = buf_size - write_pos;

    if (tail_space >= free_bytes) {
        *out_p0 = audio->iop_buf_addr + (u32)write_pos;
        *out_len0 = free_bytes;
        *out_p1 = 0U;
        *out_len1 = 0;
    } else {
        *out_p0 = audio->iop_buf_addr + (u32)write_pos;
        *out_len0 = tail_space;
        *out_p1 = audio->iop_buf_addr;
        *out_len1 = free_bytes - tail_space;
    }
}

s32 Movie_ProcessStep_012(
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
    s32 total_dst = dst0_len + dst1_len;
    s32 total_src = src0_len + src1_len;

    if (total_dst < total_src) {
        s32 overflow = total_src - total_dst;

        if (overflow < src1_len) {
            src1_len -= overflow;
        } else {
            src0_len -= (overflow - src1_len);
            src1_len = 0;
        }
    }

    if (src0_len < dst0_len) {
        s32 dst0_rem = dst0_len - src0_len;

        if (src1_len < dst0_rem) {
            Movie_ProcessStep_013(dst0, src0, src0_len);
            Movie_ProcessStep_013(dst0 + src0_len, src1, src1_len);
        } else {
            Movie_ProcessStep_013(dst0, src0, src0_len);
            Movie_ProcessStep_013(dst0 + src0_len, src1, dst0_rem);
            Movie_ProcessStep_013(dst1, src1 + dst0_rem, src1_len - dst0_rem);
        }
    } else {
        Movie_ProcessStep_013(dst0, src0, dst0_len);
        Movie_ProcessStep_013(dst1, src0 + dst0_len, src0_len - dst0_len);
        Movie_ProcessStep_013(dst1 + (src0_len - dst0_len), src1, src1_len);
    }

    return src0_len + src1_len;
}

s32 Movie_ProcessStep_013(s32 val_a, s32 val_b, s32 val_c) {
    MovieSifDmaEntry dma;
    s32 dma_id;

    if (val_c <= 0) {
        return 0;
    }

    dma.src = (u32)val_b;
    dma.dest = (u32)val_a;
    dma.size = (u32)val_c;
    dma.attr = 0U;

    FlushCache(0);
    dma_id = sceSifSetDma(&dma, 1);
    while (sceSifDmaStat(dma_id) >= 0) {
    }
    return val_c;
}

s32 Movie_ProcessStep_014(void *obj_a) {
    MovieAudioStream *audio = obj_a;
    u32 cur_addr;

    audio->state = 3;
    SCE__sceSdRemote(1, 0x8010, 0x0F80, 0);
    SCE__sceSdRemote(1, 0x8010, 0x1080, 0);
    cur_addr = (u32)SCE__sceSdRemote(1, 0x80E0, 0, 2) & 0x00FFFFFFU;
    audio->spu_offset = (s32)(cur_addr - audio->iop_buf_addr);
    return 0;
}

s32 Movie_GsDisplaySetup_001(
    s32 val_a,
    s32 val_b,
    s32 val_c,
    s32 val_d,
    s32 val_e,
    s32 val_f,
    s32 val_g
) {
    u64 gif_template[2];
    s32 vif_pkt[4];
    s32 pkt_buf;
    s32 half_h;
    s32 fbp_blocks;

    (void)val_f;
    (void)val_g;

    gif_template[0] = g_MovieConst_001;
    gif_template[1] = g_MovieConst_002;
    pkt_buf = Boot_ProcessStep_007(0x60);
    sceDmaGetChan(2);

    g_MovieState_001 = 0x1000000000008008ULL;
    g_MovieState_002 = 0x000000000000000EULL;

    half_h = (val_e < 0) ? ((val_e + 1) >> 1) : (val_e >> 1);
    fbp_blocks = (((half_h + 31) >> 5) + ((val_e + 31) >> 5)) << 6;

    sceGsSetDefDrawEnv(
        g_MovieBuffer_006,
        0,
        (s16)val_d,
        (s16)fbp_blocks,
        0,
        0
    );
    g_MovieBuffer_006[8] = 0U;
    g_MovieBuffer_006[9] = 0U;

    FlushCache(0);
    SCE__sceGsSyncPath(0, 0);
    sceGsPutDrawEnv(&g_MovieState_001);

    SCE__Vif1PkReset(vif_pkt, pkt_buf);
    SCE__Vif1PkCnt(vif_pkt);
    SCE__Vif1PkOpenDirectCode(vif_pkt, 0, 0, 0);
    SCE__Vif1PkOpenGifTag(vif_pkt, gif_template);
    SCE__sceGifPkAddGsAD(vif_pkt, 0x00, 6ULL);
    SCE__sceGifPkAddGsAD(
        vif_pkt,
        0x01,
        ((u64)(u32)val_a) | (((u64)(u32)val_b) << 8) | (((u64)(u32)val_c) << 16)
    );
    SCE__sceGifPkAddGsAD(vif_pkt, 0x05, 0ULL);
    SCE__sceGifPkAddGsAD(vif_pkt, 0x05, (0xA000ULL << 16) | 0x2D00ULL);
    SCE__sceGifPkCloseGifTag(vif_pkt);
    sceVif1PkTerminate(vif_pkt);

    FlushCache(0);
    SCE__sceGsSyncPath(0, 0);
    SCE__sceDmaSend(&MOVIE_EE_D2_CHCR, movie_unpack_ptr((u32)vif_pkt[1]));
    SCE__sceGsSyncPath(0, 0);
    Boot_ProcessStep_009(pkt_buf);
    return 0;
}

s32 Movie_ProcessStep_015(s32 val_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e) {
    u64 gif_setup[2];
    u64 gif_img[2];
    s32 vif_pkt[4];
    s32 pkt_addr;
    s32 mb_cols = val_d >> 4;
    s32 mb_rows = val_e >> 4;
    u32 src_addr = (u32)val_b;

    gif_img[0] = g_MovieConst_003;
    gif_img[1] = g_MovieConst_004;
    gif_setup[0] = g_MovieConst_005;
    gif_setup[1] = g_MovieConst_006;

    pkt_addr = Movie_GetOrSetField_006(val_a);
    SCE__Vif1PkReset(vif_pkt, pkt_addr);
    SCE__Vif1PkCnt(vif_pkt);

    if (val_c == 0) {
        s32 disp_h = (g_MovieGpState_038 != 0U) ? 0x1C0 : 0x200;
        s32 half_h = disp_h >> 1;
        s32 y_off = (0x800 - (half_h >> 1)) << 4;
        s32 u_max = val_d << 4;
        s32 v_max = val_e << 4;

        SCE__Vif1PkOpenDirectCode(vif_pkt, 0, 0, 0);
        SCE__Vif1PkOpenGifTag(vif_pkt, gif_setup);
        SCE__sceGifPkAddGsAD(vif_pkt, 0x3F, 0ULL);
        SCE__sceGifPkAddGsAD(vif_pkt, 0x14, 0x60ULL);
        SCE__sceGifPkAddGsAD(vif_pkt, 0x06, (0xA8031800ULL) | (0xAULL << 32));
        SCE__sceGifPkAddGsAD(vif_pkt, 0x08, 0ULL);
        SCE__sceGifPkAddGsAD(vif_pkt, 0x00, 0x116ULL);
        SCE__sceGifPkAddGsAD(vif_pkt, 0x03, 0x00080008ULL);
        SCE__sceGifPkAddGsAD(vif_pkt, 0x05, (((u64)(u32)y_off) << 16) | 0x6C00ULL);
        SCE__sceGifPkAddGsAD(vif_pkt, 0x03, (((u64)(u32)(v_max + 8)) << 16) | (u32)(u_max + 8));
        SCE__sceGifPkAddGsAD(vif_pkt, 0x05, (((u64)(u32)(y_off + (half_h << 4))) << 16) | 0x9400ULL);
        SCE__sceGifPkCloseGifTag(vif_pkt);
        sceVif1PkTerminate(vif_pkt);
    } else {
        s32 col;
        s32 x_px = 0;

        for (col = 0; col < mb_cols; col++) {
            s32 row;
            s32 y_px = 0;
            u64 col_u = ((u64)(u32)x_px) << 32;

            SCE__Vif1PkCall(vif_pkt, 0, 0, 0);
            SCE__Vif1PkOpenGifTag(vif_pkt, gif_img);
            SCE__sceGifPkAddGsAD(vif_pkt, 0x50, (0x000C1800ULL) << 32);
            SCE__sceGifPkAddGsAD(vif_pkt, 0x52, (16ULL << 32) | 16ULL);
            SCE__sceGifPkCloseGifTag(vif_pkt);

            for (row = 0; row < mb_rows; row++) {
                s32 tag_addr;
                void *tag_raw;
                u64 *tag_q;

                SCE__Vif1PkCall(vif_pkt, 0, 0, 0);
                SCE__Vif1PkOpenGifTag(vif_pkt, gif_img);
                SCE__sceGifPkAddGsAD(vif_pkt, 0x51, col_u | (((u64)(u32)y_px) << 48));
                SCE__sceGifPkAddGsAD(vif_pkt, 0x53, 0ULL);
                SCE__sceGifPkCloseGifTag(vif_pkt);

                tag_addr = SCE__Vif1PkCloseDirectCode(vif_pkt, 4);
                tag_raw = movie_unpack_ptr((u32)tag_addr);
                tag_q = tag_raw;
                tag_q[0] = (0x08000000ULL << 32) | 0x40ULL;
                tag_q[1] = 0ULL;

                SCE__Vif1PkEnd(vif_pkt, Movie_GetOrSetField_005((s32)src_addr), 0x40, 0, 0, 0);
                src_addr += 0x400U;
                y_px += 16;
            }
            x_px += 16;
        }
        SCE__Vif1PkCall(vif_pkt, 0, 0, 0);
        SCE__Vif1PkOpenGifTag(vif_pkt, gif_img);
        SCE__sceGifPkAddGsAD(vif_pkt, 0x50, (0x000C1800ULL) << 32);
        SCE__sceGifPkAddGsAD(vif_pkt, 0x52, (16ULL << 32) | 16ULL);
        SCE__sceGifPkCloseGifTag(vif_pkt);
        /* Terminate the packet after the final tile batch. */
        sceVif1PkTerminate(vif_pkt);
    }

    return 0;
}

s32 Movie_GetOrSetField_005(s32 val_a) {
    return (s32)((u32)val_a & 0x0FFFFFFFU);
}

s32 Movie_GetOrSetField_006(s32 val_a) {
    return (s32)(((u32)val_a & 0x0FFFFFFFU) | 0x20000000U);
}

s32 Movie_GsDisplaySetup_002(void) {
    s32 *vobuf_entry;
    s32 tag_addr;

    sceDmaGetChan(2);
    g_MovieGpState_015 = (s32)((GS_PRIV_CSR >> 13) & 1ULL);

    if (g_MovieGpState_012 == 0U) {
        return 0;
    }

    g_MovieGpState_013++;
    SCE__sceGsSyncPath(1, 0);
    /* ee_sdk.h declares SCE__sceGsSyncPath returning void; track sync state via g_MovieGpState_016. */
    g_MovieGpState_016 = 0U;
    if (g_MovieGpState_016 != 0U) {
        return 0;
    }

    vobuf_entry = movie_unpack_ptr((u32)Actor_ProcessStep_004(movie_pack_ptr(&g_MovieState_006)));
    if (vobuf_entry == NULL) {
        return 0;
    }

    if ((g_MovieGpState_015 & 1) != 0) {
        tag_addr = Movie_GetOrSetField_006(movie_pack_ptr(g_MovieBuffer_006) + 0xF0);
    } else {
        tag_addr = Movie_GetOrSetField_006(movie_pack_ptr(g_MovieBuffer_006));
    }
    SCE__GsSetDrawEnvRaw(tag_addr, 0x800, 0x800, (s16)(g_MovieGpState_015 ^ 1));

    if (g_MovieGpState_015 == 1) {
        if (*vobuf_entry == 1) {
            u8 *entry_bytes = movie_unpack_ptr((u32)movie_pack_ptr(vobuf_entry));

            sceGsSwapDBuff(g_MovieBuffer_005, 1);
            SCE__sceGsSyncPath(0, 0);
            SCE__sceDmaSend(&MOVIE_EE_D2_CHCR, entry_bytes + 0x22340);
            *vobuf_entry = 0;
            g_MovieGpState_014 = 1U;
            return 0;
        }
    } else if (*vobuf_entry == 2) {
        u8 *entry_bytes = movie_unpack_ptr((u32)movie_pack_ptr(vobuf_entry));

        sceGsSwapDBuff(g_MovieBuffer_005, 0);
        SCE__sceGsSyncPath(0, 0);
        SCE__sceDmaSend(&MOVIE_EE_D2_CHCR, entry_bytes + 0x40);
        *vobuf_entry = 1;
        g_MovieGpState_014 = 1U;
        return 0;
    }

    g_MovieGpState_028++;
    /* Original EE INTC handler executes sync + ei before returning 0. */
    return 0;
}

s32 Movie_UpdateHelper_002(void) {
    if (g_MovieGpState_014 != 0U) {
        Actor_GetOrSetField_005(&g_MovieState_006);
        g_MovieGpState_014 = 0U;
    }
    /* Original EE DMAC handler executes sync + ei before returning 0. */
    return 0;
}

void Movie_GsDisplaySetup_003(s32 val_a) {
    (void)val_a;
    /* ee_sdk.h declares sceGsSyncV returning void; invoke once and mark VBlank sync active. */
    sceGsSyncV(0);
    g_MovieGpState_028 = 0U;
    g_MovieGpState_012 = 1U;
    g_MovieGpState_013 = 0;
}

void Movie_GetOrSetField_007(void) {
    g_MovieGpState_012 = 0U;
    g_MovieGpState_028 = 0U;
}

s32 Movie_GetOrSetField_008(void) {
    return g_MovieGpState_013;
}

static void movie_run_display_pass(void) {
    s32 full_h = (g_MovieGpState_038 == 0U) ? 0x200 : 0x1C0;
    s32 half_h = (g_MovieGpState_038 == 0U) ? 0x100 : 0xE0;

    Movie_GsDisplaySetup_001(0, 0, 0, 0x280, full_h, 0, 0);
    sceGsSetDefDBuff(g_MovieBuffer_005, 0, 0x280, half_h, 0, 0, 1);
    Movie_MpegIpuStep_001(
        movie_pack_ptr(g_MovieBuffer_007),
        movie_pack_ptr(g_MovieBuffer_004),
        g_MovieBuffer_003 + 0x10
    );
    Movie_GsDisplaySetup_001(0, 0, 0, 0x280, full_h, 0, 0);
}

s32 Movie_GsDisplaySetup_004(s32 val_a) {
    void *player_raw = g_MovieBuffer_007;
    MovieMpegPlayerHeader *player = player_raw;

    g_MovieGpState_029 = 0U;
    Movie_MpegIpuStep_002(val_a);
    SCE__sceGsResetGraph(1, 1, (g_MovieGpState_038 == 0U) ? 3 : 2, 1);

    do {
        movie_run_display_pass();
        Movie_ProcessStep_017();
    } while (g_MovieGpState_030 != 0 && g_MovieGpState_029 == 0U);

    (void)player;
    g_MovieGpState_001 = 2;
    Core_ProcessStep_091(g_MovieGpState_037);
    while (1) {
        SleepThread();
    }
    return 0;
}

void Movie_GetOrSetField_009(void) {
}

s32 Movie_ThreadSemaManage_001(void *obj_a) {
    MoviePlayerCallbackArg *arg = obj_a;
    void *stream_raw = &g_MovieState_003;
    MovieCdvdStream *stream = stream_raw;
    MovieThreadParam tparam;
    s32 start_arg = arg->start_arg;

    (void)k_MovieBinPaths[g_MenuGpState_002];
    /* game_protos.h declares Core_GetOrSetField_022(void); binary passes stream->file_desc and k_MovieBinPaths[g_MenuGpState_002]. */
    while (Core_GetOrSetField_022() < 0) {
        Core_ProcessStep_088(obj_a, 0, 0, 0);
    }

    g_MovieState_003 = 1U;
    g_MovieGpState_024 = Boot_ProcessStep_007(0x4000);
    FlushCache(0);
    scePrintf("\n\x82\xde\x81[\x82\xd1\x81[\x82\xcd\x82\xb6\x82\xdc\x82\xe8\n");

    tparam.entry = (u32)movie_pack_ptr(&Movie_GsDisplaySetup_004);
    tparam.stack = (u32)g_MovieGpState_024;
    tparam.stack_size = 0x4000;
    tparam.gp_reg = (u32)movie_pack_ptr(g_CoreBuffer_013);
    tparam.init_priority = 0x1F;
    tparam.option = 0U;

    g_MovieGpState_027 = CreateThread(&tparam);
    SCE__StartThread(g_MovieGpState_027, start_arg);
    Core_ProcessStep_088(obj_a, 0, 0, 0);

    while (g_MovieGpState_001 == 0) {
        Core_ProcessStep_088(obj_a, 0, 0, 0);
    }

    while (g_MovieGpState_001 == 1) {
        Core_ProcessStep_088(obj_a, 0, 0, 0);
    }

    scePrintf("\x82\xde\x81[\x82\xd1\x81[\x82\xa8\x82\xed\x82\xe8\n\n");
    TerminateThread(g_MovieGpState_027);
    DeleteThread(g_MovieGpState_027);
    Boot_ProcessStep_009(g_MovieGpState_024);
    Core_GsDisplaySetup_001(movie_pack_ptr(stream->file_desc), 0);
    Core_ProcessStep_088(obj_a, 0, 0, 0);
    Core_ProcessStep_093();

    if (g_MovieGpState_034 != 0) {
        /* game_protos.h declares Core_UpdateHelper_039(void); binary passes (g_MovieGpState_034, 0, g_MovieGpState_002, g_MovieGpState_035, g_MovieGpState_036). */
        Core_UpdateHelper_039();
        g_MovieGpState_034 = 0;
    }

    g_MovieGpState_001 = 3;
    Core_ProcessStep_087(obj_a);
    return 0;
}

s32 Movie_ProcessStep_016(s32 val_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e) {
    u32 flags = (u32)val_c;

    if (g_MovieGpState_034 != 0) {
        return 0;
    }

    if ((flags & 0x80000000U) != 0U) {
        flags &= 0x7FFFFFFFU;
        g_MovieGpState_032 = 1U;
    } else {
        g_MovieGpState_032 = 0U;
    }

    g_MovieGpState_034 = val_a;
    g_MovieGpState_002 = val_b;
    g_MovieGpState_035 = val_d;
    g_MovieGpState_036 = val_e;
    g_MovieGpState_033 = 0U;
    g_MovieGpState_030 = 0;
    g_MovieGpState_031 = 0U;
    (void)flags;
    /* game_protos.h declares Core_UpdateHelper_039(void); binary passes Movie_ThreadSemaManage_001, Movie_GetOrSetField_009, 0, flags, 0. */
    g_MovieGpState_037 = Core_UpdateHelper_039();
    g_MovieGpState_001 = 0;
    return 0;
}

s32 Movie_GetOrSetField_010(void) {
    return (g_MovieGpState_001 != 3) ? 1 : 0;
}
