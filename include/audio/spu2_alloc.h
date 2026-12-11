#ifndef AUDIO_SPU2_ALLOC_H
#define AUDIO_SPU2_ALLOC_H

#include "common.h"
#include "types/all_types.h"

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

typedef struct Spu2Vec3 {
    f32 x;
    f32 y;
    f32 z;
} Spu2Vec3;

typedef struct Spu2QuadSlot {
    u32 words[4];
} Spu2QuadSlot;

typedef struct Spu2AnimRecordFields {
    u8 reserved_00[0x28];
    u32 flags_28;
    u8 reserved_2c[0x48];
    f32 scale_74;
    f32 reserved_78;
    f32 scale_7c;
    u8 reserved_80[0x10];
} Spu2AnimRecordFields;

typedef struct Spu2AnimContainer {
    u8 reserved_00[0xD0];
    MichAnimationBank anim_bank;
} Spu2AnimContainer;

typedef struct Spu2ActorSlot {
    u8 reserved_00[0x13FC];
    s32 state_13fc;
    u8 reserved_1400[0x60];
} Spu2ActorSlot;

typedef struct Spu2ActorTable {
    u8 reserved_00[0x10];
    Spu2ActorSlot slots[1];
} Spu2ActorTable;

typedef struct Spu2CursorState {
    s32 row;
    s32 col;
    s32 move_count;
    s32 cells[8][9];
} Spu2CursorState;

typedef struct Spu2ScoreState {
    u8 reserved_00[0x120];
    s32 last_index;
    s32 repeat_count;
    u8 active_flag;
    u8 reserved_129[3];
} Spu2ScoreState;

typedef struct Spu2NodeFlags {
    u8 reserved_00[0x0C];
    u32 flags_0c;
    u8 reserved_10[0xAC];
    u32 flags_bc;
    u8 reserved_c0[0x50];
    u32 flags_110;
    u8 reserved_114[0x4E0];
    s32 field_5f4;
    u8 reserved_5f8[0x714];
    u8 bitset_d0c[0x8CA];
    u8 reserved_15d6[0x3EB6];
    s32 field_548c;
} Spu2NodeFlags;

typedef struct Spu2SceneObj {
    u8 reserved_00[0x5F4];
    s32 field_5f4;
    u8 reserved_5f8[0x714];
    u8 bitset_d0c[0x8CA];
    u8 reserved_15d6[0x17AA];
    s16 state_2d80;
    s16 reserved_2d82;
    s16 state_2d84;
    s16 state_2d88;
    u8 reserved_2d8a[0x27A];
    s32 field_3004;
    u8 reserved_3008[0x38];
    f32 aim_pitch_3040;
    u8 reserved_3044[0x4C];
    s32 field_3090;
    u8 reserved_3094[0x14];
    s32 field_30a8;
    u8 reserved_30ac[0x0C];
    s32 field_30b8;
    u8 reserved_30bc[0x0C];
    s32 field_30c8;
    s32 field_30cc;
    u8 reserved_30d0[0x58];
    s32 field_3128;
    u8 reserved_312c[0x14];
    s32 field_3140;
    f32 field_3144;
    u8 reserved_3148[0x0C];
    s32 field_3154;
    u8 reserved_3158[0x188];
    s8 field_32e0;
    s8 field_32e1;
    u8 reserved_32e2[2];
} Spu2SceneObj;

typedef struct Spu2FocusObj {
    u8 reserved_00[0xD38];
    s32 anim_container_ptr;
    u8 reserved_d3c[0x2C];
    s16 target_id_d68;
    u8 reserved_d6a[0x56];
    s32 timer_dc0;
    u8 reserved_dc4[0x1FC4];
    s16 mode_2d88;
    u8 reserved_2d8a[0x3BA];
    f32 speed_3144;
} Spu2FocusObj;

typedef struct Spu2CameraObj {
    u8 reserved_00[0xD50];
    s32 target_handle_d50;
    u8 reserved_d54[0x22B0];
    s32 field_3004;
    u8 reserved_3008[0xB0];
    s32 mode_30b8;
} Spu2CameraObj;

typedef struct Spu2LargeMemObj {
    u8 reserved_00[0xA86C];
    s32 field_a86c;
    s32 field_a870;
    u8 reserved_a874[4];
    s32 field_a878;
    u8 reserved_a87c[0x4ECC];
    s32 field_f748;
} Spu2LargeMemObj;

#endif /* AUDIO_SPU2_ALLOC_H */
