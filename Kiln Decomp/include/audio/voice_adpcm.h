#ifndef AUDIO_VOICE_ADPCM_H
#define AUDIO_VOICE_ADPCM_H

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

typedef struct VoiceVec3 {
    f32 x;
    f32 y;
    f32 z;
} VoiceVec3;

typedef struct VoiceVec4 {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
} VoiceVec4;

typedef struct VoiceNodeFlags {
    u8 reserved_00[0xBC];
    u32 flags_bc;
} VoiceNodeFlags;

typedef struct VoiceRotateObj {
    u8 reserved_00[0xD68];
    s16 target_id_d68;
    u8 reserved_d6a[0x0E];
    f32 speed_d78;
    u8 reserved_d7c[0x10];
    f32 yaw_d8c;
    u8 reserved_d90[0x20];
    VoiceVec4 vec_db0;
    s32 timer_dc0;
    u8 reserved_dc4[0x1FC4];
    s16 mode_2d88;
    u8 reserved_2d8a[0x322];
    s32 now_pos_30ac;
    u8 reserved_30b0[0x1C];
    s32 cam_param_b_30cc;
    u8 reserved_30d0[0x74];
    f32 yaw_step_3144;
    f32 yaw_timer_3148;
} VoiceRotateObj;

typedef struct VoiceMatBank {
    u8 reserved_00[0x20];
    u64 flags_20;
    u8 reserved_28[8];
} VoiceMatBank;

typedef struct VoiceBoneData {
    u8 reserved_00[0x70];
    f32 pos_x;
    f32 pos_y;
    f32 pos_z;
} VoiceBoneData;

typedef struct VoiceGsVertex {
    f32 s;
    f32 t;
    f32 q;
    u32 reserved_0c;
    u32 rgba_r;
    u32 rgba_g;
    u32 rgba_b;
    u32 rgba_a;
    u16 x_fixed;
    u16 reserved_22;
    u16 y_fixed;
    u16 reserved_26;
    u32 z_packed;
    u32 fog_adc;
} VoiceGsVertex;

typedef struct VoiceFootprintQuad {
    VoiceGsVertex verts[4];
} VoiceFootprintQuad;

typedef struct VoiceFootprintContext {
    u8 reserved_00[0x60];
    u32 gif_header[8];
    VoiceFootprintQuad quads[2];
    u8 reserved_200[0xD20];
} VoiceFootprintContext;

typedef struct VoiceFootprintSys {
    u8 reserved_00[0x30];
    u8 tex_info_30[0x30];
    VoiceFootprintContext contexts[2];
    f32 reserved_1ea0;
    f32 pos_x_1ea4;
    f32 pos_y_1ea8;
    f32 pos_z_1eac;
    f32 reserved_1eb0;
    f32 rot_1eb4;
    f32 rot_1eb8;
    f32 reserved_1ebc;
    s32 model_handle;
    u8 reserved_1ec4[0x0C];
    VoiceMatBank mat_banks[4];
    s32 count_1f90;
    s32 active_flag_1f94;
    f32 y_1f98;
    s32 near_1f9c;
    s32 far_1fa0;
} VoiceFootprintSys;

typedef struct VoiceFootprintScene {
    u8 reserved_00[0x104C0];
    s32 panel_state_104c0;
    s32 sub_obj_104c4;
    s32 sub_obj_104c8;
} VoiceFootprintScene;

typedef struct VoiceTriggerDef {
    f32 pos_x;
    f32 pos_y;
    f32 pos_z;
    f32 reserved_0c;
    s32 bank_id;
    s32 sound_id;
    s16 trig_type;
    s16 reserved_1a;
    f32 scalar_1c;
    f32 scalar_20;
    s32 flag_bit;
    s32 check_vis;
} VoiceTriggerDef;

typedef struct VoiceTriggerJob {
    s32 reserved_00;
    s32 scene_ctx;
    s32 trigger_def;
} VoiceTriggerJob;

typedef struct VoiceTriggerProbe {
    u8 reserved_00[0x7C];
    s16 pan_7c;
    s16 vol_7e;
    u8 reserved_80[0x10];
} VoiceTriggerProbe;

typedef struct VoiceAdpcmSemaParamLocal {
    s32 status;
    s32 max_count;
    s32 init_count;
    s32 num_wait_threads;
    u32 attr;
    u32 option;
} VoiceAdpcmSemaParamLocal;

typedef struct VoiceBankSlot {
    s32 bd_buf;
    s32 reserved_04;
    s32 bd_size;
    s32 spu2_addr;
    s32 bank_id;
    s32 hd_index;
    s32 hd_buf;
    u8 state;
    u8 reserved_1d[3];
} VoiceBankSlot;

typedef struct VoiceStreamSlot {
    s32 reserved_00;
    s32 slot_ref;
    s32 rpc_arg;
    s32 cur_val;
    s32 start_val;
    s32 target_val;
    s32 duration;
    s32 elapsed;
    u8 cmd_state;
    u8 reserved_21[3];
} VoiceStreamSlot;

typedef struct VoiceBankExecJob {
    s32 reserved_00;
    s32 reserved_04;
    s32 slot_ptr;
} VoiceBankExecJob;

typedef struct VoiceAdpcmRpcPacket {
    s32 voice_tag;
    s32 rpc_04;
    s32 rpc_08;
    s32 rpc_0c;
    s32 rpc_10;
    s32 rpc_14;
    s32 rpc_18;
    s32 rpc_1c;
    s32 rpc_20;
    s32 rpc_24;
    s32 rpc_28;
    s32 rpc_2c;
} VoiceAdpcmRpcPacket;

typedef struct VoiceAdpcmSys {
    u8 reserved_00[0x80];
    VoiceBankSlot bank_slots[16];
    u8 rpc_state_280[0x88];
    s32 archive_handle;
    u8 reserved_30c[0x1C];
    u32 init_flags;
    s32 sd_sema_id;
    u8 reserved_330[0x24];
    s32 bank_sema_id;
    s32 trans_sema_id;
    s32 voice_id_counter;
    VoiceStreamSlot stream_slots[8];
} VoiceAdpcmSys;

#define VOICE_RPC_CMD_INIT_BUF  0x80000020U
#define VOICE_RPC_CMD_STOP_CHAN 0x80000120U
#define VOICE_RPC_CMD_SET_PITCH 0x80000080U
#define VOICE_RPC_CMD_START     0x80000000U

#endif /* AUDIO_VOICE_ADPCM_H */
