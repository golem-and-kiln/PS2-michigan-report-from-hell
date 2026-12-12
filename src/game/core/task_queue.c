/* View-clip/texture-swap manager, window camera projection, and core task list initialization. */
#include <math.h>

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "game_protos.h"
#include "core/task_queue.h"

static void taskq_init_frustum_planes(u8 *frustum, f32 fov_y, f32 aspect, f32 near_z, f32 far_z) {
    f32 tan_half = tanf(fov_y / 2.0f);
    f32 far_h = far_z * tan_half;
    f32 far_w = far_h / aspect;
    f32 near_h = near_z * tan_half;
    f32 near_w = near_h / aspect;
    f32 vec_a[4];
    f32 vec_b[4];

    Camera_GetOrSetField_005(frustum + 0xC0, -near_w, near_h, -near_z);
    Camera_GetOrSetField_005(frustum + 0xD0, -near_w, -near_h, -near_z);
    Camera_GetOrSetField_005(frustum + 0xE0, near_w, -near_h, -near_z);
    Camera_GetOrSetField_005(frustum + 0xF0, near_w, near_h, -near_z);
    Camera_GetOrSetField_005(frustum + 0x100, -far_w, far_h, -far_z);
    Camera_GetOrSetField_005(frustum + 0x110, -far_w, -far_h, -far_z);
    Camera_GetOrSetField_005(frustum + 0x120, far_w, -far_h, -far_z);
    Camera_GetOrSetField_005(frustum + 0x130, far_w, far_h, -far_z);

    Camera_GetOrSetField_005(vec_a, 0.0f, 0.0f, -far_z);
    Camera_GetOrSetField_005(vec_b, 0.0f, 0.0f, -1.0f);
    Camera_Vu0Transform_003(taskq_pack_ptr(frustum), taskq_pack_ptr(vec_a), vec_b);

    Camera_GetOrSetField_005(vec_a, 0.0f, 0.0f, -near_z);
    Camera_GetOrSetField_005(vec_b, 0.0f, 0.0f, 1.0f);
    Camera_Vu0Transform_003(taskq_pack_ptr(frustum + 0x10), taskq_pack_ptr(vec_a), vec_b);

    Camera_GetOrSetField_005(vec_a, 0.0f, 0.0f, 0.0f);
    Camera_Vu0Transform_002(taskq_pack_ptr(frustum + 0x20), vec_a, frustum + 0xD0, frustum + 0xC0);
    Camera_Vu0Transform_002(taskq_pack_ptr(frustum + 0x30), vec_a, frustum + 0xF0, frustum + 0xE0);
    Camera_Vu0Transform_002(taskq_pack_ptr(frustum + 0x40), vec_a, frustum + 0xE0, frustum + 0xD0);
    Camera_Vu0Transform_002(taskq_pack_ptr(frustum + 0x50), vec_a, frustum + 0xC0, frustum + 0xF0);
}

static s32 taskq_load_view_clip_data(
    MichViewClip *self,
    s32 archive_handle,
    s32 entry_index,
    s32 sub_entry_base,
    s32 sub_arg) {
    u8 *p = taskq_unpack_ptr((s32)Archive_GetEntryOffset(taskq_unpack_ptr(archive_handle), entry_index));
    const void *raw_hdr = p;
    const u32 *hdr_u32 = raw_hdr;
    u32 flags_word;
    u32 i;
    s32 s;

    if (p[0] != 'N' || p[1] != 'P' || p[2] != 'V' || p[3] != 'S') {
        return 0;
    }

    self->node_count = hdr_u32[1];
    self->tex_count = hdr_u32[2];
    flags_word = hdr_u32[3];
    p += 0x10;

    self->clip_type = flags_word & 0xFFU;
    self->has_tex_swap = ((flags_word & 0xF00U) != 0U) ? 1U : 0U;
    self->has_obj_swap = ((flags_word & 0xF000U) != 0U) ? 1U : 0U;

    self->nodes_ptr = Boot_ProcessStep_007((s32)(self->node_count * TASKQ_NODE_STRIDE));
    if (self->node_count > 0U) {
        MichViewClipNode *nodes = taskq_unpack_ptr(self->nodes_ptr);

        for (i = 0U; i < self->node_count; i++) {
            MichViewClipNode *node = &nodes[i];
            const void *raw_p = p;
            const f32 *src_f = raw_p;

            Core_GetOrSetField_004(node);
            node->vec_a[0] = src_f[0];
            node->vec_a[1] = src_f[1];
            node->vec_a[2] = src_f[2];
            node->vec_a[3] = src_f[3];
            node->vec_b[0] = src_f[4];
            node->vec_b[1] = src_f[5];
            node->vec_b[2] = src_f[6];
            node->vec_b[3] = src_f[7];
            p += 0x20;
        }
    }

    if (self->has_tex_swap != 0U) {
        u32 read_bytes = 0U;
        MichTexSwapSlot *slots;
        s32 col_pos = 0;
        s32 row_pos = 0;

        scePrintf("TexSwap     Load\n");
        self->tex_entries_ptr = Boot_ProcessStep_007((s32)(self->tex_count * TASKQ_TEX_ENTRY_STRIDE));
        self->swap_slots_ptr = Boot_ProcessStep_007(TASKQ_SWAP_POOL_BYTES);
        slots = taskq_unpack_ptr(self->swap_slots_ptr);

        for (s = 0; s < TASKQ_SWAP_SLOT_COUNT; s++) {
            slots[s].tex_id = 0xFFU;
            slots[s].active_flag = 0U;
            slots[s].src_x = (u16)(col_pos % 0x280);
            slots[s].src_y = (u16)((col_pos / 0x280) << 6);
            slots[s].src_tbp = (u16)Core_ProcessStep_009(slots[s].src_x, slots[s].src_y);
            slots[s].dst_x = (u16)((row_pos & 0x7F) + 0x200);
            slots[s].dst_y = (u16)(((row_pos >> 7) << 4) + 0x1A0);
            slots[s].dst_tbp = (u16)Core_ProcessStep_009(slots[s].dst_x, slots[s].dst_y);
            slots[s].lru_age = 0U;
            col_pos += 0x40;
            row_pos += 0x10;
        }

        if (self->tex_count > 0U) {
            u8 *tex_base = taskq_unpack_ptr(self->tex_entries_ptr);

            for (i = 0U; i < self->tex_count; i++) {
                tex_base[i * TASKQ_TEX_ENTRY_STRIDE + 0x50] = *p++;
                read_bytes = (read_bytes + 1U) & 0xFFU;
            }
        }

        if (self->node_count > 0U) {
            MichViewClipNode *nodes = taskq_unpack_ptr(self->nodes_ptr);

            for (i = 0U; i < self->node_count; i++) {
                u8 cnt = *p++;
                u8 *list;
                u8 j;

                read_bytes = (read_bytes + 1U) & 0xFFU;
                nodes[i].list_len = cnt;
                nodes[i].list_ptr = Boot_ProcessStep_007((s32)cnt + 1);
                list = taskq_unpack_ptr(nodes[i].list_ptr);
                for (j = 0U; j < cnt; j++) {
                    list[j] = *p++;
                    read_bytes = (read_bytes + 1U) & 0xFFU;
                }
                list[cnt] = 0xFFU;
            }
        }

        scePrintf("read_byte %d\n", (s32)read_bytes);
        if ((read_bytes & 3U) != 0U) {
            p += (4U - (read_bytes & 3U));
        }
    }

    if (self->has_obj_swap != 0U) {
        u8 *sub_base;
        const void *raw_cnt = p;
        const u32 *cnt_word = raw_cnt;

        scePrintf("ObjSwap     Load\n");
        self->sub_count = *cnt_word;
        p += 4;
        self->sub_objs_ptr = Boot_ProcessStep_007((s32)(self->sub_count << 8));
        sub_base = taskq_unpack_ptr(self->sub_objs_ptr);

        for (i = 0U; i < self->sub_count; i++) {
            u8 *sub = sub_base + i * TASKQ_SUB_OBJ_STRIDE;
            const void *raw_ids = p;
            const u32 *ids = raw_ids;
            u32 id_a = ids[0];
            u32 id_b = ids[1];
            void *entry_data = taskq_unpack_ptr(
                (s32)Archive_GetEntryOffset(taskq_unpack_ptr(archive_handle), sub_entry_base + (s32)i));
            const void *raw_sub = sub;
            const u32 *sub_u32 = raw_sub;
            u32 sub_node_cnt;
            u32 j;

            p += 8;
            Audio_UpdateHelper_020(sub);
            Core_GetOrSetField_003(sub, (s32)i);
            Audio_ProcessStep_027(sub, (s32)id_a, (s32)id_b, taskq_pack_ptr(entry_data), sub_arg);
            if (id_a != id_b) {
                sub[0xF0] = 1U;
            }

            sub_node_cnt = sub_u32[1];
            for (j = 0U; j < sub_node_cnt; j++) {
                u8 *dst_entry = taskq_unpack_ptr((s32)sub_u32[0xE0 / 4]) + j * 0x50;
                const void *raw_src = p;
                const f32 *src_f = raw_src;
                void *raw_dst = dst_entry;
                f32 *dst_f = raw_dst;

                dst_f[0] = src_f[0];
                dst_f[1] = src_f[1];
                dst_f[2] = src_f[2];
                dst_f[3] = src_f[3];
                dst_f[4] = src_f[4];
                dst_f[5] = src_f[5];
                dst_f[6] = src_f[6];
                dst_f[7] = src_f[7];
                dst_f[12] = src_f[8];
                dst_f[13] = src_f[9];
                dst_f[14] = src_f[10];
                dst_f[15] = src_f[11];
                dst_f[16] = src_f[12];
                dst_f[17] = src_f[13];
                dst_f[18] = src_f[14];
                dst_f[19] = src_f[15];
                p += 0x40;
                Camera_GetOrSetField_005(dst_entry + 0x20, 0.0f, 0.0f, 0.0f);
            }
        }
        self->state = 4;
        return 1;
    }

    self->state = 5;
    return 1;
}

void Core_GetOrSetField_001(s32 val_a) {
    Render_ProcessStep_080(taskq_unpack_ptr(val_a + 0x10), 0.0f, 0.0f);
}

f32 Core_ProcessStep_001(void *obj_a, s32 val_b, void *obj_c) {
    const u8 *sub = obj_a;
    f32 *out_vec = obj_c;
    const void *raw_sub = sub;
    const u32 *sub_u32 = raw_sub;
    u32 count = sub_u32[1];
    s32 state = (s32)sub_u32[0xE4 / 4];

    if (state == 6 && (u32)val_b < count) {
        const void *raw_entry = (const u8 *)taskq_unpack_ptr((s32)sub_u32[0xE0 / 4]) + (u32)val_b * 0x50U;
        const f32 *entry = raw_entry;

        out_vec[0] = entry[0];
        out_vec[1] = entry[1];
        out_vec[2] = entry[2];
    }
    return 0.0f;
}

f32 Core_ProcessStep_002(void *obj_a, s32 val_b, void *obj_c) {
    const u8 *sub = obj_a;
    f32 *out_vec = obj_c;
    const void *raw_sub = sub;
    const u32 *sub_u32 = raw_sub;
    u32 count = sub_u32[1];
    s32 state = (s32)sub_u32[0xE4 / 4];

    if (state == 6 && (u32)val_b < count) {
        const void *raw_entry = (const u8 *)taskq_unpack_ptr((s32)sub_u32[0xE0 / 4]) + (u32)val_b * 0x50U;
        const f32 *entry = raw_entry;

        out_vec[0] = entry[4];
        out_vec[1] = entry[5];
        out_vec[2] = entry[6];
    }
    return 0.0f;
}

void Core_UpdateHelper_001(void *obj_a, s32 val_b, f32 scalar_a, f32 scalar_b, f32 scalar_c) {
    const u8 *sub = obj_a;
    const void *raw_sub = sub;
    const u32 *sub_u32 = raw_sub;
    u32 count = sub_u32[1];
    s32 state = (s32)sub_u32[0xE4 / 4];

    if (state == 6 && (u32)val_b < count) {
        u8 *entry_base = taskq_unpack_ptr((s32)sub_u32[0xE0 / 4]);
        void *raw_entry = entry_base + (u32)val_b * 0x50U;
        f32 *entry = raw_entry;

        entry[8] = scalar_a;
        entry[9] = scalar_b;
        entry[10] = scalar_c;
    }
}

s32 Core_ProcessStep_003(void *obj_a) {
    MichViewClip *self = obj_a;
    u32 i;

    if (self->nodes_ptr != 0) {
        MichViewClipNode *nodes = taskq_unpack_ptr(self->nodes_ptr);

        for (i = 0U; i < self->node_count; i++) {
            Core_UpdateHelper_002(&nodes[i]);
        }
        Boot_ProcessStep_009(self->nodes_ptr);
        self->nodes_ptr = 0;

        if (self->tex_entries_ptr != 0) {
            Boot_ProcessStep_009(self->tex_entries_ptr);
            self->tex_entries_ptr = 0;
        }
        if (self->swap_slots_ptr != 0) {
            Boot_ProcessStep_009(self->swap_slots_ptr);
            self->swap_slots_ptr = 0;
        }
    }

    if (self->sub_count > 0U && self->sub_objs_ptr != 0) {
        u8 *sub_base = taskq_unpack_ptr(self->sub_objs_ptr);
        s32 all_done = 1;

        for (i = 0U; i < self->sub_count; i++) {
            u8 *sub = sub_base + i * TASKQ_SUB_OBJ_STRIDE;

            Audio_ProcessStep_030(sub);
            if (Core_GetOrSetField_002(sub) != 0) {
                all_done = 0;
            }
        }
        if (all_done == 0) {
            self->state = 7;
            return 0;
        }
    }

    if (self->sub_objs_ptr != 0) {
        Boot_ProcessStep_009(self->sub_objs_ptr);
        self->sub_objs_ptr = 0;
    }

    if (self->gmf_target != 0) {
        Camera_GetOrSetField_007(taskq_unpack_ptr(self->gmf_target), 0);
        self->gmf_target = 0;
    }

    self->state = 0;
    self->node_count = 0U;
    self->tex_count = 0U;
    self->sub_count = 0U;
    self->clip_type = 0U;
    self->has_tex_swap = 0U;
    self->has_obj_swap = 0U;
    self->tex_swap_dirty = 0U;
    scePrintf("nViewClip   Release!\n\n");
    return 0;
}

s32 Core_GetOrSetField_002(void *obj_a) {
    const u8 *sub = obj_a;
    const void *raw = sub + 0xE4;
    const s32 *state_ptr = raw;

    return *state_ptr;
}

void Core_UpdateHelper_002(void *obj_a) {
    MichViewClipNode *node = obj_a;

    if (node->list_ptr != 0) {
        Boot_ProcessStep_009(node->list_ptr);
    }
    node->list_ptr = 0;
}

s32 Core_ProcessStep_004(void *obj_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e) {
    MichViewClip *self = obj_a;

    if (self->state == 5) {
        return 1;
    }
    if (self->state == 4) {
        u8 *sub_base = taskq_unpack_ptr(self->sub_objs_ptr);
        s32 all_ready = 1;
        u32 i;

        for (i = 0U; i < self->sub_count; i++) {
            u8 *sub = sub_base + i * TASKQ_SUB_OBJ_STRIDE;

            Audio_ProcessStep_029(taskq_pack_ptr(sub));
            if (Core_GetOrSetField_002(sub) != 6) {
                all_ready = 0;
            }
        }
        if (all_ready != 0) {
            self->state = 5;
            return 1;
        }
        return 0;
    }
    if (self->state == 0) {
        scePrintf("nViewClip   Init!\n");
        return taskq_load_view_clip_data(self, val_b, val_c, val_d, val_e);
    }
    return 1;
}

void Core_GetOrSetField_003(void *obj_a, s32 val_b) {
    u8 *sub = obj_a;
    void *raw = sub + 0xE8;
    s32 *idx_ptr = raw;

    *idx_ptr = val_b;
}

void Core_GetOrSetField_004(void *obj_a) {
    MichViewClipNode *node = obj_a;

    node->list_ptr = 0;
}

s32 Core_ProcessStep_005(void *obj_a, s32 val_b) {
    MichViewClip *self = obj_a;
    void *gmf;
    s32 gmf_node_cnt;
    s32 gmf_tex_cnt;
    u32 i;

    if (self->state != 5) {
        return 0;
    }

    self->gmf_target = val_b;
    gmf = taskq_unpack_ptr(val_b);

    if (self->has_tex_swap != 0U) {
        u8 *disp_base = taskq_unpack_ptr(taskq_pack_ptr(g_DisplayBufferState) + (g_RenderViewContext << 12));
        MichViewClipTexEntry *entries = taskq_unpack_ptr(self->tex_entries_ptr);

        for (i = 0U; i < self->tex_count; i++) {
            MichViewClipTexEntry *entry = &entries[i];
            s32 tex_handle = Audio_GetOrSetField_007(entry);
            s32 tex_info = Render_UpdateHelper_015(gmf, (s32)i);

            Audio_UpdateHelper_010(entry, tex_info);
            if (entry->entry_type == 'B') {
                /* game_protos.h declares Render_ProcessStep_086/087(void *obj_a); binary also passes i. */
                s32 a = Render_ProcessStep_086(gmf);
                s32 b = Render_ProcessStep_087(gmf);

                Render_ProcessStep_084(gmf, a, b, (s32)i, (s32)i, (s32)(i & 0xFFU));
            } else {
                entry->entry_type = 0;
                Audio_GetOrSetField_008(taskq_pack_ptr(entry), taskq_pack_ptr(disp_base));
            }
            (void)tex_handle;
        }
    }

    self->state = 6;
    scePrintf("nViewClip   \x8F\x80\x94\xF5\x8A\xAE\x97\xB9\n");
    scePrintf(
        "Node %d, Tex %d, ClipType %d, TexSwap %d, ObjSwap %d\n",
        (s32)self->node_count,
        (s32)self->tex_count,
        (s32)self->clip_type,
        (s32)self->has_tex_swap,
        (s32)self->has_obj_swap);

    gmf_node_cnt = Render_UpdateHelper_017(gmf);
    gmf_tex_cnt = Render_UpdateHelper_016(gmf);
    scePrintf("Node %d, Tex %d  -----TargetGmf\n", gmf_node_cnt, gmf_tex_cnt);

    if (self->has_obj_swap != 0U && self->sub_count > 0U) {
        u8 *sub_base = taskq_unpack_ptr(self->sub_objs_ptr);

        for (i = 0U; i < self->sub_count; i++) {
            const void *raw_sub = sub_base + i * TASKQ_SUB_OBJ_STRIDE;
            const s32 *sub_words = raw_sub;

            scePrintf("obj buf %d, pos %d\n", sub_words[0], sub_words[1]);
        }
    }

    scePrintf("\n");
    return 0;
}

f32 Core_UpdateHelper_003(s32 val_a, f32 scalar_a, f32 scalar_b, f32 scalar_c, f32 scalar_d) {
    u8 *base = taskq_unpack_ptr(val_a);
    f32 clamped_far = scalar_d;

    if (clamped_far > 6000.0f) {
        clamped_far = 6000.0f;
    }
    taskq_init_frustum_planes(base + 0x20, scalar_a, 0.7f, scalar_c, clamped_far);
    (void)scalar_b;
    return 0.0f;
}

s32 Core_Vu0Transform_001(void *obj_a) {
    MichViewClip *self = obj_a;
    f32 rot_x;
    f32 rot_y;
    f32 rot_z;
    f32 mtx_a[4][4];
    f32 mtx_b[4][4];
    u32 i;

    if (self->state != 6) {
        return 0;
    }

    rot_x = self->rot[0];
    rot_y = TASKQ_PI_F + self->rot[1];
    rot_z = self->rot[2];

    if (rot_y > TASKQ_PI_F) {
        rot_y -= TASKQ_TWO_PI_F;
    } else if (rot_y < -TASKQ_PI_F) {
        rot_y += TASKQ_TWO_PI_F;
    }

    sceVu0UnitMatrix(mtx_a);
    sceVu0RotMatrixZ(mtx_b, mtx_a, rot_z);
    sceVu0RotMatrixX(mtx_a, mtx_b, rot_x);
    sceVu0RotMatrixY(mtx_b, mtx_a, rot_y);
    sceVu0TransMatrix(mtx_a, mtx_b, self->pos);
    Camera_Vu0Transform_001(taskq_pack_ptr(self->frustum_data));

    if (self->has_tex_swap == 0U) {
        MichViewClipNode *nodes = taskq_unpack_ptr(self->nodes_ptr);

        for (i = 0U; i < self->node_count; i++) {
            nodes[i].visible_flag = (u8)(Camera_ProcessStep_028(
                taskq_pack_ptr(self->frustum_data),
                taskq_pack_ptr(&nodes[i])) != 0);
        }
    } else if (self->has_tex_swap == 1U) {
        MichViewClipTexEntry *entries = taskq_unpack_ptr(self->tex_entries_ptr);
        MichViewClipNode *nodes = taskq_unpack_ptr(self->nodes_ptr);

        for (i = 0U; i < self->tex_count; i++) {
            entries[i].visible_flag = 0;
        }

        for (i = 0U; i < self->node_count; i++) {
            nodes[i].visible_flag = (u8)(Camera_ProcessStep_028(
                taskq_pack_ptr(self->frustum_data),
                taskq_pack_ptr(&nodes[i])) != 0);
            if (nodes[i].visible_flag != 0U && nodes[i].list_len > 0U) {
                const u8 *list = taskq_unpack_ptr(nodes[i].list_ptr);
                u8 j;

                for (j = 0U; j < nodes[i].list_len; j++) {
                    entries[list[j]].visible_flag = 1;
                }
            }
        }
        Core_ProcessStep_006(taskq_pack_ptr(self));
    }

    if (self->has_obj_swap != 0U) {
        Core_ProcessStep_008(self);
    }

    return 0;
}

s32 Core_ProcessStep_006(s32 val_a) {
    MichViewClip *self = taskq_unpack_ptr(val_a);
    MichTexSwapSlot *slots = taskq_unpack_ptr(self->swap_slots_ptr);
    MichViewClipTexEntry *entries = taskq_unpack_ptr(self->tex_entries_ptr);
    s32 i;
    u32 ti;

    WaitSema(g_BootState_076);

    for (i = 0; i < TASKQ_SWAP_SLOT_COUNT; i++) {
        slots[i].active_flag = 0U;
    }

    if (self->tex_swap_dirty == 0U) {
        for (ti = 0U; ti < self->tex_count; ti++) {
            if (entries[ti].visible_flag != 0) {
                entries[ti].swapped_flag = 0;
                if (entries[ti].entry_type == 'B') {
                    for (i = 0; i < TASKQ_SWAP_SLOT_COUNT; i++) {
                        if (slots[i].tex_id == (u8)ti) {
                            slots[i].active_flag = 1U;
                            entries[ti].swapped_flag = 1;
                            break;
                        }
                    }
                }
            }
        }
    } else {
        s32 disp_addr = taskq_pack_ptr(g_DisplayBufferState) + (g_RenderViewContext << 12);

        for (ti = 0U; ti < self->tex_count; ti++) {
            if (entries[ti].entry_type == 'B') {
                Audio_GetOrSetField_008(taskq_pack_ptr(&entries[ti]), disp_addr);
            } else if (entries[ti].entry_type == 0) {
                for (i = 0; i < TASKQ_SWAP_SLOT_COUNT; i++) {
                    if (slots[i].tex_id == (u8)ti) {
                        slots[i].active_flag = 1U;
                        entries[ti].swapped_flag = 1;
                        Audio_GetOrSetField_008(taskq_pack_ptr(&entries[ti]), disp_addr);
                        break;
                    }
                }
            }
        }
        self->tex_swap_dirty = 0U;
    }

    for (ti = 0U; ti < self->tex_count; ti++) {
        if (entries[ti].visible_flag != 0 &&
            entries[ti].swapped_flag == 0 &&
            entries[ti].entry_type == 'B') {
            u8 best_age = 0xFFU;
            s32 best_idx = -1;

            for (i = 0; i < TASKQ_SWAP_SLOT_COUNT; i++) {
                if (slots[i].active_flag != 0U) {
                    slots[i].lru_age = 0xFFU;
                } else if (slots[i].lru_age == 0U) {
                    best_idx = i;
                    break;
                } else {
                    slots[i].lru_age--;
                    if (slots[i].lru_age < best_age) {
                        best_age = slots[i].lru_age;
                        best_idx = i;
                    }
                }
            }

            if (best_idx >= 0) {
                Core_ProcessStep_007(taskq_pack_ptr(self), &slots[best_idx], (s32)ti);
                slots[best_idx].active_flag = 1U;
            } else {
                scePrintf("TexSwap OverFlow! B\n");
            }
        }
    }

    return SignalSema(g_BootState_076);
}

s32 Core_ProcessStep_007(s32 val_a, void *obj_b, s32 val_c) {
    MichViewClip *self = taskq_unpack_ptr(val_a);
    MichTexSwapSlot *slot = obj_b;
    MichViewClipTexEntry *entries = taskq_unpack_ptr(self->tex_entries_ptr);
    MichViewClipTexEntry *entry = &entries[val_c];
    void *gmf = taskq_unpack_ptr(self->gmf_target);
    u8 *buf0;
    u8 *buf1;
    u64 q;

    if (slot->tex_id != 0xFFU) {
        Render_ProcessStep_084(
            gmf,
            slot->src_tbp,
            slot->dst_tbp,
            slot->tex_id,
            slot->tex_id,
            slot->tex_id);
    }

    Render_ProcessStep_084(
        gmf,
        val_c,
        val_c,
        slot->src_tbp,
        slot->dst_tbp,
        (u8)val_c);

    slot->tex_id = (u8)val_c;
    buf0 = taskq_unpack_ptr(entry->pkt_buf0);
    buf1 = taskq_unpack_ptr(entry->pkt_buf1);

    {
        void *raw_buf0_20 = buf0 + 0x20;
        u64 *q_buf0_20 = raw_buf0_20;
        void *raw_buf1_10 = buf1 + 0x10;
        u64 *q_buf1_10 = raw_buf1_10;
        void *raw_buf0_30 = buf0 + 0x30;
        u64 *q_buf0_30 = raw_buf0_30;
        void *raw_buf1_20 = buf1 + 0x20;
        u64 *q_buf1_20 = raw_buf1_20;

        q = *q_buf0_20;
        q = (q & ~(0x3FFFULL << 32)) | ((u64)(slot->src_tbp & 0x3FFFU) << 32);
        *q_buf0_20 = q;

        q = *q_buf1_10;
        q = (q & ~(0x3FFFULL << 32)) | ((u64)(slot->dst_tbp & 0x3FFFU) << 32);
        *q_buf1_10 = q;

        q = *q_buf0_30;
        q &= ~(0x7FFULL << 32);
        q &= ~(0x7FFULL << 48);
        *q_buf0_30 = q;

        q = *q_buf1_20;
        q &= ~(0x7FFULL << 32);
        q &= ~(0x7FFULL << 48);
        *q_buf1_20 = q;
    }

    return Audio_GetOrSetField_009(
        taskq_pack_ptr(entry),
        taskq_pack_ptr(g_DisplayBufferState) + (g_RenderViewContext << 12));
}

s32 Core_ProcessStep_008(void *obj_a) {
    MichViewClip *self = obj_a;
    u8 *sub_base = taskq_unpack_ptr(self->sub_objs_ptr);
    u32 i;

    for (i = 0U; i < self->sub_count; i++) {
        Audio_ProcessStep_028(sub_base + i * TASKQ_SUB_OBJ_STRIDE, taskq_pack_ptr(self->frustum_data));
    }
    return 0;
}

s32 Core_ProcessStep_009(s32 val_a, s32 val_b) {
    s32 x = val_a & 0xFFFF;
    s32 y = val_b & 0xFFFF;
    s32 page_y = (y >> 5) * 20;
    s32 page_x = (x >> 5) << 4;
    s32 rem_y = y & 0x1F;
    s32 rem_x = x & 0x1F;
    s32 blk = ((rem_y >> 4) << 3) + ((rem_x >> 4) << 2);

    return (page_y * 16 + page_x + blk + 0x1E00) & 0xFFFF;
}

s32 Core_ProcessStep_010(void *obj_a, f32 scalar_a, f32 scalar_b) {
    MichViewClip *self = obj_a;

    if (self->state == 6 && self->has_obj_swap != 0U) {
        u8 *sub_base = taskq_unpack_ptr(self->sub_objs_ptr);
        u32 i;

        for (i = 0U; i < self->sub_count; i++) {
            Render_ProcessStep_080(sub_base + i * TASKQ_SUB_OBJ_STRIDE + 0x10, scalar_a, scalar_b);
        }
    }
    return 0;
}

void Core_UpdateHelper_004(void *obj_a) {
    MichViewClip *self = obj_a;

    if (self->state == 6 && self->has_tex_swap != 0U) {
        self->tex_swap_dirty = 1U;
    }
}

s32 Core_UpdateHelper_005(void *obj_a, s32 val_b, s32 val_c, s32 val_d) {
    MichViewClip *self = obj_a;

    if (self->state == 6 && self->has_obj_swap != 0U && (u32)val_b < self->sub_count) {
        u8 *sub = taskq_unpack_ptr(self->sub_objs_ptr) + (u32)val_b * TASKQ_SUB_OBJ_STRIDE;

        Core_ProcessStep_001(sub, val_c, taskq_unpack_ptr(val_d));
    }
    return 0;
}

s32 Core_UpdateHelper_006(void *obj_a, s32 val_b, s32 val_c, s32 val_d) {
    MichViewClip *self = obj_a;

    if (self->state == 6 && self->has_obj_swap != 0U && (u32)val_b < self->sub_count) {
        u8 *sub = taskq_unpack_ptr(self->sub_objs_ptr) + (u32)val_b * TASKQ_SUB_OBJ_STRIDE;

        Core_ProcessStep_002(sub, val_c, taskq_unpack_ptr(val_d));
    }
    return 0;
}

s32 Core_UpdateHelper_007(void *obj_a, s32 val_b, s32 val_c) {
    MichViewClip *self = obj_a;

    if (self->state == 6 && self->has_obj_swap != 0U && (u32)val_b < self->sub_count) {
        u8 *sub = taskq_unpack_ptr(self->sub_objs_ptr) + (u32)val_b * TASKQ_SUB_OBJ_STRIDE;

        Core_UpdateHelper_001(sub, val_c, 0.0f, 0.0f, 0.0f);
    }
    return 0;
}

void Core_ProcessStep_011(void *obj_a) {
    MichViewClip *self = obj_a;

    self->win_state = 0;
    self->target_a = 0;
    self->target_b = 0;
    self->anim_handle = 0;
    self->win_cfg_ptr = 0;

    /* game_protos.h declares Audio_GetOrSetField_013/015/017(void); binary passes sub-block pointers. */
    Audio_GetOrSetField_013();
    Audio_UpdateHelper_011(taskq_pack_ptr(self->sub_block_2a0));
    Audio_GetOrSetField_015();
    Audio_UpdateHelper_012(taskq_pack_ptr(self->sub_block_360));
    Audio_ProcessStep_014(self->sub_block_360, 0);
    Audio_GetOrSetField_017();
    Audio_UpdateHelper_013(taskq_pack_ptr(self->sub_block_3c0));
    Audio_ProcessStep_015(self->sub_block_3c0, 0);
    Audio_ProcessStep_022(taskq_pack_ptr(self));
    Audio_ProcessStep_023(taskq_pack_ptr(self));
}

void Core_GetOrSetField_005(void *obj_a) {
    MichViewClip *self = obj_a;

    self->win_state = 0;
    self->target_a = 0;
    self->target_b = 0;
    self->anim_handle = 0;
    self->win_cfg_ptr = 0;
}

s32 Core_ProcessStep_012(void *obj_a) {
    MichViewClip *self = obj_a;

    switch (self->win_state) {
    case 0:
        Core_ProcessStep_019(self);
        break;
    case 1:
        Core_ProcessStep_020(taskq_pack_ptr(self));
        break;
    case 2:
        Core_UpdateHelper_008(taskq_pack_ptr(self));
        break;
    case 3:
        break;
    default:
        return 0;
    }
    return Core_ProcessStep_013(taskq_pack_ptr(self));
}

s32 Core_ProcessStep_013(s32 val_a) {
    MichViewClip *self = taskq_unpack_ptr(val_a);
    s32 disp_ctx = taskq_pack_ptr(g_DisplayBufferState) + (g_RenderViewContext << 12) + 0xFF0;

    Audio_ProcessStep_025(self);
    Audio_ProcessStep_026(self, disp_ctx);
    Audio_GetOrSetField_014(taskq_pack_ptr(self->sub_block_2a0), disp_ctx);
    Audio_GetOrSetField_016(taskq_pack_ptr(self->sub_block_360), disp_ctx);
    return Audio_GetOrSetField_018(taskq_pack_ptr(self->sub_block_3c0), disp_ctx);
}

s32 Core_ProcessStep_014(void *obj_a) {
    MichViewClip *self = obj_a;
    MichViewWinCfg *cfg = taskq_unpack_ptr(self->win_cfg_ptr);

    switch (cfg->win_type) {
    case 0x0B:
        self->win_mode = 1;
        break;
    case 0x0C:
        self->win_mode = 0;
        break;
    default:
        self->win_mode = 1;
        scePrintf("WinType = %d  akan!\n", cfg->win_type);
        break;
    }
    return 0;
}

s32 Core_ProcessStep_015(s32 val_a) {
    MichViewClip *self = taskq_unpack_ptr(val_a);
    f32 local_off[4];
    f32 rotated[4];

    Camera_GetOrSetField_005(local_off, 0.0f, 0.0f, -120.0f);
    Camera_Vu0Transform_006(taskq_pack_ptr(rotated), taskq_pack_ptr(local_off), taskq_pack_ptr(self->rot_a));

    self->world_pt_0[0] = self->base_pos[0] + rotated[0];
    self->world_pt_0[1] = self->base_pos[1] + rotated[1];
    self->world_pt_0[2] = self->base_pos[2] + rotated[2];
    self->world_pt_0[3] = 1.0f;

    if (self->win_mode == 0) {
        self->world_pt_0[0] += 10000.0f;
    } else {
        self->world_pt_0[0] -= 10000.0f;
    }
    return 0;
}

s32 Core_ProcessStep_016(s32 val_a) {
    MichViewClip *self = taskq_unpack_ptr(val_a);
    f32 local_off[4];

    Camera_GetOrSetField_005(local_off, 0.0f, 0.0f, 0.0f);
    self->world_pt_1[0] = self->rot_b[0] + local_off[0];
    self->world_pt_1[1] = self->rot_b[1] + local_off[1];
    self->world_pt_1[2] = self->rot_b[2] + local_off[2];
    self->world_pt_1[3] = 1.0f;

    Camera_ProcessStep_033(&self->world_pt_1[0]);
    Camera_ProcessStep_033(&self->world_pt_1[1]);
    Camera_ProcessStep_033(&self->world_pt_1[2]);
    return 0;
}

s32 Core_ProcessStep_017(s32 val_a) {
    MichViewClip *self = taskq_unpack_ptr(val_a);
    f32 local_off[4];
    f32 rotated[4];

    Camera_GetOrSetField_005(local_off, 0.0f, 220.0f, -500.0f);
    Camera_Vu0Transform_006(taskq_pack_ptr(rotated), taskq_pack_ptr(local_off), taskq_pack_ptr(self->rot_a));

    self->world_pt_2[0] = self->base_pos[0] + rotated[0];
    self->world_pt_2[1] = self->base_pos[1] + rotated[1];
    self->world_pt_2[2] = self->base_pos[2] + rotated[2];
    self->world_pt_2[3] = 1.0f;

    if (self->win_mode == 0) {
        self->world_pt_2[0] += 10000.0f;
    } else {
        self->world_pt_2[0] -= 10000.0f;
    }
    return 0;
}

s32 Core_ProcessStep_018(s32 val_a) {
    MichViewClip *self = taskq_unpack_ptr(val_a);
    f32 local_off[4];

    Camera_GetOrSetField_005(local_off, -0.28797933f, TASKQ_PI_F, 0.0f);
    self->world_pt_3[0] = self->rot_b[0] + local_off[0];
    self->world_pt_3[1] = self->rot_b[1] + local_off[1];
    self->world_pt_3[2] = self->rot_b[2] + local_off[2];
    self->world_pt_1[3] = 1.0f;

    Camera_ProcessStep_033(&self->world_pt_3[0]);
    Camera_ProcessStep_033(&self->world_pt_3[1]);
    Camera_ProcessStep_033(&self->world_pt_3[2]);
    return 0;
}

s32 Core_ProcessStep_019(void *obj_a) {
    MichViewClip *self = obj_a;
    MichViewWinCfg *cfg;
    f32 yaw_angle;

    if (self->target_a == 0 || self->target_b == 0 || self->anim_handle == 0 || self->win_cfg_ptr == 0) {
        return 0;
    }

    cfg = taskq_unpack_ptr(self->win_cfg_ptr);
    Camera_UpdateHelper_011(self->base_pos, cfg->base_pos);

    yaw_angle = tanf(cfg->tan_angle_rad);
    if (cfg->flip_sign < 0.0f) {
        yaw_angle = -yaw_angle;
    }

    Camera_GetOrSetField_005(self->rot_a, 0.0f, yaw_angle, 0.0f);
    Camera_GetOrSetField_005(self->rot_b, 0.0f, TASKQ_PI_F + yaw_angle, 0.0f);
    Camera_ProcessStep_033(&self->rot_a[1]);
    Camera_ProcessStep_033(&self->rot_b[1]);

    Core_ProcessStep_014(self);
    Core_ProcessStep_015(taskq_pack_ptr(self));
    Core_ProcessStep_016(taskq_pack_ptr(self));
    Core_ProcessStep_017(taskq_pack_ptr(self));
    Core_ProcessStep_018(taskq_pack_ptr(self));

    Audio_UpdateHelper_019(self, 0, 0x80, 0xC);
    self->win_state = 1;
    return 0;
}

void Core_ProcessStep_020(s32 val_a) {
    MichViewClip *self = taskq_unpack_ptr(val_a);

    if (Field_GetOrSetField_002(self) == 0) {
        Render_ProcessStep_114(self->target_a, 0);
        Render_GetOrSetField_030(self->target_a, self->world_pt_0);
        Render_GetOrSetField_031(self->target_a, self->world_pt_1);
        Anim_UpdateHelper_009(taskq_unpack_ptr(self->anim_handle), self->world_pt_2);
        Anim_UpdateHelper_011(taskq_unpack_ptr(self->anim_handle), self->world_pt_3);
        Audio_UpdateHelper_019(self, 0x80, 0, 0xC);
        self->win_state = 2;
    }
}

void Core_UpdateHelper_008(s32 val_a) {
    MichViewClip *self = taskq_unpack_ptr(val_a);

    if (Field_GetOrSetField_002(self) == 0) {
        self->win_state = 3;
    }
}

s32 Core_ThreadSemaManage_001(void) {
    MichQueueSemaParam sema;
    s32 buf14_base;
    s32 buf16_base;
    s32 buf17_base;

    if (g_CoreGpState_001 != 0) {
        return 0;
    }

    g_CoreGpState_001 = 1;
    g_QueueLinkHead = NULL;
    g_CoreGpState_002 = 0U;
    g_QueueLinkTail = NULL;
    g_TaskActiveListHead = NULL;
    g_CoreBuffer_001 = 0;
    g_CoreGpState_003 = 0U;
    g_TaskFreeListHead = NULL;
    g_CoreGpState_008 = 0U;
    g_CoreGpState_009 = 0U;
    g_CoreGpState_005 = 0U;
    g_CoreGpState_006 = 0U;
    g_TaskQueueActiveFlag = 0;
    g_RenderBuffer_002[0] = 0.0f;
    g_RenderBuffer_003[0] = 0.0f;

    buf14_base = taskq_pack_ptr(g_CoreBuffer_014);
    buf16_base = taskq_pack_ptr(g_CoreBuffer_016);
    buf17_base = taskq_pack_ptr(g_CoreBuffer_017);

    Render_ProcessStep_095(buf14_base, 1);
    Render_ProcessStep_095(buf14_base + 0x30, 1);
    Render_ProcessStep_095(taskq_pack_ptr(g_CoreBuffer_015), 0);
    Render_ProcessStep_095(taskq_pack_ptr(g_CoreBuffer_015) + 0x30, 0);

    Render_ProcessStep_096(buf16_base, 1);
    Render_ProcessStep_096(buf16_base + 0x30, 1);
    Render_ProcessStep_096(buf16_base + 0x60, 0);
    Render_ProcessStep_096(buf16_base + 0x90, 0);

    Render_ProcessStep_094(buf17_base, 1);
    Render_ProcessStep_094(buf17_base + 0x60, 1);
    Render_ProcessStep_094(taskq_pack_ptr(g_CoreBuffer_018), 2);
    Render_ProcessStep_094(taskq_pack_ptr(g_CoreBuffer_018) + 0x60, 2);

    memset(&sema, 0, sizeof(sema));
    sema.max_count = 1;
    sema.init_count = 1;
    g_CoreBuffer_003 = CreateSema(&sema);
    return 0;
}
