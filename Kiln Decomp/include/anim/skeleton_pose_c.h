#ifndef MICH_ANIM_SKELETON_POSE_C_H
#define MICH_ANIM_SKELETON_POSE_C_H

#include "common.h"
#include "types/field.h"

#define ANIM_POSEC_BOOT_RES_A           0x19
#define ANIM_POSEC_BOOT_RES_B           0x1A
#define ANIM_POSEC_FLAG_FOV_SCALE       0x00000004U
#define ANIM_POSEC_ENTRY_FLAG_FORCE     0x20000000U
#define ANIM_POSEC_GRID_RANGE_SCALE     0.8f
#define ANIM_POSEC_GRID_TRIG_SCALE      10.0f
#define ANIM_POSEC_GRID_CONE_COS_SQ25   25

typedef struct {
    u32 flags;
    u8 pad_04[0x10];
    u32 vis_flags;
    void *next;
} MichAnimPoseCSceneObj;

typedef struct {
    u32 flags;
    MichAnimPoseCSceneObj *obj_head;
    u32 pad_08;
    u32 pad_0c;
} MichAnimPoseCGridCell;

typedef struct {
    u16 cols;
    u16 rows;
    MichAnimPoseCGridCell *cells;
    f32 min_z;
    f32 max_z;
    f32 min_x;
    f32 max_x;
} MichAnimPoseCGrid;

typedef struct {
    s32 state;
    u8 pad_04[0xC0];
    void *next;
} MichAnimPoseCActor;

typedef struct {
    u8 pad_00[0x08];
    s16 sort_id;
    u16 sub_count;
    u32 flags;
    u8 pad_10[0x3E8];
    f32 sort_key;
    void *next_sorted;
    u8 pad_400[0x50];
    void *sub_entries[1];
} MichAnimPoseCZoneEntry;

typedef struct {
    u8 pad_00[0x08];
    u16 mode;
    u16 count;
    u8 pad_0c[0x34];
    MichAnimPoseCZoneEntry *entries[1];
} MichAnimPoseCZoneHdr;

typedef struct {
    s32 type;
    u8 pad_04[0x1C];
    MichAnimPoseCZoneHdr *hdr;
    u8 pad_24[0x8C];
    s32 ready_flag;
    s32 gate_flag;
} MichAnimPoseCZone;

typedef struct {
    s32 status;
    s32 active;
    s32 pad_08;
    s32 sema_id;
    u32 flags;
    MichAnimPoseCActor *actor_head;
    s32 pad_18;
    s32 req_id;
    s32 boot_buf;
    u8 pad_24[0x10];
    void *cam_ctx_34;
    s32 list_a[3];
    s32 list_b[3];
    s32 list_c[3];
    u32 pad_5c;
    MichAnimPoseCZoneEntry *alpha_head;
    u32 pad_64;
    f32 near_68;
    u32 pad_6c;
    f32 far_70;
    u32 pad_74;
    u32 pad_78;
    s32 cb_ctx_7c;
    s32 cb_fn_80;
    u8 pad_84[0x10EC];
    u8 cam_follow[0xE30];
} MichAnimPoseCWorld;

typedef struct {
    u8 pad_00[0xE10];
    f32 out_pos_x;
    f32 out_pos_y;
    f32 out_pos_z;
    f32 pad_e1c;
    f32 out_rot_x;
    f32 out_rot_y;
    f32 out_rot_z;
    f32 pad_e2c;
} MichAnimPoseCCamFollow;

typedef union {
    s32 (*fn)(s32 ctx);
    s32 raw;
} MichAnimPoseCCallback;

#endif /* MICH_ANIM_SKELETON_POSE_C_H */
