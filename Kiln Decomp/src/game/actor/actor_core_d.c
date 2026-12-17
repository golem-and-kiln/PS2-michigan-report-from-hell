/* Event and dialogue script virtual machine update loop and opcode dispatcher. */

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
#include "actor/actor_core_d.h"

static const MichActorVmFwdEntry s_actor_vm_fwd_table[] = {
    { 0x078U, VM_FWD_STEP_001,   0x00U, 0U },
    { 0x079U, VM_FWD_STEP_001,   0x01U, 0U },
    { 0x07AU, VM_FWD_STEP_001,   0x02U, 0U },
    { 0x07BU, VM_FWD_STEP_001,   0x03U, 0U },
    { 0x07CU, VM_FWD_STEP_001,   0x04U, 0U },
    { 0x07DU, VM_FWD_STEP_005,   0x05U, 0U },
    { 0x07EU, VM_FWD_STEP_001,   0x06U, 0U },
    { 0x07FU, VM_FWD_STEP_002,   0x07U, 0U },
    { 0x080U, VM_FWD_STEP_007,   0x08U, 1U },
    { 0x081U, VM_FWD_STEP_005,   0x09U, 0U },
    { 0x082U, VM_FWD_STEP_006,   0x0AU, 1U },
    { 0x083U, VM_FWD_STEP_006,   0x0BU, 1U },
    { 0x0A0U, VM_FWD_STEP_002,   0x64U, 0U },
    { 0x0A1U, VM_FWD_STEP_001,   0x65U, 0U },
    { 0x0A2U, VM_FWD_STEP_002,   0x66U, 0U },
    { 0x0A3U, VM_FWD_HELPER_003, 0x67U, 0U },
    { 0x0A4U, VM_FWD_STEP_002,   0x68U, 0U },
    { 0x0A5U, VM_FWD_STEP_001,   0x69U, 0U },
    { 0x0A6U, VM_FWD_STEP_002,   0x6AU, 0U },
    { 0x0A7U, VM_FWD_STEP_001,   0x6BU, 0U },
    { 0x0A8U, VM_FWD_STEP_001,   0x6CU, 0U },
    { 0x0A9U, VM_FWD_HELPER_003, 0x6DU, 0U },
    { 0x0AAU, VM_FWD_STEP_001,   0x6EU, 0U },
    { 0x0ABU, VM_FWD_STEP_001,   0x6FU, 0U },
    { 0x0ACU, VM_FWD_STEP_001,   0x70U, 0U },
    { 0x0C8U, VM_FWD_STEP_001,   0x14U, 0U },
    { 0x0C9U, VM_FWD_STEP_003,   0x15U, 0U },
    { 0x0CAU, VM_FWD_STEP_003,   0x16U, 0U },
    { 0x0CBU, VM_FWD_STEP_003,   0x17U, 0U },
    { 0x0CCU, VM_FWD_STEP_001,   0x18U, 0U },
    { 0x0F0U, VM_FWD_STEP_001,   0x5AU, 0U },
    { 0x0F1U, VM_FWD_STEP_003,   0x5BU, 0U },
    { 0x0F2U, VM_FWD_STEP_003,   0x5CU, 0U },
    { 0x0F3U, VM_FWD_STEP_002,   0x5DU, 0U },
    { 0x0F4U, VM_FWD_HELPER_003, 0x5EU, 0U },
    { 0x0F5U, VM_FWD_STEP_001,   0x5FU, 0U },
    { 0x0F6U, VM_FWD_STEP_001,   0x60U, 0U },
    { 0x0F7U, VM_FWD_STEP_001,   0x61U, 0U },
    { 0x0F8U, VM_FWD_STEP_001,   0x62U, 0U },
    { 0x0F9U, VM_FWD_STEP_001,   0x63U, 1U },
    { 0x118U, VM_FWD_STEP_003,   0x78U, 0U },
    { 0x119U, VM_FWD_STEP_001,   0x79U, 0U },
    { 0x11AU, VM_FWD_STEP_003,   0x7AU, 0U },
    { 0x11BU, VM_FWD_STEP_003,   0x7BU, 0U },
    { 0x11CU, VM_FWD_STEP_003,   0x7CU, 0U },
    { 0x11DU, VM_FWD_STEP_003,   0x7DU, 0U },
    { 0x11EU, VM_FWD_STEP_001,   0x7EU, 0U },
    { 0x11FU, VM_FWD_STEP_003,   0x7FU, 0U },
    { 0x120U, VM_FWD_STEP_001,   0x80U, 0U },
    { 0x121U, VM_FWD_STEP_001,   0x81U, 0U },
    { 0x140U, VM_FWD_STEP_004,   0x1EU, 1U },
    { 0x141U, VM_FWD_STEP_004,   0x1FU, 1U },
    { 0x142U, VM_FWD_STEP_005,   0x20U, 0U },
    { 0x143U, VM_FWD_STEP_002,   0x21U, 0U },
    { 0x144U, VM_FWD_STEP_002,   0x22U, 0U },
    { 0x145U, VM_FWD_STEP_002,   0x23U, 0U },
    { 0x146U, VM_FWD_STEP_002,   0x24U, 0U },
    { 0x147U, VM_FWD_STEP_002,   0x25U, 0U },
    { 0x148U, VM_FWD_STEP_004,   0x26U, 0U },
    { 0x149U, VM_FWD_STEP_004,   0x27U, 0U },
    { 0x14AU, VM_FWD_STEP_002,   0x28U, 0U },
    { 0x14BU, VM_FWD_STEP_002,   0x29U, 0U },
    { 0x14CU, VM_FWD_HELPER_003, 0x2AU, 1U },
    { 0x14DU, VM_FWD_STEP_001,   0x2BU, 1U },
    { 0x14EU, VM_FWD_STEP_002,   0x2CU, 0U },
    { 0x14FU, VM_FWD_HELPER_003, 0x2DU, 0U },
    { 0x150U, VM_FWD_STEP_002,   0x2EU, 0U },
    { 0x151U, VM_FWD_STEP_002,   0x2FU, 0U },
    { 0x152U, VM_FWD_STEP_002,   0x30U, 0U },
    { 0x153U, VM_FWD_STEP_001,   0x31U, 0U },
    { 0x154U, VM_FWD_HELPER_003, 0x32U, 0U },
    { 0x155U, VM_FWD_STEP_005,   0x33U, 0U },
    { 0x156U, VM_FWD_HELPER_003, 0x34U, 0U },
    { 0x157U, VM_FWD_HELPER_003, 0x35U, 0U },
    { 0x158U, VM_FWD_HELPER_003, 0x36U, 0U },
    { 0x159U, VM_FWD_STEP_001,   0x37U, 0U },
    { 0x15AU, VM_FWD_STEP_001,   0x38U, 0U },
    { 0x15BU, VM_FWD_STEP_002,   0x39U, 0U },
    { 0x15CU, VM_FWD_HELPER_003, 0x3AU, 0U },
    { 0x169U, VM_FWD_HELPER_003, 0x47U, 1U },
    { 0x16AU, VM_FWD_STEP_002,   0x48U, 0U },
    { 0x16BU, VM_FWD_STEP_002,   0x49U, 0U },
    { 0x16CU, VM_FWD_STEP_002,   0x4AU, 0U },
    { 0x16DU, VM_FWD_STEP_002,   0x4BU, 0U },
    { 0x171U, VM_FWD_STEP_002,   0x4FU, 0U },
    { 0x172U, VM_FWD_HELPER_003, 0x50U, 0U },
    { 0x173U, VM_FWD_STEP_002,   0x51U, 0U },
    { 0x174U, VM_FWD_HELPER_003, 0x52U, 0U },
    { 0x176U, VM_FWD_HELPER_003, 0x54U, 0U },
    { 0x177U, VM_FWD_STEP_003,   0x55U, 0U },
    { 0x178U, VM_FWD_STEP_001,   0x56U, 0U },
    { 0x190U, VM_FWD_STEP_002,   0x8CU, 0U },
    { 0x191U, VM_FWD_STEP_002,   0x8DU, 1U },
    { 0x192U, VM_FWD_STEP_001,   0x8EU, 1U },
    { 0x193U, VM_FWD_STEP_001,   0x8FU, 1U },
    { 0x194U, VM_FWD_STEP_001,   0x90U, 1U },
    { 0x196U, VM_FWD_STEP_001,   0x92U, 0U },
    { 0x197U, VM_FWD_STEP_001,   0x93U, 0U },
    { 0x198U, VM_FWD_STEP_001,   0x94U, 0U },
    { 0x19AU, VM_FWD_STEP_002,   0x96U, 1U },
    { 0x19BU, VM_FWD_STEP_006,   0x97U, 1U },
    { 0x19CU, VM_FWD_STEP_002,   0x98U, 1U },
    { 0x19DU, VM_FWD_STEP_001,   0x99U, 1U },
    { 0x19EU, VM_FWD_STEP_002,   0x9AU, 0U },
    { 0x19FU, VM_FWD_STEP_001,   0x9BU, 1U },
    { 0x1A0U, VM_FWD_STEP_001,   0x9CU, 0U },
    { 0x1A1U, VM_FWD_STEP_001,   0x9DU, 0U },
    { 0x1A4U, VM_FWD_STEP_001,   0x9EU, 1U },
    { 0x1A5U, VM_FWD_HELPER_003, 0x9FU, 1U },
    { 0x1A6U, VM_FWD_STEP_001,   0xA0U, 1U },
    { 0x1A7U, VM_FWD_STEP_001,   0xA1U, 1U },
    { 0x1AAU, VM_FWD_STEP_005,   0xA2U, 0U },
    { 0x1ABU, VM_FWD_STEP_004,   0xA3U, 0U },
    { 0x1ACU, VM_FWD_STEP_004,   0xA4U, 0U },
    { 0x1ADU, VM_FWD_STEP_002,   0xA5U, 0U },
    { 0x1AEU, VM_FWD_STEP_001,   0xA6U, 0U },
    { 0x1AFU, VM_FWD_STEP_001,   0xA7U, 0U },
    { 0x1B0U, VM_FWD_STEP_002,   0xA8U, 0U },
    { 0x1B3U, VM_FWD_STEP_002,   0xABU, 0U },
    { 0x1B4U, VM_FWD_STEP_002,   0xACU, 0U },
    { 0x1B5U, VM_FWD_STEP_006,   0xADU, 1U },
    { 0x1B6U, VM_FWD_STEP_002,   0xAEU, 0U },
    { 0x1B7U, VM_FWD_HELPER_003, 0xAFU, 0U },
    { 0x1B8U, VM_FWD_STEP_005,   0xB0U, 0U },
    { 0x1B9U, VM_FWD_HELPER_003, 0xB1U, 1U },
    { 0x1BAU, VM_FWD_STEP_007,   0xB2U, 1U },
    { 0x1BBU, VM_FWD_STEP_002,   0xB3U, 0U },
    { 0x1BCU, VM_FWD_STEP_002,   0xB4U, 0U },
    { 0x1BDU, VM_FWD_STEP_001,   0xB5U, 0U },
    { 0x1BEU, VM_FWD_STEP_002,   0xB6U, 0U },
    { 0x1BFU, VM_FWD_HELPER_003, 0xB7U, 0U },
    { 0x1C0U, VM_FWD_STEP_005,   0xB8U, 0U },
    { 0x1C1U, VM_FWD_STEP_001,   0xB9U, 0U },
    { 0x1C2U, VM_FWD_STEP_001,   0xBAU, 0U },
    { 0x1C3U, VM_FWD_STEP_002,   0xBBU, 0U },
    { 0x1C4U, VM_FWD_STEP_004,   0xBCU, 0U },
    { 0x1C5U, VM_FWD_STEP_004,   0xBDU, 0U },
    { 0x1C6U, VM_FWD_HELPER_003, 0xBEU, 0U },
    { 0x1C7U, VM_FWD_STEP_001,   0xBFU, 1U },
    { 0x1C8U, VM_FWD_STEP_001,   0xC0U, 0U },
    { 0x1C9U, VM_FWD_STEP_001,   0xC1U, 0U },
    { 0x1CAU, VM_FWD_HELPER_003, 0xC2U, 0U },
    { 0x1CBU, VM_FWD_STEP_001,   0xC3U, 0U },
    { 0x1CCU, VM_FWD_STEP_001,   0xC4U, 1U },
    { 0x1CDU, VM_FWD_STEP_001,   0xC5U, 1U },
    { 0x1CEU, VM_FWD_STEP_001,   0xC6U, 0U },
    { 0x1CFU, VM_FWD_STEP_001,   0xC7U, 0U },
    { 0x1D0U, VM_FWD_STEP_001,   0xC8U, 1U },
    { 0x1D1U, VM_FWD_STEP_001,   0xC9U, 1U },
    { 0x1D2U, VM_FWD_STEP_002,   0xCAU, 0U },
    { 0x1D3U, VM_FWD_STEP_001,   0xCBU, 0U },
    { 0x1D4U, VM_FWD_STEP_007,   0xCCU, 1U },
    { 0x1D5U, VM_FWD_STEP_002,   0xCDU, 0U },
    { 0x1D6U, VM_FWD_STEP_001,   0xCEU, 0U },
    { 0x1D7U, VM_FWD_STEP_001,   0xCFU, 0U },
    { 0x1D8U, VM_FWD_STEP_001,   0xD0U, 0U },
    { 0x1D9U, VM_FWD_HELPER_003, 0xD1U, 1U },
    { 0x1DAU, VM_FWD_HELPER_003, 0xD2U, 1U },
    { 0x1DBU, VM_FWD_STEP_001,   0xD3U, 1U },
    { 0x1DDU, VM_FWD_STEP_001,   0xD5U, 1U },
    { 0x1E0U, VM_FWD_STEP_001,   0xD8U, 1U },
    { 0x1E2U, VM_FWD_STEP_002,   0xDAU, 0U },
    { 0x1E4U, VM_FWD_STEP_002,   0xDCU, 1U },
    { 0x1E5U, VM_FWD_STEP_002,   0xDDU, 0U },
    { 0x1E6U, VM_FWD_STEP_001,   0xDEU, 0U },
    { 0x1E7U, VM_FWD_HELPER_003, 0xDFU, 0U },
    { 0x1E8U, VM_FWD_HELPER_003, 0xE0U, 0U },
    { 0x1E9U, VM_FWD_HELPER_003, 0xE1U, 1U },
    { 0x1ECU, VM_FWD_HELPER_003, 0xE4U, 1U },
    { 0x1EDU, VM_FWD_STEP_002,   0xE5U, 1U },
    { 0x1EEU, VM_FWD_STEP_001,   0xE6U, 1U },
    { 0x1EFU, VM_FWD_STEP_001,   0xE7U, 1U },
    { 0x1F0U, VM_FWD_HELPER_003, 0xE8U, 1U },
    { 0x1F1U, VM_FWD_HELPER_003, 0xE9U, 1U },
    { 0x1F2U, VM_FWD_HELPER_003, 0xEAU, 1U },
    { 0x1F3U, VM_FWD_STEP_001,   0xEBU, 1U },
    { 0x1F4U, VM_FWD_STEP_001,   0xECU, 1U },
    { 0x1F5U, VM_FWD_STEP_001,   0xEDU, 1U },
    { 0x1F6U, VM_FWD_HELPER_003, 0xEEU, 1U },
    { 0x1F7U, VM_FWD_HELPER_003, 0xEFU, 1U },
    { 0x1F8U, VM_FWD_HELPER_003, 0xF0U, 1U },
    { 0x1F9U, VM_FWD_HELPER_003, 0xF1U, 1U }
};

static void *actor_d_decode_ptr(s32 addr) {
    uintptr_t raw = (uintptr_t)(u32)addr;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static s32 actor_d_encode_ptr(void *obj) {
    uintptr_t raw = 0;

    memcpy(&raw, &obj, sizeof(raw));
    return (s32)(u32)raw;
}

static s16 actor_d_read_s16(MichActorEventVm *self) {
    s16 *script = actor_d_decode_ptr(self->script_5b0);
    s16 val = script[self->pc_794];

    self->pc_794++;
    return val;
}

static s16 actor_d_scale_pal_frames(const MichActorEventVm *self, s16 frames) {
    if (g_MovieGpState_038 == 0U && self->is_pal_5f8 == 1U) {
        return (s16)(((s32)frames * 5) / 6);
    }
    return frames;
}

static void actor_d_set_audio_channel(s32 channel_id) {
    void *raw_stage = g_StageEntityState;

    AudioRouter_SetActiveChannel(raw_stage, channel_id);
}

static s32 actor_d_is_gvg_ready(void) {
    void *raw_field = g_MathFieldWork;

    return CameraUnit_IsFlagBit3Set(raw_field);
}

static void actor_d_dispatch_fwd(MichActorEventVm *self, const MichActorVmFwdEntry *entry) {
    s32 sub_id = (s32)entry->sub_id;

    switch (entry->kind) {
        case VM_FWD_HELPER_003:
            Event_UpdateHelper_003(actor_d_encode_ptr(self), sub_id);
            break;
        case VM_FWD_STEP_001:
            Event_ProcessStep_001(self, sub_id);
            break;
        case VM_FWD_STEP_002:
            Event_ProcessStep_002(self, sub_id);
            break;
        case VM_FWD_STEP_003:
            Event_ProcessStep_003(self, sub_id);
            break;
        case VM_FWD_STEP_004:
            Event_ProcessStep_004(self, sub_id);
            break;
        case VM_FWD_STEP_005:
            Event_ProcessStep_005(self, sub_id);
            break;
        case VM_FWD_STEP_006:
            Event_ProcessStep_006(self, sub_id);
            break;
        case VM_FWD_STEP_007:
            Event_ProcessStep_007(self, sub_id);
            break;
        default:
            break;
    }
}

static s32 actor_d_handle_skip(MichActorEventVm *self) {
    void *pad_raw = g_ActivePadState;
    MichActorDPadView *pad = pad_raw;

    if ((pad->edge_132 & ACTOR_D_PAD_START) != 0U &&
        pad->held_130 == ACTOR_D_PAD_START &&
        self->can_skip_5c4 != 0U &&
        self->wait_audio_864 == 0) {
        self->skipping_5c0 = 1;
        actor_d_set_audio_channel(1);
    }

    if (self->can_skip_5c4 == 0U && self->skipping_5c0 != 0) {
        actor_d_set_audio_channel((self->night_vision_5a4 != 0) ? 2 : 0);
        self->skipping_5c0 = 0;
    }

    if (self->skipping_5c0 != 0) {
        self->fade_mode_5cc = 3;
        if (Audio_GetOrSetField_110(g_MenuBuffer_023) != 0) {
            self->wait_audio_864 = 0;
            self->wait_voice_868 = 0;
            if (actor_d_is_gvg_ready() != 0) {
                Audio_UpdateHelper_079(g_MenuBuffer_023);
            }
        }
        if (Audio_GetOrSetField_112(g_MenuBuffer_023) == 1) {
            self->wait_86c = 0;
            if (actor_d_is_gvg_ready() != 0) {
                Audio_UpdateHelper_083(g_MenuBuffer_023);
            }
        } else if (Audio_GetOrSetField_112(g_MenuBuffer_023) == 2) {
            self->wait_86c = 0;
            if (actor_d_is_gvg_ready() != 0) {
                Audio_UpdateHelper_082(actor_d_encode_ptr(g_MenuBuffer_023));
            }
        }
    }

    Event_GetOrSetField_002();
    return self->skipping_5c0;
}

static void actor_d_handle_choice_menu(MichActorEventVm *self) {
    void *pad_raw = g_ActivePadState;
    MichActorDPadView *pad = pad_raw;
    s8 prev_stick;
    s8 cur_stick;
    s32 row_y;
    s32 i;

    if (self->choice_count_7d2 == 0) {
        self->choice_count_7d2 = 1;
    }
    if ((pad->edge_132 & ACTOR_D_PAD_DOWN) != 0U &&
        self->choice_cursor_7d1 < (self->choice_count_7d2 - 1)) {
        self->choice_cursor_7d1++;
    }
    if ((pad->edge_132 & ACTOR_D_PAD_UP) != 0U && self->choice_cursor_7d1 > 0) {
        self->choice_cursor_7d1--;
    }

    prev_stick = g_ActorGpState_006;
    cur_stick = pad->stick_y_16b;
    g_ActorGpState_006 = cur_stick;
    if (prev_stick < 0x40 && cur_stick >= 0x41 &&
        self->choice_cursor_7d1 < (self->choice_count_7d2 - 1)) {
        self->choice_cursor_7d1++;
    }
    if (prev_stick >= -0x3F && cur_stick < -0x40 && self->choice_cursor_7d1 > 0) {
        self->choice_cursor_7d1--;
    }

    Event_UpdateHelper_002(actor_d_decode_ptr(self->obj_5a0));
    row_y = 0xE0;
    for (i = 0; i < (s32)self->choice_count_7d2; i++) {
        if (i == (s32)self->choice_cursor_7d1) {
            Field_GetOrSetField_005(self->text_buf_80, 0x80, 0x80, 0x80, 0x80);
        } else {
            Field_GetOrSetField_005(self->text_buf_80, 0x80, 0x80, 0x80, 0x40);
        }
        Actor_ProcessStep_102(actor_d_encode_ptr(self->text_buf_80), self->lines_7b0[i], 0xA0, row_y / 2);
        row_y += self->line_step_e4;
    }
    Event_UpdateHelper_001(self->text_buf_80);

    if ((pad->edge_132 & g_RenderConst_001) != 0U) {
        self->state_7d4 = 1;
        scePrintf("selected!  %d\n", (s32)self->choice_cursor_7d1);
    }
}

static void actor_d_render_dialog_lines(MichActorEventVm *self) {
    MichActorDObjView *obj = actor_d_decode_ptr(self->obj_5a0);
    s32 i;
    s32 row_y;

    switch (self->dialog_layout_5fc) {
        case 0:
            row_y = 0xE6;
            for (i = 0; i < self->line_count_7ac; i++) {
                Actor_ProcessStep_101(self->obj_5a0, actor_d_decode_ptr(self->lines_7b0[i]), 0x30, row_y / 2);
                row_y += obj->line_height_64;
            }
            break;
        case 1:
            if (self->line_count_7ac == 1) {
                row_y = 0x15C - obj->line_height_64;
            } else if (self->line_count_7ac == 2) {
                row_y = 0x140 - obj->line_height_64;
            } else if (self->line_count_7ac == 3) {
                row_y = 0x12C - obj->line_height_64;
            } else {
                row_y = 0;
            }
            for (i = 0; i < self->line_count_7ac; i++) {
                Actor_ProcessStep_102(self->obj_5a0, self->lines_7b0[i], 0x140, row_y / 2);
                row_y += obj->line_height_64;
            }
            break;
        case 2:
            row_y = 0xC6;
            for (i = 0; i < 8; i++) {
                Actor_ProcessStep_101(self->obj_5a0, actor_d_decode_ptr(self->extra_lines_24[i]), 0x1A4, row_y / 2);
                row_y += obj->line_height_64;
            }
            break;
        case 3:
            Actor_ProcessStep_102(self->obj_5a0, self->extra_lines_24[0], self->text_pos_x_04, 0xA0);
            break;
        default:
            break;
    }
}

static s32 actor_d_update_fade_and_text(MichActorEventVm *self) {
    if (self->wait_timer_79c != 0) {
        self->wait_timer_79c--;
        return 1;
    }
    if (self->wait_frames_798 != 0) {
        self->wait_frames_798 = (self->skipping_5c0 != 0) ? 0 : (self->wait_frames_798 - 1);
    }

    if (self->fade_step_7a4 != 0.0f) {
        f32 next_alpha = self->fade_alpha_7a8 + self->fade_step_7a4;

        if (next_alpha >= 128.0f) {
            self->fade_alpha_7a8 = 128.0f;
            self->fade_step_7a4 = 0.0f;
        } else if (next_alpha <= 0.0f) {
            self->fade_alpha_7a8 = 0.0f;
            self->fade_step_7a4 = 0.0f;
            self->text_visible_20 = 0U;
        } else {
            self->fade_alpha_7a8 = next_alpha;
        }
    }

    if (self->fade_alpha_7a8 > 0.0f) {
        MichActorDObjView *obj = actor_d_decode_ptr(self->obj_5a0);

        if (self->skipping_5c0 != 0) {
            self->fade_alpha_7a8 = 0.0f;
            self->fade_step_7a4 = 0.0f;
        }
        Field_GetOrSetField_004(self);
        if (self->dialog_layout_5fc == 0) {
            obj->fade_alpha_83 = (u8)self->fade_alpha_7a8;
        } else {
            f32 voice_alpha = Audio_UpdateHelper_081(g_MenuBuffer_023);
            f32 clamped = (self->fade_alpha_7a8 <= voice_alpha) ? self->fade_alpha_7a8 : voice_alpha;
            obj->fade_alpha_83 = (u8)clamped;
        }
        actor_d_render_dialog_lines(self);
        if (self->fade_step_7a4 != 0.0f) {
            return 1;
        }
    }
    return 0;
}

static s32 actor_d_check_waits(MichActorEventVm *self) {
    void *pad_raw = g_ActivePadState;
    MichActorDPadView *pad = pad_raw;

    if (g_ActorBuffer_001 != 0) {
        return 1;
    }

    if (self->wait_mode_7a0 == 2) {
        if ((pad->edge_132 & ACTOR_D_PAD_CROSS) == 0U) {
            return 1;
        }
        self->wait_frames_798 = 0;
        self->wait_mode_7a0 = 0;
    }

    if (self->wait_frames_798 != 0) {
        if (self->wait_mode_7a0 == 0 || (pad->edge_132 & ACTOR_D_PAD_CROSS) == 0U) {
            return 1;
        }
        self->wait_frames_798 = 0;
    }

    if (self->wait_mode_7a0 == 3) {
        if (self->arr_5d0[self->idx_5e8] != 0) {
            return 1;
        }
        self->wait_frames_798 = 0;
        self->wait_mode_7a0 = 0;
        self->idx_5e8 = -1;
        self->val_5ec = 0;
    }

    if (self->wait_pcm_85c != 0) {
        s32 pcm_state = Audio_GetOrSetField_006() & 0xFF;

        if (self->wait_pcm_85c == 1) {
            if (pcm_state == 1) {
                self->wait_pcm_85c = 0;
                self->pcm_timeout_860 = 0;
            } else {
                self->pcm_timeout_860++;
                if (self->pcm_timeout_860 >= 0x5B) {
                    scePrintf("PCM timeout\n");
                    self->wait_pcm_85c = 0;
                    self->pcm_timeout_860 = 0;
                }
            }
        } else if (self->wait_pcm_85c == 2 && pcm_state == 0) {
            self->wait_pcm_85c = 0;
            self->pcm_timeout_860 = 0;
        }

        if (self->skipping_5c0 == 0) {
            return 1;
        }
        self->wait_pcm_85c = 0;
        self->pcm_timeout_860 = 0;
    }

    if (self->wait_voice_868 != 0) {
        if (Audio_GetOrSetField_110(g_MenuBuffer_023) != 0) {
            return 1;
        }
        self->fade_mode_5cc = 3;
        self->wait_voice_868 = 0;
    }

    if (self->wait_audio_864 != 0) {
        if (Audio_GetOrSetField_110(g_MenuBuffer_023) == 0) {
            self->fade_mode_5cc = 3;
            self->wait_voice_868 = 0;
            self->wait_audio_864 = 0;
            return 1;
        }
        if (Audio_UpdateHelper_080() == 0) {
            return 1;
        }
        self->wait_audio_864 = 0;
    }

    if (self->wait_86c != 0) {
        if (Audio_GetOrSetField_112(g_MenuBuffer_023) != 0) {
            return 1;
        }
        self->wait_86c = 0;
    }

    if (self->wait_gvg_5f0 != 0) {
        if (actor_d_is_gvg_ready() == 0) {
            return 1;
        }
        self->wait_gvg_5f0 = 0;
    }

    return 0;
}

static void actor_d_read_text_lines(MichActorEventVm *self, s16 count, s32 has_extra_arg) {
    s16 *script = actor_d_decode_ptr(self->script_5b0);
    s32 i;

    if (has_extra_arg != 0) {
        (void)actor_d_read_s16(self);
        scePrintf("SET_TEXT2  %d---%d\n", (s32)count, 0);
    } else {
        scePrintf("SET_TEXT    %d\n", (s32)count);
    }

    self->line_count_7ac = (s32)count;
    for (i = 0; i < 8; i++) {
        if (i < self->line_count_7ac) {
            s16 *entry_ptr = &script[self->pc_794];
            s32 len;

            self->lines_7b0[i] = actor_d_encode_ptr(entry_ptr);
            len = Event_GetOrSetField_001(actor_d_encode_ptr(entry_ptr));
            self->pc_794 += len + 1;
        } else {
            self->lines_7b0[i] = 0;
        }
    }
}

static void actor_d_start_text_display(MichActorEventVm *self, s32 check_mode) {
    if (self->skipping_5c0 != 0) {
        self->line_count_7ac = 0;
        return;
    }
    if (check_mode != 0 && self->dialog_layout_5fc < 2) {
        return;
    }

    if (self->dialog_layout_5fc == 3 && self->speaker_id_00 == -1) {
        self->speaker_id_00 = 0;
    }
    if (self->line_count_7ac > 0) {
        s32 i;

        for (i = 0; i < self->line_count_7ac; i++) {
            if (self->lines_7b0[i] != 0) {
                self->history_44[self->history_count_64] = self->lines_7b0[i];
                self->history_count_64++;
            }
        }
    }
    if (self->text_visible_20 == 0U) {
        self->text_visible_20 = 1U;
        self->fade_alpha_7a8 = 0.0f;
        self->fade_step_7a4 = 128.0f;
        self->wait_frames_798 = 1;
    }
}

static void actor_d_exec_opcode(MichActorEventVm *self, s16 op, s32 *yield_out) {
    u32 i;
    s16 op_arg_a;
    s16 op_arg_b;
    s16 op_arg_c;

    *yield_out = 0;

    for (i = 0U; i < (sizeof(s_actor_vm_fwd_table) / sizeof(s_actor_vm_fwd_table[0])); i++) {
        if ((u16)op == s_actor_vm_fwd_table[i].opcode) {
            actor_d_dispatch_fwd(self, &s_actor_vm_fwd_table[i]);
            *yield_out = (s32)s_actor_vm_fwd_table[i].yields;
            return;
        }
    }

    switch ((u16)op) {
        case ACTOR_D_VM_OP_JUMP_IF_0:
            op_arg_a = actor_d_read_s16(self);
            scePrintf("============  Event %d  ============\n", (s32)op_arg_a);
            break;
        case ACTOR_D_VM_OP_END:
            scePrintf("END\n");
            if (Event_UpdateHelper_009(self, &op_arg_a) != 0) {
                self->pc_794 = (s32)op_arg_a;
            } else {
                scePrintf("\n");
                self->end_flag_5c8 = -1;
                self->pc_794 = self->len_5b8;
                self->state_7d4 = 0;
                if (self->skipping_5c0 != 0 && self->voice_skip_lock_5f4 == 0) {
                    Actor_GetOrSetField_076(self);
                }
                self->voice_skip_lock_5f4 = 0;
                self->skipping_5c0 = 0;
                *yield_out = 1;
            }
            break;
        case ACTOR_D_VM_OP_CALL_FUNC:
            op_arg_a = actor_d_read_s16(self);
            scePrintf("\nCALL_FUNC   %d\n", (s32)op_arg_a);
            Event_UpdateHelper_008(self, (s32)(s16)self->pc_794);
            self->pc_794 = (s32)(s16)Actor_UpdateHelper_034(self, (s32)op_arg_a);
            break;
        case ACTOR_D_VM_OP_IF:
            scePrintf("IF\n");
            if (self->cond_flag_7d0 != 0) {
                self->pc_794 += 2;
            }
            break;
        case ACTOR_D_VM_OP_ELSE:
            scePrintf("ELSE\n");
            break;
        case ACTOR_D_VM_OP_END_IF:
            scePrintf("END_IF\n");
            break;
        case ACTOR_D_VM_OP_SET_VAR:
            op_arg_a = actor_d_read_s16(self);
            op_arg_b = actor_d_read_s16(self);
            self->vars_7d8[op_arg_a] = (s32)op_arg_b;
            scePrintf("SET_VARIABLE %d, %d  ----%d\n", (s32)op_arg_a, (s32)op_arg_b, self->vars_7d8[op_arg_a]);
            break;
        case ACTOR_D_VM_OP_ADD_VAR:
            op_arg_a = actor_d_read_s16(self);
            op_arg_b = actor_d_read_s16(self);
            self->vars_7d8[op_arg_a] += (s32)op_arg_b;
            scePrintf("ADD_VARIABLE %d, %d  ----%d\n", (s32)op_arg_a, (s32)op_arg_b, self->vars_7d8[op_arg_a]);
            break;
        case ACTOR_D_VM_OP_CHK_VAR:
            op_arg_a = actor_d_read_s16(self);
            self->cond_flag_7d0 = (self->vars_7d8[op_arg_a] != 0) ? 1 : 0;
            scePrintf("CHECK_VARIABLE %d  ----%d\n", (s32)op_arg_a, self->vars_7d8[op_arg_a]);
            break;
        case ACTOR_D_VM_OP_SELECT: {
            s16 *script = actor_d_decode_ptr(self->script_5b0);
            s32 idx;

            op_arg_a = actor_d_read_s16(self);
            scePrintf("SELECT      %d\n", (s32)op_arg_a);
            self->line_count_7ac = (s32)op_arg_a;
            for (idx = 0; idx < 8; idx++) {
                if (idx < self->line_count_7ac) {
                    s16 *entry_ptr = &script[self->pc_794];
                    s32 len;

                    self->lines_7b0[idx] = actor_d_encode_ptr(entry_ptr);
                    len = Event_GetOrSetField_001(actor_d_encode_ptr(entry_ptr));
                    self->pc_794 += len + 1;
                } else {
                    self->lines_7b0[idx] = 0;
                }
            }
            self->state_7d4 = 2;
            self->choice_cursor_7d1 = 0;
            self->choice_count_7d2 = (s8)op_arg_a;
            *yield_out = 1;
            break;
        }
        case ACTOR_D_VM_OP_CHK_SEL:
            op_arg_a = actor_d_read_s16(self);
            scePrintf("CHECK_SELECT %d\n", (s32)op_arg_a);
            if ((s32)op_arg_a == (s32)self->choice_cursor_7d1) {
                scePrintf("select true\n");
                self->cond_flag_7d0 = 1;
            } else {
                scePrintf("selectfalse\n");
                self->cond_flag_7d0 = 0;
            }
            break;
        case ACTOR_D_VM_OP_LABEL:
            scePrintf("LABEL\n");
            break;
        case ACTOR_D_VM_OP_JUMP:
            op_arg_a = actor_d_read_s16(self);
            scePrintf("JUMP        %d\n", (s32)op_arg_a);
            self->pc_794 = ((s32)op_arg_a < self->len_5b8) ? (s32)op_arg_a : self->len_5b8;
            break;
        case ACTOR_D_VM_OP_WAIT:
            op_arg_a = actor_d_read_s16(self);
            scePrintf("WAIT        %d\n", (s32)op_arg_a);
            if (self->skipping_5c0 == 0) {
                self->wait_frames_798 = (s32)actor_d_scale_pal_frames(self, op_arg_a);
                self->wait_mode_7a0 = 0;
                *yield_out = 1;
            }
            break;
        case ACTOR_D_VM_OP_WAIT2:
            op_arg_a = actor_d_read_s16(self);
            scePrintf("WAIT2        %d\n", (s32)op_arg_a);
            self->wait_timer_79c = (s32)actor_d_scale_pal_frames(self, op_arg_a);
            self->wait_mode_7a0 = 0;
            *yield_out = 1;
            break;
        case ACTOR_D_VM_OP_WAIT_KEY:
            op_arg_a = actor_d_read_s16(self);
            scePrintf("WAIT_KEY    %d\n", (s32)op_arg_a);
            self->wait_frames_798 = (s32)op_arg_a;
            self->wait_mode_7a0 = (op_arg_a == 0) ? 2 : 1;
            *yield_out = 1;
            break;
        case ACTOR_D_VM_OP_SATOSH_IN:
            op_arg_a = actor_d_read_s16(self);
            scePrintf("SATOSH_IN!  %d\n", (s32)op_arg_a);
            Actor_ProcessStep_108(self);
            break;
        case ACTOR_D_VM_OP_SET_TEXT:
            op_arg_a = actor_d_read_s16(self);
            actor_d_read_text_lines(self, op_arg_a, 0);
            actor_d_start_text_display(self, 1);
            break;
        case ACTOR_D_VM_OP_SET_TEXT2:
            op_arg_a = actor_d_read_s16(self);
            actor_d_read_text_lines(self, op_arg_a, 1);
            actor_d_start_text_display(self, 1);
            break;
        case ACTOR_D_VM_OP_SHOW:
            scePrintf("SHOW\n");
            self->fade_alpha_7a8 = 128.0f;
            break;
        case ACTOR_D_VM_OP_HIDE:
            scePrintf("HIDE\n");
            self->fade_alpha_7a8 = 0.0f;
            break;
        case ACTOR_D_VM_OP_FADE_IN:
            self->fade_mode_5cc = 1;
            op_arg_a = actor_d_read_s16(self);
            scePrintf("FADE_IN     %d\n", (s32)op_arg_a);
            op_arg_a = actor_d_scale_pal_frames(self, op_arg_a);
            if (self->skipping_5c0 == 0) {
                if (op_arg_a == 0) {
                    self->fade_alpha_7a8 = 128.0f;
                } else {
                    self->fade_alpha_7a8 = 0.0f;
                    self->fade_step_7a4 = 128.0f / (f32)op_arg_a;
                    self->wait_frames_798 = (s32)op_arg_a;
                }
                *yield_out = 1;
            }
            break;
        case ACTOR_D_VM_OP_FADE_OUT:
            if (self->fade_mode_5cc != 3) {
                self->fade_mode_5cc = 2;
            }
            op_arg_a = actor_d_read_s16(self);
            op_arg_a = actor_d_scale_pal_frames(self, op_arg_a);
            scePrintf("FADE_OUT    %d\n", (s32)op_arg_a);
            if (self->skipping_5c0 == 0) {
                if (op_arg_a == 0) {
                    self->fade_alpha_7a8 = 0.0f;
                } else {
                    self->fade_alpha_7a8 = 128.0f;
                    self->fade_step_7a4 = -(128.0f / (f32)op_arg_a);
                    self->wait_frames_798 = (s32)op_arg_a;
                }
                *yield_out = 1;
            }
            break;
        case 0x168U:
            Event_ProcessStep_002(self, 0x46);
            self->wait_pcm_85c = 1;
            *yield_out = 1;
            break;
        case 0x16EU:
            op_arg_a = actor_d_read_s16(self);
            (void)actor_d_read_s16(self);
            if (self->skipping_5c0 == 0) {
                self->wait_pcm_85c = 2;
                self->pcm_timeout_860 = 0;
            }
            scePrintf("WAIT_PCM    %d\n", (s32)op_arg_a);
            if (self->skipping_5c0 == 0) {
                *yield_out = 1;
            }
            break;
        case 0x16FU:
            if (self->skipping_5c0 == 0) {
                if (Audio_GetOrSetField_110(g_MenuBuffer_023) == 0) {
                    self->wait_audio_864 = 1;
                }
                self->fade_mode_5cc = 1;
                Event_ProcessStep_002(self, 0x4D);
            }
            *yield_out = 1;
            break;
        case 0x170U:
            op_arg_a = actor_d_read_s16(self);
            (void)actor_d_read_s16(self);
            if (self->skipping_5c0 == 0) {
                self->wait_voice_868 = 1;
                scePrintf("WAIT_VOICE     %d\n", (s32)op_arg_a);
            }
            *yield_out = 1;
            break;
        case 0x175U:
            op_arg_a = actor_d_read_s16(self);
            (void)actor_d_read_s16(self);
            if (self->skipping_5c0 == 0) {
                self->wait_86c = 1;
            }
            *yield_out = 1;
            break;
        case 0x195U:
            Event_ProcessStep_001(self, 0x91);
            self->voice_skip_lock_5f4 = 1;
            *yield_out = 1;
            break;
        case 0x199U: {
            s32 res;

            op_arg_a = actor_d_read_s16(self);
            op_arg_b = actor_d_read_s16(self);
            res = Event_ProcessStep_013(actor_d_encode_ptr(self), 0x95);
            scePrintf("%s  %d  %d\n", res, (s32)op_arg_a, (s32)op_arg_b);
            if (self->skipping_5c0 != 0) {
                op_arg_a = 1;
            }
            Event_UpdateHelper_006(self, 0x95, (s32)op_arg_a, (s32)op_arg_b);
            *yield_out = 1;
            break;
        }
        case 0x1A2U: {
            void *raw_tint = g_ActorEventPool;

            op_arg_a = actor_d_read_s16(self);
            op_arg_b = actor_d_read_s16(self);
            op_arg_c = actor_d_read_s16(self);
            TintChannel_SetRgb(raw_tint, (u8)op_arg_a, (u8)op_arg_b, (u8)op_arg_c);
            scePrintf("SET_FADE_COLOR %d, %d, %d\n", (s32)op_arg_a, (s32)op_arg_b, (s32)op_arg_c);
            break;
        }
        case 0x1A3U: {
            void *raw_tint = g_ActorEventPool;

            op_arg_a = actor_d_read_s16(self);
            op_arg_b = actor_d_read_s16(self);
            op_arg_c = actor_d_read_s16(self);
            Audio_UpdateHelper_019(raw_tint, (s32)(u8)op_arg_a, (s32)(u8)op_arg_b, (s32)(u8)op_arg_c);
            scePrintf("SET_FADE      %d, %d, %d\n", (s32)op_arg_a, (s32)op_arg_b, (s32)op_arg_c);
            break;
        }
        case 0x1A8U:
            op_arg_a = actor_d_read_s16(self);
            Actor_GetOrSetField_075(self, (s32)op_arg_a);
            scePrintf("SET_FONT_MODE   %d\n", (s32)op_arg_a);
            break;
        case 0x1A9U:
            op_arg_a = actor_d_read_s16(self);
            self->show_window_5fa = (op_arg_a != 0) ? 1U : 0U;
            scePrintf("SHOW_WINDOW    %d\n", (s32)self->show_window_5fa);
            break;
        case 0x1DCU:
            if (self->skipping_5c0 != 0) {
                scePrintf("SKIP_CANSEL\n");
                actor_d_set_audio_channel((self->night_vision_5a4 != 0) ? 2 : 0);
                Audio_UpdateHelper_028(actor_d_encode_ptr(g_StageEntityState));
                self->skipping_5c0 = 0;
            }
            break;
        case 0x1DEU:
            self->voice_skip_lock_5f4 = 1;
            Event_ProcessStep_001(self, 0xD6);
            break;
        case 0x1DFU:
            Event_ProcessStep_001(self, 0xD7);
            self->voice_skip_lock_5f4 = 1;
            *yield_out = 1;
            break;
        case 0x1E1U:
            op_arg_a = actor_d_read_s16(self);
            self->can_skip_5c4 = (op_arg_a != 0) ? 1U : 0U;
            scePrintf("VALID_SKIP    %d\n", (s32)self->can_skip_5c4);
            *yield_out = 1;
            break;
        case 0x1E3U:
            op_arg_a = actor_d_read_s16(self);
            op_arg_b = actor_d_read_s16(self);
            scePrintf("WAIT_MOVE %d %d \n", (s32)op_arg_a, (s32)op_arg_b);
            self->idx_5e8 = (s32)op_arg_a;
            self->val_5ec = (s32)op_arg_b;
            if (self->idx_5e8 >= 0xA) {
                self->idx_5e8 = 5;
            }
            self->wait_mode_7a0 = 3;
            *yield_out = 1;
            break;
        case 0x1EAU:
            op_arg_a = actor_d_read_s16(self);
            self->night_vision_5a4 = (s32)op_arg_a;
            actor_d_set_audio_channel((op_arg_a != 0) ? 2 : 0);
            scePrintf("SET_NIGHT_VISION %d\n", self->night_vision_5a4);
            break;
        case 0x1EBU:
            scePrintf("WAIT_GVGBOOT\n");
            self->wait_gvg_5f0 = 1;
            *yield_out = 1;
            break;
        default:
            scePrintf("NOT_TAG\n");
            self->pc_794 = self->len_5b8;
            self->state_7d4 = 0;
            *yield_out = 1;
            break;
    }
}

s32 Actor_UpdateStateMachine_003(s32 val_a) {
    MichActorEventVm *self = actor_d_decode_ptr(val_a);

    Event_ProcessStep_010(self, 0);
    Actor_UpdateHelper_036(self);

    if (self->pc_794 >= self->len_5b8) {
        self->state_7d4 = 0;
        return 0;
    }
    if (self->state_7d4 == 0) {
        return 0;
    }

    actor_d_handle_skip(self);

    if (self->state_7d4 == 2) {
        actor_d_handle_choice_menu(self);
        return 0;
    }

    if (actor_d_update_fade_and_text(self) != 0) {
        return 0;
    }
    if (actor_d_check_waits(self) != 0) {
        return 0;
    }

    while (self->pc_794 < self->len_5b8) {
        s16 op = actor_d_read_s16(self);
        s32 yield_frame = 0;

        if (op == 0) {
            scePrintf("NOT_TAG\n");
            self->pc_794 = self->len_5b8;
            self->state_7d4 = 0;
            break;
        }
        actor_d_exec_opcode(self, op, &yield_frame);
        if (yield_frame != 0) {
            break;
        }
    }
    return 0;
}
