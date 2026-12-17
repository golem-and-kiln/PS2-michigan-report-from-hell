/* GMF model scene group management, instance state machine, and node relocation. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "render/gmf_models.h"
#include "sdk/ee_sdk.h"
#include "game_protos.h"

static void *gmf_unpack_ptr(s32 addr_val) {
    uintptr_t raw = (uintptr_t)(u32)addr_val;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static s32 gmf_pack_ptr(const void *ptr) {
    uintptr_t raw = 0;

    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)(u32)raw;
}

static u32 gmf_pack_rgba_bytes(u32 base_val, const u8 bytes[4]) {
    base_val = (base_val & GMF_MASK_BYTE0) | (u32)bytes[0];
    base_val = (base_val & GMF_MASK_BYTE1) | ((u32)bytes[1] << 8);
    base_val = (base_val & GMF_MASK_BYTE2) | ((u32)bytes[2] << 16);
    base_val = (base_val & GMF_MASK_BYTE3) | ((u32)bytes[3] << 24);
    return base_val;
}

static void gmf_reloc_mesh_sub_v3(MichGmfMeshHdr *hdr, s32 base_addr, MichGmfNodeObj *node) {
    s32 ctx_idx;

    for (ctx_idx = 0; ctx_idx < 2; ctx_idx++) {
        if (hdr->sub_ptrs_00[ctx_idx] == 0) {
            continue;
        }
        hdr->sub_ptrs_00[ctx_idx] += base_addr;
        {
            s32 ctx_buf = gmf_pack_ptr(&node->ctx_40[ctx_idx].data[0x40]);
            MichGmfMeshSubV3 *sub = gmf_unpack_ptr(hdr->sub_ptrs_00[ctx_idx]);
            s32 sub_addr = hdr->sub_ptrs_00[ctx_idx];
            s32 i;

            for (i = 0; i < (s32)hdr->count_0c; i++) {
                sub[i].offset_00 += sub_addr;
                sub[i].ctx_ptr_14 = ctx_buf;
                sub[i].offset_74 += base_addr;
                sub[i].offset_d4 += base_addr;
                sub[i].tag_28 = GMF_VIF_NOP_TAG;
                sub[i].tag_88 = GMF_VIF_NOP_TAG;
                sub_addr += (s32)sizeof(MichGmfMeshSubV3);
            }
        }
    }
}

static void gmf_reloc_mesh_sub_v0(MichGmfMeshHdr *hdr, s32 base_addr, MichGmfNodeObj *node) {
    s32 ctx_idx;

    for (ctx_idx = 0; ctx_idx < 2; ctx_idx++) {
        if (hdr->sub_ptrs_00[ctx_idx] == 0) {
            continue;
        }
        hdr->sub_ptrs_00[ctx_idx] += base_addr;
        {
            s32 ctx_buf = gmf_pack_ptr(&node->ctx_40[ctx_idx].data[0x40]);
            MichGmfMeshSubV0 *sub = gmf_unpack_ptr(hdr->sub_ptrs_00[ctx_idx]);
            s32 sub_addr = hdr->sub_ptrs_00[ctx_idx];
            s32 i;

            for (i = 0; i < (s32)hdr->count_0c; i++) {
                sub[i].offset_00 += sub_addr;
                sub[i].ctx_ptr_14 = ctx_buf;
                sub[i].offset_24 += base_addr;
                sub_addr += (s32)sizeof(MichGmfMeshSubV0);
            }
        }
    }
}

static void gmf_mask_unaligned_u32(u8 *buf, s32 offset, u32 clear_mask, u32 set_bits) {
    u32 val = 0;

    memcpy(&val, &buf[offset], sizeof(val));
    val = (val & clear_mask) | set_bits;
    memcpy(&buf[offset], &val, sizeof(val));
}

static void gmf_write_u32_at(u8 *buf, s32 offset, u32 val) {
    memcpy(&buf[offset], &val, sizeof(val));
}

static void gmf_write_u16_at(u8 *buf, s32 offset, u16 val) {
    memcpy(&buf[offset], &val, sizeof(val));
}

static void gmf_init_node_tag_pair(MichGmfNodeObj *node) {
    s32 ctx_idx;

    for (ctx_idx = 0; ctx_idx < 2; ctx_idx++) {
        u8 *d = node->ctx_40[ctx_idx].data;

        gmf_mask_unaligned_u32(d, 0x1A2, GMF_TAG_CLEAR_10BIT, 0U);
        gmf_mask_unaligned_u32(d, 0x1A3, GMF_TAG_CLEAR_BITS2_3, 0U);
        gmf_mask_unaligned_u32(d, 0x1A3, GMF_TAG_CLEAR_BITS4_6, GMF_TAG_SET_CTX_A);
        gmf_mask_unaligned_u32(d, 0x1A3, GMF_TAG_CLEAR_BIT7, 0U);
        gmf_write_u32_at(d, 0x1A8, 0U);
        gmf_write_u16_at(d, 0x1B0, 0U);

        gmf_mask_unaligned_u32(d, 0x1B2, GMF_TAG_CLEAR_10BIT, 0U);
        gmf_mask_unaligned_u32(d, 0x1B3, GMF_TAG_CLEAR_BITS2_3, 0U);
        gmf_mask_unaligned_u32(d, 0x1B3, GMF_TAG_CLEAR_BITS4_6, GMF_TAG_SET_CTX_B);
        gmf_mask_unaligned_u32(d, 0x1B3, GMF_TAG_CLEAR_BIT7, 0U);
        gmf_write_u32_at(d, 0x1B4, 0U);
        gmf_write_u32_at(d, 0x1BC, 0U);
        gmf_write_u32_at(d, 0x1B8, 0U);
    }
}

static s32 gmf_get_tex_clut_info(s32 tex_handle, s32 *out_clut_addr) {
    MichGmfTexInfo *tex = gmf_unpack_ptr(tex_handle);
    u32 fmt = tex->flags_0c & 0x3FU;

    if (fmt == GMF_TEX_FMT_PSMCT32 || fmt == GMF_TEX_FMT_PSMCT24) {
        s32 info_addr = Core_GetOrSetField_027(tex_handle);
        MichGmfTexInfo *info = gmf_unpack_ptr(info_addr);
        u64 dims = info->dims_30;
        u32 w = (u32)(dims & GMF_TEX_DIM_MASK);
        u32 h = (u32)((dims >> 32) & GMF_TEX_DIM_MASK);

        *out_clut_addr = info_addr;
        return (s32)(w * h);
    }
    if (fmt == GMF_TEX_FMT_PSMT8) {
        *out_clut_addr = Core_UpdateHelper_032(tex);
        return 0x100;
    }
    if (fmt == GMF_TEX_FMT_PSMT4) {
        *out_clut_addr = Core_UpdateHelper_032(tex);
        return 0x10;
    }
    return 0;
}

static s32 gmf_process_active_instance(MichGmfInstanceObj *inst) {
    MichGmfArchiveObj *arch;

    if ((inst->flags_0c & 2U) != 0U) {
        inst->state_00 = 3;
        inst->flags_0c &= GMF_MASK_INST_BIT1;
        return 1;
    }

    arch = gmf_unpack_ptr(inst->arch_20);
    if ((s16)arch->count_0a > 0) {
        u16 i;

        for (i = 0; i < arch->count_0a; i++) {
            Camera_ProcessStep_004(gmf_unpack_ptr(arch->entries_40[i]));
        }
    }

    if (arch->count_26 != 0U) {
        MichGmfArchiveRefItem *items = gmf_unpack_ptr(arch->ref_items_28);
        u16 i;

        for (i = 0; i < arch->count_26; i++) {
            Core_ProcessStep_072(gmf_unpack_ptr(items[i].target_obj_08), 0, 0, 0, 0);
        }
    }

    if (Render_GetOrSetField_003(inst) != 0) {
        s32 tex_count = Render_UpdateHelper_016(inst);
        u8 *copy_src = gmf_unpack_ptr(inst->tex_nodes_bc);
        s32 clut_addr = 0;
        s32 entry_count = 0;
        s32 i;

        Render_UpdateHelper_008(inst, 0);
        for (i = 0; i < tex_count; i++) {
            s32 tex_handle = Render_UpdateHelper_015(inst, i);
            s32 j;

            entry_count = gmf_get_tex_clut_info(tex_handle, &clut_addr);
            if (Render_GetOrSetField_002(inst) != 0) {
                memcpy(gmf_unpack_ptr(clut_addr), copy_src, GMF_NODE_CTX_SIZE);
            } else {
                MichGmfClutBlock *clut = gmf_unpack_ptr(clut_addr);

                for (j = 0; j < entry_count; j++) {
                    Anim_ProcessStep_046(&clut->entries[j], g_RenderGpState_005, g_RenderGpState_006);
                }
            }
            copy_src += GMF_NODE_CTX_SIZE;
        }
        FlushCache(0);
        Render_ProcessStep_054(gmf_pack_ptr(inst));
    }

    return 1;
}

static s32 gmf_release_instance(MichGmfInstanceObj *inst) {
    MichGmfArchiveObj *arch = gmf_unpack_ptr(inst->arch_20);

    if (arch != NULL) {
        if (((inst->flags_0c >> 19) & 1U) != 0U && arch->reserved_18[4] != 0) {
            /* Free arch+0x1C resource if present. */
            s32 handle_1c = 0;

            memcpy(&handle_1c, &arch->reserved_18[4], sizeof(handle_1c));
            if (handle_1c != 0) {
                Boot_ProcessStep_009(handle_1c);
            }
            memset(&arch->reserved_18[4], 0, sizeof(s32));
        }
        if ((inst->flags_0c & 1U) != 0U) {
            Boot_ProcessStep_009(inst->arch_20);
        }
        inst->flags_0c &= GMF_MASK_INST_BIT0;
    }

    if (inst->tex_nodes_bc != 0) {
        Boot_ProcessStep_009(inst->tex_nodes_bc);
        inst->tex_nodes_bc = 0;
    }

    Anim_ProcessStep_045(0);
    inst->arch_20 = 0;
    inst->archive_src_14 = 0;
    inst->archive_id_18 = -1;
    inst->load_handle_1c = -1;
    inst->extra_id_a8 = -1;
    inst->extra_handle_ac = -1;
    Render_UpdateHelper_007(inst, 0);
    inst->state_00 = 0;
    return 1;
}

s32 Render_ProcessStep_012(void *obj_a, s32 val_b) {
    MichGmfGroupObj *grp = obj_a;
    MichGmfViewBuf *view_buf = gmf_unpack_ptr(val_b);
    MichGmfTexCtx *tex_ctx;
    u64 f24_bits;
    u64 prim_bits;

    if ((grp->flags_10 & 1U) == 0U) {
        return 0;
    }

    tex_ctx = &grp->tex_ctx[g_RenderViewContext];
    f24_bits = (u64)((u32)grp->tex_tbp_24 & 0x3FFFU);
    tex_ctx->tag_20 = (tex_ctx->tag_20 & GMF_MASK_LOWER_14_HI32) | (f24_bits << 32);
    tex_ctx->tag_80 = (tex_ctx->tag_80 & GMF_MASK_LOWER_14) | f24_bits;
    tex_ctx->tag_200 = (tex_ctx->tag_200 & GMF_MASK_LOWER_14) | f24_bits;

    prim_bits = ((g_RenderGpState_004 & 8) != 0) ? GMF_GS_PRIM_ALPHA : GMF_GS_PRIM_OPAQUE;
    tex_ctx->tag_190 = (tex_ctx->tag_190 & GMF_MASK_GS_PRIM_BITS) | (prim_bits << 47);
    tex_ctx->tag_2d0 = (tex_ctx->tag_2d0 & GMF_MASK_GS_PRIM_BITS) | (prim_bits << 47);

    tex_ctx->tag_90 = (tex_ctx->tag_90 & GMF_MASK_ALPHA_BITS) | ((u64)grp->alpha_30 << 4);
    tex_ctx->rgba_c0 = gmf_pack_rgba_bytes(tex_ctx->rgba_c0, grp->color_a);
    tex_ctx->tag_210 = (tex_ctx->tag_210 & GMF_MASK_ALPHA_BITS) | ((u64)grp->alpha_30 << 4);
    tex_ctx->rgba_220 = gmf_pack_rgba_bytes(tex_ctx->rgba_220, grp->color_b);

    return Core_ProcessStep_076(gmf_pack_ptr(view_buf->queue_890), gmf_pack_ptr(tex_ctx), 0);
}

s32 Render_ProcessStep_013(void *obj_a) {
    MichGmfGroupObj *grp = obj_a;
    void *buf_raw = g_RenderBuffer_008;
    MichGmfViewBuf *view_bufs = buf_raw;
    MichGmfViewBuf *view_buf;
    MichGmfCtx90 *ctx90;
    MichGmfCtx1070 *ctx1070;
    MichGmfInstanceObj *inst;

    if (grp->state_04 != 2) {
        return 0;
    }

    WaitSema(grp->sema_0c);
    grp->active_slot_74 = -1;

    view_buf = &view_bufs[g_RenderViewContext];
    ctx90 = &grp->ctx_90[g_RenderViewContext];
    ctx1070 = &grp->ctx_1070[g_RenderViewContext];

    for (inst = gmf_unpack_ptr(grp->child_head_14); inst != NULL; inst = gmf_unpack_ptr(inst->next_c4)) {
        Render_ProcessStep_080(inst, grp->fade_param_64, grp->fade_param_68);
    }

    Render_ProcessStep_014(grp, gmf_pack_ptr(view_buf));
    Render_ProcessStep_012(grp, gmf_pack_ptr(view_buf));
    Render_ProcessStep_015(grp, gmf_pack_ptr(view_buf));

    Core_ProcessStep_076(gmf_pack_ptr(view_buf->queue_870), gmf_pack_ptr(ctx90), 0);
    for (inst = gmf_unpack_ptr(grp->child_head_14); inst != NULL; inst = gmf_unpack_ptr(inst->next_c4)) {
        Render_ProcessStep_043(inst);
    }
    Core_ProcessStep_076(gmf_pack_ptr(view_buf->queue_870), gmf_pack_ptr(ctx90->body), 0);

    Core_ProcessStep_076(gmf_pack_ptr(view_buf->queue_910), gmf_pack_ptr(ctx1070), 0);
    for (inst = gmf_unpack_ptr(grp->child_head_14); inst != NULL; inst = gmf_unpack_ptr(inst->next_c4)) {
        Render_ProcessStep_044(inst);
    }
    Core_ProcessStep_076(gmf_pack_ptr(view_buf->queue_910), gmf_pack_ptr(ctx1070->body), 0);

    for (inst = gmf_unpack_ptr(grp->child_head_14); inst != NULL; inst = gmf_unpack_ptr(inst->next_c4)) {
        Render_ProcessStep_045(inst);
    }

    Render_ProcessStep_010(grp, gmf_pack_ptr(view_buf));
    return SignalSema(grp->sema_0c);
}

s32 Render_ProcessStep_014(void *obj_a, s32 val_b) {
    MichGmfGroupObj *grp = obj_a;
    MichGmfViewBuf *view_buf = gmf_unpack_ptr(val_b);
    MichGmfCtx8F0 *ctx8f0 = &grp->ctx_8f0[g_RenderViewContext];
    MichGmfNodeObj *node = gmf_unpack_ptr(grp->node_head_60);

    while (node != NULL) {
        MichGmfInstanceObj *inst = gmf_unpack_ptr(node->inst_3e4);
        MichGmfArchiveObj *arch = gmf_unpack_ptr(inst->arch_20);

        if ((arch->flags_10 & 1U) != 0U) {
            if (((node->flags_0c >> 22) & 7U) != 3U) {
                node->flags_0c = (node->flags_0c & GMF_MASK_NODE_MODE) | (1U << 22);
            }
            Render_ProcessStep_031(node->inst_3e4, node, 0, 0, 0, 0, 0, 0);
        }
        node = gmf_unpack_ptr(node->next_3fc);
    }

    return Core_ProcessStep_076(gmf_pack_ptr(view_buf->queue_8f0), gmf_pack_ptr(ctx8f0), 0);
}

void Render_ProcessStep_015(void *obj_a, s32 val_b) {
    MichGmfGroupObj *grp = obj_a;
    MichGmfViewBuf *view_buf = gmf_unpack_ptr(val_b);
    MichGmfCtxCF0 *ctxcf0 = &grp->ctx_cf0[g_RenderViewContext];
    MichGmfCtx9B0 *ctx9b0 = &grp->ctx_9b0[g_RenderViewContext];
    MichGmfInstanceObj *inst = gmf_unpack_ptr(grp->child_head_14);
    s32 active_count = 0;

    while (inst != NULL) {
        if (inst->state_00 == 1) {
            MichGmfArchiveObj *arch = gmf_unpack_ptr(inst->arch_20);

            if (arch->mode_08 == 3U) {
                Render_ProcessStep_042(inst);
                if ((arch->flags_10 & 1U) != 0U) {
                    active_count++;
                }
            }
        }
        inst = gmf_unpack_ptr(inst->next_c4);
    }

    if (active_count != 0) {
        Core_ProcessStep_076(gmf_pack_ptr(view_buf->queue_850), gmf_pack_ptr(ctxcf0), 0);
        Core_ProcessStep_076(gmf_pack_ptr(view_buf->queue_830), gmf_pack_ptr(ctx9b0), 0);
        Core_ProcessStep_076(gmf_pack_ptr(view_buf->queue_8d0), gmf_pack_ptr(ctxcf0->body), 0);
        Core_ProcessStep_076(gmf_pack_ptr(view_buf->queue_8b0), gmf_pack_ptr(ctx9b0->body), 0);
    }
}

s32 Render_UpdateHelper_004(s32 val_a) {
    void *grp_obj = gmf_unpack_ptr(val_a);

    if (g_ActorBuffer_001 == 0) {
        Anim_ProcessStep_048(grp_obj);
    }
    Anim_ProcessStep_049(grp_obj);
    Anim_ProcessStep_050(grp_obj);
    Anim_ProcessStep_051(grp_obj);
    return Render_ProcessStep_013(grp_obj);
}

s32 Render_GetOrSetField_001(void *obj_a, s32 val_b, s32 val_c, s32 val_d) {
    MichGmfGroupObj *grp = obj_a;

    grp->param_a_6c = (s8)val_b;
    grp->param_b_6e = (s8)val_c;
    grp->param_c_6d = (s8)val_d;
    return 1;
}

s32 Render_ProcessStep_016(void *obj_a, s32 val_b) {
    MichGmfGroupObj *grp = obj_a;
    MichGmfInstanceObj *inst = gmf_unpack_ptr(val_b);

    WaitSema(grp->sema_0c);
    if (inst->owner_c8 != 0) {
        if ((Render_ProcessStep_017(gmf_unpack_ptr(inst->owner_c8), val_b) & 0xFF) == 0) {
            return 0;
        }
    }

    inst->owner_c8 = gmf_pack_ptr(grp);
    if (grp->child_head_14 == 0) {
        grp->child_head_14 = val_b;
        grp->child_tail_18 = val_b;
        inst->prev_c0 = 0;
        inst->next_c4 = 0;
    } else {
        MichGmfInstanceObj *tail = gmf_unpack_ptr(grp->child_tail_18);

        inst->prev_c0 = grp->child_tail_18;
        tail->next_c4 = val_b;
        inst->next_c4 = 0;
        grp->child_tail_18 = val_b;
    }

    SignalSema(grp->sema_0c);
    return 1;
}

s32 Render_UpdateHelper_005(void *obj_a, s32 val_b) {
    MichGmfGroupObj *grp = obj_a;
    s32 res;

    WaitSema(grp->sema_0c);
    res = Anim_UpdateHelper_001(grp->anim_ctx_50, gmf_unpack_ptr(val_b)) & 0xFF;
    SignalSema(grp->sema_0c);
    return res;
}

s32 Render_ProcessStep_017(void *obj_a, s32 val_b) {
    MichGmfGroupObj *grp = obj_a;
    MichGmfInstanceObj *inst = gmf_unpack_ptr(val_b);
    MichGmfInstanceObj *cur;

    WaitSema(grp->sema_0c);
    if (grp->active_child_7c == val_b) {
        grp->active_child_7c = 0;
    }

    if (inst->prev_c0 != 0) {
        MichGmfInstanceObj *prev = gmf_unpack_ptr(inst->prev_c0);

        prev->next_c4 = inst->next_c4;
    } else if (grp->child_head_14 == val_b) {
        grp->child_head_14 = inst->next_c4;
    }

    if (inst->next_c4 != 0) {
        MichGmfInstanceObj *next = gmf_unpack_ptr(inst->next_c4);

        next->prev_c0 = inst->prev_c0;
    } else if (grp->child_tail_18 == val_b) {
        grp->child_tail_18 = inst->prev_c0;
    }

    for (cur = gmf_unpack_ptr(grp->child_head_14); cur != NULL; cur = gmf_unpack_ptr(cur->next_c4)) {
        Render_ProcessStep_052(cur, val_b);
    }

    inst->owner_c8 = 0;
    SignalSema(grp->sema_0c);
    return 1;
}

s32 Render_ProcessStep_018(void *obj_a, s32 val_b) {
    MichGmfGroupObj *grp = obj_a;
    MichGmfSubLinkObj *sub = gmf_unpack_ptr(val_b);

    WaitSema(grp->sema_0c);
    if (sub != NULL) {
        grp->link_34 = val_b;
        sub->owner_10 = gmf_pack_ptr(grp);
    } else {
        MichGmfSubLinkObj *old_sub = gmf_unpack_ptr(grp->link_34);

        if (old_sub != NULL) {
            old_sub->owner_10 = 0;
        }
        grp->link_34 = 0;
    }
    SignalSema(grp->sema_0c);
    return 1;
}

s32 Render_ProcessStep_019(void *obj_a, s32 val_b) {
    MichGmfGroupObj *grp = obj_a;
    MichGmfInstanceObj *cur;
    s32 count = 0;

    WaitSema(grp->sema_0c);
    for (cur = gmf_unpack_ptr(grp->child_head_14); cur != NULL; cur = gmf_unpack_ptr(cur->next_c4)) {
        if (Render_ProcessStep_053(cur, val_b) < 0) {
            count++;
        }
    }
    SignalSema(grp->sema_0c);
    return count;
}

s32 Render_UpdateHelper_006(void *obj_a) {
    MichGmfGroupObj *grp = obj_a;
    MichGmfInstanceObj *inst = gmf_unpack_ptr(grp->active_child_7c);

    if (inst != NULL && inst->state_00 == 1) {
        MichGmfArchiveObj *arch = gmf_unpack_ptr(inst->arch_20);

        return arch->ready_flag_2c;
    }
    return 0;
}

s32 Render_UpdateHelper_007(void *obj_a, s32 val_b) {
    MichGmfInstanceObj *inst = obj_a;

    inst->flags_0c = (inst->flags_0c & GMF_MASK_INST_BIT22) | (((u32)val_b & 1U) << 22);
    return 0;
}

s32 Render_UpdateHelper_008(void *obj_a, s32 val_b) {
    MichGmfInstanceObj *inst = obj_a;

    inst->flags_0c = (inst->flags_0c & GMF_MASK_INST_BIT21) | (((u32)val_b & 1U) << 21);
    return 0;
}

s32 Render_ProcessStep_020(void *obj_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e, s32 val_f, s32 val_g) {
    MichGmfInstanceObj *inst = obj_a;

    (void)val_b;
    (void)val_c;
    (void)val_d;
    (void)val_e;
    (void)val_f;
    (void)val_g;

    inst->state_00 = 0;
    inst->sub_state_04 = 0;
    inst->alpha_scale_08 = 0x80;
    inst->arch_20 = 0;
    inst->prev_c0 = 0;
    inst->next_c4 = 0;
    inst->owner_c8 = 0;
    inst->chain_tail_cc = 0;
    inst->archive_src_14 = 0;
    inst->archive_id_18 = -1;
    inst->load_handle_1c = -1;
    inst->extra_id_a8 = -1;
    inst->extra_handle_ac = -1;
    inst->aux_param_a_b0 = 0;
    inst->aux_param_b_b4 = 0;
    inst->aux_mode_b8 = 0;

    inst->flags_0c = 0U;
    inst->flags_0c = (inst->flags_0c & GMF_MASK_INST_BIT7) | 0x80U;
    inst->flags_0c = (inst->flags_0c & GMF_MASK_INST_BIT3) | 0x8U;
    inst->flags_0c = (inst->flags_0c & GMF_MASK_INST_BIT8) | 0x100U;
    inst->flags_0c = (inst->flags_0c & GMF_MASK_INST_BIT4) | 0x10U;

    inst->vec_90.x = 0.0f;
    inst->vec_90.y = 0.0f;
    inst->vec_90.z = 0.0f;
    inst->vec_80.x = 0.0f;
    inst->vec_80.y = 0.0f;
    inst->vec_80.z = 0.0f;
    inst->vec_80.w = 0.0f;
    inst->scale_9c.x = 1.0f;
    inst->scale_9c.y = 1.0f;
    inst->scale_9c.z = 1.0f;

    inst->draw_flags_70 = 0;
    inst->anim_sub_76 = 0;
    inst->float_78 = -1.0f;
    inst->anim_slot_74 = -1;
    return 1;
}

s32 Render_UpdateHelper_009(void *obj_a, s32 val_b) {
    MichGmfInstanceObj *inst = obj_a;

    if (inst->state_00 != 0) {
        return 0;
    }
    inst->flags_0c &= GMF_MASK_INST_BIT0;
    inst->archive_src_14 = 0;
    inst->archive_id_18 = -1;
    inst->load_handle_1c = -1;
    inst->arch_20 = val_b;
    inst->state_00 = 2;
    inst->sub_state_04 = 2;
    return 1;
}

s32 Render_UpdateHelper_010(void *obj_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e, s32 val_f) {
    MichGmfInstanceObj *inst = obj_a;

    (void)val_d;
    (void)val_e;
    (void)val_f;

    if (inst->state_00 != 0) {
        return 0;
    }
    inst->flags_0c = (inst->flags_0c & GMF_MASK_INST_BIT0) | 1U;
    inst->archive_src_14 = val_b;
    inst->archive_id_18 = val_c;
    inst->load_handle_1c = -1;
    inst->arch_20 = 0;
    inst->state_00 = 4;
    inst->sub_state_04 = 0;
    return 1;
}

s32 Render_ProcessStep_021(void *obj_a, s32 val_b) {
    MichGmfInstanceObj *inst = obj_a;

    (void)val_b;

    switch (inst->state_00) {
        case -3:
        case -2:
        case -1:
        case 1:
            inst->flags_0c = (inst->flags_0c & GMF_MASK_INST_BIT1) | 2U;
            return 1;
        case 0:
            return 1;
        default:
            return 0;
    }
}

s32 Render_ProcessStep_022(void *obj_a) {
    MichGmfInstanceObj *inst = obj_a;

    switch (inst->state_00) {
        case 1:
            return gmf_process_active_instance(inst);
        case 2: {
            s32 res = Render_ProcessStep_026(inst, 0);

            if (res == 0) {
                return 0;
            }
            if (res != 1) {
                inst->state_00 = res;
                return 1;
            }
            inst->state_00 = 1;
            if (inst->owner_c8 != 0) {
                MichGmfArchiveObj *arch = gmf_unpack_ptr(inst->arch_20);

                if (arch->ready_flag_2c != 0) {
                    MichGmfGroupObj *owner = gmf_unpack_ptr(inst->owner_c8);

                    if (owner->active_child_7c == 0) {
                        owner->active_child_7c = gmf_pack_ptr(inst);
                    }
                }
            }
            if (inst->extra_id_a8 >= 0) {
                inst->state_00 = 5;
                inst->sub_state_04 = 0;
            }
            return 1;
        }
        case 3:
            return gmf_release_instance(inst);
        case 4:
            if (inst->sub_state_04 == 0) {
                if (inst->archive_src_14 != 0) {
                    s32 h = Core_ProcessStep_063(gmf_unpack_ptr(inst->archive_src_14), inst->archive_id_18, &inst->arch_20, 0);

                    inst->load_handle_1c = h;
                    if (h >= 0) {
                        inst->sub_state_04 = 1;
                    }
                }
            } else if (inst->sub_state_04 == 1) {
                if (Core_UpdateHelper_016(inst->load_handle_1c) != 0) {
                    inst->state_00 = 2;
                    inst->sub_state_04 = 2;
                }
            }
            return 1;
        case 5:
            if (inst->sub_state_04 == 0) {
                if (inst->archive_src_14 != 0) {
                    MichGmfArchiveObj *arch = gmf_unpack_ptr(inst->arch_20);

                    if (((arch->flags_10 >> 7) & 1U) == 0U) {
                        inst->state_00 = 1;
                        inst->sub_state_04 = 2;
                    } else {
                        s32 h;

                        memset(&arch->reserved_18[4], 0, sizeof(s32));
                        h = Core_ProcessStep_063(gmf_unpack_ptr(inst->archive_src_14), inst->extra_id_a8, &arch->reserved_18[4], 0);
                        inst->extra_handle_ac = h;
                        if (h >= 0) {
                            inst->sub_state_04 = 1;
                        }
                    }
                }
            } else if (inst->sub_state_04 == 1) {
                if (Core_UpdateHelper_016(inst->extra_handle_ac) != 0) {
                    inst->state_00 = 6;
                    inst->sub_state_04 = 2;
                }
            }
            return 1;
        case 6:
            if (Render_UpdateHelper_011(inst) == 1) {
                inst->state_00 = 1;
                return 1;
            }
            return 0;
        case -3:
        case -2:
        case -1:
        case 0:
        default:
            return 1;
    }
}

s32 Render_GetOrSetField_002(void *obj_a) {
    MichGmfInstanceObj *inst = obj_a;

    return (s32)((inst->flags_0c >> 22) & 1U);
}

s32 Render_GetOrSetField_003(void *obj_a) {
    MichGmfInstanceObj *inst = obj_a;

    return (s32)((inst->flags_0c >> 21) & 1U);
}

s32 Render_ProcessStep_023(void *obj_a) {
    MichGmfInstanceObj *inst = obj_a;

    if (inst->state_00 == 1) {
        MichGmfArchiveObj *arch = gmf_unpack_ptr(inst->arch_20);
        u16 i;

        for (i = 0; i < arch->count_0a; i++) {
            Camera_ProcessStep_003(gmf_unpack_ptr(arch->entries_40[i]));
        }
    }
    return 0;
}

void Render_ProcessStep_024(s32 val_a, void *obj_b, s32 val_c) {
    MichGmfRelocBlock *blk = obj_b;

    (void)val_a;

    if (blk->reloc_entries_08 != 0) {
        MichGmfRelocEntry *entries;
        u16 i;

        blk->reloc_entries_08 += val_c;
        entries = gmf_unpack_ptr(blk->reloc_entries_08);
        for (i = 0; i < blk->count_00; i++) {
            entries[i].target_off_04 += blk->reloc_entries_08;
            entries[i].data_off_08 += blk->reloc_entries_08;
        }
    }
    if (blk->reloc_sub_a_0c != 0) {
        blk->reloc_sub_a_0c += val_c;
    }
    if (blk->reloc_sub_b_10 != 0) {
        blk->reloc_sub_b_10 += val_c;
    }
}

s32 Render_ProcessStep_025(s32 val_a, void *obj_b, s32 val_c) {
    MichGmfInstanceObj *inst = gmf_unpack_ptr(val_a);
    MichGmfNodeObj *node = obj_b;
    MichGmfArchiveObj *arch = gmf_unpack_ptr(inst->arch_20);

    node->inst_3e4 = val_a;
    node->draw_param_3d8 = 0;
    node->draw_mask_3dc = 0;
    node->depth_3e8 = (s16)val_c;
    node->slot_idx_3ea = -1;
    node->mesh_group_id_3f4 = -1;
    node->float_404 = -1.0f;
    node->bounds_pad_428 = 0;
    node->bounds_pad_430 = 0;
    node->bounds_pad_42c = 0;
    node->bounds_pad_434 = 0;
    node->scale_factors_43c[0] = 1;
    node->scale_factors_43c[1] = 1;
    node->scale_factors_43c[2] = 1;
    node->node_mode_442 = 0;
    node->extra_flags_3f8 = 0;
    node->next_3fc = 0;

    Render_GetOrSetField_004(&node->vec_28, &node->vec_10);
    Render_GetOrSetField_004(&node->vec_34, &node->vec_1c);
    Render_GetOrSetField_004(&node->vec_410, &node->vec_10);
    Render_GetOrSetField_004(&node->vec_41c, &node->vec_1c);

    if (node->data_3e0 == -1) {
        node->data_3e0 = 0;
    } else {
        MichGmfMeshHdr *hdr;

        node->data_3e0 += arch->base_14;
        hdr = gmf_unpack_ptr(node->data_3e0);
        if (hdr->mesh_sub_08 != 0) {
            hdr->mesh_sub_08 += node->data_3e0;
            if (arch->mode_08 == 3U) {
                gmf_reloc_mesh_sub_v3(hdr, node->data_3e0, node);
            } else {
                gmf_reloc_mesh_sub_v0(hdr, node->data_3e0, node);
            }
        } else {
            gmf_reloc_mesh_sub_v3(hdr, node->data_3e0, node);
        }
    }

    if (node->count_3f6 == 0) {
        node->mesh_hdrs_408 = 0;
    } else {
        MichGmfMeshHdr *items;
        s16 i;

        node->mesh_hdrs_408 += arch->base_14;
        items = gmf_unpack_ptr(node->mesh_hdrs_408);
        for (i = 0; i < node->count_3f6; i++) {
            s32 item_addr = node->mesh_hdrs_408 + (s32)i * (s32)sizeof(MichGmfMeshHdr);

            if (items[i].mesh_sub_08 != 0) {
                items[i].mesh_sub_08 += item_addr;
            }
            if (arch->mode_08 != 3U) {
                gmf_reloc_mesh_sub_v0(&items[i], node->mesh_hdrs_408, node);
            }
        }
    }

    if (((node->flags_0c >> 25) & 1U) == 0U) {
        node->cam_bind_rec_3f0 = 0;
    } else if (node->count_40c == 0U) {
        MichGmfCamBindRecord *rec;

        node->cam_bind_rec_3f0 += arch->base_20;
        rec = gmf_unpack_ptr(node->cam_bind_rec_3f0);
        Render_ProcessStep_024(val_a, rec, node->cam_bind_rec_3f0);
        rec->node_14 = gmf_pack_ptr(node);
    } else {
        MichGmfCamSlot *slots;
        u16 i;

        node->cam_slots_438 += arch->base_20;
        slots = gmf_unpack_ptr(node->cam_slots_438);
        for (i = 0; i < node->count_40c; i++) {
            slots[i].f04 = 0;
            slots[i].f08 = 0;
            slots[i].f0c = 0;
            Render_ProcessStep_024(val_a, &slots[i].reloc_10, node->cam_slots_438);
            Camera_ProcessStep_015(gmf_unpack_ptr(arch->cam_30), &slots[i]);
            slots[i].node_24 = gmf_pack_ptr(node);
        }
    }

    node->pose_c_3d4 = 0;
    node->pose_a_3d0 = 0;
    node->pose_b_3d2 = 0;
    node->pose_d_3d6 = 0;
    node->anim_state_3c0 = 0;
    node->anim_sub_3c4 = 0;
    node->anim_flag_3c6 = 0;
    node->anim_ptr_3c8 = 0;
    node->anim_idx_3cc = 0;
    node->anim_cnt_3ce = 0;
    gmf_init_node_tag_pair(node);

    if (g_RenderGpState_004 != 8 && g_RenderGpState_004 != 0) {
        u16 mode = arch->mode_08;

        if (mode == 0U || mode == 1U) {
            Render_ProcessStep_065(node);
        } else if (mode == 2U) {
            Render_ProcessStep_066(node);
        } else if (mode == 3U) {
            Render_ProcessStep_067(node);
        }
    }

    if (node->count_3f6 != 0) {
        Camera_ProcessStep_014(node);
    }

    if (node->child_count_0a > 0U) {
        s32 node_addr = gmf_pack_ptr(node);
        s16 next_depth = (s16)(val_c + 1);
        u16 i;

        for (i = 0; i < node->child_count_0a; i++) {
            MichGmfNodeObj *child;

            node->children_450[i] += node_addr;
            child = gmf_unpack_ptr(node->children_450[i]);
            if (Render_ProcessStep_025(val_a, child, (s32)next_depth) <= 0) {
                return 0;
            }
            child->parent_400 = node_addr;
        }
    }

    return 1;
}

s32 Render_GetOrSetField_004(void *obj_a, void *obj_b) {
    MichVec3 *dst = obj_a;
    MichVec3 *src = obj_b;

    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
    return gmf_pack_ptr(dst);
}
