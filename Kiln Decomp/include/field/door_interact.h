#ifndef FIELD_DOOR_INTERACT_H
#define FIELD_DOOR_INTERACT_H

#include "common.h"
#include "types/all_types.h"

#ifdef __clang__
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif

typedef enum MichDoorInitPhase {
    DOOR_INIT_PHASE_READY = 0,
    DOOR_INIT_PHASE_1 = 1,
    DOOR_INIT_PHASE_2 = 2,
    DOOR_INIT_PHASE_3 = 3,
    DOOR_INIT_PHASE_4 = 4,
    DOOR_INIT_PHASE_5 = 5,
    DOOR_INIT_PHASE_6 = 6,
    DOOR_INIT_PHASE_7 = 7,
    DOOR_INIT_PHASE_8 = 8
} MichDoorInitPhase;

typedef enum MichDoorStepMode {
    DOOR_STEP_MODE_WAIT = 1,
    DOOR_STEP_MODE_ACTIVATE = 2,
    DOOR_STEP_MODE_TRIGGER = 3,
    DOOR_STEP_MODE_FINALIZE = 20
} MichDoorStepMode;

typedef enum MichDoorSubSwitch {
    DOOR_SUB_SWITCH_A = 1,
    DOOR_SUB_SWITCH_B = 2,
    DOOR_SUB_SWITCH_C = 3
} MichDoorSubSwitch;

typedef enum MichDoorEndingBranch {
    DOOR_END_BRANCH_0 = 0,
    DOOR_END_BRANCH_1 = 1,
    DOOR_END_BRANCH_2 = 2,
    DOOR_END_BRANCH_3 = 3
} MichDoorEndingBranch;

typedef struct MichFieldPtmf {
    s32 this_delta;
    s32 vtable_index;
    s32 func_addr;
} MichFieldPtmf;

typedef struct MichFieldSubF748 {
    u8 reserved_00[0x448];
    f32 pos_x_448;
    f32 pos_z_44c;
    u8 reserved_450[0x08];
    f32 yaw_deg_458;
} MichFieldSubF748;

typedef struct MichFieldSlotEntry {
    u8 bytes[0xD0];
} MichFieldSlotEntry;

typedef struct MichFieldStage {
    u32 vtable_id_0000;
    u8 reserved_0004[0x0C];
    u8 block_0010[0xA840];
    s32 nav_state_a850;
    s32 pad_a854;
    u8 reserved_a858[0x1C];
    s32 door_state_a874;
    u8 reserved_a878[0x28];
    s32 pad_a8a0;
    u8 reserved_a8a4[0x24];
    s32 pad_a8c8;
    u8 reserved_a8cc[0x0C];
    u8 pad_a8d8;
    u8 reserved_a8d9[0x27E7];
    u8 nav_d0c0[0x12C];
    MichFieldPtmf ptmf_d1ec;
    MichFieldPtmf ptmf_d1f8;
    MichFieldPtmf ptmf_d204;
    MichFieldPtmf ptmf_d210;
    MichFieldPtmf ptmf_d21c;
    s32 stage_param_d228;
    u8 reserved_d22c[0x04];
    s32 work_d230_ptr;
    u8 reserved_d234[0x0C];
    u8 block_d240[0x1170];
    u8 anim_e3b0[0xD90];
    u8 block_f140[0xA0];
    u8 block_f1e0[0x18];
    u8 block_f1f8[0x110];
    u8 block_f308[0x110];
    u8 block_f418[0x110];
    u8 block_f528[0x110];
    u8 block_f638[0x110];
    s32 sub_f748_ptr;
    s32 sub_f74c_ptr;
    s32 sub_f750_ptr;
    s32 sub_f754_ptr;
    s32 sub_f758_ptr;
    s32 sub_f75c_ptr;
    s32 sub_f760_ptr;
    u8 reserved_f764[0x4C];
    s32 stage_id_f7b0;
    s32 room_id_f7b4;
    u8 reserved_f7b8[0x04];
    s32 state_f7bc;
    u8 reserved_f7c0[0x10];
    u8 block_f7d0[0xCF0];
    s32 ctrl_actor_ptrs_104c0[5];
    u8 reserved_104d4[0x135DC];
    MichFlagBitset flag_bitset_23ab0;
    u8 reserved_25950[0x12A0];
    MichFieldSlotEntry slots_26bf0[4];
    u8 reserved_26f30[0x04];
    s32 field_26f34;
    s32 field_26f38;
    s32 field_26f3c;
    s32 field_26f40;
    s32 field_26f44;
    s32 field_26f48;
    s32 field_26f4c;
    s32 field_26f50;
    s32 field_26f54;
    s32 field_26f58;
    s32 field_26f5c;
    s32 field_26f60;
    s32 field_26f64;
    u8 reserved_26f68[0x04];
    s32 field_26f6c;
    s32 field_26f70;
    s32 field_26f74;
    s32 field_26f78;
    s32 field_26f7c;
    u8 reserved_26f80[0x08];
    s32 field_26f88;
    s32 field_26f8c;
    s32 field_26f90;
    s32 field_26f94;
    s32 field_26f98;
    s32 field_26f9c;
    u8 reserved_26fa0[0x04];
    s32 field_26fa4;
} MichFieldStage;

typedef struct MichFieldRunner {
    s32 ctx_ptr;
    u8 reserved_04[0x14];
    s16 is_active_18;
    u8 reserved_1a[0x02];
    MichFieldPtmf state_handlers_1c[26];
    u8 reserved_154[0x0C];
    u8 block_160[0xCD0];
    MichFieldStage stage;
    u8 reserved_27dd8[0x08];
    s32 field_27de0;
    s32 field_27de4;
    s32 field_27de8;
    u8 save_27dec[0x414];
    u8 debug_flag_28200;
    u8 reserved_28201[0x191DF];
    s32 flag_ptr_413e0;
    s32 flag_413e4;
    u8 reserved_413e8[0x14];
    s32 slot_flags_413fc[4];
    u8 reserved_4140c[0x04];
    s32 next_state_41410;
} MichFieldRunner;

STATIC_ASSERT(offsetof(MichFieldStage, nav_state_a850) == 0xA850, "MichFieldStage nav_state_a850 mismatch");
STATIC_ASSERT(offsetof(MichFieldStage, nav_d0c0) == 0xD0C0, "MichFieldStage nav_d0c0 mismatch");
STATIC_ASSERT(offsetof(MichFieldStage, ptmf_d1ec) == 0xD1EC, "MichFieldStage ptmf_d1ec mismatch");
STATIC_ASSERT(offsetof(MichFieldStage, ptmf_d21c) == 0xD21C, "MichFieldStage ptmf_d21c mismatch");
STATIC_ASSERT(offsetof(MichFieldStage, work_d230_ptr) == 0xD230, "MichFieldStage work_d230_ptr mismatch");
STATIC_ASSERT(offsetof(MichFieldStage, anim_e3b0) == 0xE3B0, "MichFieldStage anim_e3b0 mismatch");
STATIC_ASSERT(offsetof(MichFieldStage, block_f528) == 0xF528, "MichFieldStage block_f528 mismatch");
STATIC_ASSERT(offsetof(MichFieldStage, block_f638) == 0xF638, "MichFieldStage block_f638 mismatch");
STATIC_ASSERT(offsetof(MichFieldStage, sub_f748_ptr) == 0xF748, "MichFieldStage sub_f748_ptr mismatch");
STATIC_ASSERT(offsetof(MichFieldStage, stage_id_f7b0) == 0xF7B0, "MichFieldStage stage_id_f7b0 mismatch");
STATIC_ASSERT(offsetof(MichFieldStage, ctrl_actor_ptrs_104c0) == 0x104C0, "MichFieldStage ctrl_actor_ptrs_104c0 mismatch");
STATIC_ASSERT(offsetof(MichFieldStage, flag_bitset_23ab0) == 0x23AB0, "MichFieldStage flag_bitset_23ab0 mismatch");
STATIC_ASSERT(offsetof(MichFieldStage, slots_26bf0) == 0x26BF0, "MichFieldStage slots_26bf0 mismatch");
STATIC_ASSERT(offsetof(MichFieldStage, field_26f34) == 0x26F34, "MichFieldStage field_26f34 mismatch");
STATIC_ASSERT(offsetof(MichFieldStage, field_26f6c) == 0x26F6C, "MichFieldStage field_26f6c mismatch");
STATIC_ASSERT(offsetof(MichFieldStage, field_26fa4) == 0x26FA4, "MichFieldStage field_26fa4 mismatch");
STATIC_ASSERT(offsetof(MichFieldRunner, state_handlers_1c) == 0x1C, "MichFieldRunner state_handlers_1c mismatch");
STATIC_ASSERT(offsetof(MichFieldRunner, stage) == 0xE30, "MichFieldRunner stage mismatch");
STATIC_ASSERT(offsetof(MichFieldRunner, field_27de0) == 0x27DE0, "MichFieldRunner field_27de0 mismatch");
STATIC_ASSERT(offsetof(MichFieldRunner, save_27dec) == 0x27DEC, "MichFieldRunner save_27dec mismatch");
STATIC_ASSERT(offsetof(MichFieldRunner, debug_flag_28200) == 0x28200, "MichFieldRunner debug_flag_28200 mismatch");
STATIC_ASSERT(offsetof(MichFieldRunner, flag_ptr_413e0) == 0x413E0, "MichFieldRunner flag_ptr_413e0 mismatch");
STATIC_ASSERT(offsetof(MichFieldRunner, slot_flags_413fc) == 0x413FC, "MichFieldRunner slot_flags_413fc mismatch");
STATIC_ASSERT(offsetof(MichFieldRunner, next_state_41410) == 0x41410, "MichFieldRunner next_state_41410 mismatch");

s32 Field_RunnerState14(void *runner_obj);
s32 Field_RunnerState15(void *runner_obj);
s32 Field_RunnerState16(void *runner_obj);
s32 Field_RunnerState17(void *runner_obj);
s32 Field_RunnerState18(void *runner_obj);
s32 Field_RunnerState19(void *runner_obj);

#endif /* FIELD_DOOR_INTERACT_H */
