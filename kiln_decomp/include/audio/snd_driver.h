#ifndef AUDIO_SND_DRIVER_H
#define AUDIO_SND_DRIVER_H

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

typedef struct SndVec3 {
    f32 x;
    f32 y;
    f32 z;
} SndVec3;

typedef struct SndPadView {
    u8 reserved_00[0x132];
    u16 buttons_132;
    u8 reserved_134[0x1F];
    s8 rstick_x_153;
    u8 reserved_154[7];
    s8 rstick_y_15b;
    u8 reserved_15c[4];
} SndPadView;

typedef struct SndCamState {
    s32 mode_00;
    s32 reserved_04;
    s32 anim_obj_08;
    u8 reserved_0c[0x24];
    SndVec3 pos_30;
    u32 reserved_3c;
    SndVec3 rot_40;
    u8 reserved_4c[0x54];
    SndVec3 target_pos_a0;
    u32 reserved_ac;
    SndVec3 target_rot_b0;
    u32 reserved_bc;
    SndVec3 target_pos_c0;
    u32 reserved_cc;
    SndVec3 target_rot_d0;
    u32 reserved_dc;
    SndVec3 rot_e0;
    u8 reserved_ec[0x6C];
    s32 alt_flag_158;
} SndCamState;

typedef struct SndSoundTrigger {
    s32 bank_id;
    s32 prog_id;
    s32 note_id;
    s32 pitch_val;
    s32 voice_handle;
} SndSoundTrigger;

typedef struct SndBankSlot {
    s32 bd_buf;
    s32 reserved_04;
    s32 bd_size;
    s32 spu2_addr;
    s32 bank_id;
    s32 hd_index;
    s32 hd_buf;
    u8 state;
    u8 reserved_1d[3];
} SndBankSlot;

typedef struct SndAdpcmWork {
    u8 reserved_00[0x80];
    SndBankSlot bank_slots[16];
    u8 reserved_280[0x88];
    s32 archive_handle;
    u8 reserved_30c[0x1C];
    u32 init_flags;
    s32 sd_sema_id;
    u8 reserved_330[0x24];
    s32 bank_sema_id;
    s32 trans_sema_id;
} SndAdpcmWork;

typedef struct SndDmaHeader {
    u32 dma_tag_00;
    s32 next_ptr;
    u32 reserved_08;
    u32 reserved_0c;
} SndDmaHeader;

typedef struct SndDmaSlotNode {
    u8 reserved_00[0x10];
    SndDmaHeader tag;
} SndDmaSlotNode;

typedef struct SndTim2Block {
    u8 reserved_00[0x20];
    s32 tex_id_20;
    s32 clut_id_24;
    u8 reserved_28[0x18];
    s32 tim2_ptr_40;
    s32 clut_ptr_44;
} SndTim2Block;

typedef struct SndGifPacket {
    u32 dma_tag_lo;
    u32 dma_tag_hi;
    u32 vif_nop0;
    u32 vif_nop1;
    u64 gif_tag_lo;
    u64 gif_tag_hi;
    u64 reg_data_lo;
    u64 reg_data_hi;
} SndGifPacket;

typedef struct SndTim2Header {
    u8 reserved_00[0x08];
    u32 info_word;
    u32 reserved_0c;
    u64 clut_tex0_10;
    u64 pad_18;
    u64 bitblt_tex0;
} SndTim2Header;

typedef struct SndClutHeader {
    u8 reserved_00[0x10];
    u64 clut_tex0_10;
} SndClutHeader;

#endif /* AUDIO_SND_DRIVER_H */
