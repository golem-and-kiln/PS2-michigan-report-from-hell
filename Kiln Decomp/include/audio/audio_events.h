#ifndef AUDIO_AUDIO_EVENTS_H
#define AUDIO_AUDIO_EVENTS_H

#include "common.h"
#include "types/core.h"

typedef struct AudioEventActors {
    s32 actors[5];
    u8 reserved_0014[0x1A4C];
    u8 slot_1a60[0xD20];
    u8 slot_2780[0x40];
} AudioEventActors;

typedef struct AudioEventStageData {
    u8 reserved_000[0x14C];
    u8 field_obj_14c[0x494];
    u8 stage_mode_5e0;
    u8 reserved_5e1;
    s16 short_5e2;
} AudioEventStageData;

typedef struct AudioEventCdcWork {
    u8 reserved_0000[0xD0C0];
    u8 sub_d0c0[0xC534];
    s32 slots_ptr_addr_195f4;
    u8 reserved_195f8[0x08];
    s32 slots_19600[4];
    u8 reserved_19610[0x14];
    s32 mode_19624;
} AudioEventCdcWork;

typedef struct AudioEventNodePos {
    u8 reserved_00[0x70];
    f32 x;
    f32 y;
    f32 z;
} AudioEventNodePos;

typedef struct AudioEventSystem {
    u8 flag_bitset_000[0xCDC];
    s32 zone_mgr_cdc;
    s32 scene_ce0;
    s32 actors_addr;
    u8 reserved_ce8[0x14];
    s32 npc_mgr_cfc;
    u8 reserved_d00[0x04];
    s32 stage_data_addr;
    u8 reserved_d08[0x23AC];
    MichRectConfig rect_30b4;
    MichRectConfig rect_30c8;
    u8 reserved_30dc[0x18];
    s32 slots_30f4[4];
    u8 reserved_3104[0x0C];
    s32 state_3110;
} AudioEventSystem;

#endif /* AUDIO_AUDIO_EVENTS_H */
