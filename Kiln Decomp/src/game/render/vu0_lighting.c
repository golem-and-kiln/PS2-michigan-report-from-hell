/* VU0 lighting transforms, GMDF model relocation, hierarchy traversal, and DMA chain submission. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "game_protos.h"
#include "render/vu0_lighting.h"

static void *vu0_unpack_ptr(s32 addr) {
    uintptr_t raw = (uintptr_t)(u32)addr;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static s32 vu0_pack_ptr(const void *ptr) {
    uintptr_t raw = 0;

    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)(u32)raw;
}

static MichVu0ObjCallback vu0_unpack_obj_cb(s32 addr) {
    MichVu0ObjCallback fn = NULL;
    uintptr_t raw = (uintptr_t)(u32)addr;

    memcpy(&fn, &raw, sizeof(fn));
    return fn;
}

static MichVu0SubmitCallback vu0_unpack_submit_cb(s32 addr) {
    MichVu0SubmitCallback fn = NULL;
    uintptr_t raw = (uintptr_t)(u32)addr;

    memcpy(&fn, &raw, sizeof(fn));
    return fn;
}

static void vu0_init_dmatag_pair(MichVu0DmaTag *pair) {
    pair[0].flags = VU0_DMA_FLAGS_REF;
    pair[0].vif0 = 0U;
    pair[1].qwc = 0U;
    pair[1].flags = VU0_DMA_FLAGS_NEXT;
    pair[1].addr = 0U;
    pair[1].vif0 = 0U;
    pair[1].vif1 = 0U;
}

static u32 vu0_dmatag_get_id(const MichVu0DmaTag *tag) {
    return (u32)((tag->flags & VU0_DMA_ID_MASK) >> VU0_DMA_ID_SHIFT);
}

static void vu0_dmatag_set_id(MichVu0DmaTag *tag, u32 id_val) {
    tag->flags = (u16)((tag->flags & ~VU0_DMA_ID_MASK) | ((id_val & 7U) << VU0_DMA_ID_SHIFT));
}

static void vu0_link_dmatag(MichVu0DmaTag *chain_head, MichVu0DmaTag *sub_tags) {
    u32 saved_id = vu0_dmatag_get_id(chain_head);

    sub_tags[0].addr = chain_head->addr;
    vu0_dmatag_set_id(&sub_tags[0], saved_id);
    chain_head->addr = (u32)vu0_pack_ptr(&sub_tags[1]);
    vu0_dmatag_set_id(chain_head, VU0_DMA_ID_NEXT);
}

static void vu0_relocate_group18(MichVu0RootNode *root, s32 base_addr) {
    MichVu0SlotHeader *hdr = vu0_unpack_ptr(root->slot_header_20);
    MichVu0Group18 *grp;
    s32 grp_addr;
    s32 i;

    if (hdr->offset_18 == 0) {
        return;
    }
    grp_addr = base_addr + hdr->offset_18;
    hdr->offset_18 = grp_addr;
    grp = vu0_unpack_ptr(grp_addr);
    vu0_init_dmatag_pair(&grp->tags_10[0]);
    if (grp->offset_08 == 0) {
        grp->offsets_00[1] = 0;
        grp->offsets_00[0] = 0;
        return;
    }
    grp->offset_08 += grp_addr;
    for (i = 0; i < 2; i++) {
        s32 view_bias = i * 0x1C0;
        s32 *sub_ptrs = vu0_unpack_ptr(grp_addr + grp->offsets_00[i]);
        s32 j;

        grp->offsets_00[i] = grp_addr + grp->offsets_00[i];
        for (j = 0; j < grp->count_0c; j++) {
            s32 list_addr = grp_addr + sub_ptrs[j];
            MichVu0PatchList *plist = vu0_unpack_ptr(list_addr);
            u32 k;

            sub_ptrs[j] = list_addr;
            plist->list_base_00 += list_addr;
            for (k = 0U; k < plist->count_04; k++) {
                plist->entries_b0[k].view_addr_a_04 += base_addr + view_bias + 0x110;
                plist->entries_b0[k].view_addr_b_14 += base_addr + view_bias + 0x110;
                plist->entries_b0[k].view_addr_c_24 += base_addr + view_bias + 0x110;
                plist->entries_b0[k].grp_addr_34 += grp_addr;
            }
        }
    }
}

static void vu0_relocate_grid2c(MichVu0SlotHeader *hdr, s32 base_addr) {
    MichVu0GridTable *grid;
    u32 *entries;
    s32 total;
    s32 i;

    if (hdr->offset_2c == 0) {
        return;
    }
    hdr->offset_2c += base_addr;
    grid = vu0_unpack_ptr(hdr->offset_2c);
    grid->entries_addr_04 += hdr->offset_2c;
    entries = vu0_unpack_ptr(grid->entries_addr_04);
    total = (s32)((u16)grid->w_00) * (s32)((u16)grid->h_02);
    for (i = 0; i < total; i++) {
        entries[i * 4 + 0] = 1U;
        entries[i * 4 + 1] = 0U;
    }
}

static void vu0_apply_root_light(MichVu0Mat110View *view_raw, MichVu0LightRig *light, u32 apply_rot) {
    MichVu0NodeView *view = vu0_unpack_ptr(vu0_pack_ptr(view_raw));

    Core_Vu0Transform_009(
        vu0_pack_ptr(&view->mat_110),
        vu0_pack_ptr(&light->dir_10),
        vu0_pack_ptr(&light->dir_20),
        vu0_pack_ptr(&light->dir_30)
    );
    sceVu0LightColorMatrix(&view->mat_90, &light->col_40, &light->col_50, &light->col_60, &light->amb_70);
    if (apply_rot != 0U) {
        MichMat44 *depth_mat = vu0_unpack_ptr(g_RenderMatrixDepth);
        MichMat44 rot_mat;
        MichVec4 dir;
        f32 sin_yaw = sinf(g_FieldGpState_003);
        f32 cos_yaw = cosf(g_FieldGpState_003);
        f32 sin_pitch = sinf(g_FieldGpState_008);
        f32 cos_pitch = cosf(g_FieldGpState_008);

        rot_mat.cells[0][0] = depth_mat->cells[0][0];
        rot_mat.cells[0][1] = depth_mat->cells[1][0];
        rot_mat.cells[0][2] = depth_mat->cells[2][0];
        rot_mat.cells[0][3] = 1.0f;
        rot_mat.cells[1][0] = depth_mat->cells[0][1];
        rot_mat.cells[1][1] = depth_mat->cells[1][1];
        rot_mat.cells[1][2] = depth_mat->cells[2][1];
        rot_mat.cells[1][3] = 1.0f;
        rot_mat.cells[2][0] = depth_mat->cells[0][2];
        rot_mat.cells[2][1] = depth_mat->cells[1][2];
        rot_mat.cells[2][2] = depth_mat->cells[2][2];
        rot_mat.cells[2][3] = 1.0f;
        rot_mat.cells[3][0] = 0.0f;
        rot_mat.cells[3][1] = 0.0f;
        rot_mat.cells[3][2] = 0.0f;
        rot_mat.cells[3][3] = 1.0f;

        dir.x = cos_yaw * sin_pitch;
        dir.y = sin_yaw;
        dir.z = cos_yaw * cos_pitch;
        dir.w = 0.0f;
        sceVu0ApplyMatrix(&dir, &rot_mat, &dir);
        view_raw->col3_11c = dir.x;
        view_raw->col3_12c = dir.y;
        view_raw->col3_13c = dir.z;
    }
    view_raw->f_14c = VU0_LIGHT_FLOAT_ONE;
    view_raw->f_cc = VU0_LIGHT_FLOAT_ONE;
}

static void vu0_update_frustum_bit(MichVu0ModelNode *node) {
    void *node_raw = node;
    MichVu0BBoxNode *bbox = node_raw;
    MichVec4 proj_pos;
    f32 z_dist;

    sceVu0ApplyMatrix(&proj_pos, vu0_unpack_ptr(g_CoreBuffer_006), &bbox->cached_70);
    z_dist = proj_pos.z + (node->radius_3ec / sinf(g_RenderGpState_014));
    if (z_dist < 0.0f) {
        node->flags_0c = (node->flags_0c & ~1U) | 1U;
        return;
    }
    if (z_dist == 0.0f) {
        node->flags_0c &= ~1U;
        return;
    }
    if (proj_pos.x > z_dist * tanf(g_RenderGpState_014)) {
        node->flags_0c &= ~1U;
        return;
    }
    if (proj_pos.y > z_dist * tanf(g_RenderGpState_013)) {
        node->flags_0c &= ~1U;
        return;
    }
    node->flags_0c = (node->flags_0c & ~1U) | 1U;
}

static s32 vu0_select_mesh_index(const MichVu0RootNode *root, const MichVu0ModelNode *model, s32 mesh_count) {
    if (root->type_74 == 2) {
        return (model->lod_mesh_idx_3f4 > 0 && model->lod_mesh_idx_3f4 < mesh_count) ? model->lod_mesh_idx_3f4 : -1;
    }
    if (root->type_74 == 3 || root->type_74 == 1) {
        return (root->lod_mesh_idx_76 > 0 && root->lod_mesh_idx_76 < mesh_count) ? root->lod_mesh_idx_76 : -1;
    }
    return 0;
}

s32 Render_ProcessStep_026(void *obj_a, s32 val_b) {
    MichVu0RootNode *root = obj_a;
    s32 base_addr = root->slot_header_20;
    MichVu0SlotHeader *hdr = vu0_unpack_ptr(base_addr);
    MichVu0DmaTag *root_tags;
    MichVu0GridTable *grid20;
    MichVu0GridSlot40 *slot40;
    s32 slot_count;
    s32 i;

    (void)val_b;
    if (hdr->magic_00 != VU0_GMDF_MAGIC) {
        return -2;
    }
    if (hdr->version_04 != 8U && hdr->version_04 < 7U) {
        return -3;
    }
    if (hdr->version_04 != 8U) {
        return -2;
    }

    if (root->type_74 == -1) {
        root->type_74 = 1;
    }
    root_tags = vu0_unpack_ptr(vu0_pack_ptr(root) + 0x30);
    vu0_init_dmatag_pair(&root_tags[0]);
    vu0_init_dmatag_pair(&root_tags[2]);

    if (hdr->offset_14 != 0) {
        hdr->offset_14 += base_addr;
    }
    if (hdr->offset_20 != 0) {
        hdr->offset_20 += base_addr;
    }
    hdr->offset_30 = base_addr + hdr->offset_20;
    grid20 = vu0_unpack_ptr(hdr->offset_30);
    grid20->entries_addr_04 += hdr->offset_30;
    slot40 = vu0_unpack_ptr(grid20->entries_addr_04);
    slot_count = (s32)grid20->w_00 * (s32)grid20->h_02;
    if (slot_count > 0) {
        for (i = 0; i < slot_count; i++) {
            slot40[i].flags_30 = 1U;
            slot40[i].slot_tag_34 = 0U;
            slot40[i].slot_state_04 = 0U;
            slot40[i].slot_param_08 = 0U;
            slot40[i].slot_index_0c = 0U;
            Render_ProcessStep_024(vu0_pack_ptr(root), slot40[i].data_10, vu0_pack_ptr(grid20));
            slot40[i].slot_flags_24 = 0U;
        }
    } else {
        slot40[0].flags_30 = 0U;
    }

    if (((hdr->flags_10 >> 4) & 1U) == 0U) {
        hdr->offset_34 = 0;
    } else {
        s32 *patch34;

        hdr->offset_34 += hdr->offset_20;
        Render_ProcessStep_024(vu0_pack_ptr(root), vu0_unpack_ptr(hdr->offset_34), hdr->offset_34);
        patch34 = vu0_unpack_ptr(hdr->offset_34);
        patch34[5] = 0;
    }

    vu0_relocate_group18(root, base_addr);
    if (g_RenderGpState_004 != 8 && g_RenderGpState_004 != 0) {
        Render_ProcessStep_077(root);
    }
    vu0_relocate_grid2c(hdr, base_addr);

    for (i = 0; i < (s32)hdr->child_count_0a; i++) {
        s32 child_addr = base_addr + hdr->child_ptrs_40[i];
        MichVu0BBoxNode *child;

        hdr->child_ptrs_40[i] = child_addr;
        if (Render_ProcessStep_025(vu0_pack_ptr(root), vu0_unpack_ptr(child_addr), 0) <= 0) {
            return 0;
        }
        child = vu0_unpack_ptr(child_addr);
        child->vis_flag_400 = 0U;
    }

    if (hdr->offset_1c == 0) {
        hdr->tex_count_0e = 0U;
    } else if (((hdr->flags_10 >> 7) & 1U) != 0U) {
        hdr->offset_1c += base_addr;
        Render_ProcessStep_027(root, 0, 0, 0, 0, 0, 0, 0);
    }

    if (hdr->offset_28 == 0 || hdr->count_26 == 0U) {
        hdr->offset_28 = 0;
        hdr->count_26 = 0U;
    } else {
        MichVu0TexEntry *tex_entries;

        hdr->offset_28 += base_addr;
        tex_entries = vu0_unpack_ptr(hdr->offset_28);
        for (i = 0; i < (s32)hdr->count_26; i++) {
            tex_entries[i].name_offset_08 += hdr->offset_28;
            Core_UpdateHelper_027(tex_entries[i].name_offset_08);
        }
    }

    if (hdr->render_slot_0c < 0) {
        if (hdr->kind_08 == 1U) {
            root->type_00 = 0x89U;
        } else if (hdr->kind_08 == 3U) {
            root->type_00 = 0x8BU;
        } else {
            root->type_00 = 0x81U;
        }
    }
    hdr->init_tag_24 = 0x8F;

    switch (hdr->kind_08) {
    case 0U:
    case 3U:
        if (hdr->version_04 == 7U) {
            Render_ProcessStep_074(root, 0.25f);
            Render_ProcessStep_076(root, 3);
        }
        root->flags_0c &= ~0x8000U;
        Render_ProcessStep_081(root, 1);
        break;
    case 1U:
        for (i = 0; i < (s32)hdr->child_count_0a; i++) {
            MichVu0BBoxNode *child = vu0_unpack_ptr(hdr->child_ptrs_40[i]);

            child->cached_70 = child->pos_28;
            Camera_ProcessStep_013(child);
        }
        root->flags_0c &= ~0x8000U;
        break;
    case 2U:
        root->flags_0c &= ~0x8000U;
        break;
    default:
        break;
    }
    return 1;
}

s32 Render_ProcessStep_027(void *obj_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e, s32 val_f, s32 val_g, s32 val_h) {
    MichVu0RootNode *root = obj_a;
    MichVu0SlotHeader *hdr = vu0_unpack_ptr(root->slot_header_20);
    s32 grp_addr = hdr->offset_1c;
    MichVu0Group1C *grp;
    s32 *tex_ptrs;
    u8 *dst_buf;
    s32 i;

    (void)val_b;
    (void)val_c;
    (void)val_d;
    (void)val_e;
    (void)val_f;
    (void)val_g;
    (void)val_h;
    if (grp_addr == 0) {
        return 0;
    }
    grp = vu0_unpack_ptr(grp_addr);
    hdr->tex_count_0e = grp->count_0c;
    grp->offsets_00[0] += grp_addr;
    tex_ptrs = vu0_unpack_ptr(grp->offsets_00[0]);
    root->buf_bc = Boot_ProcessStep_007((s32)hdr->tex_count_0e * 0x460);
    dst_buf = vu0_unpack_ptr(root->buf_bc);
    Render_UpdateHelper_007(root, 0);

    for (i = 0; i < (s32)hdr->tex_count_0e; i++) {
        MichVu0TexMeta *meta;
        void *src_tex;
        u32 tex_kind;

        tex_ptrs[i] += grp_addr;
        meta = vu0_unpack_ptr(tex_ptrs[i]);
        tex_kind = meta->flags_0c & 0x3FU;
        if (tex_kind == 0x14U) {
            src_tex = vu0_unpack_ptr(Core_GetOrSetField_027(tex_ptrs[i]));
        } else {
            src_tex = vu0_unpack_ptr(Core_UpdateHelper_032(meta));
        }
        memcpy(dst_buf, src_tex, 0x460U);
        dst_buf += 0x460;

        if (g_RenderGpState_004 != 8 && g_RenderGpState_004 != 0) {
            s32 tex_base = 0;
            s32 count = 0;
            s32 j;

            if (tex_kind == 0x14U) {
                tex_base = Core_GetOrSetField_027(tex_ptrs[i]);
                if (tex_base != 0) {
                    MichVu0TexMeta *m = vu0_unpack_ptr(tex_base);
                    u32 tw = (u32)(m->tex0_30 & 0xFFFULL);
                    u32 th = (u32)((m->tex0_30 >> 12) & 0xFFFULL);

                    count = (s32)(tw * th);
                }
            } else if (tex_kind == 0x13U) {
                tex_base = Core_UpdateHelper_032(meta);
                if (tex_base != 0) {
                    count = 0x100;
                }
            } else if (tex_kind == 0U || tex_kind == 1U) {
                tex_base = Core_UpdateHelper_032(meta);
                if (tex_base != 0) {
                    count = 0x10;
                }
            }

            if (tex_base != 0 && count > 0) {
                u8 *pal_ptr = vu0_unpack_ptr(tex_base + 0x60);

                for (j = 0; j < count; j++) {
                    Anim_ProcessStep_046(pal_ptr + j * 4, g_RenderGpState_005, g_RenderGpState_006);
                }
            }
        }
    }

    for (i = 0; i < 2; i++) {
        MichVu0DmaTag *tags = vu0_unpack_ptr(grp_addr + grp->offsets_00[i]);
        s32 j;

        grp->offsets_00[i] = grp_addr + grp->offsets_00[i];
        for (j = 0; j < (s32)hdr->tex_count_0e; j++) {
            if (i == 0) {
                vu0_dmatag_set_id(&tags[j], VU0_DMA_ID_REF);
                tags[j].addr += (u32)grp_addr;
            } else {
                vu0_dmatag_set_id(&tags[j], VU0_DMA_ID_NEXT);
                tags[j].vif0 = VU0_VIF_FLUSH;
            }
        }
    }
    return 0;
}

s32 Render_UpdateHelper_011(void *obj_a) {
    MichVu0RootNode *root = obj_a;

    if (root->slot_header_20 != 0) {
        MichVu0SlotHeader *hdr = vu0_unpack_ptr(root->slot_header_20);

        if (((hdr->flags_10 >> 7) & 1U) != 0U) {
            Render_ProcessStep_027(root, 0, 0, 0, 0, 0, 0, 0);
            return 1;
        }
    }
    return 0;
}

void Render_ProcessStep_028(s32 val_a, void *obj_b) {
    MichVu0ModelNode *node = obj_b;
    s32 i;

    node->flags_0c &= ~0x0182U;
    node->f_3f8 = 0.0f;
    node->f_3fc = 0.0f;
    for (i = 0; i < (s32)node->child_count_0a; i++) {
        Render_ProcessStep_028(val_a, vu0_unpack_ptr(node->children_450[i]));
    }
}

s32 Render_ProcessStep_029(void *obj_a) {
    MichVu0RootNode *root = obj_a;

    if (root->type_00 == 1U) {
        MichVu0SlotHeader *hdr = vu0_unpack_ptr(root->slot_header_20);
        s32 i;

        root->flags_0c &= ~0x0064U;
        for (i = 0; i < (s32)hdr->child_count_0a; i++) {
            Render_ProcessStep_028(vu0_pack_ptr(root), vu0_unpack_ptr(hdr->child_ptrs_40[i]));
        }
    }
    return 0;
}

s32 Render_UpdateHelper_012(f32 scalar_a) {
    MichVu0PosState *state = vu0_unpack_ptr(g_RenderMatrixDepth);
    f32 dx = state->pos_30.x - g_RenderGpState_015;
    f32 dy = state->pos_30.y - g_RenderGpState_016;
    f32 dz = state->pos_30.z - g_RenderGpState_017;
    f32 dist_sq = dx * dx + dy * dy + dz * dz;

    return (dist_sq <= scalar_a * scalar_a) ? 1 : 0;
}

f32 Render_Vu0Transform_001(s32 val_a, f32 scalar_a) {
    MichVu0ModelNode *node = vu0_unpack_ptr(val_a);
    MichMat44 mat_a;
    MichMat44 mat_b;
    MichMat44 mat_out;
    MichVec4 vec_a = {0.0f, 0.0f, 0.0f, 0.0f};
    MichVec4 vec_b = {0.0f, 0.0f, 0.0f, 0.0f};
    MichVec4 vec_out = {0.0f, 0.0f, 0.0f, 0.0f};
    f32 inv_t = 1.0f - scalar_a;

    sceVu0RotMatrixZ(&mat_a, vu0_unpack_ptr(g_AnimBuffer_001), node->alt_rot_41c.z);
    sceVu0RotMatrixX(&mat_a, &mat_a, node->alt_rot_41c.x);
    sceVu0RotMatrixY(&mat_a, &mat_a, node->alt_rot_41c.y);

    sceVu0RotMatrixZ(&mat_b, vu0_unpack_ptr(g_AnimBuffer_001), node->rot_34.z);
    sceVu0RotMatrixX(&mat_b, &mat_b, node->rot_34.x);
    sceVu0RotMatrixY(&mat_b, &mat_b, node->rot_34.y);

    Camera_ProcessStep_017(vu0_pack_ptr(&vec_b), &mat_b);
    Camera_ProcessStep_017(vu0_pack_ptr(&vec_a), &mat_a);
    Camera_TrigCalc_001(vu0_pack_ptr(&vec_out), &vec_a, &vec_b, scalar_a);
    MichMat44_SetIdentity(&mat_out);
    Camera_ProcessStep_016(&mat_out, &vec_out);
    Core_Vu0Transform_012(
        scalar_a * node->pos_28.x + inv_t * node->alt_pos_410.x,
        scalar_a * node->pos_28.y + inv_t * node->alt_pos_410.y,
        scalar_a * node->pos_28.z + inv_t * node->alt_pos_410.z
    );
    sceVu0MulMatrix(vu0_unpack_ptr(g_RenderMatrixDepth), vu0_unpack_ptr(g_RenderMatrixDepth), &mat_out);
    return 0.0f;
}

s32 Render_Vu0Transform_002(s32 val_a, void *obj_b, f32 scalar_a) {
    MichVu0RootNode *root = vu0_unpack_ptr(val_a);
    MichVu0ModelNode *node = obj_b;
    MichVu0NodeView *view;
    MichVu0Mat110View *mat110_view;
    s32 i;

    if (((node->flags_0c >> 28) & 1U) != 0U || ((node->flags_0c >> 1) & 1U) != 0U) {
        return 1;
    }
    Core_UpdateHelper_047();
    if (((node->flags_0c >> 25) & 1U) != 0U) {
        return 1;
    }

    view = vu0_unpack_ptr(vu0_pack_ptr(node->views_40) + g_RenderViewContext * 0x1C0);
    mat110_view = vu0_unpack_ptr(vu0_pack_ptr(view));

    if (node->parent_3d8 != 0) {
        MichVu0ModelNode *parent = vu0_unpack_ptr(node->parent_3d8);

        if (((parent->flags_0c >> 1) & 1U) == 0U && parent->aux_3e4 != 0) {
            Render_Vu0Transform_003(vu0_unpack_ptr(parent->aux_3e4));
        }
        Core_UpdateHelper_045(node->parent_3d8 + 0x40);
        if (((root->flags_0c >> 7) & 1U) == 0U && root->type_74 == 3) {
            MichVu0RootNode *p_aux = vu0_unpack_ptr(parent->aux_3e4);

            if (p_aux->lod_mesh_idx_76 >= 0) {
                root->lod_mesh_idx_76 = p_aux->lod_mesh_idx_76;
            }
        }
        if (((node->flags_0c >> 16) & 1U) != 0U) {
            Core_Vu0Transform_012(node->pos_28.x, node->pos_28.y, node->pos_28.z);
        } else if (((node->flags_0c >> 17) & 1U) != 0U) {
            Core_UpdateHelper_049(node->rot_34.x, node->rot_34.y, node->rot_34.z);
        }
        /* TODO: game_protos.h declares Core_GetOrSetField_029(void); binary passes &node->views_40[0]. */
        Core_GetOrSetField_029();
    } else {
        if (((node->flags_0c >> 9) & 1U) == 0U && root->type_74 == 2) {
            if (node->f_404 >= 0.0f) {
                node->lod_mesh_idx_3f4 = (s16)Render_UpdateHelper_012(node->f_404);
            } else if ((node->u16_3d6 & 1U) != 0U) {
                node->lod_mesh_idx_3f4 = (s16)Render_UpdateHelper_012(3.0f * node->radius_3ec);
            }
        }
        if ((node->u16_3d6 & 1U) != 0U) {
            Render_Vu0Transform_001(vu0_pack_ptr(node), (f32)node->u16_3d0 / (f32)node->u16_3d2);
        } else if (scalar_a >= 0.0f) {
            Render_Vu0Transform_001(vu0_pack_ptr(node), scalar_a);
        } else {
            Core_Vu0Transform_012(node->pos_28.x, node->pos_28.y, node->pos_28.z);
            Core_UpdateHelper_049(node->rot_34.x, node->rot_34.y, node->rot_34.z);
        }
        /* TODO: game_protos.h declares Core_GetOrSetField_029(void); binary passes &node->views_40[0]. */
        Core_GetOrSetField_029();
    }

    if (((node->flags_0c >> 18) & 1U) != 0U) {
        Core_Vu0Transform_008(vu0_pack_ptr(&view->mat_150));
        Core_Vu0Transform_005(vu0_pack_ptr(&view->mat_d0));
    } else {
        Core_Vu0Transform_007(vu0_pack_ptr(&view->mat_150));
        Core_Vu0Transform_004(vu0_pack_ptr(&view->mat_d0));
    }
    /* TODO: game_protos.h declares Core_GetOrSetField_030(void); binary passes &view->mat_50. */
    Core_GetOrSetField_030();

    if (root->light_70 != 0) {
        u32 apply_rot = (root->flags_0c >> 17) & 1U;
        u32 use_light = apply_rot;

        if (use_light == 0U) {
            if (((node->flags_0c >> 4) & 1U) != 0U) {
                use_light = (node->flags_0c >> 5) & 1U;
            } else {
                use_light = (root->flags_0c >> 4) & 1U;
            }
            if (use_light == 0U) {
                use_light = (root->flags_0c >> 15) & 1U;
            }
        }
        if (use_light != 0U) {
            MichVu0LightRig *light = vu0_unpack_ptr(root->light_70);

            if (light->enabled_00 != 0U) {
                vu0_apply_root_light(mat110_view, light, apply_rot);
            }
        }
    }

    node->flags_0c = (node->flags_0c & ~3U) | 2U;
    if (node->cb_428 != 0) {
        vu0_unpack_obj_cb((u32)node->cb_428)(node);
    }
    if (((node->flags_0c >> 10) & 1U) != 0U && node->s16_08 < 0) {
        node->f_3f8 = mat110_view->f_188;
    }

    for (i = 0; i < (s32)node->child_count_0a; i++) {
        if ((Render_Vu0Transform_002(val_a, vu0_unpack_ptr(node->children_450[i]), scalar_a) & 0xFF) == 0) {
            Core_UpdateHelper_048();
            return 0;
        }
    }
    Core_UpdateHelper_048();
    if (((node->flags_0c >> 27) & 1U) != 0U) {
        vu0_update_frustum_bit(node);
    }
    return 1;
}

s32 Render_Vu0Transform_003(void *obj_a) {
    MichVu0RootNode *root = obj_a;
    MichVu0SlotHeader *hdr;
    s32 i;

    if (root->type_00 == 1U) {
        hdr = vu0_unpack_ptr(root->slot_header_20);
        if (hdr->child_count_0a != 0U &&
            ((root->flags_0c >> 2) & 1U) == 0U &&
            ((root->flags_0c >> 10) & 1U) != 0U) {
            Camera_ProcessStep_012(root);
        }
    }

    Core_UpdateHelper_047();
    MichMat44_SetIdentity(vu0_unpack_ptr(g_RenderMatrixDepth));
    if (root->mode_b8 == 1) {
        Core_ProcessStep_094(0.0f, 0.0f, 0.0f, 0.0f);
    }
    Core_Vu0Transform_012(root->pos_90.x, root->pos_90.y, root->pos_90.z);

    if (((root->flags_0c >> 20) & 1U) != 0U) {
        if (((root->flags_0c >> 16) & 1U) != 0U) {
            MichMat44 mat;
            MichMat44 *depth_mat = vu0_unpack_ptr(g_RenderMatrixDepth);

            Camera_ProcessStep_016(&mat, &root->rot_80);
            mat.cells[0][3] = 0.0f;
            mat.cells[1][3] = 0.0f;
            mat.cells[2][3] = 0.0f;
            mat.cells[3][0] = 0.0f;
            mat.cells[3][1] = 0.0f;
            mat.cells[3][2] = 0.0f;
            mat.cells[3][3] = 1.0f;
            sceVu0MulMatrix(depth_mat, depth_mat, &mat);
        } else {
            Core_UpdateHelper_049(root->rot_80.x, root->rot_80.y, root->rot_80.z);
        }
        Core_Vu0Transform_013(root->scale_9c.x, root->scale_9c.y, root->scale_9c.z);
    } else {
        Core_Vu0Transform_013(root->scale_9c.x, root->scale_9c.y, root->scale_9c.z);
    }

    if (((root->flags_0c >> 7) & 1U) == 0U && root->type_74 == 1) {
        if (root->f_78 >= 0.0f) {
            root->lod_mesh_idx_76 = (s16)Render_UpdateHelper_012(root->f_78);
        } else {
            root->lod_mesh_idx_76 = (s16)Render_UpdateHelper_012(600.0f);
        }
    }

    hdr = vu0_unpack_ptr(root->slot_header_20);
    if (Anim_GetOrSetField_019(root) != 0) {
        void *gate_raw = g_RenderBuffer_007;
        const MichZoneGateList *gate_list = gate_raw;

        for (i = 0; i < (s32)hdr->child_count_0a; i++) {
            if (ZoneGateList_IsGateLocked(gate_list, (u32)i) != 0) {
                if ((Render_Vu0Transform_002(vu0_pack_ptr(root), vu0_unpack_ptr(hdr->child_ptrs_40[i]), -1.0f) & 0xFF) == 0) {
                    Core_UpdateHelper_048();
                    return 0;
                }
            }
        }
    } else {
        s32 do_traverse = (Anim_GetOrSetField_018(root) == 0) ? 1 : 0;

        if (do_traverse == 0) {
            for (i = 0; i < (s32)hdr->child_count_0a; i++) {
                MichVu0ModelNode *child = vu0_unpack_ptr(hdr->child_ptrs_40[i]);

                if (((child->flags_0c >> 29) & 1U) != 0U) {
                    do_traverse = 1;
                    break;
                }
            }
        }
        if (do_traverse != 0) {
            for (i = 0; i < (s32)hdr->child_count_0a; i++) {
                if ((Render_Vu0Transform_002(vu0_pack_ptr(root), vu0_unpack_ptr(hdr->child_ptrs_40[i]), -1.0f) & 0xFF) == 0) {
                    Core_UpdateHelper_048();
                    return 0;
                }
            }
        }
    }

    if (hdr->kind_08 == 1U && hdr->offset_18 != 0) {
        MichVu0Group18 *grp = vu0_unpack_ptr(hdr->offset_18);

        if (grp->count_0c != 0) {
            s16 idx = (root->lod_mesh_idx_76 <= 0) ? 0 : root->lod_mesh_idx_76;

            if (idx < grp->count_0c) {
                s32 *view_ptrs = vu0_unpack_ptr(grp->offsets_00[g_RenderViewContext]);
                s32 entry_addr = view_ptrs[idx];

                /* TODO: game_protos.h declares Core_GetOrSetField_030(void); binary passes entry_addr + 0x30. */
                Core_GetOrSetField_030();
                if (root->light_70 != 0 &&
                    (((root->flags_0c >> 4) & 1U) != 0U ||
                     ((root->flags_0c >> 15) & 1U) != 0U ||
                     ((root->flags_0c >> 17) & 1U) != 0U)) {
                    MichVu0LightRig *light = vu0_unpack_ptr(root->light_70);

                    if (light->enabled_00 != 0U) {
                        MichVu0MeshLightEntry *light_entry = vu0_unpack_ptr(entry_addr);

                        sceVu0LightColorMatrix(
                            &light_entry->light_col_70,
                            &light->col_40,
                            &light->col_50,
                            &light->col_60,
                            &light->amb_70
                        );
                        light_entry->light_col_70.cells[3][3] = VU0_LIGHT_FLOAT_ONE;
                    }
                }
            }
        }
    }

    Core_UpdateHelper_048();
    root->flags_0c = (root->flags_0c & ~4U) | 4U;
    return 1;
}

s32 Render_ProcessStep_030(void *obj_a, void *obj_b) {
    MichVu0RootNode *root = obj_a;
    MichVu0ModelNode *model = obj_b;
    s32 base = vu0_pack_ptr(g_RenderBuffer_008) + (g_RenderViewContext << 12);
    MichVu0SlotHeader *hdr;
    u32 sel;

    if (model->s16_08 >= 0) {
        return base + ((s32)model->s16_08 << 4);
    }

    hdr = vu0_unpack_ptr(root->slot_header_20);
    if (hdr->kind_08 == 0U || hdr->kind_08 == 1U) {
        if (((root->flags_0c >> 17) & 1U) != 0U && root->light_70 != 0 && hdr->render_slot_0c >= 0) {
            return base + ((s32)hdr->render_slot_0c << 4);
        }
    } else if (hdr->kind_08 == 3U) {
        if (hdr->render_slot_0c >= 0) {
            return base + ((s32)hdr->render_slot_0c << 4);
        }
        return base + 0x8B0;
    }

    sel = (model->flags_0c >> 22) & 7U;
    switch (sel) {
    case 2U:
        return base + 0x870;
    case 3U:
        return base + 0x8F0;
    case 4U:
        return base + 0x910;
    default:
        if (hdr->render_slot_0c >= 0) {
            return base + ((s32)hdr->render_slot_0c << 4);
        }
        return base + 0x810;
    }
}

s32 Render_ProcessStep_031(s32 val_a, void *obj_b, s32 val_c, s32 val_d, s32 val_e, s32 val_f, s32 val_g, s32 val_h) {
    MichVu0RootNode *root = vu0_unpack_ptr(val_a);
    MichVu0ModelNode *model = obj_b;
    MichVu0DmaTag *chain_head;
    MichVu0MeshGroup *primary;
    s32 linked = 0;

    (void)val_c;
    (void)val_d;
    (void)val_e;
    (void)val_f;
    (void)val_g;
    (void)val_h;
    model->flags_0c &= ~2U;
    if ((model->flags_0c & 1U) == 0U) {
        if (model->cb_430 != 0) {
            s32 dmatag_addr = Render_ProcessStep_030(root, model);

            vu0_unpack_submit_cb((u32)model->cb_430)(model, dmatag_addr);
        }
        return 1;
    }

    chain_head = vu0_unpack_ptr(Render_ProcessStep_030(root, model));
    if (model->cb_430 != 0) {
        vu0_unpack_submit_cb((u32)model->cb_430)(model, vu0_pack_ptr(chain_head));
    }
    Boot_GetOrSetField_004();

    primary = vu0_unpack_ptr(model->primary_group_3e0);
    if (primary != NULL && primary->count_0c > 0) {
        s32 view_base = primary->views_00[g_RenderViewContext];

        if (view_base != 0) {
            if (model->extra_count_3f6 == 0) {
                if (model->extra_groups_408 != 0) {
                    MichVu0MeshGroup *extra0 = vu0_unpack_ptr(model->extra_groups_408);

                    if ((extra0->views_00[0] & 1) != 0) {
                        s32 idx = vu0_select_mesh_index(root, model, (s32)primary->count_0c);

                        if (idx >= 0) {
                            vu0_link_dmatag(chain_head, vu0_unpack_ptr(view_base + (idx << 6)));
                            linked = 1;
                        }
                    }
                }
            } else {
                MichVu0MeshGroup *extras = vu0_unpack_ptr(model->extra_groups_408);
                s32 i;

                for (i = 0; i < (s32)model->extra_count_3f6; i++) {
                    MichVu0MeshGroup *grp = &extras[i];

                    if ((grp->flags_14 & 1U) != 0U && grp->count_0c > 0) {
                        s32 grp_view = grp->views_00[g_RenderViewContext];

                        if (grp_view != 0 &&
                            ((model->flags_0c >> 20) & 1U) != 0U &&
                            ((model->flags_0c >> 21) & 1U) != 0U) {
                            s32 idx = vu0_select_mesh_index(root, model, (s32)grp->count_0c);

                            if (idx >= 0) {
                                vu0_link_dmatag(chain_head, vu0_unpack_ptr(grp_view + (idx << 6)));
                                linked = 1;
                            }
                        }
                    }
                }
            }

            if (linked == 1) {
                u32 sel = (model->flags_0c >> 22) & 7U;
                u32 param_e = (sel == 4U) ? ((model->flags_0c >> 10) & 1U) : 1U;

                if (sel == 4U || (sel != 0U && ((root->flags_0c >> 18) & 1U) == 0U)) {
                    MichVu0Mat110View *mview = vu0_unpack_ptr(
                        vu0_pack_ptr(model->views_40) + g_RenderViewContext * 0x1C0
                    );
                    u32 param_c = (((model->flags_0c >> 4) & 1U) != 0U)
                        ? ((model->flags_0c >> 5) & 1U)
                        : ((root->flags_0c >> 4) & 1U);

                    Render_ProcessStep_047(
                        root,
                        &mview->dmatag_160,
                        (s32)param_c,
                        (s32)((model->flags_0c >> 12) & 1U),
                        (s32)param_e,
                        (s32)((model->flags_0c >> 13) & 1U)
                    );
                    vu0_link_dmatag(chain_head, &mview->dmatag_160);
                }
            }
            Boot_GetOrSetField_005();
        }
    }
    return 1;
}
