#ifndef ACTOR_NPC_BEHAVIOR_C_H
#define ACTOR_NPC_BEHAVIOR_C_H

#include "common.h"
#include "types/all_types.h"

#ifdef __clang__
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif

#define NPC_C_PI 3.1415927f
#define NPC_C_TWO_PI 6.2831855f
#define NPC_C_WIND_STEP 0.006981317f
#define NPC_C_WIND_LIMIT 0.7853982f
#define NPC_C_FOV_RAD 0.87266463f
#define NPC_C_UV_SCALE 1.3f

#define NPC_C_STATE_ACTIVE 3
#define NPC_C_TEX_READY 3
#define NPC_C_TEX_INVALID 4

#define NPC_C_UV_MAGIC_0 'U'
#define NPC_C_UV_MAGIC_1 'V'

/* GS TEX0_1 bitfield clear masks */
#define NPC_C_TEX0_MASK_TBP0 0xFFFFFFFFFFFFC000ULL
#define NPC_C_TEX0_MASK_TBW  0xFFFFFFFFFFF03FFFULL
#define NPC_C_TEX0_MASK_PSM  0xFFFFFFFFFC0FFFFFULL
#define NPC_C_TEX0_MASK_TW   0xFFFFFFFFC3FFFFFFULL
#define NPC_C_TEX0_MASK_TH   0xFFFFFFFC3FFFFFFFULL
#define NPC_C_TEX0_MASK_TCC  0xFFFFFFFBFFFFFFFFULL
#define NPC_C_TEX0_MASK_TFX  0xFFFFFFE7FFFFFFFFULL
#define NPC_C_TEX0_MASK_CBP  0xFFF8001FFFFFFFFFULL
#define NPC_C_TEX0_MASK_CPSM 0xFF87FFFFFFFFFFFFULL
#define NPC_C_TEX0_MASK_CSM  0xFF7FFFFFFFFFFFFFULL
#define NPC_C_TEX0_MASK_CSA  0xE0FFFFFFFFFFFFFFULL
#define NPC_C_TEX0_MASK_CLD  0x1FFFFFFFFFFFFFFFULL

/* GS TEX1 / CLAMP / TEX0 bitfield clear mask for bits 32..45 */
#define NPC_C_TEX_DIM_MASK   0xFFFFC000FFFFFFFFULL

/* 48-byte weather/snow particle entry */
typedef struct MichNpcWeatherParticle {
    MichVec4 pos;       /* 0x00..0x0C */
    MichVec4 vel;       /* 0x10..0x1C */
    s8 corner_idx;      /* 0x20 */
    u8 reserved_21[0x0F];
} MichNpcWeatherParticle;
STATIC_ASSERT(sizeof(MichNpcWeatherParticle) == 0x30, "MichNpcWeatherParticle size");

/* 80-byte billboard quad draw entry */
typedef struct MichNpcBillboardEntry {
    f32 stq0_s;         /* 0x00 */
    f32 stq0_t;         /* 0x04 */
    f32 stq0_q;         /* 0x08 */
    u32 pad_0c;         /* 0x0C */
    u32 rgba_r;         /* 0x10 */
    u32 rgba_g;         /* 0x14 */
    u32 rgba_b;         /* 0x18 */
    u32 rgba_a;         /* 0x1C */
    u16 xyz0_x;         /* 0x20 */
    u16 pad_22;         /* 0x22 */
    u16 xyz0_y;         /* 0x24 */
    u16 pad_26;         /* 0x26 */
    u32 xyz0_z;         /* 0x28 */
    u32 pad_2c;         /* 0x2C */
    f32 stq1_s;         /* 0x30 */
    f32 stq1_t;         /* 0x34 */
    f32 stq1_q;         /* 0x38 */
    u32 pad_3c;         /* 0x3C */
    u16 xyz1_x;         /* 0x40 */
    u16 pad_42;         /* 0x42 */
    u16 xyz1_y;         /* 0x44 */
    u16 pad_46;         /* 0x46 */
    u32 xyz1_z;         /* 0x48 */
    u32 pad_4c;         /* 0x4C */
} MichNpcBillboardEntry;
STATIC_ASSERT(sizeof(MichNpcBillboardEntry) == 0x50, "MichNpcBillboardEntry size");

/* Frustum bounds accessor helper layout */
typedef struct MichNpcFrustumView {
    u8 local_planes[0x60]; /* 0x00 */
    MichVec4 world_planes[6]; /* 0x60 */
    f32 min_x;          /* 0xC0 */
    f32 half_w_c4;      /* 0xC4 */
    f32 neg_depth_c8;   /* 0xC8 */
    u8 reserved_cc[0x14];
    f32 half_h_e0;      /* 0xE0 */
} MichNpcFrustumView;
STATIC_ASSERT(sizeof(MichNpcFrustumView) == 0xE4, "MichNpcFrustumView size");

/* Weather / particle volume controller */
typedef struct MichNpcWeatherSystem {
    u8 reserved_00[0x308];
    u32 draw_buf_ptrs[6];   /* 0x308..0x31C */
    s32 draw_count;         /* 0x320 */
    u8 reserved_324[0x0C];
    MichMat44 rot_mat;      /* 0x330 */
    MichMat44 proj_mat;     /* 0x370 */
    f32 cam_pos[3];         /* 0x3B0 */
    u32 cam_pos_pad;        /* 0x3BC */
    f32 rot_x;              /* 0x3C0 */
    f32 rot_y;              /* 0x3C4 */
    f32 rot_z;              /* 0x3C8 */
    u32 rot_pad;            /* 0x3CC */
    u8 frustum_3d0[0x1C0];  /* 0x3D0 */
    f32 box_center[3];      /* 0x590 */
    u32 box_center_pad;     /* 0x59C */
    f32 half_extent;        /* 0x5A0 */
    f32 wind_angle;         /* 0x5A4 */
    f32 wind_speed;         /* 0x5A8 */
    s32 wind_dir;           /* 0x5AC */
    s32 wind_timer;         /* 0x5B0 */
    s32 particle_alpha;     /* 0x5B4 */
    u32 particles_ptr;      /* 0x5B8 */
    s32 particle_count;     /* 0x5BC */
    u8 rng_state[0x9C4];    /* 0x5C0..0xF83 */
    s32 state_f84;          /* 0xF84 */
    s32 is_snow_mode_f88;   /* 0xF88 */
} MichNpcWeatherSystem;
STATIC_ASSERT(sizeof(MichNpcWeatherSystem) == 0xF8C, "MichNpcWeatherSystem size");

/* 32-byte layer streak slot */
typedef struct MichNpcLayerSlot {
    u8 reserved_00[0x10];
    s32 life_timer_10;      /* 0x10 */
    u8 reserved_14[0x04];
    s8 draw_state_18;       /* 0x18 */
    s8 corner_19;           /* 0x19 */
    u8 reserved_1a[0x06];
} MichNpcLayerSlot;
STATIC_ASSERT(sizeof(MichNpcLayerSlot) == 0x20, "MichNpcLayerSlot size");

/* 0xA00-byte rain/dust layer block */
typedef struct MichNpcEffectLayer {
    u8 reserved_00[0x10];
    f32 offset_vec[3];      /* 0x10 */
    u32 pad_1c;             /* 0x1C */
    f32 height_20;          /* 0x20 */
    f32 height_24;          /* 0x24 */
    u8 rng_state[0x9C4];    /* 0x28..0x9EB */
    s32 rand_kind;          /* 0x9EC */
    u32 slots_ptr;          /* 0x9F0 */
    s32 slot_count;         /* 0x9F4 */
    u8 reserved_9f8[0x08];
} MichNpcEffectLayer;
STATIC_ASSERT(sizeof(MichNpcEffectLayer) == 0xA00, "MichNpcEffectLayer size");

/* Multi-layer environment effect controller */
typedef struct MichNpcEffectController {
    u8 reserved_00[0x230];
    u32 archive_buf_ptr;    /* 0x230 */
    s32 load_task_id;       /* 0x234 */
    u8 reserved_238[0x28];
    s32 active_count;       /* 0x260 */
    u8 reserved_264[0x8C];
    f32 vec_2f0[4];         /* 0x2F0 */
    f32 vec_300[4];         /* 0x300 */
    u8 frustum_310[0x1D0];  /* 0x310 */
    f32 vec_4e0[4];         /* 0x4E0 */
    u32 pad_4f0;            /* 0x4F0 */
    s32 load_state;         /* 0x4F4 */
    u8 reserved_4f8[0x08];
    MichNpcEffectLayer layers[4]; /* 0x500..0x2CFF */
} MichNpcEffectController;
STATIC_ASSERT(sizeof(MichNpcEffectController) == 0x2D00, "MichNpcEffectController size");

/* Texture / UV animation packet descriptor */
typedef struct MichNpcUvSprite {
    u32 uv_data_ptr;        /* 0x00 */
    u8 reserved_04[0x4C];
    u32 tex_pkt0_ptr;       /* 0x50 */
    u32 tex_pkt1_ptr;       /* 0x54 */
    u8 reserved_58[0x08];
    s32 anim_frame;         /* 0x60 */
    s32 frame_count;        /* 0x64 */
    s32 anim_timer;         /* 0x68 */
    s32 load_state;         /* 0x6C */
    f32 scale_x;            /* 0x70 */
    f32 scale_y;            /* 0x74 */
    f32 cur_scale_x;        /* 0x78 */
    f32 cur_scale_y;        /* 0x7C */
    u8 rgba[4];             /* 0x80 */
    u8 cur_rgba[4];         /* 0x84 */
    u8 flip_u_88;             /* 0x88 */
    u8 flip_v_89;             /* 0x89 */
    u8 reserved_8a[0x46];
    u64 tex0_reg_a;         /* 0xD0 */
    u8 reserved_d8[0x28];
    u64 tex0_reg_b;         /* 0x100 */
} MichNpcUvSprite;
STATIC_ASSERT(sizeof(MichNpcUvSprite) == 0x108, "MichNpcUvSprite size");

#endif /* ACTOR_NPC_BEHAVIOR_C_H */
