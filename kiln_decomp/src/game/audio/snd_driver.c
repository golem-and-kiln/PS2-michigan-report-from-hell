/* Sound driver trigger queues, camera audio follow, and GS/GIF texture packet setup. */

#include <math.h>
#include <stddef.h>
#include <string.h>

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "audio/snd_driver.h"
#include "sdk/ee_sdk.h"
#include "game_protos.h"

STATIC_ASSERT(offsetof(SndPadView, buttons_132) == 0x132, "snd_pad_132");
STATIC_ASSERT(offsetof(SndPadView, rstick_x_153) == 0x153, "snd_pad_153");
STATIC_ASSERT(offsetof(SndPadView, rstick_y_15b) == 0x15B, "snd_pad_15b");
STATIC_ASSERT(offsetof(SndCamState, pos_30) == 0x30, "snd_cam_pos30");
STATIC_ASSERT(offsetof(SndCamState, rot_40) == 0x40, "snd_cam_rot40");
STATIC_ASSERT(offsetof(SndCamState, target_pos_a0) == 0xA0, "snd_cam_a0");
STATIC_ASSERT(offsetof(SndCamState, target_rot_b0) == 0xB0, "snd_cam_b0");
STATIC_ASSERT(offsetof(SndCamState, target_pos_c0) == 0xC0, "snd_cam_c0");
STATIC_ASSERT(offsetof(SndCamState, target_rot_d0) == 0xD0, "snd_cam_d0");
STATIC_ASSERT(offsetof(SndCamState, rot_e0) == 0xE0, "snd_cam_e0");
STATIC_ASSERT(offsetof(SndCamState, alt_flag_158) == 0x158, "snd_cam_158");
STATIC_ASSERT(sizeof(SndSoundTrigger) == 0x14, "snd_trig_size");
STATIC_ASSERT(sizeof(SndBankSlot) == 0x20, "snd_bank_slot_size");
STATIC_ASSERT(offsetof(SndAdpcmWork, archive_handle) == 0x308, "snd_work_arch");
STATIC_ASSERT(offsetof(SndAdpcmWork, init_flags) == 0x328, "snd_work_flags");
STATIC_ASSERT(offsetof(SndAdpcmWork, bank_sema_id) == 0x354, "snd_work_bsema");
STATIC_ASSERT(offsetof(SndTim2Block, tex_id_20) == 0x20, "snd_tim2_20");
STATIC_ASSERT(offsetof(SndTim2Block, tim2_ptr_40) == 0x40, "snd_tim2_40");
STATIC_ASSERT(sizeof(SndGifPacket) == 0x30, "snd_gif_pkt_size");
STATIC_ASSERT(offsetof(SndTim2Header, info_word) == 0x08, "snd_tim2_hdr_08");
STATIC_ASSERT(offsetof(SndTim2Header, bitblt_tex0) == 0x20, "snd_tim2_hdr_20");
STATIC_ASSERT(offsetof(SndClutHeader, clut_tex0_10) == 0x10, "snd_clut_hdr_10");

static void *snd_ptr_from_s32(s32 addr_val) {
    uintptr_t raw_addr = (uintptr_t)(u32)addr_val;
    void *ptr = NULL;
    memcpy(&ptr, &raw_addr, sizeof(ptr));
    return ptr;
}

static s32 snd_s32_from_ptr(const void *ptr) {
    uintptr_t raw_addr = 0U;
    memcpy(&raw_addr, &ptr, sizeof(ptr));
    return (s32)raw_addr;
}

static s32 snd_update_camera_follow(SndCamState *cam, const SndVec3 *target_pos, const SndVec3 *target_rot) {
    SndVec3 pos_diff;
    SndVec3 rot_diff;
    f32 dist;

    Camera_GetOrSetField_005(&pos_diff,
                             cam->pos_30.x - target_pos->x,
                             cam->pos_30.y - target_pos->y,
                             cam->pos_30.z - target_pos->z);
    dist = sqrtf((pos_diff.y * pos_diff.y) + (pos_diff.x * pos_diff.x) + (pos_diff.z * pos_diff.z));

    Camera_GetOrSetField_005(&rot_diff,
                             cam->rot_40.x - target_rot->x,
                             cam->rot_40.y - target_rot->y,
                             cam->rot_40.z - target_rot->z);
    Camera_ProcessStep_033(&rot_diff.x);
    Camera_ProcessStep_033(&rot_diff.y);
    Camera_ProcessStep_033(&rot_diff.z);

    Camera_ProcessStep_034(snd_s32_from_ptr(&cam->rot_40.x), cam->rot_40.x, target_rot->x, 0.12f * rot_diff.x);
    Camera_ProcessStep_034(snd_s32_from_ptr(&cam->rot_40.y), cam->rot_40.y, target_rot->y, 0.12f * rot_diff.y);
    Camera_ProcessStep_034(snd_s32_from_ptr(&cam->rot_40.z), cam->rot_40.z, target_rot->z, 0.12f * rot_diff.z);

    Audio_ProcessStep_004(snd_s32_from_ptr(cam), snd_s32_from_ptr(&cam->rot_40), 1);
    Anim_GetOrSetField_017(snd_ptr_from_s32(cam->anim_obj_08),
                           &cam->pos_30.x, &cam->pos_30.y, &cam->pos_30.z);
    Camera_Vu0Transform_007(snd_s32_from_ptr(&cam->pos_30), &cam->pos_30,
                            snd_ptr_from_s32(snd_s32_from_ptr(target_pos)), 0.1f * dist);
    Anim_UpdateHelper_009(snd_ptr_from_s32(cam->anim_obj_08), &cam->pos_30);
    return 1;
}

static s32 snd_load_bank_slot(void *sys_ptr, s32 bank_id) {
    SndAdpcmWork *work = sys_ptr;
    SndBankSlot *slot = NULL;
    s32 i;

    if ((work->init_flags & 4U) == 0U) {
        return 0;
    }

    WaitSema(work->bank_sema_id);
    for (i = 0; i < 8; i++) {
        if (work->bank_slots[i].state == 0U) {
            slot = &work->bank_slots[i];
            break;
        }
    }
    if (slot == NULL) {
        SignalSema(work->bank_sema_id);
        return 0;
    }

    slot->bank_id = bank_id;
    slot->hd_index = bank_id + 1;
    slot->bd_size = Core_UpdateHelper_024(snd_ptr_from_s32(work->archive_handle), slot->hd_index);
    if ((slot->bd_size & 0x3F) != 0) {
        slot->bd_size = (slot->bd_size + 0x3F) & ~0x3F;
    }
    slot->spu2_addr = SCE__sceSpu2MemAllocate(slot->bd_size);
    if (slot->spu2_addr == -1) {
        slot->bank_id = 0;
        slot->hd_index = 0;
        slot->bd_size = 0;
        slot->spu2_addr = 0;
        SignalSema(work->bank_sema_id);
        return 0;
    }

    slot->state = 1U;
    if (Core_ThreadSemaManage_005(snd_s32_from_ptr(Audio_UpdateHelper_061),
                                  0, 0x1C, snd_s32_from_ptr(work),
                                  snd_s32_from_ptr(slot), 0, 0, 0) < 0) {
        SCE__sceSpu2MemFree(slot->spu2_addr);
        slot->state = 0U;
        slot->bank_id = 0;
        slot->hd_index = 0;
        slot->bd_size = 0;
        slot->spu2_addr = 0;
        SignalSema(work->bank_sema_id);
        return 0;
    }

    SignalSema(work->bank_sema_id);
    return 1;
}

static void snd_unload_bank_slot(void *sys_ptr, s32 bank_id) {
    SndAdpcmWork *work = sys_ptr;
    s32 slot_addr;

    if ((work->init_flags & 4U) == 0U) {
        return;
    }

    WaitSema(work->bank_sema_id);
    slot_addr = Audio_UpdateHelper_059(snd_s32_from_ptr(work), bank_id);
    if (slot_addr != 0) {
        SndBankSlot *slot = snd_ptr_from_s32(slot_addr);
        SCE__sceSpu2MemFree(slot->spu2_addr);
        SCE__SifLoadElfPart(slot->bd_buf);
        slot->state = 0U;
        slot->bank_id = 0;
        slot->hd_index = 0;
        slot->bd_size = 0;
        slot->bd_buf = 0;
        slot->spu2_addr = 0;
    }
    SignalSema(work->bank_sema_id);
}

static void snd_link_dma_tag_20(void *head_ptr, void *node_ptr) {
    SndDmaHeader *head = head_ptr;
    SndDmaSlotNode *node = node_ptr;
    u32 head_id = (head->dma_tag_00 >> 28) & 7U;

    node->tag.next_ptr = head->next_ptr;
    node->tag.dma_tag_00 = (node->tag.dma_tag_00 & 0x8FFFFFFFU) | (head_id << 28);
    head->next_ptr = snd_s32_from_ptr(node_ptr);
    head->dma_tag_00 = (head->dma_tag_00 & 0x8FFFFFFFU) | 0x20000000U;
}

static u64 snd_build_tex0(u64 orig_tex0, const void *tim2_ptr, const void *clut_ptr) {
    const SndTim2Header *tim2 = tim2_ptr;
    u64 tbp0 = (tim2->bitblt_tex0 >> 32) & 0x3FFFULL;
    u64 tbw = (tim2->bitblt_tex0 >> 48) & 0x3FULL;
    u64 psm = (tim2->bitblt_tex0 >> 56) & 0x3FULL;
    u64 tw = ((u64)tim2->info_word >> 16) & 0xFULL;
    u64 th = ((u64)tim2->info_word >> 24) & 0xFULL;
    u64 tex0 = orig_tex0;

    tex0 = (tex0 & 0xFFFFFFE000000000ULL)
         | tbp0
         | (tbw << 14)
         | (psm << 20)
         | (tw << 26)
         | (th << 30)
         | (1ULL << 34);

    if (clut_ptr != NULL) {
        const SndClutHeader *clut = clut_ptr;
        u64 cbp = clut->clut_tex0_10 & 0x3FFFULL;
        u64 cpsm = (u64)g_AudioSystemState[0] & 0xFULL;
        tex0 = (tex0 & 0x0000001FFFFFFFFFULL)
             | (cbp << 37)
             | (cpsm << 51)
             | (1ULL << 61);
    }

    return tex0;
}

static void snd_enqueue_trigger(u32 *trig_buf, u32 *vol_buf, u32 *pan_buf, s32 *count_ptr,
                                const SndSoundTrigger *src, s16 vol, s16 pan) {
    s32 idx = *count_ptr;
    void *trig_raw = trig_buf;
    void *vol_raw = vol_buf;
    void *pan_raw = pan_buf;
    SndSoundTrigger *trigs = trig_raw;
    s16 *vols = vol_raw;
    s16 *pans = pan_raw;

    if (idx < 0x20) {
        Audio_UpdateHelper_007(&trigs[idx], snd_ptr_from_s32(snd_s32_from_ptr(src)));
        vols[idx] = vol;
        pans[idx] = pan;
        *count_ptr = idx + 1;
    }
}

static void snd_flush_queue(u32 *trig_buf, u32 *vol_buf, u32 *pan_buf, s32 count) {
    void *trig_raw = trig_buf;
    void *vol_raw = vol_buf;
    void *pan_raw = pan_buf;
    SndSoundTrigger *trigs = trig_raw;
    s16 *vols = vol_raw;
    s16 *pans = pan_raw;
    s32 i;

    for (i = 0; i < count; i++) {
        s32 slot_idx = Audio_UpdateHelper_060(snd_s32_from_ptr(g_MathFieldWork), trigs[i].bank_id);
        Audio_UpdateHelper_066(snd_s32_from_ptr(g_MathFieldWork), slot_idx,
                               trigs[i].voice_handle, vols[i], pans[i]);
    }
}

void Audio_ProcessStep_001(s32 val_a) {
    SndCamState *cam = snd_ptr_from_s32(val_a);
    void *pad_raw = g_ActivePadState;
    SndPadView *pad = pad_raw;

    Audio_ProcessStep_002(cam);
    if ((pad->buttons_132 & g_RenderConst_001) != 0U) {
        return;
    }
    if ((pad->buttons_132 & g_RenderConst_002) != 0U) {
        cam->mode_00 = 4;
    } else if (cam->alt_flag_158 != 0) {
        cam->mode_00 = 2;
    }
}

void Audio_UpdateHelper_001(s32 val_a) {
    SndCamState *cam = snd_ptr_from_s32(val_a);
    void *pad_raw = g_ActivePadState;
    SndPadView *pad = pad_raw;

    Audio_ProcessStep_003(cam);
    if ((pad->buttons_132 & g_RenderConst_002) != 0U) {
        cam->mode_00 = 4;
    }
}

void Audio_GetOrSetField_001(s32 val_a) {
    Audio_ProcessStep_004(val_a, val_a + 0x40, 0);
}

s32 Audio_ProcessStep_002(void *obj_a) {
    SndCamState *cam = obj_a;
    return snd_update_camera_follow(cam, &cam->target_pos_a0, &cam->target_rot_b0);
}

s32 Audio_ProcessStep_003(void *obj_a) {
    SndCamState *cam = obj_a;
    return snd_update_camera_follow(cam, &cam->target_pos_c0, &cam->target_rot_d0);
}

s32 Audio_ProcessStep_004(s32 val_a, s32 val_b, s32 val_c) {
    SndCamState *cam = snd_ptr_from_s32(val_a);
    const SndVec3 *rot_vec = snd_ptr_from_s32(val_b);
    SndVec3 delta;
    SndVec3 rot_diff;
    f32 final_rx;
    f32 final_ry;

    if (val_c == 0) {
        Camera_GetOrSetField_005(&delta, 0.0f, 0.0f, 0.0f);
    } else {
        void *pad_raw = g_ActivePadState;
        SndPadView *pad = pad_raw;
        f32 scale_x = -0.34906584f * (f32)pad->rstick_y_15b / 127.0f;
        f32 scale_y = -0.52359879f * (f32)pad->rstick_x_153 / 127.0f;
        Camera_GetOrSetField_005(&delta, scale_x, scale_y, 0.0f);
    }

    Camera_GetOrSetField_005(&rot_diff,
                             cam->rot_e0.x - delta.x,
                             cam->rot_e0.y - delta.y,
                             cam->rot_e0.z - delta.z);
    Camera_ProcessStep_033(&rot_diff.x);
    Camera_ProcessStep_033(&rot_diff.y);
    Camera_ProcessStep_033(&rot_diff.z);

    Camera_ProcessStep_034(snd_s32_from_ptr(&cam->rot_e0.x), cam->rot_e0.x, delta.x, 0.12f * rot_diff.x);
    Camera_ProcessStep_034(snd_s32_from_ptr(&cam->rot_e0.y), cam->rot_e0.y, delta.y, 0.12f * rot_diff.y);

    final_rx = rot_vec->x + cam->rot_e0.x;
    final_ry = rot_vec->y + cam->rot_e0.y;
    Camera_ProcessStep_033(&final_rx);
    Camera_ProcessStep_033(&final_ry);
    Anim_UpdateHelper_012(snd_ptr_from_s32(cam->anim_obj_08), final_rx, final_ry, rot_vec->z);
    return 0;
}

s32 Audio_ProcessStep_005(s32 val_a) {
    /* Binary stub immediately returns; unlabelled loader at 0x180810 follows. */
    (void)val_a;
    return 0;
}

void Audio_ProcessStep_006(void) {
    s32 next_bank = ((s32)g_AudioGpState_003 + 1) & 1;

    g_AudioGpState_003 = (u32)next_bank;
    if (next_bank == 0) {
        if (g_AudioGpState_001 > 0) {
            snd_flush_queue(g_AudioBuffer_003, g_AudioBuffer_004, g_AudioBuffer_005, g_AudioGpState_001);
        }
        g_AudioGpState_001 = 0;
    } else {
        if ((s32)g_AudioGpState_002 > 0) {
            snd_flush_queue(g_AudioBuffer_006, g_AudioBuffer_007, g_AudioBuffer_008, (s32)g_AudioGpState_002);
        }
        g_AudioGpState_002 = 0U;
    }
}

s32 Audio_GetOrSetField_002(s32 val_a) {
    return snd_load_bank_slot(g_MathFieldWork, val_a);
}

s32 Audio_UpdateHelper_002(s32 val_a) {
    return (Audio_UpdateHelper_062(g_MathFieldWork, val_a) == 0) ? 1 : 0;
}

void Audio_GetOrSetField_003(s32 val_a) {
    snd_unload_bank_slot(g_MathFieldWork, val_a);
}

s32 Audio_ProcessStep_007(s32 val_a) {
    SndSoundTrigger *trig = snd_ptr_from_s32(val_a);
    s32 slot_idx = Audio_UpdateHelper_060(snd_s32_from_ptr(g_MathFieldWork), trig->bank_id);

    if (slot_idx < 0) {
        scePrintf("SE Play Error!  \203\215\201[\203h\202\265\202\304\202\351\201H HD_FileID : %d\n",
                  trig->bank_id);
        return 0;
    }
    trig->voice_handle = Audio_ProcessStep_079(g_MathFieldWork, slot_idx,
                                               trig->prog_id, trig->note_id, trig->pitch_val);
    return trig->voice_handle;
}

void Audio_ProcessStep_008(s32 val_a, s32 val_b) {
    SndSoundTrigger *trig = snd_ptr_from_s32(val_a);
    s32 slot_idx = Audio_UpdateHelper_060(snd_s32_from_ptr(g_MathFieldWork), trig->bank_id);

    if (slot_idx < 0) {
        scePrintf("SE Play Error!  \203\215\201[\203h\202\265\202\304\202\351\201H HD_FileID : %d\n",
                  trig->bank_id);
        return;
    }
    trig->voice_handle = Audio_ProcessStep_080(g_MathFieldWork, slot_idx,
                                               trig->prog_id, trig->note_id, trig->pitch_val, val_b);
}

s32 Audio_ProcessStep_009(s32 val_a, s32 val_b, s32 val_c) {
    SndSoundTrigger *trig = snd_ptr_from_s32(val_a);
    s32 slot_idx = Audio_UpdateHelper_060(snd_s32_from_ptr(g_MathFieldWork), trig->bank_id);

    if (slot_idx < 0) {
        scePrintf("SE Play Error!  \203\215\201[\203h\202\265\202\304\202\351\201H HD_FileID : %d\n",
                  trig->bank_id);
        return 0;
    }
    trig->voice_handle = Audio_ProcessStep_081(g_MathFieldWork, slot_idx,
                                               trig->prog_id, trig->note_id, trig->pitch_val, val_b, val_c);
    return trig->voice_handle;
}

s32 Audio_UpdateHelper_003(s32 val_a, s32 val_b) {
    MichRectConfig rect;

    ViewportRect_InitDefault(&rect);
    rect.origin_x = val_a;
    rect.origin_y = val_b;
    return Audio_ProcessStep_007(snd_s32_from_ptr(&rect));
}

void Audio_UpdateHelper_004(s32 val_a, s32 val_b, s32 val_c) {
    MichRectConfig rect;

    ViewportRect_InitDefault(&rect);
    rect.origin_x = val_a;
    rect.origin_y = val_b;
    Audio_ProcessStep_008(snd_s32_from_ptr(&rect), val_c);
}

s32 Audio_UpdateHelper_005(s32 val_a) {
    SndSoundTrigger *trig = snd_ptr_from_s32(val_a);
    s32 slot_idx = Audio_UpdateHelper_060(snd_s32_from_ptr(g_MathFieldWork), trig->bank_id);

    if (slot_idx < 0) {
        return 0;
    }
    return Audio_UpdateHelper_064(snd_s32_from_ptr(g_MathFieldWork), slot_idx,
                                  trig->prog_id, trig->note_id, trig->voice_handle);
}

s32 Audio_UpdateHelper_006(s32 val_a, s32 val_b) {
    SndSoundTrigger *trig = snd_ptr_from_s32(val_a);
    s32 slot_idx = Audio_UpdateHelper_060(snd_s32_from_ptr(g_MathFieldWork), trig->bank_id);

    return Audio_UpdateHelper_065(snd_s32_from_ptr(g_MathFieldWork), slot_idx,
                                  trig->voice_handle, (s16)val_b);
}

s32 Audio_ProcessStep_010(s32 val_a, s32 val_b, s32 val_c) {
    SndSoundTrigger *trig = snd_ptr_from_s32(val_a);

    if (g_AudioGpState_003 == 0U) {
        snd_enqueue_trigger(g_AudioBuffer_003, g_AudioBuffer_004, g_AudioBuffer_005,
                          &g_AudioGpState_001, trig, (s16)val_b, (s16)val_c);
    } else {
        s32 count = (s32)g_AudioGpState_002;
        snd_enqueue_trigger(g_AudioBuffer_006, g_AudioBuffer_007, g_AudioBuffer_008,
                          &count, trig, (s16)val_b, (s16)val_c);
        g_AudioGpState_002 = (u32)count;
    }
    return 0;
}

s32 Audio_UpdateHelper_007(void *obj_a, void *obj_b) {
    SndSoundTrigger *dst = obj_a;
    const SndSoundTrigger *src = obj_b;

    *dst = *src;
    return snd_s32_from_ptr(dst);
}

s32 Audio_GetOrSetField_004(void) {
    return 1;
}

s32 Audio_GetOrSetField_005(void) {
    return 0;
}

s32 Audio_GetOrSetField_006(void) {
    return 0;
}

s32 Audio_GetOrSetField_007(void *obj_a) {
    SndTim2Block *blk = obj_a;

    blk->tim2_ptr_40 = 0;
    blk->clut_ptr_44 = 0;
    return 0;
}

void Audio_UpdateHelper_008(void *obj_a) {
    SndTim2Block *blk = obj_a;

    if (blk->tim2_ptr_40 != 0) {
        Boot_ProcessStep_009(blk->tim2_ptr_40);
    }
    blk->tim2_ptr_40 = 0;
    blk->clut_ptr_44 = 0;
}

s32 Audio_UpdateHelper_009(void *obj_a, s32 val_b) {
    SndTim2Block *blk = obj_a;

    blk->tim2_ptr_40 = val_b;
    blk->clut_ptr_44 = Core_UpdateHelper_032(snd_ptr_from_s32(val_b));
    Core_ProcessStep_080(blk, snd_ptr_from_s32(blk->tim2_ptr_40));
    Core_ProcessStep_080(&blk->tex_id_20, snd_ptr_from_s32(blk->tim2_ptr_40));
    return 0;
}

s32 Audio_GetOrSetField_008(s32 val_a, s32 val_b) {
    return Core_ProcessStep_077(val_b, val_a + (g_RenderViewContext * 0x20), 0);
}

s32 Audio_GetOrSetField_009(s32 val_a, s32 val_b) {
    snd_link_dma_tag_20(snd_ptr_from_s32(val_b), snd_ptr_from_s32(val_a + (g_RenderViewContext * 0x20)));
    return 0;
}

s32 Audio_UpdateHelper_010(void *obj_a, s32 val_b) {
    SndTim2Block *blk = obj_a;

    blk->tim2_ptr_40 = val_b;
    blk->clut_ptr_44 = Core_UpdateHelper_032(snd_ptr_from_s32(val_b));
    Core_ProcessStep_080(blk, snd_ptr_from_s32(blk->tim2_ptr_40));
    Core_ProcessStep_080(&blk->tex_id_20, snd_ptr_from_s32(blk->tim2_ptr_40));
    return 0;
}

void Audio_GetOrSetField_010(void *obj_a) {
    SndTim2Block *blk = obj_a;

    blk->tim2_ptr_40 = 0;
    blk->clut_ptr_44 = 0;
}

void Audio_GetOrSetField_011(void) {
}

void Audio_ProcessStep_011(void *obj_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e, s32 val_f, s32 val_g) {
    SndGifPacket *pkts = obj_a;
    s32 i;

    (void)val_b;
    (void)val_c;
    (void)val_d;
    (void)val_e;
    (void)val_f;
    (void)val_g;

    for (i = 0; i < 2; i++) {
        pkts[i].dma_tag_lo = 0x20000002U;
        pkts[i].dma_tag_hi = 0U;
        pkts[i].vif_nop0 = 0U;
        pkts[i].vif_nop1 = 0U;
        pkts[i].gif_tag_lo = 0x2000400000008001ULL;
        pkts[i].gif_tag_hi = 7ULL;
        pkts[i].reg_data_hi = 0ULL;
    }
}

s32 Audio_ProcessStep_012(void *obj_a, void *obj_b) {
    SndGifPacket *pkts = obj_a;
    const SndTim2Block *blk = obj_b;
    const void *tim2 = snd_ptr_from_s32(blk->tim2_ptr_40);
    const void *clut = snd_ptr_from_s32(blk->clut_ptr_44);

    pkts[0].reg_data_lo = snd_build_tex0(pkts[0].reg_data_lo, tim2, clut);
    pkts[1].reg_data_lo = snd_build_tex0(pkts[1].reg_data_lo, tim2, clut);
    return 0;
}

s32 Audio_GetOrSetField_012(s32 val_a, s32 val_b) {
    return Core_ProcessStep_076(val_b, val_a + (g_RenderViewContext * 0x30), 0);
}

void Audio_GetOrSetField_013(void) {
}
