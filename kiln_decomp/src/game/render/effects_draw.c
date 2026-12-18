/* Effect draw traversal, visibility flag propagation, and VU microcode DMA linking. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#include "sdk/ee_sdk.h"
#pragma clang diagnostic pop
#include "game_protos.h"
#include "render/effects_draw.h"

static void *ed_unpack_ptr(s32 addr_val) {
    void *ptr = NULL;

    if (addr_val != 0) {
        u32 raw = (u32)addr_val;

        memcpy(&ptr, &raw, sizeof(ptr));
    }
    return ptr;
}

static s32 ed_pack_ptr(const void *ptr) {
    u32 raw = 0U;

    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)raw;
}

static void ed_link_dma_call(void *src_tag_ptr, void *dst_tag_ptr) {
    u8 *src_bytes = src_tag_ptr;
    u8 *dst_bytes = dst_tag_ptr;
    EdDmaTag *src_tag = src_tag_ptr;
    EdDmaTag *dst_tag = dst_tag_ptr;
    u8 orig_id;

    Boot_GetOrSetField_004();
    dst_tag->addr_04 = src_tag->addr_04;
    orig_id = (u8)(((src_bytes[3] >> 4) & 7U) << 4);
    dst_bytes[3] = (u8)((dst_bytes[3] & (u8)(~ED_DMA_TAG_ID_MASK)) | orig_id);
    src_tag->addr_04 = (u32)ed_pack_ptr(dst_tag);
    src_bytes[3] = (u8)((src_bytes[3] & (u8)(~ED_DMA_TAG_ID_MASK)) | ED_DMA_TAG_ID_CALL);
    Boot_GetOrSetField_005();
}

static const void *ed_ucode_ptr(s32 byte_off) {
    const void *raw = g_RenderTable_001;
    const u8 *base = raw;

    return base + byte_off;
}

static s32 ed_get_slot_pkt(const EdSlotTable *tbl) {
    void *raw_buf = g_RenderBuffer_008;
    u8 *buf_bytes = raw_buf;
    u8 *ctx_base = buf_bytes + (g_RenderViewContext * ED_VIEW_CTX_BUF_STRIDE);

    if (tbl->idx_0c < 0) {
        return ed_pack_ptr(ctx_base + ED_VIEW_CTX_FALLBACK_OFF);
    }
    return ed_pack_ptr(ctx_base + ((s32)tbl->idx_0c * 16));
}

static s32 ed_is_gate_locked(u32 gate_index) {
    const void *raw_gates = g_RenderBuffer_007;
    const MichZoneGateList *gate_list = raw_gates;

    return ZoneGateList_IsGateLocked(gate_list, gate_index);
}

static s32 ed_run_slot_type1(EdNode *self, s32 pass_arg, s32 (*step_fn)(s32, void *), s32 use_self_as_first) {
    EdSlotTable *tbl = self->slot_table;
    u16 count;
    u16 i;

    if (Anim_GetOrSetField_019(self) != 0) {
        count = tbl->count_0a;
        for (i = 0U; i < count; i++) {
            if (ed_is_gate_locked((u32)i) != 0) {
                void *entry = tbl->entries_40[i];
                s32 first_arg = (use_self_as_first != 0) ? ed_pack_ptr(self) : pass_arg;

                if ((step_fn(first_arg, entry) & 0xFF) == 0) {
                    return 0;
                }
            }
        }
    } else if (Anim_GetOrSetField_018(self) != 0) {
        count = tbl->count_0a;
        for (i = 0U; i < count; i++) {
            EdNode *entry = tbl->entries_40[i];

            if ((entry->flags_0c & ED_NODE_FLAG_BIT29) != 0U) {
                s32 first_arg = (use_self_as_first != 0) ? ed_pack_ptr(self) : pass_arg;

                if ((step_fn(first_arg, entry) & 0xFF) == 0) {
                    return 0;
                }
            }
        }
    } else {
        count = tbl->count_0a;
        for (i = 0U; i < count; i++) {
            void *entry = tbl->entries_40[i];
            s32 first_arg = (use_self_as_first != 0) ? ed_pack_ptr(self) : pass_arg;

            if ((step_fn(first_arg, entry) & 0xFF) == 0) {
                return 0;
            }
        }
    }
    return 1;
}

static s32 ed_step34_adaptor(s32 self_val, void *entry) {
    return Render_ProcessStep_034(ed_unpack_ptr(self_val), ed_pack_ptr(entry));
}

static s32 ed_step34_self(void *self, void *entry) {
    return Render_ProcessStep_034(self, ed_pack_ptr(entry));
}

static s32 ed_dispatch_type_filter(EdNode *self, s32 pass_arg, s32 (*step_fn)(s32, void *), s32 use_self_first) {
    EdSlotTable *tbl = self->slot_table;
    u16 i;

    switch (tbl->type_08) {
    case 0:
        for (i = 0U; i < tbl->count_0a; i++) {
            s32 first_arg = (use_self_first != 0) ? ed_pack_ptr(self) : pass_arg;

            if ((step_fn(first_arg, tbl->entries_40[i]) & 0xFF) == 0) {
                return 0;
            }
        }
        break;
    case 1:
        if (ed_run_slot_type1(self, pass_arg, step_fn, use_self_first) == 0) {
            return 0;
        }
        break;
    case 3:
    default:
        break;
    }
    return 1;
}

static void ed_post_flag_steps(EdNode *self) {
    if ((self->flags_0c & ED_NODE_FLAG_BIT08) != 0U) {
        self->flags_0c |= ED_NODE_FLAG_BIT14;
    }
    Render_ProcessStep_056(self, 0, self->node_param_08);
    if ((self->flags_0c & ED_NODE_FLAG_BIT03) != 0U) {
        self->flags_0c |= ED_NODE_FLAG_BIT13;
    }
    Render_ProcessStep_055(self, self->node_param_08);
}

static u32 ed_compute_chain_bits(const EdNode *self, const EdNode *entry, s32 allow_high_flags) {
    u32 eflags = entry->flags_0c;

    if (allow_high_flags != 0) {
        if ((self->flags_0c & ED_NODE_FLAG_BIT18) != 0U) {
            return ED_NODE_FLAG_CHAIN_CASE4;
        }
        if ((eflags & ED_NODE_FLAG_BIT26) != 0U) {
            return ED_NODE_FLAG_CHAIN_CASE4;
        }
    }
    if ((eflags & ED_NODE_FLAG_BIT10) != 0U) {
        return ED_NODE_FLAG_CHAIN_CASE3;
    }
    if ((eflags & ED_NODE_FLAG_BIT14) != 0U) {
        return ED_NODE_FLAG_CHAIN_CASE2;
    }
    if (((eflags >> 13) & 1U) != ((self->slot_table->flags_10 >> 3) & 1U)) {
        return ED_NODE_FLAG_CHAIN_CASE1;
    }
    if (((eflags >> 12) & 1U) != ((self->slot_table->flags_10 >> 2) & 1U)) {
        return ED_NODE_FLAG_CHAIN_CASE1;
    }
    if ((eflags & ED_NODE_FLAG_BIT04) == 0U) {
        return 0U;
    }
    if (((eflags >> 5) & 1U) == ((self->flags_0c >> 4) & 1U)) {
        return 0U;
    }
    return ED_NODE_FLAG_CHAIN_CASE1;
}

s32 Render_ProcessStep_032(s32 val_a, void *obj_b) {
    EdDrawCtx *ctx = ed_unpack_ptr(val_a);
    EdNode *self = obj_b;
    u16 i;

    self->flags_0c &= ~ED_NODE_FLAG_VISITED;
    if (((self->flags_0c & ED_NODE_FLAG_ACTIVE) != 0U) && (self->alt_table_3e0 != NULL) &&
        (self->alt_table_3e0->count_0c > 0)) {
        u8 *buf = self->alt_table_3e0->ctx_buf[g_RenderViewContext];

        if (buf != NULL) {
            s32 idx;
            u8 *entry;
            s32 pkt_val;
            void *pkt;
            void *entry_head;
            s32 bit13;

            if ((self->short_3f6 == 0) &&
                ((self->flag_block_408 == NULL) || ((self->flag_block_408->flags_00 & 1U) == 0U))) {
                return 1;
            }
            if (ctx->mode_74 == 2) {
                idx = (s32)self->short_3f4;
            } else if ((ctx->mode_74 == 3) || (ctx->mode_74 == 1)) {
                idx = (s32)ctx->idx_76;
            } else {
                idx = 0;
            }
            if ((idx <= 0) || (idx >= (s32)self->short_76)) {
                idx = 0;
            }
            entry = buf + (idx * ED_ALT_ENTRY_STRIDE);
            pkt_val = Render_ProcessStep_030(ctx, self);
            pkt = ed_unpack_ptr(pkt_val);
            bit13 = (s32)((self->flags_0c >> 13) & 1U);
            Render_ProcessStep_048(self, entry + 0x20, bit13, 0);
            Render_ProcessStep_048(self, entry + 0x80, bit13, 1);
            memcpy(&entry_head, entry, sizeof(entry_head));
            ed_link_dma_call(pkt, entry_head);
            if (self->callback_430 != NULL) {
                self->callback_430(self, pkt);
            }
            if ((self->short_76 != 0) &&
                (((self->flags_0c & ED_NODE_FLAG_ACTIVE) != 0U) ||
                 ((self->flags_0c & ED_NODE_FLAG_BIT15) != 0U))) {
                for (i = 0U; i < (u16)self->short_76; i++) {
                    if ((Render_ProcessStep_032(val_a, self->child_nodes[i]) & 0xFF) == 0) {
                        return 0;
                    }
                }
            }
            return 1;
        }
    }

    if (self->callback_430 != NULL) {
        s32 pkt_val = Render_ProcessStep_030(ctx, self);

        self->callback_430(self, ed_unpack_ptr(pkt_val));
    }
    if ((self->short_76 != 0) &&
        (((self->flags_0c & ED_NODE_FLAG_ACTIVE) != 0U) ||
         ((self->flags_0c & ED_NODE_FLAG_BIT15) != 0U))) {
        for (i = 0U; i < (u16)self->short_76; i++) {
            if ((Render_ProcessStep_032(val_a, self->child_nodes[i]) & 0xFF) == 0) {
                return 0;
            }
        }
    }
    return 1;
}

s32 Render_ProcessStep_033(s32 val_a, s32 val_b) {
    EdNode *node = ed_unpack_ptr(val_b);
    u16 i;

    if ((Render_ProcessStep_031(val_a, node, 0, 0, 0, 0, 0, 0) & 0xFF) == 0) {
        return 0;
    }
    if ((node->short_76 != 0) &&
        (((node->flags_0c & ED_NODE_FLAG_ACTIVE) != 0U) ||
         ((node->flags_0c & ED_NODE_FLAG_BIT15) != 0U))) {
        for (i = 0U; i < (u16)node->short_76; i++) {
            if ((Render_ProcessStep_033(val_a, ed_pack_ptr(node->child_nodes[i])) & 0xFF) == 0) {
                return 0;
            }
        }
    }
    return 1;
}

s32 Render_ProcessStep_034(void *obj_a, s32 val_b) {
    EdNode *self = obj_a;
    EdNode *entry = ed_unpack_ptr(val_b);
    u32 chain = ed_compute_chain_bits(self, entry, 1);
    u16 i;

    entry->flags_0c = (entry->flags_0c & ED_NODE_FLAG_CHAIN_MASK) | chain;
    for (i = 0U; i < (u16)entry->short_76; i++) {
        if ((ed_step34_self(self, entry->child_nodes[i]) & 0xFF) == 0) {
            return 0;
        }
    }
    return 1;
}

s32 Render_ProcessStep_035(void *obj_a, s32 val_b) {
    EdNode *self = obj_a;
    EdNode *entry = ed_unpack_ptr(val_b);
    u32 chain;
    u16 i;

    if (((self->flags_0c & ED_NODE_FLAG_BIT17) != 0U) && (self->active_70 != 0)) {
        chain = 0U;
    } else {
        chain = ed_compute_chain_bits(self, entry, 0);
    }
    entry->flags_0c = (entry->flags_0c & ED_NODE_FLAG_CHAIN_MASK) | chain;
    for (i = 0U; i < (u16)entry->short_76; i++) {
        if ((Render_ProcessStep_035(self, ed_pack_ptr(entry->child_nodes[i])) & 0xFF) == 0) {
            return 0;
        }
    }
    return 1;
}

s32 Render_ProcessStep_036(void *obj_a) {
    EdNode *self = obj_a;
    EdSlotTable *tbl;
    u16 i;

    if (self->type_00 != 1) {
        return 0;
    }
    tbl = self->slot_table;
    if (tbl == NULL) {
        return 0;
    }
    if ((tbl->flags_10 & ED_SLOT_FLAG_ENABLED) == 0U) {
        return 1;
    }
    switch (tbl->type_08) {
    case 0:
        for (i = 0U; i < tbl->count_0a; i++) {
            if ((Render_ProcessStep_035(self, ed_pack_ptr(tbl->entries_40[i])) & 0xFF) == 0) {
                return 0;
            }
        }
        break;
    case 1:
        if (ed_run_slot_type1(self, 0, ed_step34_adaptor, 1) == 0) {
            return 0;
        }
        break;
    case 3:
    default:
        break;
    }
    return 1;
}

s32 Render_ProcessStep_037(s32 val_a, void *obj_b) {
    EdNode *node = obj_b;
    u32 chain = (node->flags_0c >> 22) & 7U;
    u16 i;

    if (chain != 2U) {
        if ((Render_ProcessStep_031(val_a, node, 0, 0, 0, 0, 0, 0) & 0xFF) == 0) {
            return 0;
        }
    }
    if ((node->short_76 != 0) &&
        (((node->flags_0c & ED_NODE_FLAG_ACTIVE) != 0U) ||
         ((node->flags_0c & ED_NODE_FLAG_BIT15) != 0U))) {
        for (i = 0U; i < (u16)node->short_76; i++) {
            if ((Render_ProcessStep_037(val_a, node->child_nodes[i]) & 0xFF) == 0) {
                return 0;
            }
        }
    }
    return 1;
}

s32 Render_ProcessStep_038(s32 val_a, void *obj_b) {
    EdNode *node = obj_b;
    u32 chain = (node->flags_0c >> 22) & 7U;
    u16 i;

    if ((chain != 4U) && (chain != 1U)) {
        if ((Render_ProcessStep_031(val_a, node, 0, 0, 0, 0, 0, 0) & 0xFF) == 0) {
            return 0;
        }
    }
    if ((node->short_76 != 0) &&
        (((node->flags_0c & ED_NODE_FLAG_ACTIVE) != 0U) ||
         ((node->flags_0c & ED_NODE_FLAG_BIT15) != 0U))) {
        for (i = 0U; i < (u16)node->short_76; i++) {
            if ((Render_ProcessStep_038(val_a, node->child_nodes[i]) & 0xFF) == 0) {
                return 0;
            }
        }
    }
    return 1;
}

s32 Render_ProcessStep_039(s32 val_a, void *obj_b) {
    EdNode *node = obj_b;
    u32 chain = (node->flags_0c >> 22) & 7U;
    u16 i;

    if (chain != 0U) {
        if ((Render_ProcessStep_031(val_a, node, 0, 0, 0, 0, 0, 0) & 0xFF) == 0) {
            return 0;
        }
    }
    if ((node->short_76 != 0) &&
        (((node->flags_0c & ED_NODE_FLAG_ACTIVE) != 0U) ||
         ((node->flags_0c & ED_NODE_FLAG_BIT15) != 0U))) {
        for (i = 0U; i < (u16)node->short_76; i++) {
            if ((Render_ProcessStep_039(val_a, node->child_nodes[i]) & 0xFF) == 0) {
                return 0;
            }
        }
    }
    return 1;
}

s32 Render_ProcessStep_040(void *obj_a) {
    EdNode *self = obj_a;
    EdSlotTable *tbl = self->slot_table;
    EdAltTable *alt = tbl->sub_buf_18;
    void **buf_table;
    s16 idx;
    void *sub_entry;
    void *raw_buf = g_RenderBuffer_008;
    u8 *buf_bytes = raw_buf;
    u8 *ctx_base;
    void *pkt_tag;
    void *entry_head;

    if (alt == NULL) {
        return 0;
    }
    buf_table = alt->ctx_buf;
    if (buf_table[g_RenderViewContext] == NULL) {
        return 0;
    }
    if (alt->count_0c == 0) {
        return 0;
    }
    idx = self->short_76;
    if (idx <= 0) {
        idx = 0;
    } else if ((s32)idx >= (s32)alt->count_0c) {
        return 1;
    }
    {
        void **entries = buf_table[g_RenderViewContext];

        sub_entry = entries[idx];
    }
    if (sub_entry == NULL) {
        return 0;
    }
    ctx_base = buf_bytes + (g_RenderViewContext * ED_VIEW_CTX_BUF_STRIDE);
    if (tbl->idx_0c < 0) {
        pkt_tag = ctx_base + ED_VIEW_CTX_FALLBACK_OFF;
    } else {
        pkt_tag = ctx_base + ((s32)tbl->idx_0c * 16);
    }
    memcpy(&entry_head, sub_entry, sizeof(entry_head));
    ed_link_dma_call(pkt_tag, entry_head);
    return 1;
}

s32 Render_ProcessStep_041(void *obj_a) {
    EdNode *self = obj_a;
    u32 flags = self->flags_0c;

    if (((flags >> 9) & 1U) != 0U) {
        if ((self->parent_cc == NULL) || (((u32)self->parent_cc->type_00 & 1U) == 0U)) {
            return 0;
        }
        return 1;
    }
    if ((flags & ED_NODE_FLAG_BIT12) != 0U) {
        EdNode *cur = self->parent_cc;

        while (cur != NULL) {
            if (((cur->flags_0c >> 9) & 1U) != 0U) {
                if ((cur->parent_cc == NULL) || (((u32)cur->parent_cc->type_00 & 1U) == 0U)) {
                    return 0;
                }
                return 1;
            }
            cur = cur->parent_cc;
        }
    }
    return 1;
}

s32 Render_ProcessStep_042(void *obj_a) {
    EdNode *self = obj_a;
    EdSlotTable *tbl;
    s32 pkt;
    u16 i;

    if (self->type_00 != 1) {
        return 0;
    }
    tbl = self->slot_table;
    if (tbl == NULL) {
        return 0;
    }
    if ((tbl->flags_10 & ED_SLOT_FLAG_ENABLED) == 0U) {
        return 1;
    }
    if ((Render_ProcessStep_041(self) & 0xFF) == 0) {
        return 1;
    }
    pkt = ed_get_slot_pkt(tbl);
    if (tbl->type_08 == 0U) {
        for (i = 0U; i < tbl->count_0a; i++) {
            if ((Render_ProcessStep_033(pkt, ed_pack_ptr(tbl->entries_40[i])) & 0xFF) == 0) {
                return 0;
            }
        }
        Render_ProcessStep_046(self, pkt);
        ed_post_flag_steps(self);
    } else if (tbl->type_08 == 1U) {
        for (i = 0U; i < tbl->count_0a; i++) {
            if ((Render_ProcessStep_032(pkt, tbl->entries_40[i]) & 0xFF) == 0) {
                return 0;
            }
        }
    } else if (tbl->type_08 == 3U) {
        if ((Render_ProcessStep_040(self) & 0xFF) == 1) {
            Render_ProcessStep_049(self, pkt);
        }
        ed_post_flag_steps(self);
    } else {
        Render_ProcessStep_046(self, pkt);
        ed_post_flag_steps(self);
    }
    return 1;
}

s32 Render_ProcessStep_043(void *obj_a) {
    EdNode *self = obj_a;
    EdSlotTable *tbl;
    s32 pkt;

    if (self->type_00 != 1) {
        return 0;
    }
    tbl = self->slot_table;
    if (tbl == NULL) {
        return 0;
    }
    if ((tbl->flags_10 & ED_SLOT_FLAG_ENABLED) == 0U) {
        return 1;
    }
    if ((Render_ProcessStep_041(self) & 0xFF) == 0) {
        return 1;
    }
    pkt = ed_get_slot_pkt(tbl);
    return ed_dispatch_type_filter(self, pkt, Render_ProcessStep_037, 0);
}

s32 Render_ProcessStep_044(void *obj_a) {
    EdNode *self = obj_a;
    EdSlotTable *tbl;
    s32 pkt;

    if (self->type_00 != 1) {
        return 0;
    }
    tbl = self->slot_table;
    if (tbl == NULL) {
        return 0;
    }
    if ((tbl->flags_10 & ED_SLOT_FLAG_ENABLED) == 0U) {
        return 1;
    }
    if ((Render_ProcessStep_041(self) & 0xFF) == 0) {
        return 1;
    }
    pkt = ed_get_slot_pkt(tbl);
    return ed_dispatch_type_filter(self, pkt, Render_ProcessStep_038, 0);
}

s32 Render_ProcessStep_045(void *obj_a) {
    EdNode *self = obj_a;
    EdSlotTable *tbl;
    s32 pkt;

    if (self->type_00 != 1) {
        return 0;
    }
    tbl = self->slot_table;
    if (tbl == NULL) {
        return 0;
    }
    if ((tbl->flags_10 & ED_SLOT_FLAG_ENABLED) == 0U) {
        return 1;
    }
    if ((Render_ProcessStep_041(self) & 0xFF) == 0) {
        return 1;
    }
    pkt = ed_get_slot_pkt(tbl);
    if (tbl->type_08 == 3U) {
        if ((Render_ProcessStep_040(self) & 0xFF) == 1) {
            Render_ProcessStep_049(self, pkt);
        }
    } else if ((tbl->type_08 == 0U) || (tbl->type_08 == 1U)) {
        if (ed_dispatch_type_filter(self, pkt, Render_ProcessStep_039, 0) == 0) {
            return 0;
        }
        Render_ProcessStep_046(self, pkt);
    } else {
        Render_ProcessStep_046(self, pkt);
    }
    ed_post_flag_steps(self);
    return 1;
}

s32 Render_ProcessStep_046(void *obj_a, s32 val_b) {
    EdNode *self = obj_a;
    EdSlotTable *tbl = self->slot_table;
    u8 *dst_base = self->mat_buf + (g_RenderViewContext * ED_SLOT_SUB_STRIDE);
    void *pkt = ed_unpack_ptr(val_b);
    u32 nflags = self->flags_0c;
    u32 sflags = tbl->flags_10;

    Render_ProcessStep_047(self, dst_base, (s32)((nflags >> 4) & 1U),
                           (s32)((nflags >> 18) & 1U), (s32)((sflags >> 2) & 1U),
                           (s32)((sflags >> 3) & 1U));
    ed_link_dma_call(pkt, dst_base + ED_SLOT_SUB_OFF);
    return 1;
}

static const void *ed_select_ucode_type1(const EdNode *self, s32 val_c, s32 val_f) {
    if (self->active_70 == 0) {
        return ed_ucode_ptr((val_f != 0) ? ED_UCODE_OFF_55 : ED_UCODE_OFF_54);
    }
    if ((self->flags_0c & ED_NODE_FLAG_BIT17) != 0U) {
        return ed_ucode_ptr((val_f != 0) ? ED_UCODE_OFF_57 : ED_UCODE_OFF_56);
    }
    if ((self->flags_0c & ED_NODE_FLAG_BIT15) != 0U) {
        if (val_c != 0) {
            return ed_ucode_ptr((val_f != 0) ? ED_UCODE_OFF_61 : ED_UCODE_OFF_60);
        }
        return ed_ucode_ptr((val_f != 0) ? ED_UCODE_OFF_59 : ED_UCODE_OFF_58);
    }
    if (val_c != 0) {
        return ed_ucode_ptr((val_f != 0) ? ED_UCODE_OFF_53 : ED_UCODE_OFF_52);
    }
    return ed_ucode_ptr((val_f != 0) ? ED_UCODE_OFF_55 : ED_UCODE_OFF_54);
}

static const void *ed_select_ucode_type2(const EdNode *self, s32 val_c, s32 val_d, s32 val_e, s32 val_f) {
    if ((val_c != 0) && (self->active_70 != 0)) {
        if (val_d != 0) {
            if (val_e != 0) {
                return ed_ucode_ptr((val_f != 0) ? ED_UCODE_OFF_07 : ED_UCODE_OFF_06);
            }
            if ((self->flags_0c & ED_NODE_FLAG_BIT15) != 0U) {
                return ed_ucode_ptr((val_f != 0) ? ED_UCODE_OFF_22 : ED_UCODE_OFF_21);
            }
            return ed_ucode_ptr((val_f != 0) ? ED_UCODE_OFF_14 : ED_UCODE_OFF_13);
        }
        if (val_e != 0) {
            return ed_ucode_ptr((val_f != 0) ? ED_UCODE_OFF_08 : ED_UCODE_OFF_05);
        }
        if ((self->flags_0c & ED_NODE_FLAG_BIT15) != 0U) {
            return ed_ucode_ptr((val_f != 0) ? ED_UCODE_OFF_23 : ED_UCODE_OFF_20);
        }
        return ed_ucode_ptr((val_f != 0) ? ED_UCODE_OFF_15 : ED_UCODE_OFF_04);
    }
    if (val_d != 0) {
        if (val_e != 0) {
            return ed_ucode_ptr((val_f != 0) ? ED_UCODE_OFF_11 : ED_UCODE_OFF_10);
        }
        return ed_ucode_ptr((val_f != 0) ? ED_UCODE_OFF_18 : ED_UCODE_OFF_17);
    }
    if (val_e != 0) {
        return ed_ucode_ptr((val_f != 0) ? ED_UCODE_OFF_12 : ED_UCODE_OFF_09);
    }
    return ed_ucode_ptr((val_f != 0) ? ED_UCODE_OFF_19 : ED_UCODE_OFF_16);
}

static const void *ed_select_ucode_type0_common(s32 val_c, s32 val_d, s32 val_e, s32 val_f) {
    if (val_c != 0) {
        if (val_d != 0) {
            if (val_e != 0) {
                return ed_ucode_ptr((val_f != 0) ? ED_UCODE_OFF_27 : ED_UCODE_OFF_26);
            }
            return ed_ucode_ptr((val_f != 0) ? ED_UCODE_OFF_34 : ED_UCODE_OFF_33);
        }
        if (val_e != 0) {
            return ed_ucode_ptr((val_f != 0) ? ED_UCODE_OFF_28 : ED_UCODE_OFF_25);
        }
        return ed_ucode_ptr((val_f != 0) ? ED_UCODE_OFF_35 : ED_UCODE_OFF_24);
    }
    if (val_d != 0) {
        if (val_e != 0) {
            return ed_ucode_ptr((val_f != 0) ? ED_UCODE_OFF_31 : ED_UCODE_OFF_30);
        }
        return ed_ucode_ptr((val_f != 0) ? ED_UCODE_OFF_38 : ED_UCODE_OFF_37);
    }
    if (val_e != 0) {
        return ed_ucode_ptr((val_f != 0) ? ED_UCODE_OFF_32 : ED_UCODE_OFF_29);
    }
    return ed_ucode_ptr((val_f != 0) ? ED_UCODE_OFF_39 : ED_UCODE_OFF_36);
}

static const void *ed_select_ucode_type0(const EdNode *self, s32 val_c, s32 val_d, s32 val_e, s32 val_f) {
    if (self->active_70 == 0) {
        if ((self->flags_0c & ED_NODE_FLAG_BIT17) != 0U) {
            if (val_d != 0) {
                return ed_ucode_ptr((val_f != 0) ? ED_UCODE_OFF_42 : ED_UCODE_OFF_41);
            }
            return ed_ucode_ptr((val_f != 0) ? ED_UCODE_OFF_43 : ED_UCODE_OFF_40);
        }
        return ed_select_ucode_type0_common(0, val_d, val_e, val_f);
    }
    if ((self->flags_0c & ED_NODE_FLAG_BIT17) != 0U) {
        if (val_d != 0) {
            return ed_ucode_ptr((val_f != 0) ? ED_UCODE_OFF_46 : ED_UCODE_OFF_45);
        }
        return ed_ucode_ptr((val_f != 0) ? ED_UCODE_OFF_47 : ED_UCODE_OFF_44);
    }
    if ((self->flags_0c & ED_NODE_FLAG_BIT15) != 0U) {
        if (val_d != 0) {
            return ed_ucode_ptr((val_f != 0) ? ED_UCODE_OFF_50 : ED_UCODE_OFF_49);
        }
        return ed_ucode_ptr((val_f != 0) ? ED_UCODE_OFF_51 : ED_UCODE_OFF_48);
    }
    return ed_select_ucode_type0_common(val_c, val_d, val_e, val_f);
}

void Render_ProcessStep_047(void *obj_a, void *obj_b, s32 val_c, s32 val_d, s32 val_e, s32 val_f) {
    const EdNode *self = obj_a;
    EdDmaTag *out_tag = obj_b;
    const EdUcodeDesc *desc = NULL;
    u16 tbl_type = self->slot_table->type_08;

    if (tbl_type == 1U) {
        desc = ed_select_ucode_type1(self, val_c, val_f);
    } else if (tbl_type == 2U) {
        desc = ed_select_ucode_type2(self, val_c, val_d, val_e, val_f);
    } else if (tbl_type == 0U) {
        desc = ed_select_ucode_type0(self, val_c, val_d, val_e, val_f);
    } else {
        return;
    }

    if (desc != NULL) {
        out_tag->qwc_00 = desc->qwc_00;
        out_tag->addr_04 = (u32)ed_pack_ptr(desc->data_10);
        out_tag->vif0_08 = ED_VIF_NOP_CALL;
        out_tag->extra_0c = desc->extra_0c;
    }
}

void Render_ProcessStep_048(void *obj_a, void *obj_b, s32 val_c, s32 val_d) {
    const EdNode *self = obj_a;
    EdDmaTag *out_tag = obj_b;
    const EdUcodeDesc *desc;

    if (self->slot_table->type_08 != 3U) {
        return;
    }
    if (val_d != 0) {
        desc = ed_ucode_ptr((val_c != 0) ? ED_UCODE_OFF_03 : ED_UCODE_OFF_02);
    } else {
        desc = ed_ucode_ptr((val_c != 0) ? ED_UCODE_OFF_01 : ED_UCODE_OFF_00);
    }
    out_tag->qwc_00 = desc->qwc_00;
    out_tag->addr_04 = (u32)ed_pack_ptr(desc->data_10);
    out_tag->vif0_08 = ED_VIF_NOP_CALL;
    out_tag->extra_0c = desc->extra_0c;
}

s32 Render_ProcessStep_049(void *obj_a, s32 val_b) {
    EdNode *self = obj_a;
    u8 *sub_base = self->slot_table->sub_buf_18;
    u8 *sub_tag = sub_base + (g_RenderViewContext * ED_SLOT_SUB_STRIDE) + ED_SLOT_SUB_OFF;

    Render_ProcessStep_050(self, sub_tag);
    ed_link_dma_call(ed_unpack_ptr(val_b), sub_tag);
    return 1;
}
