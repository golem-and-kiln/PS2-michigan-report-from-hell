#ifndef ACTOR_ACTOR_CORE_D_H
#define ACTOR_ACTOR_CORE_D_H

#include "common.h"
#include "types/all_types.h"

#define ACTOR_D_PAD_CROSS       0x0020U
#define ACTOR_D_PAD_START       0x0800U
#define ACTOR_D_PAD_UP          0x1000U
#define ACTOR_D_PAD_DOWN        0x4000U

#define ACTOR_D_VM_OP_JUMP_IF_0 0x001U
#define ACTOR_D_VM_OP_END       0x002U
#define ACTOR_D_VM_OP_CALL_FUNC 0x003U
#define ACTOR_D_VM_OP_IF        0x004U
#define ACTOR_D_VM_OP_ELSE      0x005U
#define ACTOR_D_VM_OP_END_IF    0x006U
#define ACTOR_D_VM_OP_SET_VAR   0x007U
#define ACTOR_D_VM_OP_ADD_VAR   0x008U
#define ACTOR_D_VM_OP_CHK_VAR   0x009U
#define ACTOR_D_VM_OP_SELECT    0x00AU
#define ACTOR_D_VM_OP_CHK_SEL   0x00BU
#define ACTOR_D_VM_OP_LABEL     0x00CU
#define ACTOR_D_VM_OP_JUMP      0x00DU
#define ACTOR_D_VM_OP_WAIT      0x00EU
#define ACTOR_D_VM_OP_WAIT_KEY  0x00FU
#define ACTOR_D_VM_OP_SATOSH_IN 0x010U
#define ACTOR_D_VM_OP_SET_TEXT  0x011U
#define ACTOR_D_VM_OP_SHOW      0x012U
#define ACTOR_D_VM_OP_HIDE      0x013U
#define ACTOR_D_VM_OP_FADE_IN   0x014U
#define ACTOR_D_VM_OP_FADE_OUT  0x015U
#define ACTOR_D_VM_OP_WAIT2     0x01EU
#define ACTOR_D_VM_OP_SET_TEXT2 0x020U

typedef struct MichActorDPadView {
    u8 prefix_00[0x130];
    u16 held_130;
    u16 edge_132;
    u8 mid_134[0x37];
    s8 stick_y_16b;
} MichActorDPadView;

typedef struct MichActorDObjView {
    u8 prefix_00[0x64];
    s32 line_height_64;
    u8 mid_68[0x1B];
    u8 fade_alpha_83;
} MichActorDObjView;

typedef struct MichActorEventVm {
    s32 speaker_id_00;
    s32 text_pos_x_04;
    u8 prefix_08[0x18];
    u8 text_visible_20;
    u8 pad_21[0x03];
    s32 extra_lines_24[8];
    s32 history_44[8];
    s16 history_count_64;
    u8 pad_66[0x1A];
    u8 text_buf_80[0x64];
    s32 line_step_e4;
    u8 pad_e8[0x4B8];
    s32 obj_5a0;
    s32 night_vision_5a4;
    u8 pad_5a8[0x08];
    s32 script_5b0;
    u32 pad_5b4;
    s32 len_5b8;
    u32 pad_5bc;
    s32 skipping_5c0;
    u8 can_skip_5c4;
    u8 pad_5c5[0x03];
    s32 end_flag_5c8;
    s32 fade_mode_5cc;
    s32 arr_5d0[6];
    s32 idx_5e8;
    s32 val_5ec;
    s32 wait_gvg_5f0;
    s32 voice_skip_lock_5f4;
    u8 is_pal_5f8;
    u8 pad_5f9;
    u8 show_window_5fa;
    u8 pad_5fb;
    s32 dialog_layout_5fc;
    u8 pad_600[0x194];
    s32 pc_794;
    s32 wait_frames_798;
    s32 wait_timer_79c;
    s32 wait_mode_7a0;
    f32 fade_step_7a4;
    f32 fade_alpha_7a8;
    s32 line_count_7ac;
    s32 lines_7b0[8];
    s8 cond_flag_7d0;
    s8 choice_cursor_7d1;
    s8 choice_count_7d2;
    s8 pad_7d3;
    s32 state_7d4;
    s32 vars_7d8[32];
    u32 reserved_858;
    s32 wait_pcm_85c;
    s32 pcm_timeout_860;
    s32 wait_audio_864;
    s32 wait_voice_868;
    s32 wait_86c;
} MichActorEventVm;

STATIC_ASSERT(offsetof(MichActorEventVm, obj_5a0) == 0x5A0, "MichActorEventVm obj_5a0 mismatch");
STATIC_ASSERT(offsetof(MichActorEventVm, pc_794) == 0x794, "MichActorEventVm pc_794 mismatch");
STATIC_ASSERT(offsetof(MichActorEventVm, lines_7b0) == 0x7B0, "MichActorEventVm lines_7b0 mismatch");
STATIC_ASSERT(offsetof(MichActorEventVm, wait_86c) == 0x86C, "MichActorEventVm wait_86c mismatch");

typedef enum MichActorVmFwdKind {
    VM_FWD_HELPER_003 = 0,
    VM_FWD_STEP_001   = 1,
    VM_FWD_STEP_002   = 2,
    VM_FWD_STEP_003   = 3,
    VM_FWD_STEP_004   = 4,
    VM_FWD_STEP_005   = 5,
    VM_FWD_STEP_006   = 6,
    VM_FWD_STEP_007   = 7
} MichActorVmFwdKind;

typedef struct MichActorVmFwdEntry {
    u16 opcode;
    u8 kind;
    u8 sub_id;
    u8 yields;
} MichActorVmFwdEntry;

#endif /* ACTOR_ACTOR_CORE_D_H */
