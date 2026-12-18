/* Voice slot management, GS GIFtag/TEX0 packet helpers, and sound-source distance scaling. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "audio/skss_iop.h"
#include "game_protos.h"

static void *skss_unpack_ptr(u32 raw_addr) {
    uintptr_t raw = (uintptr_t)raw_addr;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static s32 skss_pack_ptr(void *ptr) {
    uintptr_t raw = 0;

    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)(u32)raw;
}

static void skss_set_dma_cnt_header(MichSkssGifPacket *pkt, u16 qwc) {
    u32 w0;
    u32 w1;

    pkt->qwc = qwc;
    /* Clear bytes 2..7 DMA header fields and set ID=2 (0x20 in byte 3, i.e. bits 28..29 of DMAtag). */
    memcpy(&w0, &pkt->qwc, sizeof(w0));
    w0 &= 0xFFFF0000U;
    memcpy(&pkt->qwc, &w0, sizeof(w0));

    memcpy(&w1, &pkt->dma_bytes[1], sizeof(w1));
    w1 = (w1 & 0xFFFFFF83U) | 0x20U;
    memcpy(&pkt->dma_bytes[1], &w1, sizeof(w1));

    memset(&pkt->dma_bytes[2], 0, 12U);
}

static void skss_build_sprite_gif_packet(MichSkssGifPacket *pkt, u16 qwc, s32 prim_bits, s32 nloop, s32 reg2) {
    u64 lo;
    u64 hi;

    skss_set_dma_cnt_header(pkt, qwc);

    lo = ((u64)(u32)nloop & 0x7FFFULL)
       | (1ULL << 15)
       | (1ULL << 46)
       | (((u64)(u32)prim_bits & 0x7FFULL) << 47)
       | (9ULL << 60);

    hi = (u64)0x2ULL
       | (0x1ULL << 4)
       | (((u64)(u32)reg2 & 0xFULL) << 8)
       | (0x2ULL << 12)
       | (0x1ULL << 16)
       | (((u64)(u32)reg2 & 0xFULL) << 20)
       | (0x2ULL << 24)
       | (0x1ULL << 28)
       | (((u64)(u32)reg2 & 0xFULL) << 32)
       | (0xFFFFFFFFFULL << 36);

    pkt->gif_lo = lo;
    pkt->gif_hi = hi;
}

s32 Audio_ProcessStep_036(s32 val_a, s32 val_b) {
    static const s32 k_slot_indices[5][4] = {
        { 3, 1, 7, -1 },
        { 0, 1, 7, -1 },
        { 3, 3, 4,  7 },
        { 2, 3, 5,  7 },
        { 2, 3, 6,  7 }
    };
    static const s32 k_quad_offsets[4] = { 0x5EF0, 0x6100, 0x6310, 0x6520 };
    s32 i;

    if (val_b < 0 || val_b > 4) {
        return 0;
    }

    for (i = 0; i < 4; i++) {
        s32 ctx_off = g_RenderViewContext * 0xE0;
        void *quad_ptr = skss_unpack_ptr((u32)(val_a + ctx_off + k_quad_offsets[i]));

        Audio_ProcessStep_035(val_a, k_slot_indices[val_b][i], quad_ptr);
    }
    return 0;
}

void Audio_ProcessStep_037(s32 val_a) {
    s32 i;

    for (i = 0; i < 20; i++) {
        Audio_UpdateHelper_026(skss_unpack_ptr((u32)(val_a + 0x9D70 + i * 0x80)));
    }
}

void Audio_UpdateHelper_026(void *obj_a) {
    MichSkssNodeEntry *node = obj_a;

    Audio_UpdateHelper_029(node->slot_id);
    Audio_UpdateHelper_030(node->slot_id);
    Audio_ProcessStep_043(node->slot_id, &node->tex_a);
    Audio_ProcessStep_043(node->slot_id, &node->tex_b);
}

s32 Audio_UpdateHelper_027(s32 val_a) {
    MichSkssSoundObj *self = skss_unpack_ptr((u32)val_a);

    if (self->sfx_active_a858 == 0) {
        Audio_ProcessStep_007(val_a + 0xA924);
        self->sfx_active_a858 = 1;
    }
    return 0;
}

s32 Audio_UpdateHelper_028(s32 val_a) {
    MichSkssSoundObj *self = skss_unpack_ptr((u32)val_a);

    if (self->sfx_active_a858 == 1) {
        Audio_UpdateHelper_005(val_a + 0xA924);
        self->sfx_active_a858 = 0;
    }
    return 0;
}

void Audio_ProcessStep_038(s32 val_a, s32 val_b, s32 val_c) {
    MichSkssTexInfo *tex = skss_unpack_ptr((u32)val_b);

    (void)val_a;
    Core_ProcessStep_081(tex, 0, 0, 0, 0, 0);
    if (val_c == 0) {
        tex->tex0_20 &= ~(1ULL << 32);
    } else {
        tex->tex0_20 |= (1ULL << 32);
    }
}

s32 Audio_ProcessStep_039(s32 val_a, s32 val_b) {
    static const s32 k_offsets[12] = {
        0x37C0, 0x39D0, 0x3BE0, 0x3DF0, 0x4000, 0x4210,
        0x38A0, 0x3AB0, 0x3CC0, 0x3ED0, 0x40E0, 0x42F0
    };
    static const s32 k_glyphs[2][12] = {
        { 0x21, 0x14, 0x12, 0x0E, 0x0E, 0x0E, 0x21, 0x14, 0x12, 0x0E, 0x0E, 0x0E },
        { 0x1E, 0x1D, 0x0E, 0x10, 0x18, 0x21, 0x1E, 0x1D, 0x0E, 0x10, 0x18, 0x21 }
    };
    s32 row = (val_b == 0) ? 0 : 1;
    s32 i;

    for (i = 0; i < 12; i++) {
        Audio_ProcessStep_034(val_a, k_glyphs[row][i], skss_unpack_ptr((u32)(val_a + k_offsets[i])));
    }
    return 0;
}

s32 Audio_GetOrSetField_029(s32 val_a, s32 val_b) {
    return val_a + val_b * 36 + 0xF8;
}

s32 Audio_GetOrSetField_030(s32 val_a) {
    g_AudioGpState_006 = (u16)val_a;
    return 0;
}

s32 Audio_GetOrSetField_031(void) {
    return (s32)(s16)g_AudioGpState_006;
}

void Audio_GetOrSetField_032(s32 val_a) {
    /* Tail-jumps to secondary entry point inside Camera_Vu0Transform_001 region with val_a + 0x20. */
    (void)val_a;
}

s32 Audio_GetOrSetField_033(s32 val_a, s32 val_b) {
    MichSkssSoundObj *self = skss_unpack_ptr((u32)val_a);

    self->sfx_mode_a868 = val_b;
    return 0;
}

void Audio_GetOrSetField_034(s32 val_a, s32 val_b) {
    MichSkssSoundObj *self = skss_unpack_ptr((u32)val_a);
    self->sfx_param_a85c = val_b;
}

s32 Audio_GetOrSetField_035(s32 val_a) {
    return val_a;
}

s32 Audio_GetOrSetField_036(void *obj_a) {
    MichSkssSoundObj *self = obj_a;
    return self->bank_status_00f4;
}

s32 Audio_GetOrSetField_037(s32 val_a, s32 val_b) {
    return val_a + val_b * 0x110 + 0x554;
}

s32 Audio_ProcessStep_040(s32 val_a) {
    void *raw_slots = g_VoiceSlots;
    MichSkssVoiceSlot *slots = raw_slots;
    void *raw_locks = g_VoiceSlotLocks;
    s32 *locks = raw_locks;
    s32 i;

    if (g_AudioGpState_004 != 0) {
        return 0;
    }

    g_AudioGpState_005 = (u32)val_a;
    for (i = 0; i < 0x50; i++) {
        slots[i].is_active = 0;
        slots[i].secondary_param = -1;
        slots[i].primary_param = 0;
        slots[i].val_0c = 0;
        slots[i].val_10 = 0;
        slots[i].th_bits_14 = 0;
        slots[i].tw_bits_18 = 0;
        slots[i].tbp0_1c = 0;
        slots[i].cbp_20 = 0;
        slots[i].psm_24 = 0;
        slots[i].cpsm_28 = 0;
        locks[i] = 0;
    }
    g_AudioGpState_004++;
    return 0;
}

s32 Audio_ProcessStep_041(void) {
    void *raw_slots = g_VoiceSlots;
    MichSkssVoiceSlot *slots = raw_slots;
    void *raw_locks = g_VoiceSlotLocks;
    s32 *locks = raw_locks;
    s32 i;

    for (i = 0; i < 0x50; i++) {
        if (locks[i] == 0 && slots[i].secondary_param == -1) {
            slots[i].secondary_param = -1;
            return i;
        }
    }
    return -1;
}

s32 Audio_UpdateHelper_029(s32 val_a) {
    void *raw_buf = g_AudioBuffer_009;
    u8 *tex_nodes = raw_buf;
    void *raw_locks = g_VoiceSlotLocks;
    s32 *locks = raw_locks;

    return Core_ProcessStep_080(tex_nodes + val_a * 0x20, skss_unpack_ptr((u32)locks[val_a]));
}

s32 Audio_ProcessStep_042(void) {
    void *raw_slots = g_VoiceSlots;
    MichSkssVoiceSlot *slots = raw_slots;
    void *raw_locks = g_VoiceSlotLocks;
    s32 *locks = raw_locks;
    s32 i;

    for (i = 0; i < 0x50; i++) {
        MichSkssVoiceSlot *slot = &slots[i];

        switch (slot->is_active) {
            case 1: {
                s32 handle;

                locks[i] = 0;
                handle = Core_ProcessStep_063(
                    skss_unpack_ptr((u32)slot->primary_param),
                    slot->secondary_param,
                    &locks[i],
                    0
                );
                if (handle > 0) {
                    slot->secondary_param = handle;
                    slot->is_active = 2;
                }
                break;
            }
            case 2:
                if (Core_UpdateHelper_016(slot->secondary_param) != 0) {
                    s32 clut_addr = Core_UpdateHelper_032(skss_unpack_ptr((u32)locks[i]));
                    MichSkssTexInfo *lock_tex = skss_unpack_ptr((u32)locks[i]);

                    if (clut_addr != 0) {
                        u64 *clut_words = skss_unpack_ptr((u32)clut_addr);
                        slot->cbp_20 = (s32)(clut_words[2] & 0x3FFFULL);
                    }
                    slot->th_bits_14 = (s32)((lock_tex->flags_08 >> 24) & 0xFU);
                    slot->tw_bits_18 = (s32)((lock_tex->flags_08 >> 16) & 0xFU);
                    slot->tbp0_1c = (s32)(lock_tex->tex0_20 & 0x3FFFULL);
                    slot->psm_24 = (s32)((lock_tex->tex0_20 >> 48) & 0x3FULL);
                    slot->cpsm_28 = (s32)((lock_tex->tex0_20 >> 56) & 0x3FULL);
                    slot->is_active = 3;
                }
                break;
            case 0:
            case 3:
            default:
                break;
        }
    }
    return 0;
}

void Audio_ProcessStep_043(s32 val_a, void *obj_b) {
    void *raw_slots = g_VoiceSlots;
    MichSkssVoiceSlot *slots = raw_slots;
    MichSkssVoiceSlot *slot = &slots[val_a];
    MichSkssTexInfo *tex = obj_b;
    u64 tex0 = tex->tex0_20;

    tex0 = (tex0 & ~0x3FFFULL) | (u64)(u32)(slot->tbp0_1c & 0x3FFF);
    tex0 = (tex0 & ~(0x3FULL << 14)) | ((u64)(u32)(slot->psm_24 & 0x3F) << 14);
    tex0 = (tex0 & ~(0x3FULL << 20)) | ((u64)(u32)(slot->cpsm_28 & 0x3F) << 20);
    tex0 = (tex0 & ~(0xFULL << 26)) | ((u64)(u32)(slot->tw_bits_18 & 0xF) << 26);
    tex0 = (tex0 & ~(0xFULL << 30)) | ((u64)(u32)(slot->th_bits_14 & 0xF) << 30);
    tex0 = (tex0 & ~(1ULL << 34)) | (1ULL << 34);
    tex0 &= ~(3ULL << 35);
    tex0 = (tex0 & ~(0x3FFFULL << 37)) | ((u64)(u32)(slot->cbp_20 & 0x3FFF) << 37);
    tex0 = (tex0 & ~(0xFULL << 51)) | ((u64)(u32)(g_AudioSystemState[0] & 0xF) << 51);
    tex0 &= ~(1ULL << 55);
    tex0 &= ~(0x1FULL << 56);
    tex0 = (tex0 & ~(7ULL << 61)) | (1ULL << 61);

    tex->tex0_20 = tex0;
}

s32 Audio_UpdateHelper_030(s32 val_a) {
    void *raw_buf = g_AudioBuffer_009;
    u8 *tex_nodes = raw_buf;
    void *raw_disp = g_DisplayBufferState;
    u8 *disp = raw_disp;

    return Core_ProcessStep_077(
        skss_pack_ptr(disp + (g_RenderViewContext << 12)),
        skss_pack_ptr(tex_nodes + val_a * 0x20),
        0
    );
}

s32 Audio_UpdateHelper_031(s32 val_a, s32 val_b) {
    void *raw_disp = g_DisplayBufferState;
    u8 *disp = raw_disp;
    s32 disp_addr = skss_pack_ptr(disp + (g_RenderViewContext << 12) + (val_b << 4));
    s32 pkt_addr = val_a + g_RenderViewContext * 0x30;

    return Core_ProcessStep_076(disp_addr, pkt_addr, g_RenderViewContext);
}

void Audio_ProcessStep_044(void *obj_a, s32 val_b) {
    MichSkssGifPacket *pkt = obj_a;
    u64 lo;

    skss_set_dma_cnt_header(pkt, 2);
    lo = 1ULL
       | (1ULL << 15)
       | (1ULL << 46)
       | (((u64)(u32)(val_b | 0x258) & 0x7FFULL) << 47)
       | (1ULL << 60);

    pkt->gif_lo = lo;
    pkt->gif_hi = 0xFFFFFFFFFFFFFFF7ULL;
}

void Audio_ProcessStep_045(void *obj_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e, s32 val_f, s32 val_g) {
    MichSkssGifPacket *pkt = obj_a;
    u16 qwc = (u16)((u32)(val_c * 0x90 + 0x10) >> 4);

    (void)val_d;
    (void)val_e;
    (void)val_f;
    (void)val_g;
    skss_build_sprite_gif_packet(pkt, qwc, val_b | 0x218, val_c, 5);
}

void Audio_ProcessStep_046(void *obj_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e, s32 val_f, s32 val_g, s32 val_h) {
    MichSkssGifPacket *pkt = obj_a;

    /* Secondary continuation inside Audio_ProcessStep_045; sets sprite ST/RGBAQ/XYZ2 register mask. */
    (void)val_b;
    (void)val_c;
    (void)val_d;
    (void)val_e;
    (void)val_f;
    (void)val_g;
    (void)val_h;
    pkt->gif_hi = 0xFFFFFFFFULL << 36 | (0x5ULL << 32) | (0x1ULL << 28) | (0x2ULL << 24)
                | (0x5ULL << 20) | (0x1ULL << 16) | (0x2ULL << 12) | (0x5ULL << 8)
                | (0x1ULL << 4) | 0x2ULL;
}

void Audio_ProcessStep_047(void *obj_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e, s32 val_f, s32 val_g) {
    MichSkssGifPacket *pkt = obj_a;
    u16 qwc = (u16)((u32)(val_c * 0x90 + 0x10) >> 4);

    (void)val_d;
    (void)val_e;
    (void)val_f;
    (void)val_g;
    skss_build_sprite_gif_packet(pkt, qwc, val_b | 0x278, val_c, 4);
}

void Audio_ProcessStep_048(void *obj_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e, s32 val_f, s32 val_g) {
    MichSkssGifPacket *pkt = obj_a;
    u16 qwc = (u16)((u32)(val_c * 0x90 + 0x10) >> 4);

    (void)val_d;
    (void)val_e;
    (void)val_f;
    (void)val_g;
    skss_build_sprite_gif_packet(pkt, qwc, val_b | 0x208, val_c, 4);
}

s32 Audio_ProcessStep_049(s32 val_a) {
    MichSkssSoundObj *self = skss_unpack_ptr((u32)val_a);
    f32 dx;
    f32 dy;
    f32 dz;
    f32 dist;
    f32 rem;

    /* TODO: game_protos.h omits source vector ($a1) passed to sceVu0CopyVector(&self->vec_3100, src). */
    dx = self->vec_3100.x - g_FieldBuffer_008[0];
    dy = self->vec_3100.y - g_FieldBuffer_009[0];
    dz = self->vec_3100.z - g_FieldBuffer_010[0];
    dist = sqrtf(dy * dy + dx * dx + dz * dz);
    rem = 1000.0f - dist;
    if (rem < 0.0f) {
        rem = 0.0f;
    }
    self->mode_30b8 = 3;
    self->cam_blend_3094 = rem / 1000.0f;
    return 0;
}

s32 Audio_ProcessStep_050(s32 val_a, s32 val_b, s32 val_c) {
    MichSkssSoundObj *self = skss_unpack_ptr((u32)val_a);

    sceVu0CopyVector(&self->vec_3100, skss_unpack_ptr((u32)val_b));
    self->mode_30b8 = 3;
    self->cam_blend_3094 = 1.0f - ((f32)val_c / 100.0f);
    return 0;
}

void Audio_GetOrSetField_038(void) {
}
