#ifndef ACTOR_ACTOR_CORE_H
#define ACTOR_ACTOR_CORE_H

#include "common.h"
#include "types/all_types.h"

#define ACTOR_RING_ENTRY_STRIDE 0x88C40U
#define ACTOR_PARTICLE_STRIDE   0x110U
#define ACTOR_GIF_QUAD_STRIDE   0x200U
#define ACTOR_COL_NODE_TAG      0x23471120

#define ACTOR_GS_ALPHA_STD_FIX  0x80ULL
#define ACTOR_GIF_PRE_TAG_LO    0x1000000000008001ULL
#define ACTOR_GIF_PRE_TAG_HI    0xFFFFFFFFFFFFFFFEULL
#define ACTOR_GIF_PRE_HEADER    0x2000000EULL
#define ACTOR_GIF_QUAD_TAG_LO   0xD13E400000008001ULL
#define ACTOR_GIF_QUAD_TAG_HI   0xFFF4124124124127ULL
#define ACTOR_GIF_QUAD_MOD_ON   0x27CULL
#define ACTOR_GIF_QUAD_MOD_OFF  0x23CULL
#define ACTOR_GIF_QUAD_MOD_MASK 0x03FFULL

typedef struct MichActorMovieInfo {
    u64 reserved_00;
    u64 info_08;
    u64 info_10;
} MichActorMovieInfo;

typedef struct MichActorRingEntry {
    s32 state_00;
    u8 payload_04[0x88C3C];
} MichActorRingEntry;

typedef struct MichActorRingQueue {
    s32 base_ptr_00;
    s32 entries_04;
    s32 read_idx_08;
    s32 count_0c;
    s32 capacity_10;
} MichActorRingQueue;

typedef struct MichActorGsDualState {
    u8 prefix_00[0x20];
    u64 reg_20;
    u8 mid_28[0x28];
    u64 reg_50;
    u8 mid_58[0x28];
    u64 reg_80;
    u8 mid_88[0x28];
    u64 reg_b0;
} MichActorGsDualState;

typedef struct MichActorQuadGifHeader {
    u64 header_00;
    u64 pad_08;
    u64 tag_lo_10;
    u64 tag_hi_18;
    u64 reg_20;
    u64 addr_28;
    u64 header_30;
    u64 pad_38;
    u64 tag_lo_40;
    u64 tag_hi_48;
    u64 reg_50;
    u64 addr_58;
} MichActorQuadGifHeader;

typedef struct MichActorSpriteVertex {
    f32 stq[3];
    u32 stq_pad_0c;
    u32 rgba[4];
    u16 x_20;
    u16 pad_22;
    u16 y_24;
    u16 pad_26;
    s32 z_28;
    u32 xyz_flags_2c;
} MichActorSpriteVertex;

typedef struct MichActorSpriteStrip {
    u64 tag_lo_00;
    u64 tag_hi_08;
    MichActorSpriteVertex verts_10[4];
} MichActorSpriteStrip;

typedef struct MichActorSpritePacket {
    u64 header_00;
    u64 pad_08;
    u64 tag_lo_10;
    u64 tag_hi_18;
    u8 header_pad_20[0x10];
    MichActorSpriteVertex verts_a_30[4];
    MichActorSpriteVertex verts_b_f0[4];
    u64 mid_pad_1b0[0x06];
    s32 target_ptr_1e0;
} MichActorSpritePacket;

typedef struct MichActorQuadVertex {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
    f32 u;
    f32 v;
    u32 uv_pad_18;
    f32 q;
} MichActorQuadVertex;

typedef struct MichActorParticle {
    f32 mat_00[12];
    f32 color_30[16];
    MichActorQuadVertex quad_70[4];
    f32 vel_f0;
    f32 dir_f4;
    f32 rot_f8;
    f32 spin_fc;
    f32 life_100;
    s32 flags_104;
    u32 tail_108[2];
} MichActorParticle;

typedef struct MichActorParticleEmitter {
    u8 prefix_00[0x60];
    MichActorGsDualState gs_60;
    u8 mid_118[0x08];
    u8 audio_120[0x60];
    u8 audio_180[0x60];
    u8 audio_1e0[0x60];
    u8 audio_240[0x50];
    u8 audio_290[0xC0];
    s32 tim2_buf_350;
    s32 load_task_354;
    s32 count_358;
    s32 state_35c;
    f32 pos_360[3];
    u8 mid_36c[0x10];
    s32 mode_flags_37c;
    f32 vec_380[4];
    u32 reserved_390[2];
    f32 fade_alpha_398;
    u32 reserved_39c;
    s32 anim_timer_3a0;
    s32 anim_duration_3a4;
    s32 particles_3a8;
    s32 gif_array_3ac;
    u8 pad_3b0[0x10];
    u8 anim_3c0[0x30];
    f32 bounds_3f0[4];
    u8 pad_400[0x30];
    f32 offset_430[4];
} MichActorParticleEmitter;

typedef struct MichActorBurstEmitter {
    s32 node_addr_00;
    s32 gif_array_04;
    s32 particles_08;
    s32 tex_src_0c;
    f32 scale_10;
    u32 pad_14;
    s32 count_18;
} MichActorBurstEmitter;

STATIC_ASSERT(sizeof(MichActorRingEntry) == 0x88C40, "MichActorRingEntry size mismatch");
STATIC_ASSERT(sizeof(MichActorSpriteVertex) == 0x30, "MichActorSpriteVertex size mismatch");
STATIC_ASSERT(sizeof(MichActorQuadVertex) == 0x20, "MichActorQuadVertex size mismatch");
STATIC_ASSERT(sizeof(MichActorParticle) == 0x110, "MichActorParticle size mismatch");

#endif /* ACTOR_ACTOR_CORE_H */
