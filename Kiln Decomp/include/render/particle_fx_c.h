#ifndef RENDER_PARTICLE_FX_C_H
#define RENDER_PARTICLE_FX_C_H

#include "common.h"
#include "types/all_types.h"

#define PFX_C_TRAIL_CAP        60
#define PFX_C_PI_F             3.1415927f
#define PFX_C_TWO_PI_F         6.2831855f
#define PFX_C_STEP_SPEED_SLOW  3.0f
#define PFX_C_STEP_SPEED_FAST  12.5f
#define PFX_C_SFX_STEP_ID      0x55
#define PFX_C_SFX_RUN_OFFSET   0x3C

typedef struct MichPfxFootstepEntry {
    u8 mode;
    s8 value;
} MichPfxFootstepEntry;

typedef struct MichPfxFloorObj {
    u8 reserved_00[0x28];
    u32 flags_28;
} MichPfxFloorObj;

typedef struct MichPfxRigOwner {
    u8 reserved_00[0x2520];
    void **arr_2520;
    s32 event_host_2524;
} MichPfxRigOwner;

typedef struct MichPfxRigUnit {
    u8 reserved_00[0xD68];
    s16 active_preset_id;
    u8 reserved_d6a[0x12];
    f32 pos_d7c[3];
    f32 rot_d88;
    f32 rot_d8c;
    f32 rot_d90;
    u8 reserved_d94[0x1FEC];
    s16 state_2d80;
    u8 reserved_2d82[0x06];
    s16 mode_2d88;
    u8 reserved_2d8a[0x06];
    f32 move_x_2d90;
    u32 reserved_2d94;
    f32 move_y_2d98;
    u32 reserved_2d9c;
    f32 step_accum_2da0;
    u8 reserved_2da4[0x250];
    MichPfxFloorObj *floor_hit_2ff4;
    u8 reserved_2ff8[0x04];
    MichPfxFloorObj *cur_floor_2ffc;
    MichPfxFloorObj *prev_floor_3000;
    u8 reserved_3004[0x138];
    s32 interact_flag_313c;
    s32 turn_mode_3140;
    u8 reserved_3144[0x1A4];
    u8 slow_move_32e8;
    u8 reserved_32e9[0x03];
    MichPfxRigOwner *owner_b;
} MichPfxRigUnit;

typedef struct MichPfxVec3 {
    f32 x;
    f32 y;
    f32 z;
} MichPfxVec3;

STATIC_ASSERT(sizeof(MichPfxFootstepEntry) == 2, "MichPfxFootstepEntry size mismatch");
STATIC_ASSERT(offsetof(MichPfxFloorObj, flags_28) == 0x28, "MichPfxFloorObj flags_28 mismatch");
STATIC_ASSERT(offsetof(MichPfxRigUnit, active_preset_id) == 0xD68, "MichPfxRigUnit active_preset_id mismatch");
STATIC_ASSERT(offsetof(MichPfxRigUnit, pos_d7c) == 0xD7C, "MichPfxRigUnit pos_d7c mismatch");
STATIC_ASSERT(offsetof(MichPfxRigUnit, state_2d80) == 0x2D80, "MichPfxRigUnit state_2d80 mismatch");
STATIC_ASSERT(offsetof(MichPfxRigUnit, step_accum_2da0) == 0x2DA0, "MichPfxRigUnit step_accum_2da0 mismatch");

#endif /* RENDER_PARTICLE_FX_C_H */
