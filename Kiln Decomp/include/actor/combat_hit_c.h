#ifndef ACTOR_COMBAT_HIT_C_H
#define ACTOR_COMBAT_HIT_C_H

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

#define ACTOR_GS_TEXT_X_ORIGIN    0x6C00
#define ACTOR_GS_FLOAT_TO_U16_MAX 2147483648.0f
#define ACTOR_GS_U16_SIGN_BIT     0x8000U

#define ACTOR_MSG_AUDIO_A 0x8F
#define ACTOR_MSG_AUDIO_B 0x43
#define ACTOR_MSG_AUDIO_C 0x1D

typedef struct MichActorFontGlyph {
    f32 u0;
    f32 v0;
    f32 u1;
    f32 v1;
    u8 advance;
    u8 width;
    s8 x_offset;
    u8 reserved_13;
} MichActorFontGlyph;

typedef struct MichActorFontVertex {
    f32 u;
    f32 v;
    f32 q;
    u32 reserved_0c;
    u32 r;
    u32 g;
    u32 b;
    u32 a;
    u16 x;
    u16 reserved_22;
    u16 y;
    u16 reserved_26;
    s32 z;
    u32 reserved_2c;
} MichActorFontVertex;

typedef struct MichActorFontRenderer {
    u32 glyphs_addr;
    u8 reserved_04[0x60];
    s32 line_height;
    s32 quad_count;
    u32 reserved_6c;
    f32 scale_x;
    f32 scale_y;
    u8 reserved_78[0x08];
    u8 color[4];
    u8 reserved_84[0x0C];
    u8 pkt_hdr_90[0x08];
    u32 vbuf_addr[2];
    u8 pkt_tail_a0[0x10];
    u8 gif_tag_b0[0x60];
    u8 tex0_110[0x60];
    u8 clamp_170[0x60];
    u8 alpha_1d0[0x60];
} MichActorFontRenderer;

typedef struct MichActorEventEntry {
    s16 event_id;
    s16 entry_pc;
} MichActorEventEntry;

typedef struct MichActorScrHeader {
    s8 magic[4];
    s32 event_count;
    MichActorEventEntry entries[1];
} MichActorScrHeader;

typedef struct MichActorScriptHost {
    f32 vec_00[4];
    u8 reserved_10[0x10];
    u8 text_visible_20;
    u8 reserved_21[0x03];
    s32 slots_24[16];
    s16 history_count_64;
    s16 history_pad_66;
    u8 timer_active;
    u8 reserved_69[0x03];
    s32 timer_target;
    s32 timer_seconds;
    u32 reserved_74;
    u8 pending_reset_78;
    u8 reserved_79[0x07];
    u8 primary_flags[0x290];
    u8 secondary_flags[0x290];
    u32 active_flags_addr;
    s32 active_channel_flag;
    u32 archive_addr;
    u32 event_table_addr;
    u32 script_data_addr;
    s32 event_count;
    s32 default_pc;
    s32 load_state;
    s32 enqueue_enabled;
    u8 script_running;
    u8 reserved_5c5[0x03];
    s32 current_event_id;
    s32 regs_5cc[7];
    s32 slot_5e8;
    u32 reserved_5ec;
    s32 slot_5f0;
    s32 slot_5f4;
    u8 is_pal_5f8;
    u8 voice_pending_5f9;
    u8 show_window_5fa;
    u8 reserved_5fb;
    s32 slot_5fc;
    s32 slot_600;
    u8 reserved_604[0x0C];
    u8 audio_slot_610[0x60];
    u8 audio_slot_670[0x60];
    u8 audio_slot_6d0[0xC4];
    s32 script_pc;
    s32 slot_798;
    s32 slot_79c;
    s32 slot_7a0;
    s32 slot_7a4;
    f32 float_7a8;
    u32 reserved_7ac;
    s32 slots_7b0[8];
    u8 cond_flag_7d0;
    u8 choice_cursor_7d1;
    u8 choice_count_7d2;
    u8 reserved_7d3;
    s32 active_flag_7d4;
    s32 array_7d8[32];
    s32 started_flag_858;
    s32 slot_85c;
    u8 reserved_860[0x08];
    s32 slot_868;
    s32 slot_86c;
    s32 stage_arg_870;
} MichActorScriptHost;

typedef struct MichActorThreadMsg {
    u32 reserved_00;
    s32 msg_type;
    u32 target_obj_addr;
} MichActorThreadMsg;

STATIC_ASSERT(offsetof(MichActorFontGlyph, x_offset) == 0x12, "MichActorFontGlyph x_offset mismatch");
STATIC_ASSERT(sizeof(MichActorFontGlyph) == 0x14, "MichActorFontGlyph size mismatch");
STATIC_ASSERT(offsetof(MichActorFontVertex, x) == 0x20, "MichActorFontVertex x mismatch");
STATIC_ASSERT(offsetof(MichActorFontVertex, y) == 0x24, "MichActorFontVertex y mismatch");
STATIC_ASSERT(offsetof(MichActorFontVertex, z) == 0x28, "MichActorFontVertex z mismatch");
STATIC_ASSERT(sizeof(MichActorFontVertex) == 0x30, "MichActorFontVertex size mismatch");
STATIC_ASSERT(offsetof(MichActorFontRenderer, quad_count) == 0x68, "MichActorFontRenderer quad_count mismatch");
STATIC_ASSERT(offsetof(MichActorFontRenderer, vbuf_addr) == 0x98, "MichActorFontRenderer vbuf_addr mismatch");
STATIC_ASSERT(offsetof(MichActorFontRenderer, alpha_1d0) == 0x1D0, "MichActorFontRenderer alpha_1d0 mismatch");
STATIC_ASSERT(offsetof(MichActorScriptHost, primary_flags) == 0x80, "MichActorScriptHost primary_flags mismatch");
STATIC_ASSERT(offsetof(MichActorScriptHost, secondary_flags) == 0x310, "MichActorScriptHost secondary_flags mismatch");
STATIC_ASSERT(offsetof(MichActorScriptHost, active_channel_flag) == 0x5A4, "MichActorScriptHost active_channel_flag mismatch");
STATIC_ASSERT(offsetof(MichActorScriptHost, load_state) == 0x5BC, "MichActorScriptHost load_state mismatch");
STATIC_ASSERT(offsetof(MichActorScriptHost, audio_slot_610) == 0x610, "MichActorScriptHost audio_slot_610 mismatch");
STATIC_ASSERT(offsetof(MichActorScriptHost, script_pc) == 0x794, "MichActorScriptHost script_pc mismatch");
STATIC_ASSERT(offsetof(MichActorScriptHost, active_flag_7d4) == 0x7D4, "MichActorScriptHost active_flag_7d4 mismatch");
STATIC_ASSERT(offsetof(MichActorScriptHost, array_7d8) == 0x7D8, "MichActorScriptHost array_7d8 mismatch");
STATIC_ASSERT(offsetof(MichActorScriptHost, stage_arg_870) == 0x870, "MichActorScriptHost stage_arg_870 mismatch");

#endif /* ACTOR_COMBAT_HIT_C_H */
