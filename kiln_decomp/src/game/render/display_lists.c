/* Display list microcode selection, GS DMA tag patching, and VU1 chunk walkers. */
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
#include "render/display_lists.h"

static void *dl_unpack_addr(s32 addr) {
    uintptr_t raw = (uintptr_t)(u32)addr;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static s32 dl_pack_addr(void *ptr) {
    uintptr_t raw = 0;

    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)(u32)raw;
}

static u8 *dl_micro_table_at(void *base_ptr, s32 byte_offset) {
    u8 *base = base_ptr;

    return base + byte_offset;
}

static u16 dl_read_u16(const u8 *ptr, s32 off) {
    u16 val = 0;

    memcpy(&val, ptr + off, sizeof(val));
    return val;
}

static u32 dl_read_u32(const u8 *ptr, s32 off) {
    u32 val = 0;

    memcpy(&val, ptr + off, sizeof(val));
    return val;
}

static void dl_write_u32(u8 *ptr, s32 off, u32 val) {
    memcpy(ptr + off, &val, sizeof(val));
}

static void dl_write_f32(u8 *ptr, s32 off, f32 val) {
    memcpy(ptr + off, &val, sizeof(val));
}

static u8 *dl_align16(u8 *ptr) {
    uintptr_t raw = 0;

    memcpy(&raw, &ptr, sizeof(raw));
    raw = (raw + 0x0FU) & ~(uintptr_t)0x0FU;
    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static void dl_set_pkt_bit20(u8 *pkt, s32 off, s32 enable) {
    u32 word = dl_read_u32(pkt, off);
    u32 field = (word >> 15) & 0x7FFU;

    if (enable != 0) {
        field |= 0x20U;
    } else {
        field &= ~0x20U;
    }
    word = (word & DL_PKT_BIT20_KEEP_MASK) | ((field & 0x7FFU) << 15);
    dl_write_u32(pkt, off, word);
}

static void dl_set_pkt_bits34(u8 *pkt, s32 off, s32 enable) {
    u32 word = dl_read_u32(pkt, off) & ~DL_PKT_BITS34_MASK;

    if (enable != 0) {
        word |= DL_PKT_BITS34_MASK;
    }
    dl_write_u32(pkt, off, word);
}

static void dl_walk_group_bit20(MichDlMeshGroup *grp, s32 enable) {
    u8 *pkt = dl_unpack_addr(grp->pkt_addr);
    u8 *hdr = dl_unpack_addr(grp->hdr_addr);
    s32 i;

    if (pkt == NULL) {
        return;
    }
    for (i = 0; i < grp->mesh_count; i++) {
        u32 total = (u32)dl_read_u16(hdr, 0x20) << 4;
        u32 rem = total - 0x48U;

        dl_set_pkt_bit20(pkt, 0x3C, enable);
        pkt += 0x48;
        while (rem >= 0x15U) {
            u32 sub_cnt = dl_read_u32(pkt, 0x04);
            u32 step = (sub_cnt << 6) + 0x14U;

            pkt += step;
            rem -= step;
            dl_set_pkt_bit20(pkt, 0x34, enable);
            rem -= 0x44U;
            pkt += 0x44;
        }
        pkt = dl_align16(pkt);
        hdr += 0x40;
    }
}

static void dl_walk_group_bits34(MichDlMeshGroup *grp, s32 enable) {
    u8 *pkt = dl_unpack_addr(grp->pkt_addr);
    u8 *hdr = dl_unpack_addr(grp->hdr_addr);
    s32 i;

    if (pkt == NULL) {
        return;
    }
    for (i = 0; i < grp->mesh_count; i++) {
        u32 total = (u32)dl_read_u16(hdr, 0x20) << 4;
        u32 rem = total - 0x48U;

        dl_set_pkt_bits34(pkt, 0x1C, enable);
        pkt += 0x48;
        while (rem >= 0x15U) {
            u32 sub_cnt = dl_read_u32(pkt, 0x04);
            u32 step = (sub_cnt << 6) + 0x14U;

            pkt += step;
            rem -= step;
            dl_set_pkt_bits34(pkt, 0x14, enable);
            rem -= 0x44U;
            pkt += 0x44;
        }
        pkt = dl_align16(pkt);
        hdr += 0x40;
    }
}

static void dl_walk_group_write_f32(MichDlMeshGroup *grp, f32 scalar) {
    u8 *pkt = dl_unpack_addr(grp->pkt_addr);
    u8 *hdr = dl_unpack_addr(grp->hdr_addr);
    s32 i;

    if (pkt == NULL) {
        return;
    }
    for (i = 0; i < grp->mesh_count; i++) {
        u32 total = (u32)dl_read_u16(hdr, 0x20) << 4;
        u32 rem = total - 0x48U;

        pkt += 0x48;
        while (rem >= 0x15U) {
            u32 sub_cnt = dl_read_u32(pkt, 0x04);
            u8 *sub = pkt + 0x14;
            u32 j;

            for (j = 0; j < sub_cnt; j++) {
                dl_write_f32(sub, 0x1C, scalar);
                sub += 0x40;
            }
            rem -= 0x14U + (sub_cnt << 6);
            pkt += (sub_cnt << 6) + 0x14U;
            rem -= 0x44U;
            pkt += 0x44;
        }
        pkt = dl_align16(pkt);
        hdr += 0x40;
    }
}

static void dl_walk_group_write_s32(MichDlMeshGroup *grp, s32 value) {
    u8 *pkt = dl_unpack_addr(grp->pkt_addr);
    u8 *hdr = dl_unpack_addr(grp->hdr_addr);
    s32 i;

    if (pkt == NULL) {
        return;
    }
    for (i = 0; i < grp->mesh_count; i++) {
        u32 total = (u32)dl_read_u16(hdr, 0x20) << 4;
        u32 rem = total - 0x48U;

        pkt += 0x48;
        while (rem >= 0x15U) {
            u32 sub_cnt = dl_read_u32(pkt, 0x04);
            u8 *sub = pkt + 0x14;
            u32 j;

            for (j = 0; j < sub_cnt; j++) {
                dl_write_u32(sub, 0x38, (u32)value);
                sub += 0x40;
            }
            rem -= 0x14U + (sub_cnt << 6);
            pkt += (sub_cnt << 6) + 0x14U;
            rem -= 0x44U;
            pkt += 0x44;
        }
        pkt = dl_align16(pkt);
        hdr += 0x40;
    }
}

static u32 dl_float_to_u8(f32 val) {
    if (val >= 2147483648.0f) {
        return ((u32)(s32)(val - 2147483648.0f) | DL_U32_SIGN_BIT) & 0xFFU;
    }
    return (u32)(s32)val & 0xFFU;
}

static void dl_transform_rgb_slot(u8 *hdr, s32 off) {
    f32 rgb[3];
    u32 packed;

    rgb[0] = (f32)hdr[off];
    rgb[1] = (f32)hdr[off + 1];
    rgb[2] = (f32)hdr[off + 2];
    Anim_ProcessStep_047(rgb, g_RenderGpState_005, g_RenderGpState_006, 0, 0.0f, 0.0f);

    packed = dl_read_u32(hdr, off);
    packed = (packed & DL_RGBA_BYTE0_MASK) | dl_float_to_u8(rgb[0]);
    packed = (packed & DL_RGBA_BYTE1_MASK) | (dl_float_to_u8(rgb[1]) << 8);
    packed = (packed & DL_RGBA_BYTE2_MASK) | (dl_float_to_u8(rgb[2]) << 16);
    dl_write_u32(hdr, off, packed);
}

void Render_ProcessStep_050(void *obj_a, void *obj_b) {
    MichDlModelNode *self = obj_a;
    MichDlDmaDesc *out_desc = obj_b;
    MichDlSlotTable *slot_tbl = dl_unpack_addr(self->slot_table_addr);
    u32 node_flags;
    u32 tbl_bit3;
    s32 micro_off;
    u8 *micro_tbl;

    if (slot_tbl->type_08 != 1U || self->active_70 == 0U) {
        return;
    }

    node_flags = self->flags_0c;
    tbl_bit3 = (slot_tbl->flags_10 >> 3) & 1U;

    if (((node_flags >> 17) & 1U) != 0U) {
        micro_off = (tbl_bit3 != 0U) ? DL_MICRO_OFF_21610 : DL_MICRO_OFF_207C0;
    } else if (((node_flags >> 15) & 1U) != 0U) {
        if (((node_flags >> 4) & 1U) != 0U) {
            micro_off = (tbl_bit3 != 0U) ? DL_MICRO_OFF_24E50 : DL_MICRO_OFF_24090;
        } else {
            micro_off = (tbl_bit3 != 0U) ? DL_MICRO_OFF_23240 : DL_MICRO_OFF_22480;
        }
    } else if (((node_flags >> 4) & 1U) != 0U) {
        micro_off = (tbl_bit3 != 0U) ? DL_MICRO_OFF_1D180 : DL_MICRO_OFF_1C3D0;
    } else {
        micro_off = (tbl_bit3 != 0U) ? DL_MICRO_OFF_1FA30 : DL_MICRO_OFF_1DF60;
    }

    micro_tbl = dl_micro_table_at(g_RenderTable_001, micro_off);
    out_desc->qwc = dl_read_u16(micro_tbl, 0x00);
    out_desc->addr = (u32)dl_pack_addr(micro_tbl + 0x10);
    out_desc->vif_cmd = DL_VIF_CMD_BASE;
    out_desc->extra = dl_read_u32(micro_tbl, 0x0C);
}

s32 Render_ProcessStep_051(void *obj_a, s32 val_b) {
    MichDlModelNode *self = obj_a;
    MichDlSlotTable *slot_tbl;
    s32 i;

    if (self->type_00 != 1U) {
        return 0;
    }
    slot_tbl = dl_unpack_addr(self->slot_table_addr);
    for (i = 0; i < (s32)slot_tbl->count_0a; i++) {
        u64 *child = dl_unpack_addr(slot_tbl->children_40[i]);
        s32 res;

        if (*child == (u64)(s64)val_b) {
            return slot_tbl->children_40[i];
        }
        res = Camera_ProcessStep_006(child, val_b);
        if (res != 0) {
            return res;
        }
    }
    return 0;
}

s32 Render_ProcessStep_052(void *obj_a, s32 val_b) {
    MichDlModelNode *self = obj_a;
    MichDlModelNode *other = dl_unpack_addr(val_b);
    MichDlSlotTable *slot_tbl;
    s32 i;

    if (self->type_00 != 1U || other->type_00 != 1U) {
        return 0;
    }
    slot_tbl = dl_unpack_addr(self->slot_table_addr);
    for (i = 0; i < (s32)slot_tbl->count_0a; i++) {
        Render_ProcessStep_091(slot_tbl->children_40[i], other);
    }
    return 0;
}

s32 Render_ProcessStep_053(void *obj_a, s32 val_b) {
    MichDlModelNode *self = obj_a;
    MichDlSlotTable *slot_tbl;
    s32 total = 0;
    s32 i;

    if (self->type_00 != 1U) {
        return -1;
    }
    slot_tbl = dl_unpack_addr(self->slot_table_addr);
    for (i = 0; i < (s32)slot_tbl->count_0a; i++) {
        total += Render_ProcessStep_088(dl_unpack_addr(slot_tbl->children_40[i]), val_b);
    }
    return total;
}

s32 Render_UpdateHelper_013(void *obj_a, s32 val_b, s32 val_c) {
    MichDlModelNode *self = obj_a;
    u32 bit = (((u32)val_b & 0xFFU) == 1U) ? 8U : 0U;

    self->flags_0c = (self->flags_0c & ~8U) | bit;
    self->node_param_08 = (u32)val_c;
    return 0;
}

s32 Render_ProcessStep_054(s32 val_a) {
    MichDlModelNode *self = dl_unpack_addr(val_a);

    while (1) {
        if (Anim_GetOrSetField_019(self) == 0) {
            self->flags_0c |= DL_FLAG_BIT13_MASK;
            return 1;
        }
        if (Render_GetOrSetField_005(g_RenderBuffer_007) != 0) {
            return 1;
        }
    }
}

s32 Render_GetOrSetField_005(void *obj_a) {
    MichDlFlagState *state = obj_a;

    return (s32)state->active_1f4;
}

s32 Render_ProcessStep_055(void *obj_a, s32 val_b) {
    MichDlModelNode *self = obj_a;
    MichDlSlotTable *slot_tbl;
    s32 ctx;
    u32 *chain_ptrs;
    u8 *dst_tag;
    u8 *src_tag;
    u32 chain_buf_addr;
    u32 dst_word;
    u32 src_word;
    u32 src_id;

    if (self->type_00 != 1U) {
        return 0;
    }
    slot_tbl = dl_unpack_addr(self->slot_table_addr);
    if (slot_tbl->chain_1c_addr == 0) {
        self->flags_0c &= ~DL_FLAG_BIT13_MASK;
        return 1;
    }
    if (((self->flags_0c >> 13) & 1U) != 0U) {
        if (Anim_GetOrSetField_019(self) != 0 &&
            Render_GetOrSetField_005(g_RenderBuffer_007) != 0) {
            self->flags_0c &= ~DL_FLAG_BIT13_MASK;
            return 1;
        }
    }

    ctx = g_RenderViewContext;
    src_tag = dl_micro_table_at(g_RenderBuffer_008, (ctx << 12) + (val_b << 4));
    chain_ptrs = dl_unpack_addr(slot_tbl->chain_1c_addr);
    chain_buf_addr = chain_ptrs[ctx + 1];
    dst_tag = dl_unpack_addr((s32)chain_buf_addr + ((s32)slot_tbl->idx_0e << 4));

    dl_write_u32(dst_tag, 0x08, DL_VIF_CMD_BASE);
    Boot_GetOrSetField_004();

    dl_write_u32(dst_tag, 0x04, dl_read_u32(src_tag, 0x04));
    src_word = dl_read_u32(src_tag, 0x03);
    dst_word = dl_read_u32(dst_tag, 0x03);
    src_id = (src_word >> 4) & 7U;
    dst_word = (dst_word & ~DL_DMA_TAG_ID_MASK) | (src_id << 4);
    dl_write_u32(dst_tag, 0x03, dst_word);

    dl_write_u32(src_tag, 0x04, chain_buf_addr);
    src_word = (src_word & ~DL_DMA_TAG_ID_MASK) | DL_DMA_TAG_ID_CNT;
    dl_write_u32(src_tag, 0x03, src_word);

    Boot_GetOrSetField_005();
    self->flags_0c &= ~DL_FLAG_BIT13_MASK;
    return 1;
}

s32 Render_ProcessStep_056(void *obj_a, s32 val_b, s32 val_c) {
    MichDlModelNode *self = obj_a;
    MichDlSlotTable *slot_tbl;
    u8 *view_buf;
    u8 *entries;
    s32 i;

    if (self->type_00 != 1U) {
        return 0;
    }
    slot_tbl = dl_unpack_addr(self->slot_table_addr);
    if (slot_tbl->count_26 == 0U || ((self->flags_0c >> 14) & 1U) == 0U) {
        self->flags_0c &= ~DL_FLAG_BIT14_MASK;
        return 1;
    }

    view_buf = dl_micro_table_at(g_RenderBuffer_008, (g_RenderViewContext << 12) + (val_c << 4));
    if (((u32)val_b & 0xFFU) == 1U) {
        entries = dl_unpack_addr(slot_tbl->ptr_28_addr);
        for (i = 0; i < (s32)slot_tbl->count_26; i++) {
            Core_UpdateHelper_028(dl_unpack_addr((s32)dl_read_u32(entries, 0x08)), 1);
            entries += 0x10;
        }
    }

    entries = dl_unpack_addr(slot_tbl->ptr_28_addr);
    for (i = 0; i < (s32)slot_tbl->count_26; i++) {
        Core_ProcessStep_073(dl_unpack_addr((s32)dl_read_u32(entries, 0x08)), dl_pack_addr(view_buf));
        entries += 0x10;
    }

    self->flags_0c &= ~DL_FLAG_BIT14_MASK;
    return 1;
}

s32 Render_ProcessStep_057(void *obj_a, s32 val_b) {
    MichDlModelNode *self = obj_a;
    MichDlSlotTable *slot_tbl;
    s32 i;

    if (self->type_00 != 1U) {
        return 0;
    }
    slot_tbl = dl_unpack_addr(self->slot_table_addr);
    slot_tbl->flags_10 = (slot_tbl->flags_10 & ~1U) | ((u32)val_b & 1U);
    for (i = 0; i < (s32)slot_tbl->count_0a; i++) {
        Camera_ProcessStep_007(dl_unpack_addr(slot_tbl->children_40[i]), val_b);
    }
    return 1;
}

s32 Render_ProcessStep_058(void *obj_a, s32 val_b, s32 val_c) {
    MichDlModelNode *self = obj_a;
    MichDlSlotTable *slot_tbl = dl_unpack_addr(self->slot_table_addr);
    s32 i;

    if (((self->flags_0c >> 19) & 1U) != 0U) {
        self->flags_0c &= ~DL_FLAG_BIT13_MASK;
        Render_ProcessStep_061(self, 0);
    } else {
        self->flags_0c = (self->flags_0c & ~DL_FLAG_BIT13_MASK) | (((u32)val_b & 1U) << 13);
        Render_ProcessStep_061(self, val_b);
    }
    if (val_c != 0) {
        for (i = 0; i < (s32)slot_tbl->count_0a; i++) {
            Render_ProcessStep_058(dl_unpack_addr(self->child_nodes[i]), val_b, val_c);
        }
    }
    return 0;
}

s32 Render_ProcessStep_059(void *obj_a, s32 val_b, s32 val_c) {
    MichDlModelNode *self = obj_a;
    MichDlSlotTable *slot_tbl = dl_unpack_addr(self->slot_table_addr);
    s32 i;

    if (((self->flags_0c >> 19) & 1U) != 0U) {
        self->flags_0c &= ~DL_FLAG_BIT13_MASK;
        Render_ProcessStep_062(self, 0);
    } else {
        self->flags_0c = (self->flags_0c & ~DL_FLAG_BIT13_MASK) | (((u32)val_b & 1U) << 13);
        Render_ProcessStep_062(self, val_b);
    }
    if (val_c != 0) {
        for (i = 0; i < (s32)slot_tbl->count_0a; i++) {
            Render_ProcessStep_059(dl_unpack_addr(self->child_nodes[i]), val_b, val_c);
        }
    }
    return 0;
}

s32 Render_ProcessStep_060(void *obj_a, s32 val_b, s32 val_c) {
    MichDlModelNode *self = obj_a;
    MichDlSlotTable *slot_tbl = dl_unpack_addr(self->slot_table_addr);
    s32 i;

    if (((self->flags_0c >> 19) & 1U) != 0U) {
        self->flags_0c &= ~DL_FLAG_BIT13_MASK;
        Render_ProcessStep_063(self, 0);
    } else {
        self->flags_0c = (self->flags_0c & ~DL_FLAG_BIT13_MASK) | (((u32)val_b & 1U) << 13);
        Render_ProcessStep_063(self, val_b);
    }
    if (val_c != 0) {
        for (i = 0; i < (s32)slot_tbl->count_0a; i++) {
            Render_ProcessStep_060(dl_unpack_addr(self->child_nodes[i]), val_b, val_c);
        }
    }
    return 0;
}

s32 Render_ProcessStep_061(void *obj_a, s32 val_b) {
    MichDlModelNode *self = obj_a;
    MichDlMeshGroup *primary = dl_unpack_addr(self->primary_group_addr);
    MichDlMeshGroup *extras;
    s32 i;

    dl_walk_group_bit20(primary, val_b);
    if (self->extra_count != 0) {
        extras = dl_unpack_addr(self->extra_groups_addr);
        for (i = 0; i < (s32)self->extra_count; i++) {
            dl_walk_group_bit20(&extras[i], val_b);
        }
    }
    return 0;
}

s32 Render_ProcessStep_062(void *obj_a, s32 val_b) {
    MichDlModelNode *self = obj_a;
    MichDlMeshGroup *primary = dl_unpack_addr(self->primary_group_addr);
    u8 *pkt = dl_unpack_addr(primary->pkt_addr);
    u8 *hdr = dl_unpack_addr(primary->hdr_addr);
    s32 i;

    if (pkt == NULL) {
        return 0;
    }
    for (i = 0; i < (s32)primary->mesh_count; i++) {
        u32 total = (u32)dl_read_u16(hdr, 0x20) << 4;
        u32 rem = total - 0x18U;

        dl_set_pkt_bit20(pkt, 0x0C, val_b);
        pkt += 0x18;
        while (rem >= 0x15U) {
            u32 sub_cnt = dl_read_u32(pkt, 0x04);
            u32 step = (sub_cnt * 0x30U) + 0x14U;

            pkt += step;
            rem -= step;
            dl_set_pkt_bit20(pkt, 0x04, val_b);
            rem -= 0x14U;
            pkt += 0x14;
        }
        pkt = dl_align16(pkt);
        hdr += 0x40;
    }
    return 0;
}

s32 Render_ProcessStep_063(void *obj_a, s32 val_b) {
    MichDlModelNode *self = obj_a;
    MichDlMeshGroup *primary = dl_unpack_addr(self->primary_group_addr);
    u8 *pkt = dl_unpack_addr(primary->pkt_addr);
    u8 *hdr = dl_unpack_addr(primary->hdr_addr);
    s32 i;

    if (pkt == NULL) {
        return 0;
    }
    for (i = 0; i < (s32)primary->mesh_count; i++) {
        u32 total = (u32)dl_read_u16(hdr, 0x70) << 4;
        u32 rem = total - 0x18U;

        dl_set_pkt_bit20(pkt, 0x0C, val_b);
        pkt += 0x18;
        while (rem >= 0x15U) {
            u32 sub_cnt = dl_read_u32(pkt, 0x04);
            u32 step = (sub_cnt << 4) + 0x14U;

            pkt += step;
            rem -= step;
            dl_set_pkt_bit20(pkt, 0x04, val_b);
            rem -= 0x14U;
            pkt += 0x14;
        }
        pkt = dl_align16(pkt);
        hdr += 0xF0;
    }
    return 0;
}

f32 Render_ProcessStep_064(void *obj_a, f32 scalar_a, f32 scalar_b) {
    MichDlModelNode *self = obj_a;
    MichDlSlotTable *slot_tbl = dl_unpack_addr(self->slot_table_addr);
    u8 *raw = obj_a;
    void *fp_raw = raw + (g_RenderViewContext * 0x1C0) + 0x88;
    MichDlFogParams *fp = fp_raw;
    s32 i;

    fp->fog_scale = 255.0f / (scalar_a - scalar_b);
    fp->fog_bias = (255.0f * scalar_b) / (scalar_b - scalar_a);

    for (i = 0; i < (s32)slot_tbl->count_0a; i++) {
        Render_ProcessStep_064(dl_unpack_addr(self->child_nodes[i]), scalar_a, scalar_b);
    }
    return 0.0f;
}

void Render_ProcessStep_065(void *obj_a) {
    MichDlModelNode *self = obj_a;
    MichDlMeshGroup *primary = dl_unpack_addr(self->primary_group_addr);
    u8 *pkt = dl_unpack_addr(primary->pkt_addr);
    u8 *hdr = dl_unpack_addr(primary->hdr_addr);
    s32 i;

    if (pkt == NULL) {
        return;
    }
    for (i = 0; i < (s32)primary->mesh_count; i++) {
        u32 total = (u32)dl_read_u16(hdr, 0x20) << 4;
        u32 rem = total - 0x48U;

        pkt += 0x48;
        while (rem >= 0x15U) {
            u32 sub_cnt = dl_read_u32(pkt, 0x04);
            u8 *sub = pkt + 0x14;
            u32 j;

            for (j = 0; j < sub_cnt; j++) {
                Anim_ProcessStep_047(sub + 0x20, 0, 0, 0, 0.0f, 0.0f);
                sub += 0x40;
            }
            rem -= 0x14U + (sub_cnt << 6);
            pkt += (sub_cnt << 6) + 0x14U;
            rem -= 0x44U;
            pkt += 0x44;
        }
        pkt = dl_align16(pkt);
        hdr += 0x40;
    }
}

void Render_ProcessStep_066(void *obj_a) {
    MichDlModelNode *self = obj_a;
    MichDlMeshGroup *primary = dl_unpack_addr(self->primary_group_addr);
    u8 *pkt = dl_unpack_addr(primary->pkt_addr);
    u8 *hdr = dl_unpack_addr(primary->hdr_addr);
    s32 i;

    if (pkt == NULL) {
        return;
    }
    for (i = 0; i < (s32)primary->mesh_count; i++) {
        u32 total = (u32)dl_read_u16(hdr, 0x20) << 4;
        u32 rem = total - 0x18U;

        pkt += 0x18;
        while (rem >= 0x15U) {
            u32 sub_cnt = dl_read_u32(pkt, 0x04);
            u8 *sub = pkt + 0x14;
            u32 j;

            for (j = 0; j < sub_cnt; j++) {
                Anim_ProcessStep_047(sub + 0x20, 0, 0, 0, g_RenderGpState_005, g_RenderGpState_006);
                sub += 0x30;
            }
            rem -= 0x14U + (sub_cnt * 0x30U);
            pkt += (sub_cnt * 0x30U) + 0x14U;
            rem -= 0x14U;
            pkt += 0x14;
        }
        pkt = dl_align16(pkt);
        hdr += 0x40;
    }
}

s32 Render_ProcessStep_067(void *obj_a) {
    MichDlModelNode *self = obj_a;
    s32 *group_pair = dl_unpack_addr(self->primary_group_addr);
    MichDlMeshGroup *grp_hdr = dl_unpack_addr(self->primary_group_addr);
    s32 slot_idx;

    if (dl_unpack_addr(group_pair[2]) == NULL) {
        return 0;
    }
    for (slot_idx = 0; slot_idx < 2; slot_idx++) {
        u8 *hdr = dl_unpack_addr(group_pair[slot_idx]);
        s32 i;

        for (i = 0; i < (s32)grp_hdr->mesh_count; i++) {
            dl_transform_rgb_slot(hdr, 0x60);
            dl_transform_rgb_slot(hdr, 0xC0);
            hdr += 0xF0;
        }
    }
    return 0;
}

void Render_ProcessStep_068(void *obj_a, s32 val_b) {
    MichDlModelNode *self = obj_a;
    MichDlSlotTable *slot_tbl = dl_unpack_addr(self->slot_table_addr);
    MichDlMeshGroup *primary = dl_unpack_addr(self->primary_group_addr);
    MichDlMeshGroup *extras;
    s32 i;

    dl_walk_group_bits34(primary, val_b);
    if (self->extra_count != 0) {
        extras = dl_unpack_addr(self->extra_groups_addr);
        for (i = 0; i < (s32)self->extra_count; i++) {
            dl_walk_group_bits34(&extras[i], val_b);
        }
    }
    for (i = 0; i < (s32)slot_tbl->count_0a; i++) {
        Render_ProcessStep_068(dl_unpack_addr(self->child_nodes[i]), val_b);
    }
}

void Render_ProcessStep_069(void *obj_a, s32 val_b, f32 scalar_a) {
    MichDlModelNode *self = obj_a;
    MichDlSlotTable *slot_tbl = dl_unpack_addr(self->slot_table_addr);
    MichDlMeshGroup *primary = dl_unpack_addr(self->primary_group_addr);
    MichDlMeshGroup *extras;
    s32 i;

    dl_walk_group_write_f32(primary, scalar_a);
    if (self->extra_count != 0) {
        extras = dl_unpack_addr(self->extra_groups_addr);
        for (i = 0; i < (s32)self->extra_count; i++) {
            dl_walk_group_write_f32(&extras[i], scalar_a);
        }
    }
    if (val_b != 0) {
        for (i = 0; i < (s32)slot_tbl->count_0a; i++) {
            Render_ProcessStep_069(dl_unpack_addr(self->child_nodes[i]), 1, scalar_a);
        }
    }
}

void Render_ProcessStep_070(void *obj_a, s32 val_b, s32 val_c) {
    MichDlModelNode *self = obj_a;
    MichDlSlotTable *slot_tbl = dl_unpack_addr(self->slot_table_addr);
    MichDlMeshGroup *primary = dl_unpack_addr(self->primary_group_addr);
    MichDlMeshGroup *extras;
    s32 i;

    dl_walk_group_write_s32(primary, val_b);
    if (self->extra_count != 0) {
        extras = dl_unpack_addr(self->extra_groups_addr);
        for (i = 0; i < (s32)self->extra_count; i++) {
            dl_walk_group_write_s32(&extras[i], val_b);
        }
    }
    if (val_c != 0) {
        for (i = 0; i < (s32)slot_tbl->count_0a; i++) {
            Render_ProcessStep_070(dl_unpack_addr(self->child_nodes[i]), val_b, 1);
        }
    }
}

void Render_ProcessStep_071(void *obj_a, s32 val_b) {
    MichDlModelNode *self = obj_a;
    MichDlSlotTable *slot_tbl = dl_unpack_addr(self->slot_table_addr);
    MichDlMeshGroup *grp = dl_unpack_addr(slot_tbl->group_18_addr);
    u8 *pkt = dl_unpack_addr(grp->pkt_addr);
    s32 *hdr_ptrs = dl_unpack_addr(grp->hdr_addr);
    s32 i;

    if (pkt == NULL) {
        return;
    }
    for (i = 0; i < (s32)grp->mesh_count; i++) {
        u8 *hdr = dl_unpack_addr(hdr_ptrs[i]);
        u32 sub_groups = dl_read_u32(hdr, 0x04);
        u8 *entry = hdr + 0xB0;
        u32 k;

        for (k = 0; k < sub_groups; k++) {
            u32 total = (u32)dl_read_u16(entry, 0x30) << 4;
            u32 rem = total - 0x48U;

            dl_set_pkt_bit20(pkt, 0x3C, val_b);
            pkt += 0x48;
            while (rem >= 0x15U) {
                u32 sub_cnt = dl_read_u32(pkt, 0x04);
                u32 step = (sub_cnt << 6) + 0x14U;

                pkt += step;
                rem -= step;
                dl_set_pkt_bit20(pkt, 0x34, val_b);
                rem -= 0x44U;
                pkt += 0x44;
            }
            pkt = dl_align16(pkt);
            entry += 0x40;
        }
    }
}

void Render_ProcessStep_072(void *obj_a, s32 val_b, s32 val_c, s32 val_d) {
    MichDlModelNode *self = obj_a;
    MichDlSlotTable *slot_tbl = dl_unpack_addr(self->slot_table_addr);
    MichDlMeshGroup *grp = dl_unpack_addr(slot_tbl->group_18_addr);
    u8 *pkt = dl_unpack_addr(grp->pkt_addr);
    s32 *hdr_ptrs = dl_unpack_addr(grp->hdr_addr);
    s32 i;

    (void)val_c;
    (void)val_d;
    if (pkt == NULL) {
        return;
    }
    for (i = 0; i < (s32)grp->mesh_count; i++) {
        u8 *hdr = dl_unpack_addr(hdr_ptrs[i]);
        u32 sub_groups = dl_read_u32(hdr, 0x04);
        u8 *entry = hdr + 0xB0;
        u32 k;

        for (k = 0; k < sub_groups; k++) {
            u32 total = (u32)dl_read_u16(entry, 0x30) << 4;
            u32 rem = total - 0x48U;

            dl_set_pkt_bits34(pkt, 0x1C, val_b);
            pkt += 0x48;
            while (rem >= 0x15U) {
                u32 sub_cnt = dl_read_u32(pkt, 0x04);
                u32 step = (sub_cnt << 6) + 0x14U;

                pkt += step;
                rem -= step;
                dl_set_pkt_bits34(pkt, 0x14, val_b);
                rem -= 0x44U;
                pkt += 0x44;
            }
            pkt = dl_align16(pkt);
            entry += 0x40;
        }
    }
}
