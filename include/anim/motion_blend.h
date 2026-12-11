#ifndef MICH_ANIM_MOTION_BLEND_H
#define MICH_ANIM_MOTION_BLEND_H

#include "common.h"
#include "types/math.h"

#define ANIM_VIF0_DMA_END_MASK          0x70U
#define ANIM_VIF0_DMA_TAG_CLEAR_MASK    0xFFFFFF8FU
#define ANIM_VIF0_PKT_FLAGS_MASK        0xFFFF00FDU

#define ANIM_VIF0_BOX_TAG_HI            0x4A800000U
#define ANIM_VIF0_BOX_CODE_0            0x10020000U
#define ANIM_VIF0_BOX_CODE_1            0x01C28DECU
#define ANIM_VIF0_BOX_CODE_2            0x81E1233CU
#define ANIM_VIF0_BOX_CODE_3            0x01E007ACU

#define ANIM_VIF0_SPHERE_TAG_LO         0x7000002BU
#define ANIM_VIF0_SPHERE_TAG_HI         0x4A560000U

#define ANIM_GCI_DMA_QWC_BOX            7U
#define ANIM_GCI_VIF_UNPACK_V3_6        0x6C060003U
#define ANIM_GCI_VIF_MSCAL_0            0x17000000U

#define ANIM_CAM_DEFAULT_FOV            0.87266463f
#define ANIM_CAM_DEFAULT_FAR            16777215.0f
#define ANIM_PI_F                       3.14159274f
#define ANIM_TWO_PI_F                   6.28318548f

#define ANIM_POSE_FLAG_ACTIVE           0x0001U
#define ANIM_POSE_FLAG_LOOP             0x0002U
#define ANIM_POSE_FLAG_CLAMP            0x0004U
#define ANIM_POSE_FLAG_DIRTY            0x0008U

#define ANIM_MIXER_STATE_IDLE           0U
#define ANIM_MIXER_STATE_STEP           1U
#define ANIM_MIXER_STATE_PLAY           3U
#define ANIM_MIXER_STATE_DONE           4U
#define ANIM_MIXER_STATE_BLEND_END      5U

typedef struct {
    u32 flags;
    u32 pad_04[7];
    u32 zero_20;
    u32 pad_24[3];
    u32 prog_ptr;
} MichAnimVif0FlushPkt;

typedef struct {
    void *next;
    u32 pad_04[9];
    u32 col_flags;
    u32 pad_2c[17];
    f32 hit_dist;
} MichAnimBlendEntry;

typedef struct {
    u32 pad_00[4];
    MichVec4 center;
    MichVec4 extent;
    void *sibling;
    void *child;
    void *entry_list;
} MichAnimBlendTreeNode;

typedef struct {
    u32 pad_00[12];
    MichMat44 mat;
    MichVec4 extent;
} MichAnimBlendRayBox;

typedef struct {
    void *next;
    u32 pad_04;
    u16 pad_08;
    u16 pad_0a;
    u32 pad_0c;
    u16 dma_qwc;
    u8 dma_flags[6];
    u32 vif_nop_18;
    u32 vif_unpack;
    s64 tag;
    u32 col_flags;
    u16 pad_2c;
    u16 pad_2e;
    MichVec4 center;
    MichMat44 mat;
    u32 vif_exec;
    u32 pad_84;
    u32 pad_88;
    u32 pad_8c;
} MichAnimGciColNode;

typedef struct {
    u32 ready;
    u32 pad_04[5];
    void *track;
} MichAnimBlendClipData;

typedef struct {
    u8 pad_00[0x10];
    u16 frame_count;
    u16 stride;
    void *samples;
} MichAnimBlendTrack;

typedef struct {
    u8 pad_00[0x0A];
    u16 offset;
    u32 flags;
} MichAnimBlendCamTrack;

typedef struct {
    MichVec4 pos;
    MichVec4 rot;
    void *data;
    void *cam;
    s16 frame;
    u16 flags;
} MichAnimPoseSlot;

typedef struct {
    MichAnimPoseSlot slot0;
    MichAnimPoseSlot slot1;
    s16 blend_cur;
    s16 blend_total;
    u16 blend_state;
    u16 pad_66;
    u16 blend_flags;
    u16 pad_6a;
    u16 rate_num;
    u16 rate_den;
    u16 rate_acc;
    u16 pad_72;
} MichAnimPoseMixer;

typedef struct {
    s32 mode;
    u32 pad_04[3];
    MichVec4 fov_params;
    MichVec4 vec_pos;
    MichVec4 vec_rot;
    u8 pad_40[0xD50];
    MichAnimPoseMixer mixer;
    u8 pad_e04[0x0C];
    MichVec4 out_pos;
    MichVec4 out_rot;
} MichAnimCamFollowState;

typedef struct {
    u8 header[0x30];
    MichVec4 vec_30;
    MichVec4 vec_40;
} MichAnimBlendHitPkt;

#endif /* MICH_ANIM_MOTION_BLEND_H */
