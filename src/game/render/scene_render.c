/* Scene model LOD packet updates, animation channel binding, and bone transform evaluation. */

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
#include "render/scene_render.h"

static void *scene_unpack_obj(s32 handle) {
    uintptr_t raw = (uintptr_t)(u32)handle;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static s32 scene_pack_obj(void *obj) {
    uintptr_t raw = 0;

    memcpy(&raw, &obj, sizeof(raw));
    return (s32)(u32)raw;
}

static u8 *scene_align16(u8 *ptr) {
    uintptr_t addr = 0;
    void *aligned = NULL;

    memcpy(&addr, &ptr, sizeof(addr));
    addr = (addr + (uintptr_t)0x0FU) & ~(uintptr_t)0x0FU;
    memcpy(&aligned, &addr, sizeof(aligned));
    return aligned;
}

static void scene_write_u32(u8 *base, u32 offset, u32 value) {
    memcpy(base + offset, &value, sizeof(value));
}

static u32 scene_read_u32(const u8 *base, u32 offset) {
    u32 value = 0;

    memcpy(&value, base + offset, sizeof(value));
    return value;
}

static void scene_write_s32(u8 *base, u32 offset, s32 value) {
    memcpy(base + offset, &value, sizeof(value));
}

static void scene_write_f32(u8 *base, u32 offset, f32 value) {
    memcpy(base + offset, &value, sizeof(value));
}

static void scene_set_lod_scalar(MichSceneLodGroup *lod_group, f32 scalar_a) {
    u8 *dma_ptr;
    MichSceneLodMesh **meshes;
    s32 i;

    if (lod_group == NULL || lod_group->dma_chain == NULL) {
        return;
    }

    dma_ptr = lod_group->dma_chain;
    meshes = lod_group->view_meshes[0];
    for (i = 0; i < (s32)lod_group->mesh_count; i++) {
        MichSceneLodMesh *mesh = meshes[i];
        u32 prim_count = mesh->prim_count;
        MichSceneLodPrim *prim = mesh->prims;

        while (prim_count > 0U) {
            u32 total_bytes = (u32)prim->qwc_count << 4;
            u32 rem = total_bytes - SCENE_LOD_PRIM_HDR_BYTES;
            u8 *cur = dma_ptr + SCENE_LOD_PRIM_HDR_BYTES;

            while (rem >= SCENE_LOD_MIN_REM_BYTES) {
                u32 vtx_count = scene_read_u32(cur, 0x04U);
                u8 *verts = cur + SCENE_LOD_BATCH_HDR_BYTES;
                u32 k;

                for (k = 0U; k < vtx_count; k++) {
                    scene_write_f32(verts + (k * SCENE_LOD_VERTEX_STRIDE), 0x1CU, scalar_a);
                }
                rem = rem - SCENE_LOD_BATCH_HDR_BYTES - (vtx_count * SCENE_LOD_VERTEX_STRIDE) -
                      SCENE_LOD_BATCH_FTR_BYTES;
                cur = verts + (vtx_count * SCENE_LOD_VERTEX_STRIDE) + SCENE_LOD_BATCH_FTR_BYTES;
            }
            dma_ptr = scene_align16(cur);
            prim_count--;
            prim++;
        }
    }
}

static void scene_set_lod_color(MichSceneLodGroup *lod_group, s32 color_val) {
    u8 *dma_ptr;
    MichSceneLodMesh **meshes;
    s32 i;

    if (lod_group == NULL || lod_group->dma_chain == NULL) {
        return;
    }

    dma_ptr = lod_group->dma_chain;
    meshes = lod_group->view_meshes[0];
    for (i = 0; i < (s32)lod_group->mesh_count; i++) {
        MichSceneLodMesh *mesh = meshes[i];
        u32 prim_count = mesh->prim_count;
        MichSceneLodPrim *prim = mesh->prims;

        while (prim_count > 0U) {
            u32 total_bytes = (u32)prim->qwc_count << 4;
            u32 rem = total_bytes - SCENE_LOD_PRIM_HDR_BYTES;
            u8 *cur = dma_ptr + SCENE_LOD_PRIM_HDR_BYTES;

            while (rem >= SCENE_LOD_MIN_REM_BYTES) {
                u32 vtx_count = scene_read_u32(cur, 0x04U);
                u8 *verts = cur + SCENE_LOD_BATCH_HDR_BYTES;
                u32 k;

                for (k = 0U; k < vtx_count; k++) {
                    scene_write_s32(verts + (k * SCENE_LOD_VERTEX_STRIDE), 0x38U, color_val);
                }
                rem = rem - SCENE_LOD_BATCH_HDR_BYTES - (vtx_count * SCENE_LOD_VERTEX_STRIDE) -
                      SCENE_LOD_BATCH_FTR_BYTES;
                cur = verts + (vtx_count * SCENE_LOD_VERTEX_STRIDE) + SCENE_LOD_BATCH_FTR_BYTES;
            }
            dma_ptr = scene_align16(cur);
            prim_count--;
            prim++;
        }
    }
}

static void scene_patch_tex0_pair(u8 *base, u32 lo_off, u32 hi_off, s32 old_tbp, s32 old_cbp,
                                  s32 new_tbp, s32 new_cbp) {
    if (new_tbp >= 0) {
        u32 lo = scene_read_u32(base, lo_off);
        if ((s32)(lo & SCENE_TEX0_TBP0_MASK) == old_tbp) {
            lo = (lo & ~SCENE_TEX0_TBP0_MASK) | ((u32)new_tbp & SCENE_TEX0_TBP0_MASK);
            scene_write_u32(base, lo_off, lo);
        }
    }
    if (new_cbp >= 0) {
        u32 hi = scene_read_u32(base, hi_off);
        if ((s32)((hi >> SCENE_TEX0_CBP_SHIFT) & SCENE_TEX0_TBP0_MASK) == old_cbp) {
            u32 cbp_bits = ((u32)new_cbp & SCENE_TEX0_TBP0_MASK) << SCENE_TEX0_CBP_SHIFT;
            hi = (hi & ~SCENE_TEX0_CBP_HI_MASK) | cbp_bits;
            scene_write_u32(base, hi_off, hi);
        }
    }
}

static void scene_replace_lod_tex(MichSceneLodGroup *lod_group, s32 old_tbp, s32 old_cbp,
                                  s32 new_tbp, s32 new_cbp) {
    u8 *dma_ptr;
    MichSceneLodMesh **meshes;
    s32 i;

    if (lod_group == NULL || lod_group->dma_chain == NULL) {
        return;
    }

    dma_ptr = lod_group->dma_chain;
    meshes = lod_group->view_meshes[0];
    for (i = 0; i < (s32)lod_group->mesh_count; i++) {
        MichSceneLodMesh *mesh = meshes[i];
        u32 prim_count = mesh->prim_count;
        MichSceneLodPrim *prim = mesh->prims;

        while (prim_count > 0U) {
            u32 total_bytes = (u32)prim->qwc_count << 4;
            u32 rem = total_bytes - SCENE_LOD_PRIM_HDR_BYTES;
            u8 *cur = dma_ptr + SCENE_LOD_PRIM_HDR_BYTES;

            scene_patch_tex0_pair(dma_ptr, 0x18U, 0x1CU, old_tbp, old_cbp, new_tbp, new_cbp);
            while (rem >= SCENE_LOD_MIN_REM_BYTES) {
                u32 vtx_count = scene_read_u32(cur, 0x04U);
                u8 *ftr = cur + SCENE_LOD_BATCH_HDR_BYTES + (vtx_count * SCENE_LOD_VERTEX_STRIDE);

                scene_patch_tex0_pair(ftr, 0x10U, 0x14U, old_tbp, old_cbp, new_tbp, new_cbp);
                rem = rem - SCENE_LOD_BATCH_HDR_BYTES - (vtx_count * SCENE_LOD_VERTEX_STRIDE) -
                      SCENE_LOD_BATCH_FTR_BYTES;
                cur = ftr + SCENE_LOD_BATCH_FTR_BYTES;
            }
            dma_ptr = scene_align16(cur);
            prim_count--;
            prim++;
        }
    }
}

static s32 scene_get_tex_cbp(void *obj_a, s32 tex_idx) {
    MichSceneModelHandle *self = obj_a;
    s32 tex_handle;
    void *core_raw;
    MichSceneTexHandleObj *tex_obj;

    if (self->load_status != 1) {
        return -1;
    }
    tex_handle = Render_UpdateHelper_015(self, tex_idx);
    if (tex_handle == 0) {
        return -1;
    }
    core_raw = scene_unpack_obj(Core_GetOrSetField_027(tex_handle));
    if (core_raw == NULL) {
        return -1;
    }
    tex_obj = core_raw;
    return (s32)((tex_obj->tex0_val >> 32) & SCENE_TEX0_TBP0_MASK);
}

static s32 scene_get_tex_tbp(void *obj_a, s32 tex_idx) {
    MichSceneModelHandle *self = obj_a;
    s32 tex_handle;
    void *core_raw;
    MichSceneTexHandleObj *tex_obj;

    if (self->load_status != 1) {
        return -1;
    }
    tex_handle = Render_UpdateHelper_015(self, tex_idx);
    if (tex_handle == 0) {
        return -1;
    }
    core_raw = scene_unpack_obj(Core_UpdateHelper_032(scene_unpack_obj(tex_handle)));
    if (core_raw == NULL) {
        return -1;
    }
    tex_obj = core_raw;
    return (s32)(tex_obj->tex0_val & SCENE_TEX0_TBP0_MASK);
}

static void scene_set_blend_axis_pos(MichSceneNode *node, MichSceneAnimNode *anim_node,
                                     MichSceneAnimHandle *model, f32 **cursor, s32 is_blend) {
    f32 *src = *cursor;

    (void)is_blend;
    if ((anim_node->flags & 1U) != 0U) {
        if ((node->flags & 0x800U) == 0U || model == NULL) {
            if ((node->flags & 0x40000000U) != 0U) {
                node->pos[0] = node->base_pos[0] + src[0];
                node->pos[1] = node->base_pos[1] + src[1];
                node->pos[2] = node->base_pos[2] + src[2];
            } else {
                node->pos[0] = src[0];
                node->pos[1] = src[1];
                node->pos[2] = src[2];
            }
        }
        src += 3;
    }
    if ((anim_node->flags & 2U) != 0U) {
        if ((node->flags & 0x800U) == 0U || model == NULL) {
            if ((node->flags & 0x40000000U) != 0U) {
                node->rot[0] = node->base_rot[0] + src[0];
                node->rot[1] = node->base_rot[1] + src[1];
                node->rot[2] = node->base_rot[2] + src[2];
                Camera_ProcessStep_033(&node->rot[0]);
                Camera_ProcessStep_033(&node->rot[1]);
                Camera_ProcessStep_033(&node->rot[2]);
            } else {
                node->rot[0] = src[0];
                node->rot[1] = src[1];
                node->rot[2] = src[2];
            }
        }
    }
    *cursor = src;
}

static void scene_set_aux_vecs(MichSceneNode *node, MichSceneAnimNode *anim_node,
                               MichSceneAnimHandle *model, f32 *src) {
    if ((anim_node->flags & 1U) != 0U) {
        if ((node->flags & 0x800U) == 0U || model == NULL) {
            node->aux_vec0[0] = src[0];
            node->aux_vec0[1] = src[1];
            node->aux_vec0[2] = src[2];
        }
        src += 3;
    }
    if ((anim_node->flags & 2U) != 0U) {
        if ((node->flags & 0x800U) == 0U || model == NULL) {
            node->aux_vec1[0] = src[0];
            node->aux_vec1[1] = src[1];
            node->aux_vec1[2] = src[2];
        }
    }
}

void Render_ProcessStep_073(void *obj_a, f32 scalar_a) {
    MichSceneModelHandle *self = obj_a;

    scene_set_lod_scalar(self->data->lod_group, scalar_a);
}

s32 Render_ProcessStep_074(void *obj_a, f32 scalar_a) {
    MichSceneModelHandle *self = obj_a;
    MichSceneModelData *data = self->data;
    s32 i;

    switch (data->kind) {
        case 0:
        case 1:
            Render_ProcessStep_073(self, scalar_a);
            data = self->data;
            for (i = 0; i < (s32)data->child_count; i++) {
                Render_ProcessStep_069(data->children[i], 1, scalar_a);
                data = self->data;
            }
            return 1;
        case 2:
            return 0;
        case 3:
            return 1;
        default:
            return -1;
    }
}

void Render_ProcessStep_075(void *obj_a, s32 val_b) {
    MichSceneModelHandle *self = obj_a;

    scene_set_lod_color(self->data->lod_group, val_b);
}

s32 Render_ProcessStep_076(void *obj_a, s32 val_b) {
    MichSceneModelHandle *self = obj_a;
    MichSceneModelData *data = self->data;
    s32 i;

    switch (data->kind) {
        case 0:
        case 1:
            Render_ProcessStep_075(self, val_b);
            data = self->data;
            for (i = 0; i < (s32)data->child_count; i++) {
                Render_ProcessStep_070(data->children[i], val_b, 1);
                data = self->data;
            }
            return 1;
        case 2:
            return 0;
        case 3:
            return 1;
        default:
            return -1;
    }
}

void Render_ProcessStep_077(void *obj_a) {
    MichSceneModelHandle *self = obj_a;
    MichSceneLodGroup *lod_group = self->data->lod_group;
    u8 *dma_ptr = lod_group->dma_chain;
    MichSceneLodMesh **meshes;
    s32 i;

    if (dma_ptr == NULL) {
        return;
    }

    meshes = lod_group->view_meshes[0];
    for (i = 0; i < (s32)lod_group->mesh_count; i++) {
        MichSceneLodMesh *mesh = meshes[i];
        u32 prim_count = mesh->prim_count;
        MichSceneLodPrim *prim = mesh->prims;

        while (prim_count > 0U) {
            u32 total_bytes = (u32)prim->qwc_count << 4;
            u32 rem = total_bytes - SCENE_LOD_PRIM_HDR_BYTES;
            u8 *cur = dma_ptr + SCENE_LOD_PRIM_HDR_BYTES;

            while (rem >= SCENE_LOD_MIN_REM_BYTES) {
                u32 vtx_count = scene_read_u32(cur, 0x04U);
                u8 *verts = cur + SCENE_LOD_BATCH_HDR_BYTES;
                u32 k;

                for (k = 0U; k < vtx_count; k++) {
                    /* TODO: game_protos.h includes unused val_b, val_c, val_d integer parameters. */
                    Anim_ProcessStep_047(verts + (k * SCENE_LOD_VERTEX_STRIDE) + 0x20U,
                                         0, 0, 0, 0.0f, 0.0f);
                }
                rem = rem - SCENE_LOD_BATCH_HDR_BYTES - (vtx_count * SCENE_LOD_VERTEX_STRIDE) -
                      SCENE_LOD_BATCH_FTR_BYTES;
                cur = verts + (vtx_count * SCENE_LOD_VERTEX_STRIDE) + SCENE_LOD_BATCH_FTR_BYTES;
            }
            dma_ptr = scene_align16(cur);
            prim_count--;
            prim++;
        }
    }
}

f32 Render_ProcessStep_078(void *obj_a, f32 scalar_a, f32 scalar_b) {
    MichSceneModelHandle *self = obj_a;
    MichSceneLodGroup *lod_group = self->data->lod_group;
    MichSceneLodMesh **meshes;
    MichSceneLodMesh *mesh;
    s16 mesh_count;
    s16 lod_index;

    if (lod_group == NULL) {
        return 0.0f;
    }
    meshes = lod_group->view_meshes[g_RenderViewContext];
    if (meshes == NULL) {
        return 0.0f;
    }
    mesh_count = lod_group->mesh_count;
    if (mesh_count == 0) {
        return 0.0f;
    }
    lod_index = self->lod_index;
    if (lod_index <= 0) {
        mesh = meshes[0];
    } else if ((s32)lod_index < (s32)mesh_count) {
        mesh = meshes[lod_index];
    } else {
        mesh = meshes[(s32)mesh_count - 1];
    }
    mesh->lod_scale = 255.0f / (scalar_a - scalar_b);
    mesh->lod_bias = (255.0f * scalar_b) / (scalar_b - scalar_a);
    return mesh->lod_bias;
}

s32 Render_ProcessStep_079(void *obj_a, s32 val_b) {
    MichSceneModelHandle *self = obj_a;
    MichSceneModelData *data;
    s32 i;

    if (self->load_status != 1) {
        return -1;
    }

    data = self->data;
    switch (data->kind) {
        case 0:
            for (i = 0; i < (s32)data->child_count; i++) {
                Render_ProcessStep_059(data->children[i], val_b, 1);
                data = self->data;
            }
            break;
        case 1:
            for (i = 0; i < (s32)data->child_count; i++) {
                Render_ProcessStep_058(data->children[i], val_b, 1);
                data = self->data;
            }
            Render_ProcessStep_071(self, val_b);
            data = self->data;
            break;
        case 2:
            for (i = 0; i < (s32)data->child_count; i++) {
                Render_ProcessStep_058(data->children[i], val_b, 1);
                data = self->data;
            }
            break;
        case 3:
            for (i = 0; i < (s32)data->child_count; i++) {
                Render_ProcessStep_060(data->children[i], val_b, 1);
                data = self->data;
            }
            break;
        default:
            return -1;
    }

    data->flags = (data->flags & ~8U) | (((u32)val_b & 1U) << 3);
    return val_b;
}

s32 Render_ProcessStep_080(void *obj_a, f32 scalar_a, f32 scalar_b) {
    MichSceneModelHandle *self = obj_a;
    void *gate_raw = g_RenderBuffer_007;
    MichZoneGateList *gate_list = gate_raw;
    MichSceneModelData *data;
    s32 i;

    if (self->load_status != 1 || scalar_a == scalar_b) {
        return 0;
    }

    data = self->data;
    if (Anim_GetOrSetField_019(self) != 0) {
        for (i = 0; i < (s32)data->child_count; i++) {
            if (ZoneGateList_IsGateLocked(gate_list, (u32)i) != 0) {
                Render_ProcessStep_064(data->children[i], scalar_a, scalar_b);
            }
            data = self->data;
        }
    } else if (Anim_GetOrSetField_018(self) != 0) {
        for (i = 0; i < (s32)data->child_count; i++) {
            MichSceneModelHandle *child = data->children[i];
            if ((child->flags & 0x20000000U) != 0U) {
                Render_ProcessStep_064(child, scalar_a, scalar_b);
            }
            data = self->data;
        }
    } else {
        for (i = 0; i < (s32)data->child_count; i++) {
            Render_ProcessStep_064(data->children[i], scalar_a, scalar_b);
            data = self->data;
        }
    }

    if (data->kind == 1U) {
        Render_ProcessStep_078(self, scalar_a, scalar_b);
    }
    return 1;
}

s32 Render_UpdateHelper_014(void *obj_a) {
    MichSceneModelHandle *self = obj_a;

    if (self->load_status != 1) {
        return -1;
    }
    /* TODO: game_protos.h omits s32 val_b ($a1) parameter forwarded to Render_ProcessStep_081. */
    return Render_ProcessStep_081(self, 0);
}

s32 Render_ProcessStep_081(void *obj_a, s32 val_b) {
    MichSceneModelHandle *self = obj_a;
    MichSceneModelData *data = self->data;
    s32 i;

    if (data->kind != 0U && data->kind != 1U) {
        return 0;
    }
    Render_ProcessStep_072(self, val_b, 0, 0);
    data = self->data;
    for (i = 0; i < (s32)data->child_count; i++) {
        Render_ProcessStep_068(data->children[i], val_b);
        data = self->data;
    }
    self->flags = (self->flags & ~0x00020000U) | (((u32)val_b & 1U) << 17);
    return 1;
}

s32 Render_ProcessStep_082(void *obj_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e) {
    MichSceneNode *self = obj_a;
    s32 i;

    scene_replace_lod_tex(self->lod_group, val_b, val_c, val_d, val_e);
    for (i = 0; i < (s32)self->child_count; i++) {
        Render_ProcessStep_082(self->children[i], val_b, val_c, val_d, val_e);
    }
    return 0;
}

s32 Render_ProcessStep_083(void *obj_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e) {
    MichSceneModelHandle *self = obj_a;

    scene_replace_lod_tex(self->data->lod_group, val_b, val_c, val_d, val_e);
    return 0;
}

s32 Render_ProcessStep_084(void *obj_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e, s32 val_f) {
    MichSceneModelHandle *self = obj_a;
    void *gate_raw = g_RenderBuffer_007;
    MichZoneGateList *gate_list = gate_raw;
    u32 gate_count;
    u32 i;
    u8 target_channel;

    if (self->load_status != 1) {
        return 0;
    }
    if (self->data->kind == 3U || self->data->kind == 2U) {
        return 1;
    }

    target_channel = (u8)val_f;
    gate_count = (u32)Render_GetOrSetField_006(gate_list);
    for (i = 0U; i < gate_count; i++) {
        s32 j;

        for (j = 0; j < 256; j++) {
            MichSceneGateEntry *entry = scene_unpack_obj(Render_GetOrSetField_007(gate_list, (s32)i));
            u8 ch = entry->channel_map[j];

            if (ch == 0xFFU) {
                break;
            }
            if (ch == target_channel) {
                Render_ProcessStep_082(self->data->children[i], val_b, val_c, val_d, val_e);
                break;
            }
        }
        gate_count = (u32)Render_GetOrSetField_006(gate_list);
    }
    return 1;
}

s32 Render_GetOrSetField_006(void *obj_a) {
    MichZoneGateList *gate_list = obj_a;

    return (s32)gate_list->gate_count;
}

s32 Render_GetOrSetField_007(void *obj_a, s32 val_b) {
    MichZoneGateList *gate_list = obj_a;

    return scene_pack_obj(&gate_list->gates[val_b]);
}

s32 Render_ProcessStep_085(void *obj_a, s32 val_b, s32 val_c, s32 val_d) {
    MichSceneModelHandle *self = obj_a;
    s32 tex_handle;
    s32 old_cbp;
    s32 old_tbp;
    MichSceneModelData *data;
    s32 i;

    if (self->load_status != 1) {
        return 0;
    }
    if (self->data->kind == 3U || self->data->kind == 2U) {
        return 1;
    }

    tex_handle = Render_UpdateHelper_015(self, val_b);
    if (tex_handle == 0) {
        return 0;
    }

    old_cbp = scene_get_tex_cbp(self, val_b);
    old_tbp = scene_get_tex_tbp(self, val_b);
    data = self->data;
    for (i = 0; i < (s32)data->child_count; i++) {
        Render_ProcessStep_082(data->children[i], old_cbp, old_tbp, val_c, val_d);
        data = self->data;
    }
    Render_ProcessStep_083(self, old_cbp, old_tbp, val_c, val_d);

    if (val_c >= 0) {
        MichSceneTexHandleObj *core_obj = scene_unpack_obj(Core_GetOrSetField_027(tex_handle));
        if (core_obj != NULL) {
            u64 cbp_bits = ((u64)(val_c & (s32)SCENE_TEX0_TBP0_MASK)) << 32;
            core_obj->tex0_val = (core_obj->tex0_val & ~((u64)SCENE_TEX0_TBP0_MASK << 32)) | cbp_bits;
        }
    }

    if (val_d >= 0) {
        MichSceneTexHandleObj *core_obj =
            scene_unpack_obj(Core_UpdateHelper_032(scene_unpack_obj(tex_handle)));
        if (core_obj != NULL) {
            s32 tbp_hi = val_d & ~0x1F;
            u32 tbp_lo = (u32)val_d & 0x1FU;
            u32 off_x = 0U;
            u32 off_y = 0U;
            u32 bit_step = 8U;

            core_obj->tex0_val =
                (core_obj->tex0_val & ~(u64)SCENE_TEX0_TBP0_MASK) |
                (u64)(val_d & (s32)SCENE_TEX0_TBP0_MASK);
            while (tbp_lo != 0U) {
                if ((tbp_lo & 1U) != 0U) {
                    off_x += bit_step;
                }
                if ((tbp_lo & 2U) != 0U) {
                    off_y += bit_step;
                }
                tbp_lo >>= 2;
                bit_step <<= 1;
            }
            core_obj->clut_val =
                (core_obj->clut_val & ~((u64)0x7FFULL << 32)) |
                (((u64)(off_x & 0x7FFU)) << 32);
            core_obj->clut_val =
                (core_obj->clut_val & ~((u64)0x7FFULL << 48)) |
                (((u64)(off_y & 0x7FFU)) << 48);
            core_obj->tex0_val =
                (core_obj->tex0_val & ~((u64)SCENE_TEX0_TBP0_MASK << 32)) |
                (((u64)(tbp_hi & (s32)SCENE_TEX0_TBP0_MASK)) << 32);
        }
    }
    return 1;
}

s32 Render_ProcessStep_086(void *obj_a) {
    /* TODO: game_protos.h omits s32 tex_idx ($a1) parameter. */
    return scene_get_tex_cbp(obj_a, 0);
}

s32 Render_ProcessStep_087(void *obj_a) {
    /* TODO: game_protos.h omits s32 tex_idx ($a1) parameter. */
    return scene_get_tex_tbp(obj_a, 0);
}

s32 Render_UpdateHelper_015(void *obj_a, s32 val_b) {
    MichSceneModelHandle *self = obj_a;
    MichSceneModelData *data;
    MichSceneTexTable *tex_table;

    if (self->load_status != 1) {
        return 0;
    }
    data = self->data;
    tex_table = data->tex_table;
    if (tex_table == NULL || val_b < 0 || val_b >= (s32)data->tex_count) {
        return 0;
    }
    return (s32)tex_table->tex_ids[val_b];
}

s32 Render_UpdateHelper_016(void *obj_a) {
    MichSceneModelHandle *self = obj_a;

    if (self->load_status != 1) {
        return -1;
    }
    return (s32)self->data->tex_count;
}

s32 Render_UpdateHelper_017(void *obj_a) {
    MichSceneModelHandle *self = obj_a;

    if (self->load_status != 1) {
        return -1;
    }
    return (s32)self->data->child_count;
}

s32 Render_ProcessStep_088(void *obj_a, s32 val_b) {
    MichSceneNode *self = obj_a;
    MichSceneAnimHandle *target = scene_unpack_obj(val_b);
    s32 count = 0;
    s32 i;

    if (self->primary_model == target) {
        self->primary_model = NULL;
        count++;
        self->primary_frame = 0;
        self->state_flags_0 = 0U;
    } else if (self->blend_model == target) {
        self->blend_model = NULL;
        count++;
        self->blend_frame = 0;
        self->state_flags_1 = 0U;
    }

    for (i = 0; i < (s32)self->child_count; i++) {
        count += Render_ProcessStep_088(self->children[i], val_b);
    }
    return count;
}

s32 Render_ProcessStep_089(s32 val_a, s32 val_b, s32 val_c, s32 val_d) {
    MichSceneNode *self = scene_unpack_obj(val_a);
    MichSceneAnimHandle *new_model = scene_unpack_obj(val_b);

    Render_GetOrSetField_008(&self->blend_model, &self->primary_model);
    self->primary_model = new_model;
    self->primary_frame = 0;
    self->state_flags_0 = (u16)(self->state_flags_0 & ~6U);

    if (val_b != 0) {
        if ((val_c & 0xFF) == 1 && val_d != 0 && self->blend_model != self->primary_model) {
            self->interp_flags = (u16)((self->interp_flags & ~1U) | 1U);
            self->interp_cur = 0;
            self->interp_max = (s16)val_d;
            self->interp_mode = 3U;
        } else {
            self->interp_flags = (u16)(self->interp_flags & ~1U);
            self->interp_cur = 0;
            self->interp_max = 0;
            self->interp_mode = 3U;
        }
    } else {
        self->interp_flags = (u16)(self->interp_flags & ~1U);
        self->interp_cur = 0;
        self->interp_max = 0;
        self->interp_mode = 0U;
    }
    return 1;
}

s32 Render_GetOrSetField_008(void *obj_a, void *obj_b) {
    MichSceneAnimSlot *dst = obj_a;
    MichSceneAnimSlot *src = obj_b;

    dst->handle = src->handle;
    dst->frame = src->frame;
    dst->flags = src->flags;
    return scene_pack_obj(dst);
}

void Render_GetOrSetField_009(void) {
    /* TODO: game_protos.h omits s32 node_handle ($a0) parameter forwarded to Render_ProcessStep_089. */
    Render_ProcessStep_089(0, 0, 0, 0);
}

s32 Render_UpdateHelper_018(void *obj_a) {
    MichSceneNode *self = obj_a;

    if (self->interp_mode == 1U) {
        self->interp_mode = 3U;
        self->state_flags_0 = (u16)(self->state_flags_0 & ~8U);
        return 1;
    }
    return 0;
}

s32 Render_ProcessStep_090(void *obj_a, s32 val_b) {
    MichSceneNode *self = obj_a;

    (void)val_b;
    if ((self->state_flags_0 & 4U) != 0U || self->primary_model == NULL) {
        self->primary_frame = 0;
    } else {
        s16 frame_count = (s16)self->primary_model->info->frame_count;
        if (frame_count <= 0) {
            self->primary_frame = -1;
        } else {
            self->primary_frame = (s16)(frame_count - 1);
        }
    }
    self->interp_mode = 4U;
    self->state_flags_0 = (u16)((self->state_flags_0 & ~8U) | 8U);
    return 1;
}

s32 Render_ProcessStep_091(s32 val_a, void *obj_b) {
    MichSceneModelHandle *model = obj_b;
    MichSceneModelData *data = model->data;
    s32 i;

    for (i = 0; i < (s32)data->child_count; i++) {
        Render_ProcessStep_092(scene_unpack_obj(val_a), scene_pack_obj(data->children[i]));
        data = model->data;
    }
    return (s32)data->child_count;
}

void Render_ProcessStep_092(void *obj_a, s32 val_b) {
    MichSceneNode *self = obj_a;
    s32 i;

    if (self->attach_handle == val_b) {
        self->attach_handle = 0;
        self->attach_target->flags &= ~0x00001000U;
    }
    for (i = 0; i < (s32)self->child_count; i++) {
        Render_ProcessStep_092(self->children[i], val_b);
    }
}

f32 Render_ProcessStep_093(void *obj_a, s32 val_b, s32 val_c, s32 val_d) {
    MichSceneNode *self = obj_a;
    MichSceneAnimNode *primary_anim = scene_unpack_obj(val_b);
    MichSceneAnimNode *blend_anim = scene_unpack_obj(val_c);
    MichSceneAnimEval *eval = scene_unpack_obj(val_d);
    s32 i;

    if ((self->flags & 4U) == 0U && self->current_frame < eval->frame) {
        f32 *vec0_ptr;

        self->current_frame = eval->frame;
        vec0_ptr = eval->vec0 + primary_anim->vec_index;
        scene_set_blend_axis_pos(self, primary_anim, self->primary_model, &vec0_ptr, 0);

        if (eval->vec1 != NULL) {
            if (blend_anim != NULL) {
                scene_set_aux_vecs(self, blend_anim, self->blend_model,
                                   eval->vec1 + blend_anim->vec_index);
            } else {
                scene_set_aux_vecs(self, primary_anim, self->primary_model,
                                   eval->vec1 + primary_anim->vec_index);
            }
        }

        if (self->mirror_node != NULL) {
            s16 saved_frame = eval->frame;
            MichSceneNode *mirror = self->mirror_node;

            Render_ProcessStep_093(mirror, val_b, val_c, val_d);
            eval->frame = saved_frame;
            mirror->pos[0] = self->pos[0];
            mirror->pos[1] = self->pos[1];
            mirror->pos[2] = self->pos[2];
            mirror->rot[0] = self->rot[0];
            mirror->rot[1] = self->rot[1];
            mirror->rot[2] = self->rot[2];
            if (eval->vec1 != NULL) {
                mirror->aux_vec0[0] = self->aux_vec0[0];
                mirror->aux_vec0[1] = self->aux_vec0[1];
                mirror->aux_vec0[2] = self->aux_vec0[2];
                mirror->aux_vec1[0] = self->aux_vec1[0];
                mirror->aux_vec1[1] = self->aux_vec1[1];
                mirror->aux_vec1[2] = self->aux_vec1[2];
            }
        }
    }

    if (eval->frame < 0) {
        self->current_frame = self->default_frame;
        eval->frame = self->default_frame;
    }

    if ((self->flags & 8U) == 0U) {
        for (i = 0; i < (s32)primary_anim->child_count; i++) {
            MichSceneAnimNode *anim_child = primary_anim->children[i];
            MichSceneAnimNode *blend_child = NULL;
            s32 j;

            if (blend_anim != NULL) {
                for (j = 0; j < (s32)blend_anim->child_count; j++) {
                    MichSceneAnimNode *cand = blend_anim->children[j];
                    if (cand->id >= anim_child->id) {
                        if (cand->id == anim_child->id) {
                            blend_child = cand;
                        }
                        break;
                    }
                }
            }

            for (j = 0; j < (s32)self->child_count; j++) {
                MichSceneNode *child = self->children[j];
                if (child->id >= anim_child->id) {
                    if (child->id == anim_child->id) {
                        if (child->primary_model == NULL || child->primary_model->load_status != 1) {
                            Render_ProcessStep_093(child, scene_pack_obj(anim_child),
                                                   scene_pack_obj(blend_child), val_d);
                        }
                    }
                    break;
                }
            }
        }
    }

    return 0.0f;
}
