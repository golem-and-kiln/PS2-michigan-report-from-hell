#ifndef MICH_ANIM_BONE_IK_H
#define MICH_ANIM_BONE_IK_H

#include "common.h"
#include "types/math.h"

#define ANIM_GLIF_MAGIC                 0x46494C47U
#define ANIM_IK_MIXER_FLAG_MASK         0x7EU
#define ANIM_IK_PI_F                    3.14159274f
#define ANIM_IK_TWO_PI_F                6.28318548f

#define ANIM_YCBCR_WEIGHT_R             0.299f
#define ANIM_YCBCR_WEIGHT_G             0.587f
#define ANIM_YCBCR_WEIGHT_B             0.114f
#define ANIM_YCBCR_CR_TO_R              1.402f
#define ANIM_YCBCR_CB_TO_G              0.34414f
#define ANIM_YCBCR_CR_TO_G              0.71414f
#define ANIM_YCBCR_CB_TO_B              1.772f
#define ANIM_RGB_MAX_F                  255.0f

#define ANIM_WORLD_MEM_DEFAULT          0x35C0
#define ANIM_WORLD_FAR_A                10000.0f
#define ANIM_WORLD_FAR_B                20000.0f
#define ANIM_WORLD_CLIP_NEAR            16.0f
#define ANIM_WORLD_CLIP_FAR             10000000.0f

typedef struct {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
} MichAnimIkVec4;

typedef struct {
    MichVec4 pos;
    MichVec4 rot;
    u32 pad_20[4];
} MichAnimIkPoseSlot;

typedef struct {
    MichAnimIkPoseSlot slot0;
    MichAnimIkPoseSlot slot1;
    u16 blend_cur;
    u16 blend_total;
    u16 blend_state;
    u16 pad_66;
    u32 blend_flags;
} MichAnimIkPoseMixer;

typedef struct {
    s32 state;
    s32 head;
    s32 tail;
} MichAnimGlifList;

typedef struct {
    s32 state;
    s32 load_substate;
    u32 flags;
    s32 res_id;
    s32 file_idx;
    s32 req_id;
    s32 data;
    s32 prev;
    s32 next;
} MichAnimGlifNodeReq;

typedef struct {
    u32 pad_00[2];
    u16 child_count;
    u16 pad_0a;
    u32 pad_0c[9];
    u32 child_offsets[1];
} MichAnimGlifNode;

typedef struct {
    u32 magic;
    u32 flags;
    u16 pad_08;
    u16 root_count;
    u32 pad_0c[5];
    u32 root_offsets[1];
} MichAnimGlifHeader;

typedef struct {
    s32 state;
    u32 pad_04[3];
    MichVec4 vecs[7];
} MichAnimIkColorRig;

typedef struct {
    s32 count;
    s32 max_count;
    s32 init_count;
    s32 wait_threads;
    s32 attr;
    s32 option;
} MichAnimSemaParam;

typedef struct {
    s32 status_00;
    s32 active_04;
    s32 pad_08;
    s32 sema_id;
    u32 flags_10;
    s32 pad_14;
    s32 pad_18;
    s32 handle_1c;
    s32 pad_20;
    s32 mem_size_24;
    u32 pad_28[3];
    s32 pad_34;
    MichAnimGlifList glif_list;
    MichAnimGlifList asset_list_b;
    MichAnimGlifList asset_list_c;
    u32 pad_5c;
    s32 pad_60;
    s32 pad_64;
    f32 near_68;
    u8 rgba_6c[4];
    f32 far_70;
    s32 handle_74;
    s32 active_flag_78;
    s32 pad_7c;
    s32 pad_80;
    u8 pad_84[0x10EC];
    u8 cam_follow_1170[0xE30];
} MichAnimWorldInit;

typedef union {
    s32 (*fn)(s32 val_a, s32 val_b);
    s32 raw_addr;
} MichAnimIkCallbackAddr;

#endif /* MICH_ANIM_BONE_IK_H */
