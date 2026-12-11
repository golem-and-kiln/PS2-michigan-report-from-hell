#ifndef EVENT_CUTSCENE_SEQ_H
#define EVENT_CUTSCENE_SEQ_H

#include <stdint.h>
#include <string.h>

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

typedef struct MichCutsceneCameraCfg {
    u8 header_bytes[0x28];
    u32 packed_flags;
    u16 mode_id;
    u16 reserved_2e;
    u8 mid_bytes[0x10];
    f32 tan_angle_rad;
    u8 pad_44[0x1C];
    f32 flip_sign;
    u8 pad_64[0x0C];
    f32 base_pos[4];
} MichCutsceneCameraCfg;

typedef struct MichCutsceneSeq {
    s32 active_flag;
    s32 owner_handle;
    s32 anim_handle;
    s32 camera_cfg;
    f32 pos_a[4];
    f32 pos_b[4];
    f32 pos_c[4];
    f32 pos_d[4];
    f32 base_pos[4];
    f32 rot_a[4];
    f32 rot_b[4];
    f32 world_pt_0[4];
    f32 world_pt_1[4];
    f32 world_pt_2[4];
    f32 world_pt_3[4];
    f32 world_pt_4[4];
    f32 world_pt_5[4];
    f32 zero_vec[4];
    f32 local_off_0[4];
    f32 local_off_1[4];
    f32 local_off_2[4];
    f32 local_off_3[4];
    f32 local_off_4[4];
    f32 local_off_5[4];
    s32 seq_mode;
    u32 sub_id_a;
    u32 sub_id_b;
} MichCutsceneSeq;

STATIC_ASSERT(offsetof(MichCutsceneCameraCfg, packed_flags) == 0x28, "MichCutsceneCameraCfg packed_flags mismatch");
STATIC_ASSERT(offsetof(MichCutsceneCameraCfg, mode_id) == 0x2C, "MichCutsceneCameraCfg mode_id mismatch");
STATIC_ASSERT(offsetof(MichCutsceneCameraCfg, tan_angle_rad) == 0x40, "MichCutsceneCameraCfg tan_angle_rad mismatch");
STATIC_ASSERT(offsetof(MichCutsceneCameraCfg, flip_sign) == 0x60, "MichCutsceneCameraCfg flip_sign mismatch");
STATIC_ASSERT(offsetof(MichCutsceneCameraCfg, base_pos) == 0x70, "MichCutsceneCameraCfg base_pos mismatch");

STATIC_ASSERT(offsetof(MichCutsceneSeq, pos_a) == 0x10, "MichCutsceneSeq pos_a mismatch");
STATIC_ASSERT(offsetof(MichCutsceneSeq, base_pos) == 0x50, "MichCutsceneSeq base_pos mismatch");
STATIC_ASSERT(offsetof(MichCutsceneSeq, rot_a) == 0x60, "MichCutsceneSeq rot_a mismatch");
STATIC_ASSERT(offsetof(MichCutsceneSeq, rot_b) == 0x70, "MichCutsceneSeq rot_b mismatch");
STATIC_ASSERT(offsetof(MichCutsceneSeq, world_pt_0) == 0x80, "MichCutsceneSeq world_pt_0 mismatch");
STATIC_ASSERT(offsetof(MichCutsceneSeq, local_off_0) == 0xF0, "MichCutsceneSeq local_off_0 mismatch");
STATIC_ASSERT(offsetof(MichCutsceneSeq, seq_mode) == 0x150, "MichCutsceneSeq seq_mode mismatch");
STATIC_ASSERT(sizeof(MichCutsceneSeq) == 0x15C, "MichCutsceneSeq size mismatch");

static inline void *cutscene_unpack_ptr(s32 addr_val) {
    void *ptr = NULL;
    uintptr_t raw = (uintptr_t)(u32)addr_val;
    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static inline s32 cutscene_pack_ptr(const void *ptr) {
    uintptr_t raw = 0;
    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)(u32)raw;
}

#endif /* EVENT_CUTSCENE_SEQ_H */
