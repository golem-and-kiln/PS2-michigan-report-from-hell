#ifndef RENDER_EFFECTS_DRAW_C_H
#define RENDER_EFFECTS_DRAW_C_H

#include "common.h"
#include "types/all_types.h"

#define EDC_SLOT_ARRAY_COUNT        50
#define EDC_SLOT_START_IDX_130      30
#define EDC_SLOT_BASE_OFF           0x10
#define EDC_SLOT_STRIDE             0x60

#define EDC_LOAD_CMD_COUNT          23
#define EDC_CMD_NODE_SIZE           0x18

#define EDC_ERR_NONE                0U
#define EDC_ERR_GMF_PENDING         1U

#define EDC_VFX_DX                  30.0f
#define EDC_VFX_DZ                  5.0f

typedef struct EdcVec3 {
    f32 x;
    f32 y;
    f32 z;
} EdcVec3;

typedef struct EdcSlotEntry {
    u8 reserved_00[0x54];
    s32 state_54;
} EdcSlotEntry;

typedef struct EdcModelCmdNode {
    s32 model_target_00;
    s32 arg_04;
    struct EdcModelCmdNode *next_08;
    s32 cmd_0c;
    s32 state_10;
    s32 val_14;
} EdcModelCmdNode;

#endif /* RENDER_EFFECTS_DRAW_C_H */
