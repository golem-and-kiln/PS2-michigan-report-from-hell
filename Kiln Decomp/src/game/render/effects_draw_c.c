/* Model command queue, load dispatcher, and VFX slot control helpers. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#include "sdk/ee_sdk.h"
#pragma clang diagnostic pop
#include "game_protos.h"
#include "render/effects_draw_c.h"

static void *edc_unpack_ptr(s32 addr_val) {
    void *ptr = NULL;

    if (addr_val != 0) {
        u32 raw = (u32)addr_val;

        memcpy(&ptr, &raw, sizeof(ptr));
    }
    return ptr;
}

static s32 edc_enqueue_cmd(s32 ptr_val, s32 arg_val, s32 cmd_id, s32 state_val, s32 extra_val) {
    s32 node_addr = Render_ProcessStep_134();
    EdcModelCmdNode *cmd = edc_unpack_ptr(node_addr);

    if (cmd != NULL) {
        cmd->model_target_00 = ptr_val;
        cmd->arg_04 = arg_val;
        cmd->cmd_0c = cmd_id;
        cmd->state_10 = state_val;
        cmd->val_14 = extra_val;
    }
    return node_addr;
}

s32 Render_ProcessStep_124(s32 val_a, s32 val_b, s32 val_c) {
    const EdcVec3 *pos = edc_unpack_ptr(val_c);

    (void)val_a;
    (void)val_b;
    Core_GetOrSetField_010();
    Core_GetOrSetField_010();
    Core_GetOrSetField_010();
    Core_GetOrSetField_010();
    Core_GetOrSetField_010();
    Core_UpdateHelper_013(edc_unpack_ptr(val_a + 0x670), pos->x, pos->y, pos->z);
    return Core_GetOrSetField_010();
}

s32 Render_UpdateHelper_042(s32 val_a, s32 val_b) {
    (void)val_a;
    (void)val_b;
    Core_GetOrSetField_010();
    Core_GetOrSetField_010();
    return Core_GetOrSetField_010();
}

s32 Render_ProcessStep_125(s32 val_a, void *obj_b) {
    EdcVec3 *pos = obj_b;

    pos->x += EDC_VFX_DX;
    pos->z -= EDC_VFX_DZ;
    Core_UpdateHelper_013(edc_unpack_ptr(val_a + 0x9D0), pos->x, pos->y, pos->z);
    Core_GetOrSetField_010();
    Core_UpdateHelper_013(edc_unpack_ptr(val_a + 0xA90), pos->x, pos->y, pos->z);
    return Core_GetOrSetField_010();
}

s32 Render_ProcessStep_126(s32 val_a, s32 val_b) {
    (void)val_a;
    (void)val_b;
    Core_GetOrSetField_010();
    Core_GetOrSetField_010();
    Core_GetOrSetField_010();
    Core_GetOrSetField_010();
    Core_GetOrSetField_010();
    Core_GetOrSetField_010();
    Core_GetOrSetField_010();
    return Core_GetOrSetField_010();
}

s32 Render_UpdateHelper_043(s32 val_a, s32 val_b) {
    (void)val_a;
    (void)val_b;
    Core_GetOrSetField_010();
    return Core_GetOrSetField_010();
}

void Render_UpdateHelper_044(s32 val_a, s32 val_b) {
    (void)val_a;
    (void)val_b;
    Core_GetOrSetField_010();
    Core_GetOrSetField_010();
    Core_GetOrSetField_010();
}

s32 Render_GetOrSetField_044(s32 val_a) {
    (void)val_a;
    return Core_GetOrSetField_010();
}

s32 Render_ProcessStep_127(s32 val_a, s32 val_b) {
    (void)val_a;
    (void)val_b;
    Core_GetOrSetField_010();
    Core_GetOrSetField_010();
    Core_GetOrSetField_010();
    return Core_GetOrSetField_010();
}

void Render_ProcessStep_128(s32 val_a, s32 val_b) {
    (void)val_a;
    (void)val_b;
    Core_GetOrSetField_010();
    Core_GetOrSetField_010();
    Core_GetOrSetField_010();
    Core_GetOrSetField_010();
    Core_GetOrSetField_010();
    Core_GetOrSetField_010();
}

void Render_ProcessStep_129(s32 val_a) {
    s32 i;
    s32 cur = val_a;

    for (i = 0; i < EDC_SLOT_ARRAY_COUNT; i++) {
        void *slot = edc_unpack_ptr(cur + EDC_SLOT_BASE_OFF);

        if (Render_GetOrSetField_046(slot) != 0) {
            Render_GetOrSetField_045(slot);
        }
        cur += EDC_SLOT_STRIDE;
    }
}

s32 Render_GetOrSetField_045(void *obj_a) {
    EdcSlotEntry *slot = obj_a;

    slot->state_54 = 10;
    return 10;
}

s32 Render_GetOrSetField_046(void *obj_a) {
    const EdcSlotEntry *slot = obj_a;

    return slot->state_54;
}

void Render_ProcessStep_130(s32 val_a) {
    s32 i;
    s32 cur = val_a + (EDC_SLOT_START_IDX_130 * EDC_SLOT_STRIDE);

    for (i = EDC_SLOT_START_IDX_130; i < EDC_SLOT_ARRAY_COUNT; i++) {
        void *slot = edc_unpack_ptr(cur + EDC_SLOT_BASE_OFF);

        if (Render_GetOrSetField_046(slot) != 0) {
            Render_GetOrSetField_045(slot);
        }
        cur += EDC_SLOT_STRIDE;
    }
}

s32 Render_ProcessStep_131(s32 val_a) {
    s32 i;
    s32 cur = val_a;

    for (i = 0; i < EDC_SLOT_ARRAY_COUNT; i++) {
        void *slot = edc_unpack_ptr(cur + EDC_SLOT_BASE_OFF);

        if (Render_GetOrSetField_046(slot) != 0) {
            Core_UpdateHelper_010(slot);
        }
        cur += EDC_SLOT_STRIDE;
    }
    return 0;
}

s32 Render_UpdateHelper_045(s32 val_a) {
    if (g_RenderGpState_018 == 0) {
        g_RenderGpState_019 = val_a;
        g_RenderGpState_018 = 1;
        g_RenderBuffer_004 = 0;
        g_ModelLoadErrorCode = EDC_ERR_NONE;
    }
    return 0;
}

s32 Render_ProcessStep_132(void) {
    if (g_AudioGpState_006 == 0U) {
        if (g_ModelActiveNode == 0) {
            g_AudioGpState_006 = 1U;
        } else {
            Render_ProcessStep_133();
        }
    }
    return 0;
}

s32 Render_ProcessStep_133(void) {
    const EdcModelCmdNode *node = edc_unpack_ptr(g_ModelActiveNode);

    if (node == NULL) {
        return 0;
    }
    if ((u32)node->cmd_0c >= EDC_LOAD_CMD_COUNT) {
        return 0;
    }

    if (node->state_10 >= 0) {
        switch (node->cmd_0c) {
        case 0:
            Render_LoadGmfModel_001(node->model_target_00);
            break;
        case 1:
            Render_LoadGmfModel_002(node->model_target_00, node->arg_04);
            break;
        case 2:
            Render_LoadGmfModel_003();
            break;
        case 3:
            Render_LoadGmfModel_004();
            break;
        case 4:
            Render_LoadGmfModel_005(node->model_target_00, node->arg_04);
            break;
        case 6:
            Render_ProcessStep_138(node->model_target_00);
            break;
        case 7:
            Render_ProcessStep_139(node->model_target_00);
            break;
        case 8:
            Render_LoadGmfModel_006(node->model_target_00);
            break;
        case 10:
            Render_UpdateHelper_059();
            break;
        case 12:
            Render_ProcessStep_140(node->model_target_00);
            break;
        case 13:
            Render_ProcessStep_141(node->model_target_00);
            break;
        case 14:
            Render_ProcessStep_148();
            break;
        case 15:
            Render_LoadGmfModel_007(node->model_target_00);
            break;
        case 16:
            Render_ProcessStep_142(node->model_target_00);
            break;
        case 17:
            Render_ProcessStep_143(node->model_target_00);
            break;
        case 19:
            Render_ProcessStep_144(node->model_target_00);
            break;
        case 20:
            Render_ProcessStep_145(node->model_target_00);
            break;
        case 21:
            Render_ProcessStep_146();
            break;
        case 22:
            Render_ProcessStep_147(node->model_target_00);
            break;
        default:
            break;
        }
    } else {
        switch (node->cmd_0c) {
        case 0:
            Render_ProcessStep_149(node->model_target_00);
            break;
        case 1:
            Render_ProcessStep_150(node->model_target_00, node->arg_04);
            break;
        case 2:
            Render_ProcessStep_151(node->model_target_00);
            break;
        case 3:
            Render_ProcessStep_152(node->model_target_00);
            break;
        case 4:
            Render_ProcessStep_153(node->model_target_00, node->arg_04);
            break;
        case 6:
            Render_ProcessStep_154(node->model_target_00);
            break;
        case 7:
            Render_ProcessStep_155(node->model_target_00);
            break;
        case 8:
            Render_ProcessStep_156(node->model_target_00);
            break;
        case 12:
            Render_ProcessStep_158(node->model_target_00);
            break;
        case 13:
            Render_ProcessStep_159(node->model_target_00);
            break;
        case 14:
            Render_UpdateHelper_060();
            break;
        case 15:
            Render_ProcessStep_157(node->model_target_00);
            break;
        case 16:
            Render_ProcessStep_160(node->model_target_00);
            break;
        case 17:
            Render_ProcessStep_161(node->model_target_00);
            break;
        case 19:
            Render_ProcessStep_162(node->model_target_00);
            break;
        case 20:
            Render_ProcessStep_163(node->model_target_00);
            break;
        case 21:
            Render_ProcessStep_164(node->model_target_00);
            break;
        case 22:
            Render_ProcessStep_165(node->model_target_00, node->arg_04);
            break;
        default:
            break;
        }
    }
    return 0;
}

s32 Render_ProcessStep_134(void) {
    EdcModelCmdNode *prev = edc_unpack_ptr(g_RenderBuffer_004);
    s32 new_addr = Boot_ProcessStep_008(EDC_CMD_NODE_SIZE);
    EdcModelCmdNode *node = edc_unpack_ptr(new_addr);

    g_RenderBuffer_004 = new_addr;
    node->model_target_00 = 0;
    node->arg_04 = 0;
    node->next_08 = NULL;
    node->cmd_0c = -1;
    node->state_10 = -1;
    node->val_14 = 0;
    if (prev != NULL) {
        prev->next_08 = node;
    } else {
        g_ModelActiveNode = new_addr;
    }
    return g_RenderBuffer_004;
}

void Render_UpdateHelper_046(s32 val_a, s32 val_b, s32 val_c) {
    edc_enqueue_cmd(val_a, 0, 0, val_c, val_b);
}

void Render_UpdateHelper_047(s32 val_a, s32 val_b, s32 val_c, s32 val_d) {
    edc_enqueue_cmd(val_a, val_b, 1, val_d, val_c);
}

void Render_UpdateHelper_048(s32 val_a, s32 val_b, s32 val_c, s32 val_d) {
    edc_enqueue_cmd(val_a, val_b, 4, val_d, val_c);
}

void Render_UpdateHelper_049(s32 val_a, s32 val_b, s32 val_c) {
    edc_enqueue_cmd(val_a, 0, 6, val_c, val_b);
}

void Render_UpdateHelper_050(s32 val_a, s32 val_b, s32 val_c) {
    edc_enqueue_cmd(val_a, 0, 8, val_c, val_b);
}

s32 Render_UpdateHelper_051(s32 val_a) {
    return edc_enqueue_cmd(0, 0, 10, val_a, 0);
}

void Render_UpdateHelper_052(s32 val_a, s32 val_b, s32 val_c) {
    edc_enqueue_cmd(val_a, 0, 12, val_c, val_b);
}

void Render_ProcessStep_135(s32 val_a, s32 val_b, s32 val_c, s32 val_d) {
    (void)val_d;
    edc_enqueue_cmd(val_a, 0, 16, val_c, val_b);
}

s32 Render_ProcessStep_136(s32 val_a) {
    return edc_enqueue_cmd(0, 0, 14, val_a, 0);
}

s32 Render_UpdateHelper_053(s32 val_a, s32 val_b) {
    return edc_enqueue_cmd(val_a, val_b, 1, -1, 0);
}

void Render_UpdateHelper_054(s32 val_a, s32 val_b) {
    edc_enqueue_cmd(val_a, val_b, 4, -1, 0);
}

void Render_UpdateHelper_055(s32 val_a) {
    edc_enqueue_cmd(val_a, 0, 6, -1, 0);
}

void Render_UpdateHelper_056(s32 val_a) {
    edc_enqueue_cmd(val_a, 0, 8, -1, 0);
}

void Render_UpdateHelper_057(s32 val_a) {
    edc_enqueue_cmd(val_a, 0, 12, -1, 0);
}

void Render_ProcessStep_137(s32 val_a, s32 val_b) {
    (void)val_b;
    edc_enqueue_cmd(val_a, 0, 16, -1, 0);
}

s32 Render_UpdateHelper_058(s32 val_a) {
    return edc_enqueue_cmd(0, 0, 14, -(val_a + 1), 0);
}

s32 Render_LoadGmfModel_001(s32 val_a) {
    void *obj = edc_unpack_ptr(val_a);

    if (g_ModelLoadErrorCode == EDC_ERR_GMF_PENDING) {
        if (Anim_GetOrSetField_013(obj) == 1) {
            Render_UpdateHelper_013(obj, 0, 0x80);
            Render_ProcessStep_079(obj, 1);
            Render_UpdateHelper_014(obj);
            ModelHandle_SetActiveBit(obj, 0U);
            Render_UpdateHelper_061();
        }
        return 1;
    }
    if (g_ModelLoadErrorCode == EDC_ERR_NONE) {
        const EdcModelCmdNode *node = edc_unpack_ptr(g_ModelActiveNode);

        if ((Render_UpdateHelper_010(obj, node->val_14, node->state_10, 0, 0, 0) & 0xFF) == 0) {
            printf("GMF MODEL LOAD ERROR");
        }
        g_ModelLoadErrorCode = EDC_ERR_GMF_PENDING;
        return 1;
    }
    return 0;
}
