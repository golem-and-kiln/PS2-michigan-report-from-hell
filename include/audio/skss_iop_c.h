#ifndef AUDIO_SKSS_IOP_C_H
#define AUDIO_SKSS_IOP_C_H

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

#define SKSS_FLAG_ACTIVE      0x00000001U
#define SKSS_FLAG_MODE_MASK   0x000003C0U
#define SKSS_FLAG_MODE_SHIFT  6U
#define SKSS_FLAG_IN_RANGE    0x00001000U
#define SKSS_FLAG_LOOP_RUN    0x80000000U

#define SKSS_RAD_TO_DEG       57.2957763671875f
#define SKSS_DEG_TO_GAIN_STEP 0.00555555569f
#define SKSS_MAX_ATTENUATION  127.0f
#define SKSS_NEAR_DIST        300.0f
#define SKSS_MID_DIST_SPAN    1000.0f
#define SKSS_FAR_DIST         1800.0f
#define SKSS_FAR_DIST_THRESHOLD 500.0f
#define SKSS_MAX_PAN_VOL      0x3FFF

typedef struct SkssTaskWrapper {
    u32 header_00;
    s32 task_state_ptr;
} SkssTaskWrapper;

typedef struct SkssGameCtx {
    u8 prefix_00[0x2524];
    s32 event_handle;
    s32 actor_table_handle;
} SkssGameCtx;

typedef struct SkssZoneEmitter {
    f32 pos_x;
    f32 pos_y;
    f32 pos_z;
    f32 radius;
    u16 sound_id;
    u8 is_playing;
    u8 reserved_13;
    s16 target_vol_l;
    s16 target_vol_r;
    s16 cur_vol_l;
    s16 cur_vol_r;
    u8 reserved_1c[4];
} SkssZoneEmitter;

typedef struct SkssAudioZone {
    f32 center_x;
    f32 center_z;
    f32 size_z;
    f32 size_x;
    s32 emitter_ptr;
    s32 emitter_count;
} SkssAudioZone;

typedef struct SkssAudioTaskState {
    u8 prefix_00[0x110];
    u32 flags_110;
    s32 game_ctx_ptr;
    s32 listener_obj_ptr;
    u32 frame_counter;
    s32 zone_list_ptr;
    s32 zone_count;
    u16 bank_id_a;
    s16 track_id_a;
    u16 reserved_12c;
    u16 bank_id_b;
    s16 track_id_b;
    u8 reserved_132[0x0E];
    f32 pos_x;
    f32 pos_y;
    f32 pos_z;
    f32 pos_w;
    u8 reserved_150[0x30];
    u8 target_type;
    u8 reserved_181;
    s16 voice_id;
    f32 dist_attenuation;
    s16 pan_vol_l;
    s16 pan_vol_r;
    u8 cmd_id;
    u8 cmd_alt_flag;
    u8 cmd_tier;
    u8 cmd_timer;
} SkssAudioTaskState;

typedef struct SkssDriverWork {
    u8 prefix_00[0x925];
    u8 stop_pending_flag;
} SkssDriverWork;

STATIC_ASSERT(offsetof(SkssTaskWrapper, task_state_ptr) == 0x04, "SkssTaskWrapper task_state_ptr mismatch");
STATIC_ASSERT(offsetof(SkssGameCtx, event_handle) == 0x2524, "SkssGameCtx event_handle mismatch");
STATIC_ASSERT(offsetof(SkssGameCtx, actor_table_handle) == 0x2528, "SkssGameCtx actor_table_handle mismatch");
STATIC_ASSERT(sizeof(SkssZoneEmitter) == 0x20, "SkssZoneEmitter size mismatch");
STATIC_ASSERT(offsetof(SkssZoneEmitter, sound_id) == 0x10, "SkssZoneEmitter sound_id mismatch");
STATIC_ASSERT(offsetof(SkssZoneEmitter, is_playing) == 0x12, "SkssZoneEmitter is_playing mismatch");
STATIC_ASSERT(offsetof(SkssZoneEmitter, cur_vol_l) == 0x18, "SkssZoneEmitter cur_vol_l mismatch");
STATIC_ASSERT(offsetof(SkssZoneEmitter, cur_vol_r) == 0x1A, "SkssZoneEmitter cur_vol_r mismatch");
STATIC_ASSERT(offsetof(SkssAudioZone, emitter_ptr) == 0x10, "SkssAudioZone emitter_ptr mismatch");
STATIC_ASSERT(offsetof(SkssAudioZone, emitter_count) == 0x14, "SkssAudioZone emitter_count mismatch");
STATIC_ASSERT(offsetof(SkssAudioTaskState, flags_110) == 0x110, "SkssAudioTaskState flags_110 mismatch");
STATIC_ASSERT(offsetof(SkssAudioTaskState, game_ctx_ptr) == 0x114, "SkssAudioTaskState game_ctx_ptr mismatch");
STATIC_ASSERT(offsetof(SkssAudioTaskState, listener_obj_ptr) == 0x118, "SkssAudioTaskState listener_obj_ptr mismatch");
STATIC_ASSERT(offsetof(SkssAudioTaskState, frame_counter) == 0x11C, "SkssAudioTaskState frame_counter mismatch");
STATIC_ASSERT(offsetof(SkssAudioTaskState, zone_list_ptr) == 0x120, "SkssAudioTaskState zone_list_ptr mismatch");
STATIC_ASSERT(offsetof(SkssAudioTaskState, zone_count) == 0x124, "SkssAudioTaskState zone_count mismatch");
STATIC_ASSERT(offsetof(SkssAudioTaskState, bank_id_a) == 0x128, "SkssAudioTaskState bank_id_a mismatch");
STATIC_ASSERT(offsetof(SkssAudioTaskState, track_id_a) == 0x12A, "SkssAudioTaskState track_id_a mismatch");
STATIC_ASSERT(offsetof(SkssAudioTaskState, bank_id_b) == 0x12E, "SkssAudioTaskState bank_id_b mismatch");
STATIC_ASSERT(offsetof(SkssAudioTaskState, track_id_b) == 0x130, "SkssAudioTaskState track_id_b mismatch");
STATIC_ASSERT(offsetof(SkssAudioTaskState, pos_x) == 0x140, "SkssAudioTaskState pos_x mismatch");
STATIC_ASSERT(offsetof(SkssAudioTaskState, target_type) == 0x180, "SkssAudioTaskState target_type mismatch");
STATIC_ASSERT(offsetof(SkssAudioTaskState, voice_id) == 0x182, "SkssAudioTaskState voice_id mismatch");
STATIC_ASSERT(offsetof(SkssAudioTaskState, dist_attenuation) == 0x184, "SkssAudioTaskState dist_attenuation mismatch");
STATIC_ASSERT(offsetof(SkssAudioTaskState, pan_vol_l) == 0x188, "SkssAudioTaskState pan_vol_l mismatch");
STATIC_ASSERT(offsetof(SkssAudioTaskState, pan_vol_r) == 0x18A, "SkssAudioTaskState pan_vol_r mismatch");
STATIC_ASSERT(offsetof(SkssAudioTaskState, cmd_id) == 0x18C, "SkssAudioTaskState cmd_id mismatch");
STATIC_ASSERT(offsetof(SkssAudioTaskState, cmd_timer) == 0x18F, "SkssAudioTaskState cmd_timer mismatch");
STATIC_ASSERT(offsetof(SkssDriverWork, stop_pending_flag) == 0x925, "SkssDriverWork stop_pending_flag mismatch");

static inline void *skss_unpack_ptr(s32 addr_val) {
    void *ptr = NULL;
    uintptr_t wide = (uintptr_t)(u32)addr_val;

    memcpy(&ptr, &wide, sizeof(ptr));
    return ptr;
}

static inline s32 skss_pack_ptr(const void *ptr) {
    uintptr_t wide = 0;

    memcpy(&wide, &ptr, sizeof(wide));
    return (s32)(u32)wide;
}

#endif /* AUDIO_SKSS_IOP_C_H */
