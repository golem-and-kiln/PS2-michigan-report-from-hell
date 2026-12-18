/* PS2 DualShock 2 pad driver, polling thread, and string/buffer input helpers. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "sdk/ee_sdk.h"
#include "game_protos.h"
#include "input/pad_driver.h"

static const u8 k_PadPortSlotEnabled[2][4] = {
    { 1U, 0U, 0U, 0U },
    { 1U, 0U, 0U, 0U }
};

static const u8 k_PadActAlign[6] = {
    0U, 1U, 0xFFU, 0xFFU, 0xFFU, 0xFFU
};

static const char *const k_NogskPaths[4] = {
    "NOGU\\NOGSK_E.BIN",
    "NOGU\\NOGSK_F.BIN",
    "NOGU\\NOGSK_I.BIN",
    "NOGU\\NOGSK_S.BIN"
};

static void *input_unpack_obj(s32 handle) {
    uintptr_t raw = (uintptr_t)(u32)handle;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static s32 input_pack_obj(void *obj) {
    uintptr_t raw = 0;

    memcpy(&raw, &obj, sizeof(raw));
    return (s32)(u32)raw;
}

static MichPadDriverState *pad_port_buffer(s32 port) {
    void *raw = &g_SceneGrid.grid_header[port * 0x200];
    MichPadDriverState *pad = raw;

    return pad;
}

static MichPadDriverState *pad_fallback_buffer(void) {
    void *raw = g_InputBuffer_002;
    MichPadDriverState *pad = raw;

    return pad;
}

static MichPadSlotDesc *pad_slot_desc(s32 port, s32 slot) {
    void *raw = &g_SceneGrid.groups[port].channels[slot];
    MichPadSlotDesc *desc = raw;

    return desc;
}

static MichPadDriverState *pad_resolve_slot_buffer(u32 pad_handle) {
    if (pad_handle == 1U) {
        return pad_port_buffer(0);
    }
    if (pad_handle == 2U) {
        return pad_port_buffer(1);
    }
    return pad_fallback_buffer();
}

static void pad_apply_repeat(
    u16 held,
    u16 prev_held,
    u16 repeat_mask,
    u8 delay_limit,
    u8 interval_limit,
    u8 *timer_delay,
    u8 *timer_interval,
    u16 *out_trigger,
    u16 *out_repeat
) {
    *out_trigger = (u16)(held & (prev_held ^ held));
    if ((held & repeat_mask) == 0U) {
        *timer_interval = 0U;
        *timer_delay = 0U;
        *out_repeat = 0U;
        return;
    }

    if (*timer_delay >= delay_limit) {
        if (*timer_interval >= interval_limit) {
            *out_repeat = held;
            *timer_interval = (u8)(*timer_interval - interval_limit);
        } else {
            *out_repeat = 0U;
            *timer_interval = (u8)(*timer_interval + g_InputState_010);
        }
    } else {
        *out_repeat = (*timer_delay == 0U) ? held : 0U;
        *timer_delay = (u8)(*timer_delay + g_InputState_010);
    }
}

static void pad_sync_actuators(MichPadSlotDesc *slot_desc, MichPadDriverState *pad) {
    if (slot_desc->act_count == 0) {
        return;
    }
    if (slot_desc->act_enable == 0U) {
        void *zero_act = g_InputBuffer_001;
        SCE__scePadSetActDirect((s32)pad->port, (s32)pad->slot, zero_act);
    } else {
        SCE__scePadSetActDirect((s32)pad->port, (s32)pad->slot, slot_desc->act_direct);
    }
}

static void pad_update_main_mode(MichPadSlotDesc *slot_desc, MichPadDriverState *pad) {
    if (slot_desc->act_count != 0) {
        s32 lock_val = (slot_desc->act_count == 4) ? 1 : 0;
        if (scePadSetMainMode((s32)pad->port, (s32)pad->slot, lock_val, (s32)slot_desc->requested_mode) == 1) {
            slot_desc->mode_state = 3U;
            slot_desc->mode_dirty = 0U;
            slot_desc->ready_flag = 0U;
            return;
        }
    }
    pad_sync_actuators(slot_desc, pad);
}

static void pad_update_analog_mode(MichPadSlotDesc *slot_desc, MichPadDriverState *pad) {
    if (slot_desc->mode_dirty != 0U) {
        s32 lock_val = (slot_desc->act_count == 7) ? 1 : 0;
        if (scePadSetMainMode((s32)pad->port, (s32)pad->slot, lock_val, (s32)slot_desc->requested_mode) == 1) {
            slot_desc->mode_state = 3U;
            slot_desc->mode_dirty = 0U;
            slot_desc->ready_flag = 0U;
            slot_desc->align_done = 0U;
            return;
        }
    }

    if (slot_desc->press_mode_req != 0U) {
        if (scePadInfoPressMode((s32)pad->port, (s32)pad->slot) == 1) {
            slot_desc->mode_state = 1U;
            scePadEnterPressMode((s32)pad->port, (s32)pad->slot);
            slot_desc->ready_flag = 0U;
            return;
        }
    }

    if (pad->pad_state == 6) {
        if (slot_desc->act_enable == 0U) {
            void *zero_act = g_InputBuffer_001;
            SCE__scePadSetActDirect((s32)pad->port, (s32)pad->slot, zero_act);
        } else {
            SCE__scePadSetActDirect((s32)pad->port, (s32)pad->slot, slot_desc->act_direct);
        }
    }
}

s32 Input_ProcessStep_001(s32 val_a) {
    void *raw_obj = input_unpack_obj(val_a);
    MichInputStep001Obj *state = raw_obj;
    void *pad_raw;
    MichPadDriverState *pad;
    u16 buttons;

    if ((s32)g_InputGpState_001 < 5) {
        g_InputGpState_001++;
        return 1;
    }

    if (g_InputGpState_001 == 5U) {
        Audio_UpdateHelper_019(g_ActorEventPool, 0x80, 0, 0);
        g_InputGpState_001 = 6U;
    }

    pad_raw = g_ActivePadState;
    pad = pad_raw;
    buttons = (u16)(pad->buttons_trigger | pad->stick_trigger);
    if ((buttons & g_RenderConst_002) != 0U) {
        ViewportRect_InitDefault(&state->rect);
        state->rect.origin_x = 0x4E;
        state->rect.origin_y = 4;
        Audio_ProcessStep_007(input_pack_obj(&state->rect));
        g_InputGpState_001 = 0U;
        return 0;
    }

    return 1;
}

void Input_UpdateHelper_001(void *obj_a) {
    MichInputHeaderObj *header = obj_a;

    Boot_ProcessStep_009(header->sub_handle);
    Boot_ProcessStep_009(header->primary_handle);
}

void Input_ProcessStep_002(s32 val_a) {
    void *raw_str = input_unpack_obj(val_a);
    char *str = raw_str;
    s32 right = (s32)strlen(str) - 1;
    s32 left = 0;

    if (right <= 0) {
        return;
    }

    while (left < right) {
        char tmp = str[left];
        str[left] = str[right];
        str[right] = tmp;
        left++;
        right--;
    }
}

s32 Input_ProcessStep_003(s32 val_a, s32 val_b) {
    void *raw_buf = input_unpack_obj(val_b);
    char *buf = raw_buf;
    s32 orig = val_a;
    s32 pos = 0;

    if (val_a < 0) {
        val_a = -val_a;
    }

    do {
        buf[pos] = (char)('0' + (val_a % 10));
        pos++;
        val_a /= 10;
    } while (val_a > 0);

    if (orig < 0) {
        buf[pos] = '-';
        pos++;
    }

    buf[pos] = '\0';
    Input_ProcessStep_002(val_b);
    return 0;
}

s32 Input_UpdateHelper_002(s32 val_a, s32 val_b) {
    void *raw_obj = input_unpack_obj(val_a);
    MichInputSession *session = raw_obj;
    s32 status;

    session->sub_handle_19620 = val_b;
    status = Audio_GetOrSetField_041(input_unpack_obj(val_b));
    session->audio_status = status;
    return status;
}

s32 Input_ProcessStep_004(void *obj_a, s32 val_b, s32 val_c) {
    MichInputSession *session = obj_a;
    const char *nogsk_path;
    s32 load_res;

    session->state_000 = 0;
    session->field_195fc = -1;
    session->input_state_120 = 0;
    session->input_mode_124 = 0;
    session->input_timer_128 = 0;
    session->input_count_12c = 0;
    session->input_mask_130 = 0;
    session->input_flags_134 = 0;
    memset(session->data_414, 0, 0x191D4U);

    session->slot_arg = val_b;
    session->tail_arg_195e8 = val_c;
    memset(session->data_195ec, 0, 8U);

    session->field_195f4 = 0;
    memset(session->data_19600, 0, 0x20U);

    session->field_195f8 = 0;
    session->field_19628 = 0;

    do {
        nogsk_path = k_NogskPaths[g_MenuGpState_002];
        /* TODO: game_protos.h declares Core_GetOrSetField_022(void); assembly passes (session->work_buf, nogsk_path). */
        (void)nogsk_path;
        load_res = Core_GetOrSetField_022();
    } while (load_res < 0);

    Field_ProcessStep_010(session->bitset_14c, val_c, input_pack_obj(&session->data_448[0x18]));
    return 0;
}

s32 Input_UpdateHelper_003(void) {
    void *raw = &g_BootState_020;
    MichBootSlotEntry *entries = raw;
    s32 idx;

    for (idx = 0; idx < 32; idx++) {
        if ((entries[idx].flags & (s32)0x80000000U) == 0) {
            return input_pack_obj(&entries[idx]);
        }
    }
    return 0;
}

s32 Input_ThreadSemaManage_001(void) {
    MichEeThreadParam thread_param;
    MichEeSemaParam sema_param;
    u8 *buf3;
    void *fallback_pad = g_InputBuffer_002;
    s32 port;
    s32 slot;

    memset(&thread_param, 0, sizeof(thread_param));
    thread_param.entry = Input_ProcessStep_013;
    thread_param.stack = g_InputBuffer_004;
    thread_param.stack_size = 0x4000;
    thread_param.gp_reg = g_CoreBuffer_013;
    thread_param.init_priority = 2;
    thread_param.option = 0U;

    g_InputState_006 = 0x4000U;
    g_InputState_008 = 2U;
    g_InputState_009 = 0U;
    g_InputState_001 = CreateThread(&thread_param);
    g_InputState_002 = 0U;

    memset(&sema_param, 0, sizeof(sema_param));
    sema_param.init_count = 1;
    sema_param.max_count = 1;
    sema_param.option = 0U;
    g_InputState_003 = CreateSema(&sema_param);

    for (port = 0; port < 2; port++) {
        Input_ProcessStep_005(pad_port_buffer(port));
    }
    Input_ProcessStep_005(fallback_pad);

    {
        void *raw_buf3 = g_InputBuffer_003;
        buf3 = raw_buf3;
        buf3[0] = 0U;
        buf3[1] = 0U;
        buf3[0x10] = 0U;
        buf3[0x11] = 0U;
    }

    g_ActivePadState = fallback_pad;
    for (port = 0; port < 2; port++) {
        for (slot = 0; slot < 4; slot++) {
            MichPadSlotDesc *desc = pad_slot_desc(port, slot);
            desc->pad_handle = 0U;
            desc->is_open = 0U;
            desc->pad_id = 0U;
            desc->press_mode_req = 0U;
            desc->press_mode_active = 0U;
            desc->connected_flag = 0U;
            desc->ready_flag = 0U;
            desc->align_done = 0U;
            desc->requested_mode = 3U;
            desc->act_direct[0] = 0U;
            desc->act_direct[1] = 0U;
            desc->act_direct[2] = 0U;
            desc->act_direct[3] = 0U;
            desc->act_direct[4] = 0U;
            desc->act_direct[5] = 0U;
            desc->mode_state = 0xFFU;
            desc->req_busy = 1U;
            desc->mode_dirty = 1U;
            desc->act_enable = 1U;
            desc->lock_state = 1U;
            desc->act_pending = 1U;
            desc->mode_count = 0;
            desc->act_count = 0;
        }
    }

    scePadInit(0);
    for (port = 0; port < 2; port++) {
        for (slot = 0; slot < 4; slot++) {
            if (k_PadPortSlotEnabled[port][slot] == 1U) {
                Input_ProcessStep_007(port, slot);
            }
        }
    }

    return SCE__StartThread(g_InputState_001, 0);
}

s32 Input_ProcessStep_005(void *obj_a) {
    MichPadDriverState *pad = obj_a;
    s32 i;

    pad->is_assigned = 0;
    pad->pad_state = 0;
    pad->port = -1;
    pad->slot = -1;

    pad->buttons_held = 0U;
    pad->buttons_trigger = 0U;
    pad->buttons_repeat = 0U;
    pad->buttons_extra = 0U;
    pad->buttons_prev = 0U;
    pad->buttons_repeat_mask = 0xF0FFU;
    pad->repeat_delay = 0x10U;
    pad->repeat_interval = 4U;
    pad->repeat_timer_delay = 0U;
    pad->repeat_timer_interval = 0U;

    pad->stick_held = 0U;
    pad->stick_trigger = 0U;
    pad->stick_repeat = 0U;
    pad->stick_prev = 0U;
    pad->stick_repeat_mask = 0xF0F0U;
    pad->stick_flags = 0U;
    pad->stick_digital_thresh = 0x28U;
    pad->stick_repeat_delay = 0x10U;
    pad->stick_repeat_interval = 4U;
    pad->stick_repeat_timer_delay = 0U;
    pad->stick_repeat_timer_interval = 0U;

    for (i = 0; i < 4; i++) {
        pad->axes[i].mode = 1U;
        pad->axes[i].hysteresis = 2U;
        pad->axes[i].deadzone = 0x30U;
        pad->axes[i].max_val = 0x7FU;
        pad->axes[i].center_val = 0x7FU;
    }

    for (i = 0; i < 12; i++) {
        pad->pressures[i].mode = 0U;
        pad->pressures[i].hysteresis = 2U;
        pad->pressures[i].max_val = 0xFFU;
        pad->pressures[i].center_val = 0U;
    }

    return 0;
}

s32 Input_ProcessStep_006(void) {
    s32 port;
    s32 slot;

    TerminateThread(g_InputState_001);
    for (port = 0; port < 2; port++) {
        for (slot = 0; slot < 4; slot++) {
            Input_ProcessStep_008(port, slot);
        }
    }
    DeleteSema(g_InputState_003);
    return SCE__scePadEnd();
}

s32 Input_UpdateHelper_004(s32 val_a, s32 val_b) {
    s32 idx;

    for (idx = 0; idx < 2; idx++) {
        MichPadDriverState *pad = pad_port_buffer(idx);
        if (pad->is_assigned == 0) {
            pad->is_assigned = 1;
            pad->port = (s16)val_a;
            pad->slot = (s16)val_b;
            return input_pack_obj(pad);
        }
    }
    return 0;
}

s32 Input_GetOrSetField_001(void *obj_a) {
    MichPadDriverState *pad = obj_a;

    pad->is_assigned = 0;
    pad->port = -1;
    pad->slot = -1;
    return 0;
}

s32 Input_ProcessStep_007(s32 val_a, s32 val_b) {
    MichPadSlotDesc *slot_desc;
    s32 pad_handle;
    void *pad_ptr;

    WaitSema(g_InputState_003);
    slot_desc = pad_slot_desc(val_a, val_b);
    if (slot_desc->is_open == 1U) {
        SignalSema(g_InputState_003);
        return 1;
    }

    pad_handle = Input_UpdateHelper_004(val_a, val_b);
    if (pad_handle == 0) {
        SignalSema(g_InputState_003);
        return 0;
    }

    pad_ptr = input_unpack_obj(pad_handle);
    if (SCE__scePadPortOpen(val_a, val_b, pad_ptr) != 1) {
        Input_GetOrSetField_001(pad_ptr);
        SignalSema(g_InputState_003);
        return 0;
    }

    slot_desc->is_open = 1U;
    slot_desc->pad_handle = (pad_ptr == pad_port_buffer(0)) ? 1U : 2U;
    if (val_a == 0 && val_b == 0) {
        g_ActivePadState = pad_ptr;
    }
    SignalSema(g_InputState_003);
    return 1;
}

s32 Input_ProcessStep_008(s32 val_a, s32 val_b) {
    MichPadSlotDesc *slot_desc;
    MichPadDriverState *pad_ptr;

    WaitSema(g_InputState_003);
    slot_desc = pad_slot_desc(val_a, val_b);
    if (slot_desc->is_open == 0U) {
        SignalSema(g_InputState_003);
        return 1;
    }

    if (scePadPortClose(val_a, val_b) != 1) {
        SignalSema(g_InputState_003);
        return 0;
    }

    pad_ptr = pad_resolve_slot_buffer(slot_desc->pad_handle);
    Input_GetOrSetField_001(pad_ptr);
    slot_desc->is_open = 0U;
    slot_desc->pad_handle = 0U;
    if (val_a == 0 && val_b == 0) {
        void *fallback_raw = pad_fallback_buffer();
        g_ActivePadState = fallback_raw;
    }
    SignalSema(g_InputState_003);
    return 1;
}

s32 Input_UpdateHelper_005(s32 val_a, s32 val_b, s32 val_c) {
    MichPadSlotDesc *slot_desc = pad_slot_desc(val_a, val_b);

    if (val_c < 0 || val_c > 3) {
        return 0;
    }
    slot_desc->requested_mode = (u8)val_c;
    slot_desc->mode_dirty = 1U;
    return 1;
}

s32 Input_UpdateHelper_006(void) {
    if (g_InputState_002 != 0U) {
        g_InputState_002 = 0U;
        return iWakeupThread(g_InputState_001);
    }
    return 0;
}

void Input_GetOrSetField_002(void *obj_a) {
    MichPadAxisScaler *scaler = obj_a;

    scaler->scaled_value = 0U;
}

void Input_ProcessStep_009(void *obj_a, s32 val_b) {
    MichPadAxisScaler *scaler = obj_a;
    s32 scaled;
    s32 prev;
    s32 diff;

    if (scaler->mode == 0U) {
        s32 min_val = (s32)scaler->center_val;
        s32 denom = (s32)scaler->max_val - min_val;
        scaled = ((val_b - min_val) * 255) / denom;
        if (scaled >= 256) {
            scaled = 255;
        }
        if (scaled < 0) {
            scaled = 0;
        }
        if (scaled == 255 || scaled == 0) {
            scaler->scaled_value = (u8)scaled;
            return;
        }
        prev = (s32)scaler->scaled_value;
        diff = (prev < scaled) ? (scaled - prev) : (prev - scaled);
        if (diff > (s32)scaler->hysteresis) {
            scaler->scaled_value = (u8)scaled;
        }
        return;
    }

    {
        s32 center = (s32)scaler->center_val;
        s32 dz = (s32)scaler->deadzone;
        s32 centered = val_b - center;

        if (centered > dz) {
            s32 denom = (s32)scaler->max_val - (128 - center) - dz;
            scaled = ((centered - dz) * center) / denom;
            if (scaled >= 127) {
                scaled = 127;
            }
        } else if (centered < -dz) {
            s32 denom = (s32)scaler->max_val + (128 - center) - dz;
            scaled = ((centered + dz) * (256 - center)) / denom;
            if (scaled < -128) {
                scaled = -128;
            }
        } else {
            scaled = 0;
        }

        if (scaled == 127 || scaled == 0 || scaled == -128) {
            scaler->scaled_value = (u8)(s8)scaled;
            return;
        }

        prev = (s32)scaler->scaled_value;
        diff = (prev < scaled) ? (scaled - prev) : (prev - scaled);
        if (diff > (s32)scaler->hysteresis) {
            scaler->scaled_value = (u8)(s8)scaled;
        }
    }
}

void Input_ProcessStep_010(void *obj_a, s32 val_b) {
    MichPadDriverState *pad = obj_a;
    s8 axis_x;
    s8 axis_y;
    s32 thresh;

    if (val_b == 0) {
        pad->stick_held = 0U;
        pad->stick_trigger = 0U;
        pad->stick_repeat = 0U;
        pad->stick_prev = 0U;
        pad->stick_repeat_timer_delay = 0U;
        pad->stick_repeat_timer_interval = 0U;
        return;
    }

    axis_x = (s8)pad->axes[2].scaled_value;
    thresh = (s32)pad->stick_digital_thresh;
    if ((s32)axis_x > thresh) {
        pad->stick_held = 0x2000U;
    } else if ((s32)axis_x < -thresh) {
        pad->stick_held = 0x8000U;
    } else {
        pad->stick_held = 0U;
    }

    axis_y = (s8)pad->axes[3].scaled_value;
    if ((s32)axis_y > thresh) {
        pad->stick_held = (u16)(pad->stick_held | 0x4000U);
    } else if ((s32)axis_y < -thresh) {
        pad->stick_held = (u16)(pad->stick_held | 0x1000U);
    }

    if ((pad->stick_flags & 1U) != 0U) {
        pad->buttons_held = (u16)(pad->buttons_held | pad->stick_held);
        pad->stick_repeat_timer_interval = 0U;
        pad->stick_repeat_timer_delay = 0U;
        pad->stick_repeat = 0U;
        return;
    }

    pad_apply_repeat(
        pad->stick_held,
        pad->stick_prev,
        pad->stick_repeat_mask,
        pad->stick_repeat_delay,
        pad->stick_repeat_interval,
        &pad->stick_repeat_timer_delay,
        &pad->stick_repeat_timer_interval,
        &pad->stick_trigger,
        &pad->stick_repeat
    );
}

s32 Input_ProcessStep_011(void *obj_a) {
    MichPadDriverState *pad = obj_a;
    s32 state;
    u8 pad_id;
    s32 i;

    pad->buttons_prev = pad->buttons_held;
    state = SCE__scePadGetState((s32)pad->port, (s32)pad->slot);
    pad->pad_state = state;

    if (state == 2 || state == 6) {
        if (SCE__scePadRead((s32)pad->port, (s32)pad->slot, pad->raw_dma_buf) != 0) {
            pad_id = pad->raw_dma_buf[1];
            if ((pad_id == 0x41U || pad_id == 0x23U || pad_id == 0x79U || pad_id == 0x73U || pad_id == 0x53U)
                && pad->raw_dma_buf[0] == 0U) {
                u32 raw_buttons = ((u32)pad->raw_dma_buf[2] << 8) | (u32)pad->raw_dma_buf[3];
                pad->buttons_held = (u16)(~raw_buttons);
            } else {
                pad->buttons_held = 0U;
            }
        } else {
            pad->buttons_held = 0U;
        }
    } else {
        pad->buttons_held = 0U;
    }

    pad_id = pad->raw_dma_buf[1];
    if ((pad_id == 0x79U || pad_id == 0x73U || pad_id == 0x53U)
        && (pad->pad_state == 6 || pad->pad_state == 2)) {
        for (i = 0; i < 4; i++) {
            Input_ProcessStep_009(&pad->axes[i], (s32)pad->raw_dma_buf[4 + i]);
        }
        Input_ProcessStep_010(pad, 1);
    } else {
        for (i = 0; i < 4; i++) {
            Input_GetOrSetField_002(&pad->axes[i]);
        }
        Input_ProcessStep_010(pad, 0);
    }

    pad_apply_repeat(
        pad->buttons_held,
        pad->buttons_prev,
        pad->buttons_repeat_mask,
        pad->repeat_delay,
        pad->repeat_interval,
        &pad->repeat_timer_delay,
        &pad->repeat_timer_interval,
        &pad->buttons_trigger,
        &pad->buttons_repeat
    );

    if ((pad->stick_flags & 1U) != 0U) {
        pad->stick_held = (u16)(pad->buttons_held & pad->stick_repeat_mask);
        pad->stick_trigger = (u16)(pad->buttons_trigger & pad->stick_repeat_mask);
        pad->stick_repeat = (u16)(pad->buttons_repeat & pad->stick_repeat_mask);
    }

    if (pad->raw_dma_buf[1] == 0x79U && (pad->pad_state == 6 || pad->pad_state == 2)) {
        for (i = 0; i < 12; i++) {
            Input_ProcessStep_009(&pad->pressures[i], (s32)pad->raw_dma_buf[8 + i]);
        }
    } else {
        for (i = 0; i < 12; i++) {
            Input_GetOrSetField_002(&pad->pressures[i]);
        }
    }

    return 0;
}

s32 Input_ProcessStep_012(void *obj_a) {
    MichPadSlotDesc *slot_desc = obj_a;
    MichPadDriverState *pad;
    s32 req_state;

    if (slot_desc->is_open == 0U) {
        slot_desc->pad_id = 0U;
        return 0;
    }

    pad = pad_resolve_slot_buffer(slot_desc->pad_handle);
    slot_desc->pad_id = pad->raw_dma_buf[1];

    if (pad->pad_state == 7 || pad->pad_state == 5) {
        return 0;
    }

    if (pad->pad_state == 0 || pad->pad_state == 99) {
        slot_desc->connected_flag = 0U;
        slot_desc->ready_flag = 0U;
        slot_desc->align_done = 0U;
        slot_desc->mode_state = 0xFFU;
        slot_desc->press_mode_active = 0U;
        slot_desc->act_pending = 1U;
        return 0;
    }

    if (pad->pad_state == 1) {
        slot_desc->connected_flag = 1U;
        slot_desc->ready_flag = 0U;
        slot_desc->align_done = 0U;
        slot_desc->mode_state = 0xFFU;
        slot_desc->press_mode_active = 0U;
        return 0;
    }

    if (pad->pad_state != 2 && pad->pad_state != 6) {
        return 0;
    }

    slot_desc->connected_flag = 1U;
    slot_desc->ready_flag = 1U;
    slot_desc->mode_count = SCE__scePadInfoMode((s32)pad->port, (s32)pad->slot, 1, 0);
    slot_desc->act_count = SCE__scePadInfoMode((s32)pad->port, (s32)pad->slot, 2, 0);

    req_state = SCE__scePadGetReqState((s32)pad->port, (s32)pad->slot);
    if (req_state == 2) {
        slot_desc->req_busy = 1U;
    } else if (req_state == 0) {
        slot_desc->req_busy = 0U;
    } else if (req_state == 1) {
        slot_desc->req_busy = 1U;
        if (slot_desc->mode_state == 3U) {
            slot_desc->mode_dirty = 1U;
        }
    } else {
        slot_desc->req_busy = 1U;
    }

    if (slot_desc->req_busy == 1U) {
        return 0;
    }

    if (slot_desc->pad_id == 0x41U) {
        if (slot_desc->act_pending != 0U && slot_desc->lock_state != 0U && slot_desc->act_count != 0) {
            slot_desc->mode_dirty = 1U;
        }
        slot_desc->lock_state = 0U;
        if (slot_desc->mode_dirty != 0U) {
            pad_update_main_mode(slot_desc, pad);
        } else {
            pad_sync_actuators(slot_desc, pad);
        }
        return 0;
    }

    if (slot_desc->pad_id == 0x23U || slot_desc->pad_id == 0x53U) {
        slot_desc->press_mode_active = 0U;
        return 0;
    }

    if (slot_desc->pad_id == 0x73U) {
        slot_desc->lock_state = 1U;
        slot_desc->press_mode_active = 0U;
        if (slot_desc->align_done == 0U) {
            if (slot_desc->mode_state != 2U || slot_desc->req_busy != 0U) {
                slot_desc->mode_state = 2U;
                scePadSetActAlign((s32)pad->port, (s32)pad->slot, k_PadActAlign);
                return 0;
            }
            slot_desc->align_done = 1U;
        }
        if (slot_desc->mode_dirty != 0U) {
            s32 lock_val = (slot_desc->act_count == 7) ? 1 : 0;
            if (scePadSetMainMode((s32)pad->port, (s32)pad->slot, lock_val, (s32)slot_desc->requested_mode) == 1) {
                slot_desc->mode_state = 3U;
                slot_desc->mode_dirty = 0U;
                slot_desc->ready_flag = 0U;
                slot_desc->align_done = 0U;
                return 0;
            }
        }
        if (slot_desc->press_mode_req != 0U) {
            if (scePadInfoPressMode((s32)pad->port, (s32)pad->slot) == 1) {
                slot_desc->mode_state = 1U;
                scePadEnterPressMode((s32)pad->port, (s32)pad->slot);
                slot_desc->ready_flag = 0U;
                return 0;
            }
        }
        if (pad->pad_state == 6) {
            if (slot_desc->act_enable == 0U) {
                void *zero_act = g_InputBuffer_001;
                SCE__scePadSetActDirect((s32)pad->port, (s32)pad->slot, zero_act);
            } else {
                SCE__scePadSetActDirect((s32)pad->port, (s32)pad->slot, slot_desc->act_direct);
            }
        }
        return 0;
    }

    if (slot_desc->pad_id == 0x79U) {
        slot_desc->lock_state = 1U;
        slot_desc->press_mode_active = 1U;
        if (slot_desc->press_mode_req == 0U) {
            slot_desc->mode_state = 0U;
            scePadExitPressMode((s32)pad->port, (s32)pad->slot);
            slot_desc->ready_flag = 0U;
            return 0;
        }
        if (slot_desc->mode_dirty != 0U) {
            pad_update_analog_mode(slot_desc, pad);
            return 0;
        }
        if (pad->pad_state == 6) {
            if (slot_desc->act_enable == 0U) {
                void *zero_act = g_InputBuffer_001;
                SCE__scePadSetActDirect((s32)pad->port, (s32)pad->slot, zero_act);
            } else {
                SCE__scePadSetActDirect((s32)pad->port, (s32)pad->slot, slot_desc->act_direct);
            }
        }
        slot_desc->act_pending = 0U;
        return 0;
    }

    slot_desc->act_pending = 0U;
    return 0;
}

s32 Input_ProcessStep_013(void) {
    s32 port;
    s32 slot;

    while (1) {
        WaitSema(g_InputState_003);
        for (port = 0; port < 2; port++) {
            MichPadDriverState *pad = pad_port_buffer(port);
            if (pad->is_assigned == 1) {
                Input_ProcessStep_011(pad);
            }
        }
        for (port = 0; port < 2; port++) {
            for (slot = 0; slot < 4; slot++) {
                Input_ProcessStep_012(pad_slot_desc(port, slot));
            }
        }
        SignalSema(g_InputState_003);
        g_InputState_002 = 1U;
        SleepThread();
    }
    return 0;
}

s32 Input_UpdateHelper_007(void *obj_a, void *obj_b) {
    char *dst = obj_a;
    const char *src = obj_b;

    strcpy(dst, src);
    return input_pack_obj(obj_a);
}

s32 Input_UpdateHelper_008(void *obj_a) {
    char *dst = obj_a;
    size_t len = strlen(dst);

    /* TODO: game_protos.h omits second parameter (const char *src) for strcat-equivalent Input_UpdateHelper_008. */
    (void)len;
    return input_pack_obj(obj_a);
}

s32 Input_UpdateHelper_009(s32 val_a, void *obj_b, s32 val_c) {
    void *dst = input_unpack_obj(val_a);

    if (val_c > 0) {
        memcpy(dst, obj_b, (size_t)val_c);
    }
    return val_a;
}
