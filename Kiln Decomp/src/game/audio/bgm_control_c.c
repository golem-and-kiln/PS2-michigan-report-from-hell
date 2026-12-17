/* Streaming ADPCM command queue controller and logo splash fade driver. */

#include <string.h>

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif
#include "game_protos.h"
#include "audio/bgm_control_c.h"

static void *bgmc_unpack_ptr(s32 raw) {
    u64 wide = (u64)(u32)raw;
    void *ptr = NULL;
    memcpy(&ptr, &wide, sizeof(ptr));
    return ptr;
}

static s32 bgmc_pack_ptr(const void *ptr) {
    u32 raw = 0U;
    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)raw;
}

static const u8 kAudioMaxBufferBlocks[6] = { 3U, 3U, 2U, 2U, 3U, 3U };

static const char *kYoshiSplashBins[4] = {
    "YOSHI\\YOSHI_E.BIN",
    "YOSHI\\YOSHI_F.BIN",
    "YOSHI\\YOSHI_I.BIN",
    "YOSHI\\YOSHI_S.BIN"
};

s32 Audio_ProcessStep_089(s32 val_a, s32 val_b, s32 val_c) {
    BgmStreamController *self = bgmc_unpack_ptr(val_a);
    s32 pushed = 0;

    WaitSema(g_AudioBuffer_001);
    if (self->queue_count < 0x20U) {
        BgmCmdQueueEntry *slot = &self->queue[self->queue_count];
        slot->cmd = (u8)val_b;
        slot->arg = val_c;
        slot->timer = 0x1EU;
        self->queue_count++;
        pushed = 1;
    }
    SignalSema(g_AudioBuffer_001);
    return pushed;
}

s32 Audio_ProcessStep_090(s32 val_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e) {
    BgmStreamController *self = bgmc_unpack_ptr(val_a);
    s32 pushed = 0;

    WaitSema(g_AudioBuffer_001);
    if (self->queue_count < 0x20U) {
        BgmCmdQueueEntry *slot = &self->queue[self->queue_count];
        slot->cmd = 1U;
        slot->arg = val_b;
        slot->timer = 0x3CU;
        slot->fade_rate = (s16)val_c;
        slot->vol_left = (s16)val_d;
        slot->vol_right = (s16)val_e;
        self->queue_count++;
        pushed = 1;
    }
    SignalSema(g_AudioBuffer_001);
    return pushed;
}

s32 Audio_ProcessStep_091(s32 val_a, s32 val_b) {
    BgmStreamController *self = bgmc_unpack_ptr(val_a);
    s32 i;

    WaitSema(g_AudioBuffer_001);
    for (i = 0; i < 0x1F; i++) {
        if (self->queue[i].arg == val_b) {
            self->queue_count--;
            self->queue[i].cmd = self->queue[i + 1].cmd;
            self->queue[i].arg = self->queue[i + 1].arg;
            self->queue[i].timer = self->queue[i + 1].timer;
        }
    }
    self->queue[0x1F].cmd = 0U;
    self->queue[0x1F].arg = 0;
    self->queue[0x1F].timer = 0U;
    SignalSema(g_AudioBuffer_001);
    return 0;
}

s32 Audio_SoundSystemDriver_011(s32 val_a) {
    BgmStreamController *self = bgmc_unpack_ptr(val_a);
    s32 dequeued = 0;

    WaitSema(g_AudioBuffer_001);
    if (self->queue_count != 0U) {
        if (self->queue[0].cmd != 3U) {
            dequeued = 1;
        } else {
            s32 status = SCE__sceSkSsSTRADPCM_Status(
                self->str_adpcm_handle, 1, self->transfer, self->queue[0].arg
            );
            if (status == 0) {
                dequeued = 1;
            } else {
                scePrintf("ChBit ---> 0x%x :: \x83v\x83\x8a\x83\x8d\x81[\x83h\x91\xd2\x82\xbf\n",
                          self->queue[0].arg);
                self->queue[0].timer--;
                if (self->queue[0].timer == 0U) {
                    s32 ch;
                    for (ch = 0; ch < 6; ch++) {
                        if ((self->queue[0].arg & (1 << ch)) != 0) {
                            self->channels[ch].status_25 = 3;
                        }
                    }
                    dequeued = 1;
                }
            }
        }

        if (dequeued == 1) {
            s32 i;
            self->queue_count--;
            self->active_cmd = (s8)self->queue[0].cmd;
            self->active_arg = self->queue[0].arg;
            self->active_fade_rate = self->queue[0].fade_rate;
            self->active_vol_left = self->queue[0].vol_left;
            self->active_vol_right = self->queue[0].vol_right;
            for (i = 0; i < 0x1F; i++) {
                self->queue[i].cmd = self->queue[i + 1].cmd;
                self->queue[i].arg = self->queue[i + 1].arg;
                self->queue[i].timer = self->queue[i + 1].timer;
                self->queue[i].fade_rate = self->queue[i + 1].fade_rate;
                self->queue[i].vol_left = self->queue[i + 1].vol_left;
                self->queue[i].vol_right = self->queue[i + 1].vol_right;
            }
        }
    }
    SignalSema(g_AudioBuffer_001);
    return dequeued;
}

s32 Audio_ProcessStep_092(s32 val_a) {
    BgmStreamController *self = bgmc_unpack_ptr(val_a);
    s32 ch;

    WaitSema(g_AudioBuffer_001);
    for (ch = 0; ch < 6; ch++) {
        if ((self->active_arg & (1 << ch)) != 0) {
            self->transfer[ch].fade_rate = self->active_fade_rate;
            self->transfer[ch].vol_left = self->active_vol_left;
            self->transfer[ch].vol_right = self->active_vol_right;
            self->transfer[ch].state_flags = 4U;
            self->transfer[ch].state_flags |= 1U;
            self->transfer[ch].state_flags |= 2U;
        }
    }
    SignalSema(g_AudioBuffer_001);
    return 0;
}

s32 Audio_ProcessStep_093(void *obj_a, s32 val_b, s32 val_c, s32 val_d) {
    BgmStreamController *self = obj_a;
    BgmStreamChannel *ch;
    s32 data_size;
    s32 sectors;

    if ((self->flags_328 & 8U) == 0U) {
        return 0;
    }

    ch = &self->channels[val_c];
    ch->track_id = val_b;
    data_size = Core_UpdateHelper_024(bgmc_unpack_ptr(self->archive_handle_30c), val_b);
    ch->data_size = data_size;

    sectors = data_size >> 11;
    if (data_size >= 0) {
        if ((data_size & 0x7FF) != 0) {
            sectors++;
        }
    } else {
        s32 rem = data_size & 0x7FF;
        s32 adj = (rem != 0 && ((u32)(rem - 0x800) > 0U)) ? 1 : 0;
        sectors = ((data_size + 0x7FF) >> 11) + adj;
    }
    ch->sector_count = sectors;
    ch->stream_pos_0c = 0;
    ch->read_offset_14 = 0;
    ch->track_flag_24 = (u8)val_d;
    ch->status_25 = 0;
    ch->handle_30 = -1;
    ch->cur_block_27 = 0;

    if (ch->data_size < (s32)g_AudioTable_002[val_c]) {
        s32 chunk_size = (s32)g_AudioTable_001[val_c];
        s32 blocks = ch->data_size / chunk_size;
        if ((ch->data_size % chunk_size) != 0) {
            blocks++;
        }
        ch->num_blocks_28 = (s8)blocks;
    } else {
        ch->num_blocks_28 = (s8)kAudioMaxBufferBlocks[val_c];
    }
    return 1;
}

s32 Audio_ProcessStep_094(s32 val_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e) {
    BgmStreamController *self = bgmc_unpack_ptr(val_a);
    u16 base_track = (u16)val_b;

    Audio_ProcessStep_093(self, (s32)base_track, 0, val_e);
    Audio_ProcessStep_093(self, (s32)base_track + 1, 1, val_e);
    Audio_ProcessStep_090(val_a, 1, 0x1000, val_c, 0);
    Audio_ProcessStep_090(val_a, 2, 0x1000, 0, val_d);
    Audio_ProcessStep_089(val_a, 2, 3);
    self->channel_mask_a50 |= 3U;
    return 0;
}

s32 Audio_UpdateHelper_068(void *obj_a) {
    BgmStreamController *self = obj_a;
    if (self->channels[0].status_25 == 0) {
        return Audio_ProcessStep_089(bgmc_pack_ptr(obj_a), 4, 3);
    }
    return 0;
}

s32 Audio_ProcessStep_095(s32 val_a, s32 val_b, s32 val_c, s32 val_d) {
    BgmStreamController *self = bgmc_unpack_ptr(val_a);
    u16 track = (u16)val_b;

    Audio_ProcessStep_093(self, (s32)track, 0, 0);
    Audio_ProcessStep_090(val_a, 1, 0x1000, val_c, val_d);
    return Audio_ProcessStep_089(val_a, 2, 1);
}

s32 Audio_ProcessStep_096(s32 val_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e) {
    BgmStreamController *self = bgmc_unpack_ptr(val_a);
    u16 base_track = (u16)val_b;

    Audio_ProcessStep_093(self, (s32)base_track, 4, val_e);
    Audio_ProcessStep_093(self, (s32)base_track + 1, 5, val_e);
    Audio_ProcessStep_090(val_a, 0x10, 0x1000, val_c, 0);
    Audio_ProcessStep_090(val_a, 0x20, 0x1000, 0, val_d);
    Audio_ProcessStep_089(val_a, 2, 0x30);
    self->channel_mask_a50 |= 0x30U;
    return 0;
}

s32 Audio_GetOrSetField_102(void) {
    /* TODO: game_protos.h omits obj parameter passed implicitly in $a0 to Audio_ProcessStep_089(obj, 4, 0x30). */
    return Audio_ProcessStep_089(0, 4, 0x30);
}

void Audio_ProcessStep_097(s32 val_a, s32 val_b, s32 val_c, s32 val_d) {
    BgmStreamController *self = bgmc_unpack_ptr(val_a);
    u16 track = (u16)val_b;

    Audio_ProcessStep_093(self, (s32)track, 4, 0);
    Audio_ProcessStep_090(val_a, 0x10, 0x1000, val_c, val_d);
    Audio_ProcessStep_089(val_a, 2, 0x10);
}

void Audio_ProcessStep_098(s32 val_a, s32 val_b, s32 val_c, s32 val_d) {
    BgmStreamController *self = bgmc_unpack_ptr(val_a);
    u16 track = (u16)val_b;

    Audio_ProcessStep_093(self, (s32)track, 2, 0);
    Audio_ProcessStep_090(val_a, 4, 0x800, val_c, val_d);
    Audio_ProcessStep_089(val_a, 2, 4);
}

void Audio_ProcessStep_099(s32 val_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e) {
    BgmStreamController *self = bgmc_unpack_ptr(val_a);
    u16 track = (u16)val_b;

    Audio_ProcessStep_093(self, (s32)track, 3, val_e);
    Audio_ProcessStep_090(val_a, 8, 0x1000, val_c, val_d);
    Audio_ProcessStep_089(val_a, 2, 8);
}

void Audio_GetOrSetField_103(void) {
    /* TODO: game_protos.h omits obj parameter passed implicitly in $a0 to Audio_ProcessStep_089(obj, 4, 8). */
    Audio_ProcessStep_089(0, 4, 8);
}

s32 Audio_UpdateHelper_069(void *obj_a) {
    BgmStreamController *self = obj_a;
    if (self->channels[0].status_25 == -2 && self->channels[1].status_25 == -2) {
        return 0;
    }
    return 1;
}

s32 Audio_GetOrSetField_104(void *obj_a) {
    BgmStreamController *self = obj_a;
    return (self->channels[2].status_25 != -2) ? 1 : 0;
}

s32 Audio_GetOrSetField_105(void *obj_a) {
    BgmStreamController *self = obj_a;
    return (self->channels[0].status_25 != -2) ? 1 : 0;
}

s32 Audio_ProcessStep_100(s32 val_a, s32 val_b) {
    const BgmStreamController *self = bgmc_unpack_ptr(val_a);
    const BgmStreamChannel *ch = &self->channels[val_b];
    return (ch->cur_block_27 >= ch->num_blocks_28) ? 1 : 0;
}

void Audio_ProcessStep_101(s32 val_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e, s32 val_f, s32 val_g, s32 val_h) {
    void *raw_buf = g_AudioBuffer_022;
    BgmFadePacket *pkts = raw_buf;
    s32 i;

    (void)val_a;
    (void)val_b;
    (void)val_c;
    (void)val_d;
    (void)val_e;
    (void)val_f;
    (void)val_g;
    (void)val_h;

    for (i = 0; i < 2; i++) {
        pkts[i].dma_tag = 0x20000003ULL;
        pkts[i].dma_pad = 0ULL;
        pkts[i].gif_tag = 0x4400000000008001ULL;
        pkts[i].gif_regs = 0x00000000FFFF5510ULL;
        pkts[i].prim = 0x246ULL;
        pkts[i].xyz0 = 0x0000000079006C00ULL;
        pkts[i].xyz1 = 0x0000000087009400ULL;
        pkts[i].rgba = BGM_SPLASH_RGBA_DARK;
        pkts[i].q = 1.0f;
    }
}

s32 Audio_UpdateHelper_070(void) {
    if (g_AudioGpState_008 != 0U) {
        u8 *disp_bytes = bgmc_unpack_ptr(bgmc_pack_ptr(g_DisplayBufferState));
        u8 *pkt_bytes = bgmc_unpack_ptr(bgmc_pack_ptr(g_AudioBuffer_022));
        return Core_ProcessStep_076(
            bgmc_pack_ptr(disp_bytes + (g_RenderViewContext << 12) + 0x100),
            bgmc_pack_ptr(pkt_bytes + (g_RenderViewContext << 6)),
            g_RenderViewContext
        );
    }
    return 0;
}

void Audio_GetOrSetField_106(s32 val_a) {
    g_AudioGpState_008 = (u8)val_a;
}

s32 Audio_ProcessStep_102(s32 val_a) {
    void *obj = bgmc_unpack_ptr(val_a);
    Audio_ProcessStep_101(0, 0, 0, 0, 0, 0, 0, 0);
    Field_GetOrSetField_015(bgmc_pack_ptr(g_MenuRenderWork));
    Audio_UpdateHelper_070();
    Audio_ProcessStep_103();
    FlushCache(0);
    Core_ProcessStep_088(obj, 0, 0, 0);
    while (g_AudioGpState_009 == 1U) {
        Field_GetOrSetField_015(bgmc_pack_ptr(g_MenuRenderWork));
        Audio_UpdateHelper_070();
        Audio_ProcessStep_103();
        FlushCache(0);
        Core_ProcessStep_088(obj, 0, 0, 0);
    }
    Audio_GetOrSetField_107();
    FlushCache(0);
    Core_ProcessStep_088(obj, 0, 0, 0);
    return Core_ProcessStep_087(obj);
}

s32 Audio_UpdateHelper_071(s32 val_a) {
    void *obj = bgmc_unpack_ptr(val_a);
    Core_ProcessStep_088(obj, 0, 0, 0);
    g_AudioGpState_009 = 0U;
    return Core_ProcessStep_088(obj, 0, 0, 0);
}

s32 Audio_UpdateHelper_072(s32 val_a) {
    void *obj = bgmc_unpack_ptr(val_a);
    Core_ProcessStep_088(obj, 0, 0, 0);
    g_AudioGpState_009 = 1U;
    /* TODO: game_protos.h declares Core_UpdateHelper_039(void); binary passes (Audio_ProcessStep_102, 0, 4, 0, 0). */
    Core_UpdateHelper_039();
    return Core_ProcessStep_088(obj, 0, 0, 0);
}

s32 Audio_UpdateHelper_073(s32 val_a) {
    if (g_AudioBuffer_019 == 0U) {
        g_AudioGpState_011 = (u16)val_a;
        g_AudioState_001 = 1U;
        g_AudioGpState_010 = 0U;
        return SceneGrid_SetChannelEnabled(0, 0, 1U);
    }
    return 0;
}

s32 Audio_UpdateHelper_074(s32 val_a, s32 val_b) {
    if (g_AudioBuffer_019 == 0U) {
        g_AudioGpState_011 = (u16)val_b;
        g_AudioState_002 = (u8)val_a;
        g_AudioGpState_010 = 0U;
        return SceneGrid_SetChannelEnabled(0, 0, 1U);
    }
    return 0;
}

s32 Audio_GetOrSetField_107(void) {
    return SceneGrid_SetChannelEnabled(0, 0, 0U);
}

s32 Audio_ProcessStep_103(void) {
    if (g_AudioState_003 != 0U) {
        u16 next_timer = (u16)(g_AudioGpState_010 + 1U);
        g_AudioGpState_010 = next_timer;
        if ((s32)next_timer >= 0x1C2 || (s32)next_timer >= (s32)g_AudioGpState_011 * 30) {
            return SceneGrid_SetChannelEnabled(0, 0, 0U);
        }
        return SceneGrid_SetChannelEnabled(0, 0, 0U);
    }
    return 0;
}

s32 Audio_UpdateHelper_075(void) {
    f32 vec[4];
    void *raw_work = g_MenuRenderWork;
    u32 val = ViewportBuffer_GetPrimaryValue(raw_work);
    s32 scaled;

    Audio_GetOrSetField_046(bgmc_unpack_ptr((s32)val), vec);
    scaled = (s32)(100.0f * vec[1]);
    return scaled % 2;
}

s32 Audio_UpdateHelper_076(void) {
    g_AudioGpState_012 = 1U;
    AmbientGlobals_SetRgb(0U, 0U, 0U);
    /* TODO: game_protos.h declares Core_UpdateHelper_039(void); binary passes (Audio_ProcessStep_104, 0, 4, 0, 0). */
    return Core_UpdateHelper_039();
}

s32 Audio_GetOrSetField_108(void) {
    return (s32)g_AudioGpState_012;
}

static void bgm_init_yoshi_sprites(BgmTexSpriteEntry *sprites) {
    void *raw_menu = g_MenuBuffer_013;
    BgmSplashRenderState *menu_state = raw_menu;
    s32 screen;

    for (screen = 0; screen < 4; screen++) {
        BgmTexSpriteEntry *entry = &sprites[screen];
        u32 entry_off = Archive_GetEntryOffset(bgmc_unpack_ptr(menu_state->archive_addr), screen);
        BgmTexEntryInfo *tex = bgmc_unpack_ptr((s32)entry_off);
        u8 tex_buf[0x40];
        u8 *disp_bytes = bgmc_unpack_ptr(bgmc_pack_ptr(g_DisplayBufferState));
        BgmTexEntryInfo *clut_info;
        s32 view;

        Core_ProcessStep_080(tex_buf, tex);
        Core_ProcessStep_077(
            bgmc_pack_ptr(disp_bytes + (g_RenderViewContext << 12) + 0xF80),
            bgmc_pack_ptr(tex_buf),
            0
        );
        clut_info = bgmc_unpack_ptr(Core_UpdateHelper_032(tex));

        entry->views[0].dma_tag = 0x20000005ULL;
        entry->views[0].dma_pad = 0ULL;
        entry->views[0].gif_tag = 0x7400000000008001ULL;
        entry->views[0].gif_regs = 0x00000000F5251270ULL;
        entry->views[0].prim = 0x256ULL;

        entry->texflush_dma_tag = 0x20000002ULL;
        entry->texflush_dma_pad = 0ULL;
        entry->texflush_gif_tag = 0x1000000000008001ULL;
        entry->texflush_gif_regs = 0x00000000FFFFFFFEULL;
        entry->texflush_reg_val = 0x3FULL;

        for (view = 0; view < 2; view++) {
            BgmTexSpriteContext *ctx = &entry->views[view];
            u32 tw_shift = (tex->dims_08 >> 16) & 0xFU;
            u32 th_shift = (tex->dims_08 >> 24) & 0xFU;
            u32 scr_h = (u32)g_MathBuffer_001;
            u16 y0 = (u16)(((0x800U - (u32)((s32)scr_h >> 1)) << 4) & 0xFFFFU);
            u16 y1 = (u16)(((0x800U + (u32)((s32)scr_h >> 1)) << 4) & 0xFFFFU);
            u32 tbp = (u32)Core_GetOrSetField_028(tex) & 0x3FFFU;
            u32 psm = tex->psm_0c & 0x3FU;
            u32 cbp = (u32)clut_info->cbp_10 & 0x3FFFU;
            u32 cpsm = (u32)g_AudioSystemState[0] & 0xFU;

            ctx->u0 = 0.0f;
            ctx->v0 = 0.0f;
            ctx->u1 = 1.0f / ((f32)(1U << tw_shift) / 640.0f);
            ctx->v1 = 1.0f / ((f32)(1U << th_shift) / 448.0f);
            ctx->xyz0 = ((u64)0xFFFF0000U << 32) | ((u64)y0 << 16) | 0x6C00ULL;
            ctx->xyz1 = ((u64)0xFFFF0000U << 32) | ((u64)y1 << 16) | 0x9400ULL;
            ctx->rgba = (screen == 1) ? BGM_SPLASH_RGBA_MID : BGM_SPLASH_RGBA_BRIGHT;
            ctx->q = 1.0f;
            ctx->tex0_1 = (u64)tbp
                | ((u64)0x14U << 14)
                | ((u64)psm << 20)
                | ((u64)tw_shift << 26)
                | ((u64)th_shift << 30)
                | (1ULL << 34)
                | ((u64)cbp << 37)
                | ((u64)cpsm << 51)
                | (1ULL << 61);
        }
    }
}

static void bgm_init_splash_fade_packets(BgmFadePacket *pkts) {
    s32 i;
    u64 xyz0 = (g_MovieGpState_038 == 0U) ? 0x0000000078006C00ULL : 0x0000000079006C00ULL;
    u64 xyz1 = (g_MovieGpState_038 == 0U) ? 0x0000000088009400ULL : 0x0000000087009400ULL;

    for (i = 0; i < 2; i++) {
        pkts[i].dma_tag = 0x20000003ULL;
        pkts[i].dma_pad = 0ULL;
        pkts[i].gif_tag = 0x4400000000008001ULL;
        pkts[i].gif_regs = 0x00000000FFFF5510ULL;
        pkts[i].prim = 0x246ULL;
        pkts[i].xyz0 = xyz0;
        pkts[i].xyz1 = xyz1;
        pkts[i].rgba = 0x80000000U;
        pkts[i].q = 1.0f;
    }
}

static void bgm_render_splash_frame(BgmTexSpriteEntry *entry, u8 fade_alpha) {
    BgmFadePacket *fade_pkts = bgmc_unpack_ptr(g_MenuBuffer_001);
    u8 *disp_bytes = bgmc_unpack_ptr(bgmc_pack_ptr(g_DisplayBufferState));
    u8 *entry_bytes;
    void *entry_raw = entry;
    s32 ctx_idx = g_RenderViewContext;
    BgmFadePacket *fade = &fade_pkts[ctx_idx];

    entry_bytes = entry_raw;
    fade->rgba = ((u32)fade_alpha << 24);
    fade->q = 1.0f;

    Core_ProcessStep_076(
        bgmc_pack_ptr(disp_bytes + (ctx_idx << 12) + 0xFE0),
        bgmc_pack_ptr(fade),
        ctx_idx
    );
    Core_ProcessStep_076(
        bgmc_pack_ptr(disp_bytes + (ctx_idx << 12) + 0xF80),
        bgmc_pack_ptr(&entry->views[ctx_idx]),
        ctx_idx
    );
    Core_ProcessStep_076(
        bgmc_pack_ptr(disp_bytes + (ctx_idx << 12) + 0xF80),
        bgmc_pack_ptr(entry_bytes + ctx_idx * 0x30 + 0xC0),
        ctx_idx
    );
}

s32 Audio_ProcessStep_104(s32 val_a) {
    void *wait_obj = bgmc_unpack_ptr(val_a);
    void *raw_menu = g_MenuBuffer_013;
    BgmSplashRenderState *menu_state = raw_menu;
    s32 sprites_addr;
    BgmTexSpriteEntry *sprites;
    s32 load_id;
    s32 load_done = 0;
    s32 screen;

    if (Core_GetOrSetField_023(g_MenuBuffer_013) == 0) {
        (void)kYoshiSplashBins[g_MenuGpState_002];
        /* TODO: game_protos.h declares Core_GetOrSetField_022(void); binary passes (g_MenuBuffer_013, kYoshiSplashBins[g_MenuGpState_002]). */
        while (Core_GetOrSetField_022() < 0) {
            Core_ProcessStep_088(wait_obj, 0, 0, 0);
        }
    }

    sprites_addr = Boot_ProcessStep_008(0x480);
    sprites = bgmc_unpack_ptr(sprites_addr);

    while (1) {
        load_id = Core_ProcessStep_063(g_MenuBuffer_013, 3, &load_done, 1);
        if (load_id >= 0 && Core_UpdateHelper_016(load_id) != 0) {
            break;
        }
        Core_ProcessStep_088(wait_obj, 0, 0, 0);
    }

    FrameRange_InitDefault(bgmc_unpack_ptr(bgmc_pack_ptr(g_MenuBuffer_013) + 0x190), (u32)load_done);
    while (Core_ProcessStep_052(bgmc_unpack_ptr(bgmc_pack_ptr(g_MenuBuffer_013) + 0x190)) < 0
           || menu_state->state_8ae != 2) {
        Core_ProcessStep_088(wait_obj, 0, 0, 0);
    }

    bgm_init_yoshi_sprites(sprites);
    FlushCache(0);
    Core_ProcessStep_088(wait_obj, 0, 0, 0);

    g_MenuBuffer_001 = Boot_ProcessStep_008(0x80);
    bgm_init_splash_fade_packets(bgmc_unpack_ptr(g_MenuBuffer_001));

    for (screen = 0; screen < 4; screen++) {
        u8 alpha = 0x80U;
        u8 phase = 0U;
        u8 hold_frames = 0U;

        while (phase <= 2U) {
            if (phase == 0U) {
                if (alpha == 0U) {
                    hold_frames = 0x1EU;
                    alpha = 0U;
                    phase = 1U;
                    continue;
                }
                alpha = (u8)(alpha - 4U);
            } else if (phase == 1U) {
                if (hold_frames == 0U) {
                    phase = 2U;
                    continue;
                }
                hold_frames--;
            } else {
                if (alpha >= 0x80U) {
                    break;
                }
                alpha = (u8)(alpha + 4U);
            }

            bgm_render_splash_frame(&sprites[screen], alpha);
            FlushCache(0);
            Core_ProcessStep_088(wait_obj, 0, 0, 0);
        }
    }

    FlushCache(0);
    Core_ProcessStep_088(wait_obj, 0, 0, 0);
    Boot_ProcessStep_009(g_MenuBuffer_001);
    Boot_ProcessStep_009(sprites_addr);
    Boot_ProcessStep_009(load_done);
    Boot_ProcessStep_009(menu_state->archive_addr);
    FlushCache(0);
    Core_ProcessStep_088(wait_obj, 0, 0, 0);

    g_AudioState_004 = 1U;
    Movie_ProcessStep_016(0, 0, 0x21, 0, 0);
    while (Movie_GetOrSetField_010() != 0) {
        Core_ProcessStep_088(wait_obj, 0, 0, 0);
    }

    g_AudioGpState_012 = 0U;
    if (Core_GetOrSetField_023(g_MenuBuffer_013) != 0) {
        Core_GsDisplaySetup_001(bgmc_pack_ptr(g_MenuBuffer_013), 0);
    }
    return Core_ProcessStep_087(wait_obj);
}

s32 Audio_ProcessStep_105(s32 val_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e, s32 val_f) {
    BgmSoundArchiveInit *self = bgmc_unpack_ptr(val_a);
    void *wait_obj = bgmc_unpack_ptr(val_b);
    void *raw_work = g_MathFieldWork;
    void *raw_menu_work = g_MenuRenderWork;

    (void)val_c;
    (void)val_d;
    (void)val_e;
    (void)val_f;

    while (Audio_GetOrSetField_109(raw_work) != 0) {
        Core_ProcessStep_088(wait_obj, 0, 0, 0);
    }

    /* TODO: game_protos.h declares Core_GetOrSetField_022(void); binary passes (obj_a, "SOUND\\GVGDATAE.BIN"). */
    while (Core_GetOrSetField_022() < 0) {
        Core_ProcessStep_088(wait_obj, 0, 0, 0);
    }

    Audio_SoundSystemDriver_006(raw_work, val_a);
    self->stage_sub_114 = Field_GetOrSetField_015(bgmc_pack_ptr(raw_menu_work));
    self->viewport_val_118 = ViewportBuffer_GetPrimaryValue(raw_menu_work);
    self->init_state_11c = 0;

    self->flags_110 = (self->flags_110 & ~0x1BFFU) | 0x180U;
    self->ready_flag_12c = 0U;
    self->stream_active_18f = 0U;
    self->val_130 = 0x3A00;
    self->val_14c = 0;
    self->val_148 = 0;
    self->val_144 = 0;
    self->val_140 = 0;
    return Menu_ProcessStep_028(self);
}

s32 Audio_GetOrSetField_109(void *obj_a) {
    const BgmStreamController *self = obj_a;
    return ((self->flags_328 & 2U) != 0U) ? 1 : 0;
}
