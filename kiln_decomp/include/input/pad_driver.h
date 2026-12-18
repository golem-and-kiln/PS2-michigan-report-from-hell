#ifndef INPUT_PAD_DRIVER_H
#define INPUT_PAD_DRIVER_H

#include "common.h"
#include "types/all_types.h"

#ifdef __clang__
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif

typedef struct MichPadAxisScaler {
    u8 mode;
    u8 hysteresis;
    u8 deadzone;
    u8 scaled_value;
    u8 max_val;
    u8 center_val;
    u8 reserved_06[2];
} MichPadAxisScaler;

typedef struct MichPadDriverState {
    u8 dma_prefix[0x100];
    u8 raw_dma_buf[0x20];
    s32 is_assigned;
    s32 pad_state;
    s16 port;
    s16 slot;
    u8 reserved_12c[4];
    u16 buttons_held;
    u16 buttons_trigger;
    u16 buttons_repeat;
    u16 buttons_extra;
    u16 buttons_prev;
    u16 buttons_repeat_mask;
    u8 repeat_delay;
    u8 repeat_interval;
    u8 repeat_timer_delay;
    u8 repeat_timer_interval;
    u16 stick_held;
    u16 stick_trigger;
    u16 stick_repeat;
    u16 stick_prev;
    u16 stick_repeat_mask;
    u8 stick_flags;
    u8 stick_digital_thresh;
    u8 stick_repeat_delay;
    u8 stick_repeat_interval;
    u8 stick_repeat_timer_delay;
    u8 stick_repeat_timer_interval;
    MichPadAxisScaler axes[4];
    MichPadAxisScaler pressures[12];
    u8 reserved_1d0[0x30];
} MichPadDriverState;

typedef struct MichPadSlotDesc {
    u32 pad_handle;
    u8 is_open;
    u8 pad_id;
    u8 press_mode_req;
    u8 press_mode_active;
    u8 connected_flag;
    u8 ready_flag;
    u8 align_done;
    u8 requested_mode;
    u8 act_direct[6];
    u8 mode_state;
    u8 req_busy;
    u8 mode_dirty;
    u8 act_enable;
    u8 lock_state;
    u8 act_pending;
    s32 mode_count;
    s32 act_count;
} MichPadSlotDesc;

typedef struct MichInputStep001Obj {
    u8 prefix_00[0x1C];
    MichRectConfig rect;
} MichInputStep001Obj;

typedef struct MichInputHeaderObj {
    s32 primary_handle;
    u8 reserved_04[0x14];
    s32 sub_handle;
} MichInputHeaderObj;

typedef struct MichInputSession {
    s32 state_000;
    u8 work_buf[0x110];
    s32 slot_arg;
    u8 reserved_118[8];
    s32 input_state_120;
    s32 input_mode_124;
    s32 input_timer_128;
    s32 input_count_12c;
    s32 input_mask_130;
    s32 input_flags_134;
    u8 reserved_138[0x14];
    u8 bitset_14c[0x2C8];
    u8 data_414[0x30];
    s32 audio_status;
    u8 data_448[0x191A0];
    s32 tail_arg_195e8;
    u8 data_195ec[8];
    s32 field_195f4;
    s32 field_195f8;
    s32 field_195fc;
    u8 data_19600[0x20];
    s32 sub_handle_19620;
    u8 reserved_19624[4];
    s32 field_19628;
} MichInputSession;

typedef struct MichBootSlotEntry {
    u8 prefix[0x14];
    s32 flags;
} MichBootSlotEntry;

typedef struct MichEeThreadParam {
    s32 status;
    s32 (*entry)(void);
    void *stack;
    s32 stack_size;
    void *gp_reg;
    s32 init_priority;
    s32 current_priority;
    u32 attr;
    u32 option;
} MichEeThreadParam;

typedef struct MichEeSemaParam {
    s32 count;
    s32 max_count;
    s32 init_count;
    s32 wait_threads;
    u32 attr;
    u32 option;
} MichEeSemaParam;

STATIC_ASSERT(sizeof(MichPadAxisScaler) == 0x08, "MichPadAxisScaler size mismatch");
STATIC_ASSERT(offsetof(MichPadDriverState, raw_dma_buf) == 0x100, "MichPadDriverState raw_dma_buf mismatch");
STATIC_ASSERT(offsetof(MichPadDriverState, is_assigned) == 0x120, "MichPadDriverState is_assigned mismatch");
STATIC_ASSERT(offsetof(MichPadDriverState, buttons_held) == 0x130, "MichPadDriverState buttons_held mismatch");
STATIC_ASSERT(offsetof(MichPadDriverState, stick_held) == 0x140, "MichPadDriverState stick_held mismatch");
STATIC_ASSERT(offsetof(MichPadDriverState, axes) == 0x150, "MichPadDriverState axes mismatch");
STATIC_ASSERT(offsetof(MichPadDriverState, pressures) == 0x170, "MichPadDriverState pressures mismatch");
STATIC_ASSERT(sizeof(MichPadDriverState) == 0x200, "MichPadDriverState size mismatch");
STATIC_ASSERT(offsetof(MichPadSlotDesc, is_open) == 0x04, "MichPadSlotDesc is_open mismatch");
STATIC_ASSERT(offsetof(MichPadSlotDesc, act_direct) == 0x0C, "MichPadSlotDesc act_direct mismatch");
STATIC_ASSERT(offsetof(MichPadSlotDesc, mode_count) == 0x18, "MichPadSlotDesc mode_count mismatch");
STATIC_ASSERT(sizeof(MichPadSlotDesc) == 0x20, "MichPadSlotDesc size mismatch");
STATIC_ASSERT(offsetof(MichInputSession, audio_status) == 0x444, "MichInputSession audio_status mismatch");
STATIC_ASSERT(offsetof(MichInputSession, tail_arg_195e8) == 0x195E8, "MichInputSession tail_arg_195e8 mismatch");
STATIC_ASSERT(offsetof(MichInputSession, sub_handle_19620) == 0x19620, "MichInputSession sub_handle_19620 mismatch");
STATIC_ASSERT(offsetof(MichInputSession, field_19628) == 0x19628, "MichInputSession field_19628 mismatch");
STATIC_ASSERT(sizeof(MichBootSlotEntry) == 0x18, "MichBootSlotEntry size mismatch");

#endif /* INPUT_PAD_DRIVER_H */
