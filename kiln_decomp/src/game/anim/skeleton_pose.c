/* Skeletal asset archive relocation, scene tree bounding boxes, and VIF0 collision queries. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif
#include "game_protos.h"
#include "anim/skeleton_pose.h"

static u32 s_anim_vif0_ray_prog[] = {
    0x01E10001U, 0x01E007AAU, 0x01E20007U, 0x000002FFU,
    0x01E30003U, 0x002005EAU, 0x01ED0004U, 0x01E007ECU
};

static u32 s_anim_vif0_sphere_prog[] = {
    0x09040000U, 0x01E007ECU, 0x01E10001U, 0x01E007AAU,
    0x01E20002U, 0x002005EAU, 0x10020000U, 0x01C10E6AU
};

static void *anim_decode_ptr(s32 handle) {
    uintptr_t raw = (uintptr_t)(u32)handle;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static s32 anim_encode_ptr(void *obj) {
    uintptr_t raw = 0;

    memcpy(&raw, &obj, sizeof(raw));
    return (s32)(u32)raw;
}

static void anim_set_dma_tag_id(MichAnimDmaTag *tag, u32 qwc, u32 id) {
    tag->qwc = (u16)qwc;
    tag->flags_id = (u16)((tag->flags_id & ~0x7000U) | ((id & 0x07U) << 12));
}

static void anim_relocate_table(u32 base_addr, u32 *table_ptr_slot, u16 count) {
    u32 *entries;
    u16 i;

    if (*table_ptr_slot != 0U) {
        *table_ptr_slot += base_addr;
    }
    entries = anim_decode_ptr((s32)*table_ptr_slot);
    for (i = 0U; i < count; i++) {
        entries[i] += base_addr;
    }
}

void Anim_GetOrSetField_001(void *obj_a) {
    MichAnimSimpleFlagObj *self = obj_a;

    self->active_a8 = 0;
}

void Anim_GetOrSetField_002(void *obj_a) {
    MichAnimSimpleFlagObj *self = obj_a;

    self->active_a8 = 1;
}

void Anim_GetOrSetField_003(void) {
    s8 *menu_buf = &g_MenuState_001;
    u8 *audio_work = anim_decode_ptr(anim_encode_ptr(&g_MenuBuffer_011));
    u8 *aux_buf = anim_decode_ptr(anim_encode_ptr(g_AudioBuffer_021));
    s32 i;

    /* Reset audio/menu global slots and render mode flags (matches binary 0x1CEEA0). */
    g_AudioBuffer_020 = 0U;
    g_AudioBuffer_019 = 1U;
    g_MenuBuffer_011 = 1U;
    g_MenuState_015 = -2;
    g_RenderModeFlags = 0U;
    for (i = 0; i < 2; i++) {
        s32 base = i * 6;
        menu_buf[base + 0] = 0;
        menu_buf[base + 1] = 0;
        menu_buf[base + 2] = 0;
        menu_buf[base + 3] = 0;
        menu_buf[base + 4] = 0;
        menu_buf[base + 5] = 0;
    }
    audio_work[3 + 12] = 0U;
    for (i = 0; i < 4; i++) {
        s32 base = i * 5;
        audio_work[0x10 + base + 0] = 0U;
        audio_work[0x10 + base + 1] = 0U;
        audio_work[0x10 + base + 2] = 0U;
        audio_work[0x10 + base + 3] = 0U;
        audio_work[0x10 + base + 4] = 0U;
    }
    for (i = 0; i < 4; i++) {
        s32 base = i * 8;
        s32 j;
        for (j = 0; j < 8; j++) {
            audio_work[0x24 + base + j] = 0U;
        }
    }
    aux_buf[0x1A] = 0U;
    aux_buf[0x1B] = 0U;
}

s32 Anim_GetOrSetField_004(void *obj_a) {
    MichAnimAssetList *self = obj_a;

    self->state_00 = 2;
    self->head_04 = 0;
    self->tail_08 = 0;
    return 1;
}

void Anim_ProcessStep_001(void *obj_a) {
    MichAnimAssetList *self = obj_a;
    MichAnimAssetNode *node;

    if (self->state_00 == 2) {
        node = anim_decode_ptr(self->head_04);
        while (node != NULL) {
            MichAnimAssetNode *next = anim_decode_ptr(node->next_20);
            Anim_ProcessStep_002(self, node);
            node = next;
        }
    } else if (self->state_00 == 3) {
        node = anim_decode_ptr(self->head_04);
        while (node != NULL) {
            Anim_ProcessStep_003(node);
            node = anim_decode_ptr(node->next_20);
        }
        return;
    } else if (self->state_00 != 0) {
        return;
    }

    node = anim_decode_ptr(self->head_04);
    while (node != NULL) {
        Anim_ProcessStep_003(node);
        node = anim_decode_ptr(node->next_20);
    }

    node = anim_decode_ptr(self->head_04);
    while (node != NULL) {
        if (Anim_GetOrSetField_005(node) != 0) {
            break;
        }
        node = anim_decode_ptr(node->next_20);
    }
    if (node == NULL) {
        self->state_00 = 0;
    }
}

s32 Anim_GetOrSetField_005(void *obj_a) {
    MichAnimAssetNode *self = obj_a;

    return self->state_00;
}

s32 Anim_ProcessStep_002(void *obj_a, void *obj_b) {
    MichAnimAssetList *list = obj_a;
    MichAnimAssetNode *node = obj_b;
    MichAnimAssetNode *prev = anim_decode_ptr(node->prev_1c);
    MichAnimAssetNode *next = anim_decode_ptr(node->next_20);

    if (prev != NULL) {
        prev->next_20 = node->next_20;
    } else if (anim_decode_ptr(list->head_04) == node) {
        list->head_04 = node->next_20;
    }

    if (next != NULL) {
        next->prev_1c = node->prev_1c;
    } else if (anim_decode_ptr(list->tail_08) == node) {
        list->tail_08 = node->prev_1c;
    }
    return 1;
}

s32 Anim_ProcessStep_003(void *obj_a) {
    MichAnimAssetNode *self = obj_a;

    switch (self->state_00) {
        case -3:
        case -2:
        case -1:
        case 0:
            return 1;

        case 1:
            if ((self->flags_08 & 2U) != 0U) {
                self->state_00 = 3;
                self->flags_08 &= ~2U;
            }
            return 1;

        case 2: {
            s32 status = Anim_ProcessStep_004(self);
            if (status != 0) {
                self->state_00 = (status == 1) ? 1 : status;
            }
            return 0;
        }

        case 3:
            if ((self->flags_08 & 1U) == 0U) {
                self->state_00 = 0;
                return 1;
            }
            break;

        case 4:
            if (self->load_substate_04 == 0) {
                if (self->res_id_0c == 0) {
                    self->state_00 = -1;
                    return 0;
                }
                self->data_18 = 0;
                self->req_id_14 = Core_ProcessStep_063(
                    anim_decode_ptr(self->res_id_0c), self->file_idx_10, &self->data_18, 0);
                if (self->req_id_14 >= 0) {
                    self->load_substate_04 = 1;
                }
                return 0;
            }
            if (self->load_substate_04 == 1) {
                if (Core_UpdateHelper_016(self->req_id_14) != 0) {
                    self->state_00 = 2;
                    self->load_substate_04 = 2;
                }
                return 0;
            }
            return 1;

        default:
            break;
    }

    Boot_ProcessStep_009(self->data_18);
    self->flags_08 &= ~1U;
    self->data_18 = 0;
    self->res_id_0c = 0;
    self->file_idx_10 = -1;
    self->req_id_14 = -1;
    self->state_00 = 0;
    return 1;
}

s32 Anim_ProcessStep_004(void *obj_a) {
    MichAnimAssetNode *self = obj_a;
    u32 base_addr = (u32)self->data_18;
    MichAnimFigHeader *hdr = anim_decode_ptr(self->data_18);

    if (hdr->magic_00 != ANIM_MAGIC_GAIF) {
        return -2;
    }
    if (hdr->flags_04 != 0U) {
        return -3;
    }

    anim_relocate_table(base_addr, &hdr->table_14, hdr->count_0c);
    anim_relocate_table(base_addr, &hdr->table_18, hdr->count_0e);
    anim_relocate_table(base_addr, &hdr->table_1c, hdr->count_10);
    return 1;
}

s32 Anim_GetOrSetField_006(void *obj_a) {
    MichAnimMotionList *self = obj_a;

    self->state_00 = 2;
    self->head_08 = 0;
    self->tail_0c = 0;
    return 1;
}

void Anim_ProcessStep_005(void *obj_a) {
    MichAnimMotionList *self = obj_a;
    MichAnimAssetNode *node;

    if (self->state_00 == 2) {
        node = anim_decode_ptr(self->head_08);
        while (node != NULL) {
            MichAnimAssetNode *next = anim_decode_ptr(node->next_20);
            Anim_ProcessStep_006(self, node);
            node = next;
        }
    } else if (self->state_00 == 3) {
        node = anim_decode_ptr(self->head_08);
        while (node != NULL) {
            Anim_ProcessStep_009(node);
            node = anim_decode_ptr(node->next_20);
        }
        return;
    } else if (self->state_00 != 0) {
        return;
    }

    node = anim_decode_ptr(self->head_08);
    while (node != NULL) {
        Anim_ProcessStep_009(node);
        node = anim_decode_ptr(node->next_20);
    }

    node = anim_decode_ptr(self->head_08);
    while (node != NULL) {
        if (Anim_GetOrSetField_007(node) != 0) {
            break;
        }
        node = anim_decode_ptr(node->next_20);
    }
    if (node == NULL) {
        self->state_00 = 0;
    }
}

s32 Anim_GetOrSetField_007(void *obj_a) {
    MichAnimAssetNode *self = obj_a;

    return self->state_00;
}

s32 Anim_UpdateHelper_001(void *obj_a, void *obj_b) {
    MichAnimMotionList *list = obj_a;
    MichAnimAssetNode *node = obj_b;

    if (list->head_08 != 0) {
        MichAnimAssetNode *tail = anim_decode_ptr(list->tail_0c);
        node->prev_1c = list->tail_0c;
        tail->next_20 = anim_encode_ptr(node);
        node->next_20 = 0;
        list->tail_0c = anim_encode_ptr(node);
    } else {
        list->head_08 = anim_encode_ptr(node);
        list->tail_0c = anim_encode_ptr(node);
        node->prev_1c = 0;
        node->next_20 = 0;
    }
    return 1;
}

s32 Anim_ProcessStep_006(void *obj_a, void *obj_b) {
    MichAnimMotionList *list = obj_a;
    MichAnimAssetNode *node = obj_b;
    MichAnimAssetNode *prev = anim_decode_ptr(node->prev_1c);
    MichAnimAssetNode *next = anim_decode_ptr(node->next_20);

    if (prev != NULL) {
        prev->next_20 = node->next_20;
    } else if (anim_decode_ptr(list->head_08) == node) {
        list->head_08 = node->next_20;
    }

    if (next != NULL) {
        next->prev_1c = node->prev_1c;
    } else if (anim_decode_ptr(list->tail_0c) == node) {
        list->tail_0c = node->prev_1c;
    }
    return 1;
}

s32 Anim_UpdateHelper_002(void *obj_a) {
    MichAnimAssetNode *self = obj_a;

    self->state_00 = 0;
    self->load_substate_04 = 0;
    self->data_18 = 0;
    self->prev_1c = 0;
    self->next_20 = 0;
    self->res_id_0c = 0;
    self->file_idx_10 = -1;
    self->req_id_14 = -1;
    self->flags_08 = 0U;
    return 1;
}

s32 Anim_ProcessStep_007(void *obj_a, s32 val_b) {
    MichAnimAssetNode *self = obj_a;
    s32 status;

    if (self->state_00 != 0) {
        return 0;
    }

    self->flags_08 &= ~1U;
    self->res_id_0c = 0;
    self->file_idx_10 = -1;
    self->req_id_14 = -1;
    self->data_18 = val_b;
    self->state_00 = 2;
    self->load_substate_04 = 2;

    status = Anim_ProcessStep_010(self);
    if (status == 0) {
        return 0;
    }
    if (status == 1) {
        self->state_00 = 1;
        return 1;
    }
    self->state_00 = status;
    return 0;
}

s32 Anim_UpdateHelper_003(void *obj_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e, s32 val_f) {
    MichAnimAssetNode *self = obj_a;

    (void)val_d;
    (void)val_e;
    (void)val_f;

    if (self->state_00 != 0) {
        return 0;
    }

    self->flags_08 |= 1U;
    self->res_id_0c = val_b;
    self->file_idx_10 = val_c;
    self->req_id_14 = -1;
    self->data_18 = 0;
    self->state_00 = 4;
    self->load_substate_04 = 0;
    return 1;
}

s32 Anim_ProcessStep_008(void *obj_a, s32 val_b) {
    MichAnimAssetNode *self = obj_a;

    (void)val_b;

    switch (self->state_00) {
        case -3:
        case -2:
        case -1:
        case 1:
            self->flags_08 |= 2U;
            return 1;
        case 0:
            return 1;
        default:
            return 0;
    }
}

s32 Anim_ProcessStep_009(void *obj_a) {
    MichAnimAssetNode *self = obj_a;

    switch (self->state_00) {
        case -3:
        case -2:
        case -1:
        case 0:
            return 1;

        case 1:
            if ((self->flags_08 & 2U) != 0U) {
                self->state_00 = 3;
                self->flags_08 &= ~2U;
            }
            return 1;

        case 2: {
            s32 status = Anim_ProcessStep_010(self);
            if (status != 0) {
                self->state_00 = (status == 1) ? 1 : status;
            }
            return 0;
        }

        case 3:
            if ((self->flags_08 & 1U) == 0U) {
                self->state_00 = 0;
                return 1;
            }
            break;

        case 4:
            if (self->load_substate_04 == 0) {
                if (self->res_id_0c == 0) {
                    self->state_00 = -1;
                    return 0;
                }
                self->data_18 = 0;
                self->req_id_14 = Core_ProcessStep_063(
                    anim_decode_ptr(self->res_id_0c), self->file_idx_10, &self->data_18, 0);
                if (self->req_id_14 >= 0) {
                    self->load_substate_04 = 1;
                }
                return 0;
            }
            if (self->load_substate_04 == 1) {
                if (Core_UpdateHelper_016(self->req_id_14) != 0) {
                    self->state_00 = 2;
                    self->load_substate_04 = 2;
                }
                return 0;
            }
            return 1;

        default:
            break;
    }

    Boot_ProcessStep_009(self->data_18);
    self->flags_08 &= ~1U;
    self->data_18 = 0;
    self->res_id_0c = 0;
    self->file_idx_10 = -1;
    self->req_id_14 = -1;
    self->state_00 = 0;
    return 1;
}

s32 Anim_ProcessStep_010(void *obj_a) {
    MichAnimAssetNode *self = obj_a;
    u32 base_addr = (u32)self->data_18;
    u8 *base_bytes = anim_decode_ptr(self->data_18);
    MichAnimGciaHeader *hdr = anim_decode_ptr(self->data_18);
    MichAnimGciTreeNode *nodes;
    void *raw_entries = base_bytes + 0x20;
    MichAnimGciaEntry *entries = raw_entries;
    u16 i;

    if (hdr->magic_00 != ANIM_MAGIC_GCIF) {
        return -2;
    }

    if (hdr->flags_04 == 0U) {
        for (i = 0U; i < hdr->count_0c; i++) {
            entries[i].next_00 = 0U;
            entries[i].flags_04 = 0U;
            entries[i].tag_20 = (s64)(s32)anim_encode_ptr(&entries[i]);
            /* High 32 bits at +0x24 also set to node address in binary. */
            {
                void *entry_raw = &entries[i];
                u32 *words = entry_raw;
                words[9] = (u32)anim_encode_ptr(&entries[i]);
            }
        }
    } else if (hdr->flags_04 == 1U) {
        if (hdr->nodes_10 != 0U) {
            hdr->nodes_10 += base_addr;
        }
        nodes = anim_decode_ptr((s32)hdr->nodes_10);
        for (i = 0U; i < hdr->count_0c; i++) {
            Anim_GetOrSetField_008(&nodes[entries[i].parent_idx_08], &entries[i]);
        }
        if (hdr->count_0e >= 2U) {
            for (i = 1U; i < hdr->count_0e; i++) {
                Anim_GetOrSetField_009(&nodes[nodes[i].parent_idx_3e], &nodes[i]);
            }
        }
    } else {
        return -3;
    }

    nodes = anim_decode_ptr((s32)hdr->nodes_10);
    for (i = 0U; i < hdr->count_0e; i++) {
        Anim_Vu0Transform_001(&nodes[i]);
    }
    return 1;
}

s32 Anim_ProcessStep_011(void *obj_a, s32 val_b) {
    MichAnimAssetNode *self = obj_a;
    u8 *base_bytes;
    MichAnimGciaHeader *hdr;
    void *raw_entries;
    MichAnimGciaEntry *entries;
    u16 i;

    if (self->state_00 != 1) {
        return 0;
    }

    base_bytes = anim_decode_ptr(self->data_18);
    hdr = anim_decode_ptr(self->data_18);
    raw_entries = base_bytes + 0x20;
    entries = raw_entries;

    for (i = 0U; i < hdr->count_0c; i++) {
        if (entries[i].tag_20 == (s64)val_b) {
            return anim_encode_ptr(&entries[i]);
        }
    }
    return 0;
}

s32 Anim_ProcessStep_012(void *obj_a) {
    MichAnimAssetNode *self = obj_a;
    MichAnimGciaHeader *hdr;

    if (self->state_00 != 1) {
        return -1;
    }
    hdr = anim_decode_ptr(self->data_18);
    if (hdr->count_0e == 0U) {
        return -1;
    }

    /* TODO: game_protos.h declares Anim_ProcessStep_012(void *obj_a); binary passes val_b..val_d in $a1..$a3. */
    if (hdr->flags_04 == 0U) {
        Anim_ProcessStep_021((s32)hdr->nodes_10, 0, 0, 0);
    } else {
        Anim_ProcessStep_020((s32)hdr->nodes_10, 0, 0, 0);
    }
    return 0;
}

s32 Anim_ProcessStep_013(void *obj_a) {
    MichAnimAssetNode *self = obj_a;
    MichAnimGciaHeader *hdr;

    if (self->state_00 != 1) {
        return -1;
    }
    hdr = anim_decode_ptr(self->data_18);
    if (hdr->count_0e == 0U) {
        return -1;
    }

    /* TODO: game_protos.h declares Anim_ProcessStep_013(void *obj_a); binary passes val_b..val_d in $a1..$a3. */
    if (hdr->flags_04 == 0U) {
        Anim_ProcessStep_025((s32)hdr->nodes_10, 0, 0, 0);
        return 0;
    }
    return Anim_ProcessStep_024((s32)hdr->nodes_10, 0, 0, 0);
}

void Anim_ProcessStep_014(void *obj_a) {
    MichAnimVif0RayPacket *pkt = obj_a;

    pkt->prog_tag_00.qwc = g_AnimConst_001;
    pkt->prog_tag_00.flags_id = 0U;
    anim_set_dma_tag_id(&pkt->prog_tag_00, g_AnimConst_001, ANIM_DMA_ID_REF);
    pkt->prog_tag_00.next_addr = (u32)anim_encode_ptr(s_anim_vif0_ray_prog);
    pkt->prog_tag_00.vif0 = 0x10000000U;
    pkt->prog_tag_00.vif1 = (u32)g_AnimConst_002;

    pkt->data_tag_10.qwc = 2U;
    pkt->data_tag_10.flags_id = 0U;
    anim_set_dma_tag_id(&pkt->data_tag_10, 2U, ANIM_DMA_ID_END);
    pkt->data_tag_10.next_addr = 0U;
    pkt->data_tag_10.vif0 = 0U;
    pkt->data_tag_10.vif1 = ANIM_VIF_UNPACK_RAY;

    pkt->count_20 = 0U;
    pkt->pad_24 = 0U;
    pkt->pad_28 = 0U;
    pkt->pad_2c = 0U;
    pkt->head_40 = 0U;
    pkt->tail_44 = 0U;
    pkt->count_48 = 0U;
}

s32 Anim_UpdateHelper_004(void *obj_a, s32 val_b, s32 val_c) {
    MichAnimVif0RayPacket *pkt = obj_a;

    (void)val_b;
    (void)val_c;

    pkt->data_tag_10.flags_id = (u16)((pkt->data_tag_10.flags_id & ~0x7000U) | (ANIM_DMA_ID_END << 12));
    pkt->head_40 = 0U;
    pkt->tail_44 = 0U;
    pkt->count_48 = 0U;
    return 0;
}

s32 Anim_UpdateHelper_005(void *obj_a, void *obj_b, s32 val_c, s32 val_d, s32 val_e, s32 val_f, s32 val_g) {
    MichAnimVif0RayPacket *pkt = obj_a;
    MichAnimGciCollisionNode *node = obj_b;
    void *node_dma_raw = node->payload_10;
    MichAnimDmaTag *node_dma = node_dma_raw;

    (void)val_c;
    (void)val_d;
    (void)val_e;
    (void)val_f;
    (void)val_g;

    pkt->data_tag_10.flags_id = (u16)((pkt->data_tag_10.flags_id & ~0x7000U) | (ANIM_DMA_ID_CNT << 12));
    pkt->data_tag_10.next_addr = (u32)anim_encode_ptr(node->payload_10);

    node_dma->flags_id = (u16)((node_dma->flags_id & ~0x7000U) | (ANIM_DMA_ID_CNT << 12));
    node->vif_unpack_1c = ANIM_VIF_UNPACK_MAT4 | 2U;
    node->vif_exec_80 = ANIM_VIF_MSCAL_0;
    pkt->head_40 = (u32)anim_encode_ptr(node);
    return 0;
}

void Anim_ProcessStep_015(void *obj_a, void *obj_b, s32 val_c, s32 val_d) {
    MichAnimVif0RayPacket *pkt = obj_a;
    MichAnimGciCollisionNode *node = obj_b;
    void *node_dma_raw = node->payload_10;
    MichAnimDmaTag *node_dma = node_dma_raw;
    MichAnimGciCollisionNode *tail = anim_decode_ptr((s32)pkt->tail_44);

    (void)val_c;
    (void)val_d;

    if (tail != NULL) {
        node_dma->flags_id = (u16)((node_dma->flags_id & ~0x7000U) | (ANIM_DMA_ID_CNT << 12));
        node->next_dma_14 = (u32)anim_encode_ptr(tail->payload_10);
    } else {
        node_dma->flags_id = (u16)((node_dma->flags_id & ~0x7000U) | (ANIM_DMA_ID_END << 12));
        node->next_dma_14 = 0U;
    }

    node->vif_unpack_1c = ANIM_VIF_UNPACK_MAT4 | ((pkt->count_48 + 8U) & 0xFFFFU);
    node->vif_exec_80 = ANIM_VIF_MSCNT;
    pkt->tail_44 = (u32)anim_encode_ptr(node);
    pkt->count_48 = (pkt->count_48 == 0U) ? 6U : 0U;
}

s32 Anim_ProcessStep_016(void *obj_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e, s32 val_f) {
    MichAnimVif0RayPacket *pkt = obj_a;
    MichAnimRayHit *hit_out = anim_decode_ptr(val_b);
    MichAnimGciCollisionNode *head;
    MichAnimGciCollisionNode *tail;
    MichAnimDmaReq dma_req;
    s32 dma_id;
    MichVec4 vu_hit_pos;
    MichVec4 vu_hit_norm;
    s32 vu_hit_flag;
    s32 vu_elem_idx;

    (void)val_c;
    (void)val_d;
    (void)val_e;
    (void)val_f;

    if (pkt->head_40 == 0U || pkt->tail_44 == 0U) {
        return 0;
    }
    if (pkt->dir_30.x == 0.0f && pkt->dir_30.y == 0.0f && pkt->dir_30.z == 0.0f) {
        return 0;
    }

    pkt->count_20 = pkt->count_48;
    tail = anim_decode_ptr((s32)pkt->tail_44);
    head = anim_decode_ptr((s32)pkt->head_40);
    head->next_dma_14 = (u32)anim_encode_ptr(tail->payload_10);

    memset(&dma_req, 0, sizeof(dma_req));
    dma_req.flags_00 = 0xC5U;
    dma_req.addr_30 = (u32)anim_encode_ptr(pkt);
    FlushCache(0);
    /* TODO: game_protos.h omits (chan_idx, &dma_req, priority) from Core_GetOrSetField_017. */
    dma_id = Core_GetOrSetField_017();
    Core_ProcessStep_060(dma_id);

    /* TODO: VU0 raycast microprogram outputs ($vf30, $vf6, $vi2, $vi9) require VU0 emulation. */
    vu_hit_pos.x = 0.0f;
    vu_hit_pos.y = 0.0f;
    vu_hit_pos.z = 0.0f;
    vu_hit_pos.w = 1.0f;
    vu_hit_norm.x = 0.0f;
    vu_hit_norm.y = 0.0f;
    vu_hit_norm.z = 0.0f;
    vu_hit_norm.w = 0.0f;
    vu_hit_flag = 0;
    vu_elem_idx = 0;

    if (vu_hit_pos.w < 1.0f && hit_out != NULL && vu_hit_pos.w < hit_out->dist_18) {
        void *norm_raw = &vu_hit_norm;
        u64 *norm_u64 = norm_raw;
        u16 *norm_z_u16 = norm_raw;

        hit_out->dist_18 = vu_hit_pos.w;
        hit_out->pos_00.x = vu_hit_pos.x;
        hit_out->pos_00.y = vu_hit_pos.y;
        hit_out->pos_00.z = vu_hit_pos.z;
        hit_out->pos_00.w = 1.0f;
        hit_out->norm_xy_10 = norm_u64[0];
        hit_out->elem_idx_1c = vu_elem_idx;
        hit_out->norm_z_20 = (u32)norm_z_u16[6];
    }

    return vu_hit_flag;
}

s32 Anim_ProcessStep_017(void *obj_a) {
    MichAnimVif0SpherePacket *pkt = obj_a;

    pkt->prog_tag_00.qwc = g_AnimConst_003;
    pkt->prog_tag_00.flags_id = 0U;
    anim_set_dma_tag_id(&pkt->prog_tag_00, g_AnimConst_003, ANIM_DMA_ID_REF);
    pkt->prog_tag_00.next_addr = (u32)anim_encode_ptr(s_anim_vif0_sphere_prog);
    pkt->prog_tag_00.vif0 = 0x10000000U;
    pkt->prog_tag_00.vif1 = (u32)g_AnimConst_004;

    pkt->data_tag_10.qwc = 4U;
    pkt->data_tag_10.flags_id = 0U;
    anim_set_dma_tag_id(&pkt->data_tag_10, 4U, ANIM_DMA_ID_END);
    pkt->data_tag_10.next_addr = 0U;
    pkt->data_tag_10.vif0 = 0U;
    pkt->data_tag_10.vif1 = ANIM_VIF_UNPACK_SPHERE;

    pkt->count_20 = 0U;
    pkt->pad_24 = 0U;
    pkt->pad_28 = 0U;
    pkt->pad_2c = 0U;
    pkt->vif_exec_50 = ANIM_VIF_MSCAL_0;
    pkt->pad_54 = 0U;
    pkt->pad_58 = 0U;
    pkt->pad_5c = 0U;
    pkt->head_60 = 0U;
    pkt->count_64 = 0U;
    return 0;
}

s32 Anim_UpdateHelper_006(void *obj_a, s32 val_b, s32 val_c) {
    MichAnimVif0SpherePacket *pkt = obj_a;

    (void)val_b;
    (void)val_c;

    pkt->data_tag_10.flags_id = (u16)((pkt->data_tag_10.flags_id & ~0x7000U) | (ANIM_DMA_ID_END << 12));
    pkt->head_60 = 0U;
    pkt->count_64 = 0U;
    return 0;
}

void Anim_ProcessStep_018(void *obj_a, void *obj_b, s32 val_c, s32 val_d) {
    MichAnimVif0SpherePacket *pkt = obj_a;
    MichAnimGciCollisionNode *node = obj_b;
    void *node_dma_raw = node->payload_10;
    MichAnimDmaTag *node_dma = node_dma_raw;
    MichAnimGciCollisionNode *head = anim_decode_ptr((s32)pkt->head_60);

    (void)val_c;
    (void)val_d;

    if (head != NULL) {
        node_dma->flags_id = (u16)((node_dma->flags_id & ~0x7000U) | (ANIM_DMA_ID_CNT << 12));
        node->next_dma_14 = (u32)anim_encode_ptr(head->payload_10);
    } else {
        node_dma->flags_id = (u16)((node_dma->flags_id & ~0x7000U) | (ANIM_DMA_ID_END << 12));
        node->next_dma_14 = 0U;
    }

    node->vif_unpack_1c = ANIM_VIF_UNPACK_MAT4 | ((pkt->count_64 + 3U) & 0xFFFFU);
    node->vif_exec_80 = ANIM_VIF_MSCNT;
    pkt->head_60 = (u32)anim_encode_ptr(node);
    pkt->count_64 = (pkt->count_64 == 0U) ? 6U : 0U;
}

s32 Anim_ProcessStep_019(void *obj_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e, s32 val_f) {
    MichAnimVif0SpherePacket *pkt = obj_a;
    MichAnimRayHit *hit_out = anim_decode_ptr(val_b);
    MichAnimGciCollisionNode *head;
    MichAnimDmaReq dma_req;
    s32 dma_id;
    MichVec4 vu_hit_pos;
    MichVec4 vu_hit_norm;
    s32 vu_hit_flag;
    s32 vu_elem_idx;

    (void)val_c;
    (void)val_d;
    (void)val_e;
    (void)val_f;

    if (pkt->head_60 == 0U) {
        return 0;
    }
    if (pkt->dir_30.x == 0.0f && pkt->dir_30.y == 0.0f && pkt->dir_30.z == 0.0f) {
        return 0;
    }

    pkt->data_tag_10.flags_id = (u16)((pkt->data_tag_10.flags_id & ~0x7000U) | (ANIM_DMA_ID_CNT << 12));
    head = anim_decode_ptr((s32)pkt->head_60);
    pkt->data_tag_10.next_addr = (u32)anim_encode_ptr(head->payload_10);
    pkt->count_20 = pkt->count_64;

    memset(&dma_req, 0, sizeof(dma_req));
    dma_req.flags_00 = 0xC5U;
    dma_req.addr_30 = (u32)anim_encode_ptr(pkt);
    FlushCache(0);
    /* TODO: game_protos.h omits (chan_idx, &dma_req, priority) from Core_GetOrSetField_017. */
    dma_id = Core_GetOrSetField_017();
    Core_ProcessStep_060(dma_id);

    /* TODO: VU0 spherecast microprogram outputs ($vf30, $vf6, $vi2, $vi9) require VU0 emulation. */
    vu_hit_pos.x = 0.0f;
    vu_hit_pos.y = 0.0f;
    vu_hit_pos.z = 0.0f;
    vu_hit_pos.w = 1.0f;
    vu_hit_norm.x = 0.0f;
    vu_hit_norm.y = 0.0f;
    vu_hit_norm.z = 0.0f;
    vu_hit_norm.w = 0.0f;
    vu_hit_flag = 0;
    vu_elem_idx = 0;

    if (vu_hit_pos.w < 1.0f && hit_out != NULL) {
        f32 adj_t = vu_hit_pos.w - 0.03f;
        if (adj_t < -0.03f) {
            adj_t = -0.03f;
        }
        if (adj_t < hit_out->dist_18) {
            void *norm_raw = &vu_hit_norm;
            u64 *norm_u64 = norm_raw;
            u16 *norm_z_u16 = norm_raw;

            hit_out->dist_18 = adj_t;
            hit_out->pos_00.x = vu_hit_pos.x;
            hit_out->pos_00.y = vu_hit_pos.y;
            hit_out->pos_00.z = vu_hit_pos.z;
            hit_out->pos_00.w = 1.0f;
            hit_out->norm_xy_10 = norm_u64[0];
            hit_out->elem_idx_1c = vu_elem_idx;
            hit_out->norm_z_20 = (u32)norm_z_u16[6];
        }
    }

    return vu_hit_flag;
}

void Anim_GetOrSetField_008(void *obj_a, void *obj_b) {
    MichAnimGciTreeNode *parent = obj_a;
    MichAnimGciaEntry *entry = obj_b;

    entry->next_00 = parent->entry_list_38;
    parent->entry_list_38 = (u32)anim_encode_ptr(entry);
}

void Anim_GetOrSetField_009(void *obj_a, void *obj_b) {
    MichAnimGciTreeNode *parent = obj_a;
    MichAnimGciTreeNode *child = obj_b;

    child->sibling_30 = parent->child_34;
    parent->child_34 = (u32)anim_encode_ptr(child);
}

s32 Anim_Vu0Transform_001(void *obj_a) {
    MichAnimGciTreeNode *self = obj_a;
    MichAnimGciaEntry *entry;
    MichAnimGciTreeNode *child;
    f32 box_min[3];
    f32 box_max[3];
    MichMat44 xform;
    f32 center_v[4];
    s32 i;

    box_min[0] = 3.4028235e38f;
    box_min[1] = 3.4028235e38f;
    box_min[2] = 3.4028235e38f;
    box_max[0] = -3.4028235e38f;
    box_max[1] = -3.4028235e38f;
    box_max[2] = -3.4028235e38f;

    xform.cells[0][3] = 0.0f;
    xform.cells[1][3] = 0.0f;
    xform.cells[2][3] = 0.0f;
    xform.cells[3][3] = 1.0f;

    entry = anim_decode_ptr((s32)self->entry_list_38);
    while (entry != NULL) {
        void *entry_raw = entry;
        MichAnimGciTreeNode *node_view = entry_raw;
        f32 world_center[4];

        memcpy(&xform, node_view->mat_40, 0x30U);
        sceVu0ApplyMatrix(world_center, &xform, &node_view->sibling_30);

        for (i = 0; i < 3; i++) {
            f32 ext = 0.0f;
            s32 j;

            for (j = 0; j < 3; j++) {
                f32 comp = node_view->mat_40[i][j] * node_view->half_ext_70[j];
                ext += (comp < 0.0f) ? -comp : comp;
            }
            if (world_center[i] + ext > box_max[i]) {
                box_max[i] = world_center[i] + ext;
            }
            if (world_center[i] - ext < box_min[i]) {
                box_min[i] = world_center[i] - ext;
            }
        }
        entry = anim_decode_ptr((s32)entry->next_00);
    }

    child = anim_decode_ptr((s32)self->child_34);
    while (child != NULL) {
        if ((u8)Anim_Vu0Transform_001(child) == 0U) {
            return 0;
        }
        center_v[0] = child->center_10.x;
        center_v[1] = child->center_10.y;
        center_v[2] = child->center_10.z;
        for (i = 0; i < 3; i++) {
            f32 child_max = center_v[i] + child->extent_20.x;
            f32 child_min = center_v[i] - child->extent_20.x;
            if (i == 1) {
                child_max = center_v[1] + child->extent_20.y;
                child_min = center_v[1] - child->extent_20.y;
            } else if (i == 2) {
                child_max = center_v[2] + child->extent_20.z;
                child_min = center_v[2] - child->extent_20.z;
            }
            if (child_max > box_max[i]) {
                box_max[i] = child_max;
            }
            if (child_min < box_min[i]) {
                box_min[i] = child_min;
            }
        }
        child = anim_decode_ptr((s32)child->sibling_30);
    }

    self->center_10.x = (box_max[0] + box_min[0]) * 0.5f;
    self->extent_20.x = (box_max[0] - box_min[0]) * 0.5f;
    self->center_10.y = (box_max[1] + box_min[1]) * 0.5f;
    self->extent_20.y = (box_max[1] - box_min[1]) * 0.5f;
    self->center_10.z = (box_max[2] + box_min[2]) * 0.5f;
    self->extent_20.z = (box_max[2] - box_min[2]) * 0.5f;
    return 1;
}
