/* Camera skeletal motion evaluation, spatial grid lookup, quaternion math, and motion archive streaming. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "sdk/ee_sdk.h"
#include "game_protos.h"
#include "camera/cam_control.h"

static void *cam_unpack_obj(s32 handle) {
    uintptr_t raw = (uintptr_t)(u32)handle;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static s32 cam_pack_obj(void *obj) {
    uintptr_t raw = 0;

    memcpy(&raw, &obj, sizeof(raw));
    return (s32)(u32)raw;
}

static void *cam_relocate_u32(void *base, u32 *offset_slot) {
    uintptr_t base_addr = 0;
    uintptr_t target_addr;

    memcpy(&base_addr, &base, sizeof(base_addr));
    target_addr = base_addr + (uintptr_t)(*offset_slot);
    *offset_slot = (u32)target_addr;
    return cam_unpack_obj((s32)(u32)target_addr);
}

static f32 cam_wrap_angle_pi(f32 angle) {
    const f32 pi_val = 3.1415927f;
    const f32 two_pi = 6.2831855f;

    while (angle < -pi_val) {
        angle += two_pi;
    }
    while (angle >= pi_val) {
        angle -= two_pi;
    }
    return angle;
}

s32 Camera_ProcessStep_001(void *obj_a) {
    MichCamActorNode *self = obj_a;
    MichCamMotionHandle *primary = self->primary_motion;
    MichCamMotionData *blend_data = NULL;
    MichCamMotionNode *blend_node = NULL;
    MichCamMotionData *primary_data;
    MichCamMotionNode *target_node = NULL;
    MichCamEvalFrameInfo frame_info;
    u16 i;

    if (primary == NULL || primary->load_state != 1) {
        return 0;
    }

    if (self->frame_timer >= self->frame_interval && (self->anim_flags & 1U) != 0U) {
        s32 skip_blend = 0;

        if (self->ctx != NULL && self->ctx->mask_obj != NULL) {
            MichCamMaskObj *mask_obj = self->ctx->mask_obj;
            u32 mask_primary = (u32)Camera_UpdateHelper_008(primary, (s32)self->primary_frame);

            if ((mask_primary & mask_obj->active_mask) != 0U) {
                self->anim_flags = (u16)(self->anim_flags & ~1U);
                skip_blend = 1;
            } else if (self->blend_motion != NULL && self->blend_motion->load_state != 1) {
                u32 mask_blend = (u32)Camera_UpdateHelper_008(self->blend_motion, (s32)self->blend_frame);
                if ((mask_blend & mask_obj->active_mask) != 0U) {
                    self->anim_flags = (u16)(self->anim_flags & ~1U);
                    skip_blend = 1;
                }
            }
        }

        if (skip_blend == 0) {
            self->blend_step = (u16)(self->blend_step + 1U);
            if (self->blend_step < self->blend_duration) {
                MichCamMotionHandle *blend = self->blend_motion;
                if (blend != NULL && blend->load_state == 1) {
                    blend_data = blend->data;
                    for (i = 0U; i < blend_data->node_count; i++) {
                        MichCamMotionNode *cand = blend_data->nodes[i];
                        if (cand->tag == self->tag) {
                            blend_node = cand;
                            break;
                        }
                    }
                }
            } else {
                self->anim_flags = (u16)(self->anim_flags & ~1U);
                self->blend_step = self->blend_duration;
            }
        }
    }

    primary_data = self->primary_motion->data;
    for (i = 0U; i < primary_data->node_count; i++) {
        MichCamMotionNode *cand = primary_data->nodes[i];
        if (cand->tag == self->tag) {
            target_node = cand;
            break;
        }
    }

    if (target_node == NULL) {
        return 0;
    }

    frame_info.motion_data = primary_data;
    frame_info.frame_timer = self->frame_timer;
    frame_info.frame_interval = self->frame_interval;
    frame_info.frame_accum = self->frame_accum;
    frame_info.pad_0a = 0U;
    frame_info.bone_mode = self->bone_mode;
    frame_info.primary_frame = self->primary_frame;
    frame_info.keyframe_a = &primary_data->keyframe_words[(u32)primary_data->stride_u32 * (u32)(s32)self->primary_frame];

    if (self->frame_timer < self->frame_interval) {
        s32 next_frame = (s32)self->primary_frame;
        if (next_frame < (s32)primary_data->frame_count - 1) {
            frame_info.keyframe_b = &primary_data->keyframe_words[(u32)primary_data->stride_u32 * (u32)(next_frame + 1)];
        } else {
            frame_info.keyframe_b = primary_data->keyframe_words;
        }
    } else if (blend_data != NULL && blend_node != NULL) {
        frame_info.keyframe_b = &blend_data->keyframe_words[(u32)blend_data->stride_u32 * (u32)(s32)self->blend_frame];
    } else {
        frame_info.keyframe_b = NULL;
    }

    Render_ProcessStep_093(
        self,
        cam_pack_obj(target_node),
        cam_pack_obj(blend_node),
        cam_pack_obj(&frame_info)
    );
    return 0;
}

static void cam_apply_end_of_motion(MichCamActorNode *self, u16 frame_count) {
    if ((self->primary_flags & 4U) != 0U) {
        self->primary_frame = 0;
    } else {
        self->primary_frame = (s16)(frame_count - 1U);
    }
    self->anim_state = 4U;
    self->frame_accum = (u16)(self->frame_interval + self->frame_timer);
    self->frame_accum = (u16)(self->frame_accum - self->frame_timer);
}

void Camera_ProcessStep_002(void *obj_a) {
    MichCamActorNode *self = obj_a;

    if (self->frame_timer < self->frame_interval) {
        if (self->frame_timer >= self->frame_accum) {
            u16 frame_count;

            self->primary_frame = (s16)(self->primary_frame + 1);
            self->frame_accum = (u16)(self->frame_accum + (u16)(self->frame_interval - self->frame_timer));
            frame_count = self->primary_motion->data->frame_count;
            if ((s32)self->primary_frame >= (s32)frame_count) {
                if ((self->primary_flags & 2U) != 0U) {
                    cam_apply_end_of_motion(self, frame_count);
                    return;
                }
                if ((self->primary_flags & 4U) != 0U) {
                    self->primary_frame = 0;
                } else {
                    self->primary_frame = (s16)(frame_count - 1U);
                }
                self->anim_state = 4U;
                self->frame_accum = self->frame_interval;
            } else {
                self->frame_accum = (u16)(self->frame_accum - self->frame_timer);
            }
        } else {
            self->frame_accum = (u16)(self->frame_accum - self->frame_timer);
        }

        if (self->anim_state == 1U || self->anim_state == 3U || self->anim_state == 5U) {
            if (self->frame_timer < self->frame_interval) {
                self->blend_duration = self->frame_interval;
                if (self->frame_accum >= self->frame_interval) {
                    self->blend_step = 0U;
                    self->anim_flags = (u16)(self->anim_flags & ~1U);
                } else {
                    self->blend_step = self->frame_accum;
                    self->anim_flags = (u16)(self->anim_flags | 1U);
                }
            }
        }
        return;
    }

    if (self->frame_timer == self->frame_interval) {
        u16 frame_count;

        self->primary_frame = (s16)(self->primary_frame + 1);
        frame_count = self->primary_motion->data->frame_count;
        if ((s32)self->primary_frame >= (s32)frame_count) {
            if ((self->primary_flags & 2U) != 0U) {
                self->primary_frame = 0;
            } else if ((self->primary_flags & 4U) != 0U) {
                self->primary_frame = 0;
                self->anim_state = 4U;
            } else {
                self->primary_frame = (s16)(frame_count - 1U);
                self->anim_state = 4U;
            }
        }
        return;
    }

    while (self->frame_timer >= self->frame_accum) {
        u16 frame_count;

        self->primary_frame = (s16)(self->primary_frame + 1);
        self->frame_accum = (u16)(self->frame_accum + self->frame_interval);
        frame_count = self->primary_motion->data->frame_count;
        if ((s32)self->primary_frame >= (s32)frame_count) {
            if ((self->primary_flags & 2U) != 0U) {
                self->primary_frame = 0;
            } else {
                cam_apply_end_of_motion(self, frame_count);
                return;
            }
        }
    }
    self->frame_accum = (u16)(self->frame_accum - self->frame_timer);
}

s32 Camera_ProcessStep_003(void *obj_a) {
    MichCamActorNode *self = obj_a;
    u16 i;

    switch (self->anim_state) {
    case 1U:
        if (self->primary_motion != NULL && self->primary_motion->load_state == 1) {
            if ((self->primary_flags & 1U) == 0U) {
                self->primary_flags = (u16)(self->primary_flags | 1U);
                Camera_ProcessStep_001(self);
            }
        }
        break;
    case 3U:
    case 4U:
    case 5U:
        if ((self->primary_flags & 8U) == 0U) {
            Camera_ProcessStep_001(self);
            self->primary_flags = (u16)(self->primary_flags & ~8U);
        }
        if (self->anim_state == 4U) {
            self->primary_flags = (u16)(self->primary_flags & ~1U);
            self->blend_flags = (u16)(self->blend_flags & ~1U);
            if (self->blend_motion == NULL && self->primary_motion == NULL) {
                self->primary_frame = 0;
                self->primary_flags = 0U;
                self->anim_state = 0U;
                self->frame_accum = self->frame_interval;
            }
        } else {
            if (self->anim_state == 5U) {
                self->blend_frame = 0;
                self->blend_flags = 0U;
            }
            Camera_ProcessStep_002(self);
        }
        break;
    default:
        break;
    }

    for (i = 0U; i < self->child_count; i++) {
        Camera_ProcessStep_003(self->children[i]);
    }
    return 0;
}

void Camera_ProcessStep_004(void *obj_a) {
    MichCamActorNode *self = obj_a;
    u16 i;

    self->target_id = -1;
    for (i = 0U; i < self->child_count; i++) {
        Camera_ProcessStep_004(self->children[i]);
    }
}

s32 Camera_ProcessStep_005(void *obj_a, s32 val_b) {
    MichCamActorNode *self = obj_a;
    u64 tag_val = (u64)(u32)val_b;
    u16 i;

    if (self->tag == tag_val) {
        return cam_pack_obj(self);
    }
    for (i = 0U; i < self->child_count; i++) {
        s32 found = Camera_ProcessStep_005(self->children[i], val_b);
        if (found != 0) {
            return found;
        }
    }
    return 0;
}

s32 Camera_ProcessStep_006(void *obj_a, s32 val_b) {
    MichCamActorNode *self = obj_a;
    u16 i;

    for (i = 0U; i < self->child_count; i++) {
        s32 found = Camera_ProcessStep_005(self->children[i], val_b);
        if (found != 0) {
            return found;
        }
    }
    return 0;
}

void Camera_ProcessStep_007(void *obj_a, s32 val_b) {
    MichCamActorNode *self = obj_a;
    u16 i;

    self->node_flags = (self->node_flags & ~1U) | ((u32)val_b & 1U);
    for (i = 0U; i < self->child_count; i++) {
        Camera_ProcessStep_007(self->children[i], val_b);
    }
}

void Camera_ProcessStep_008(void *obj_a, s32 val_b) {
    MichCamActorNode *self = obj_a;
    u16 i;

    self->node_flags = (self->node_flags & ~0x20U) | (((u32)val_b & 1U) << 5);
    for (i = 0U; i < self->child_count; i++) {
        Camera_ProcessStep_008(self->children[i], val_b);
    }
}

f32 Camera_ProcessStep_009(void *obj_a, void *obj_b) {
    MichCamActorNode *self = obj_a;
    MichVec3 *in_rot = obj_b;

    self->rot[0] = cam_wrap_angle_pi(in_rot->x);
    self->rot[1] = cam_wrap_angle_pi(in_rot->y);
    self->rot[2] = cam_wrap_angle_pi(in_rot->z);
    return self->rot[2];
}

void Camera_ProcessStep_010(void *obj_a, void *obj_b, s32 val_c, s32 val_d, s32 val_e) {
    MichCamActorNode *self = obj_a;
    MichCamActorNode *target = obj_b;

    (void)val_c;
    (void)val_d;
    (void)val_e;

    if (target == NULL) {
        Camera_UpdateHelper_001(self);
        return;
    }

    while (target->link_next != NULL) {
        target = target->link_next;
    }

    target->link_next = self;
    self->link_prev = target;
    self->ctx->flags_0c = (self->ctx->flags_0c & ~0x1000U) | 0x1000U;
    self->ctx->flags_0c = (self->ctx->flags_0c & ~0xE00U);
    {
        void *raw_mask = target->ctx->mask_obj;
        self->ctx->cell_cc = raw_mask;
    }
}

void Camera_UpdateHelper_001(void *obj_a) {
    MichCamActorNode *self = obj_a;

    if (self->link_prev == NULL) {
        return;
    }
    self->link_prev->link_next = self->link_next;
    if (self->link_next != NULL) {
        self->link_next->link_prev = self->link_prev;
    }
    self->link_prev = NULL;
    self->ctx->flags_0c = (self->ctx->flags_0c & ~0x1000U);
    self->ctx->cell_cc = NULL;
}

s32 Camera_ProcessStep_011(void *obj_a, f32 scalar_a, f32 scalar_b) {
    MichCamCellGrid16 *grid = obj_a;
    f32 step_x = (grid->max_x - grid->min_x) / (f32)grid->cols;
    s32 col = (s32)((f32)(s32)(scalar_a - grid->min_x) / step_x);
    f32 step_z;
    s32 row;

    if (col < 0) {
        col = 0;
    } else if (col >= (s32)grid->cols) {
        col = (s32)grid->cols - 1;
    }

    step_z = (grid->max_z - grid->min_z) / (f32)grid->rows;
    row = (s32)((f32)(s32)(scalar_b - grid->min_z) / step_z);
    if (row < 0) {
        row = 0;
    } else if (row >= (s32)grid->rows) {
        row = (s32)grid->rows - 1;
    }

    return cam_pack_obj(&grid->cells[(u32)col + (u32)grid->cols * (u32)row]);
}

s32 Camera_ProcessStep_012(void *obj_a) {
    MichCamContext *ctx = obj_a;

    if (ctx->mask_obj != NULL) {
        void *grid = cam_unpack_obj(Render_UpdateHelper_006(ctx->mask_obj));
        if (grid != NULL) {
            ctx->cell_cc = cam_unpack_obj(Camera_ProcessStep_011(grid, ctx->grid_x, ctx->grid_z));
            return cam_pack_obj(ctx->cell_cc);
        }
    }
    ctx->cell_cc = NULL;
    return 0;
}

s32 Camera_UpdateHelper_002(void *obj_a) {
    MichCamActorNode *self = obj_a;

    if ((s32)self->tag != 1) {
        return 0;
    }
    return cam_pack_obj(self->scene_node->grid);
}

s32 Camera_ProcessStep_013(void *obj_a) {
    MichCamActorNode *self = obj_a;
    MichCamContext *ctx = self->ctx;

    if (ctx->mask_obj != NULL) {
        void *grid = cam_unpack_obj(Render_UpdateHelper_006(ctx->mask_obj));
        if (grid != NULL) {
            self->grid_items = cam_unpack_obj(Camera_ProcessStep_011(grid, self->world_x, self->world_z));
            return cam_pack_obj(self->grid_items);
        }
    }
    return 0;
}

s32 Camera_ProcessStep_014(void *obj_a) {
    MichCamActorNode *self = obj_a;
    MichCamCellGrid16 *grid = self->ctx->scene_node->grid;
    MichCamGridItem *item = self->grid_items;
    s32 i;

    if (grid == NULL) {
        return 0;
    }

    for (i = 0; i < (s32)self->item_count; i++, item++) {
        if (item->col < grid->cols && item->row < grid->rows) {
            MichCamCell16 *cell = &grid->cells[(u32)item->col + (u32)item->row * (u32)grid->cols];
            item->next = cell->head;
            item->prev = NULL;
            if (cell->head != NULL) {
                cell->head->prev = item;
            }
            cell->head = item;
        }
    }
    return 1;
}

s32 Camera_ProcessStep_015(void *obj_a, void *obj_b) {
    MichCamCellGrid64 *grid = obj_a;
    MichCamGrid64Item *item = obj_b;

    if ((s32)item->col < (s32)grid->cols && (s32)item->row < (s32)grid->rows) {
        MichCamCell64 *cell = &grid->cells[(s32)item->col + (s32)item->row * (s32)grid->cols];
        item->next = cell->head;
        item->prev = NULL;
        if (cell->head != NULL) {
            cell->head->prev = item;
        }
        cell->head = item;
        return 1;
    }
    return 0;
}

f32 Camera_ProcessStep_016(void *obj_a, void *obj_b) {
    MichMat44 *out_mat = obj_a;
    MichVec4 *quat = obj_b;
    f32 x = quat->x;
    f32 y = quat->y;
    f32 z = quat->z;
    f32 w = quat->w;
    f32 x2 = x + x;
    f32 y2 = y + y;
    f32 z2 = z + z;
    f32 xx = x * x2;
    f32 xy = x * y2;
    f32 xz = x * z2;
    f32 yy = y * y2;
    f32 yz = y * z2;
    f32 zz = z * z2;
    f32 wx = w * x2;
    f32 wy = w * y2;
    f32 wz = w * z2;
    f32 m22 = 1.0f - (xx + yy);

    out_mat->cells[0][0] = 1.0f - (yy + zz);
    out_mat->cells[0][1] = xy + wz;
    out_mat->cells[0][2] = xz - wy;
    out_mat->cells[1][0] = xy - wz;
    out_mat->cells[1][1] = 1.0f - (xx + zz);
    out_mat->cells[1][2] = yz + wx;
    out_mat->cells[2][0] = xz + wy;
    out_mat->cells[2][1] = yz - wx;
    out_mat->cells[2][2] = m22;
    return m22;
}

f32 Camera_ProcessStep_017(s32 val_a, void *obj_b) {
    MichVec4 *out_quat = cam_unpack_obj(val_a);
    MichMat44 *mat = obj_b;
    f32 trace = mat->cells[0][0] + mat->cells[1][1] + mat->cells[2][2];
    f32 s;

    if (trace > 0.0f) {
        s32 next_axis[3] = { 1, 2, 0 };
        s32 i = 0;
        s32 j;
        s32 k;
        f32 q[3];
        f32 inv_s;

        if (mat->cells[1][1] > mat->cells[0][0]) {
            i = 1;
        }
        if (mat->cells[2][2] > mat->cells[i][i]) {
            i = 2;
        }
        j = next_axis[i];
        k = next_axis[j];
        s = sqrtf(mat->cells[i][i] - (mat->cells[j][j] + mat->cells[k][k]) + 1.0f);
        q[i] = (f32)(0.5 * (f64)s);
        if (s != 0.0f) {
            inv_s = 0.5f / s;
        } else {
            inv_s = s;
        }
        out_quat->w = (mat->cells[k][j] - mat->cells[j][k]) * inv_s;
        q[j] = (mat->cells[j][i] + mat->cells[i][j]) * inv_s;
        q[k] = (mat->cells[k][i] + mat->cells[i][k]) * inv_s;
        out_quat->x = q[0];
        out_quat->y = q[1];
        out_quat->z = q[2];
    } else {
        f32 root = sqrtf(trace + 1.0f);
        f32 inv_s;

        out_quat->w = root * 0.5f;
        inv_s = (f32)(0.5 / (f64)root);
        out_quat->x = (mat->cells[1][2] - mat->cells[2][1]) * inv_s;
        out_quat->y = (mat->cells[2][0] - mat->cells[0][2]) * inv_s;
        out_quat->z = (mat->cells[0][1] - mat->cells[1][0]) * inv_s;
    }

    return out_quat->z;
}

f32 Camera_TrigCalc_001(s32 val_a, void *obj_b, void *obj_c, f32 scalar_a) {
    MichVec4 *out_quat = cam_unpack_obj(val_a);
    MichVec4 *q1 = obj_b;
    MichVec4 *q2 = obj_c;
    f32 dot = q1->y * q2->y + q1->x * q2->x + q1->z * q2->z + q1->w * q2->w;
    f32 scale0;
    f32 scale1;

    if (dot < 0.0f) {
        q2->x = -q2->x;
        q2->y = -q2->y;
        q2->z = -q2->z;
        q2->w = -q2->w;
        dot = -dot;
    }

    if (1.0f - dot <= 0.001f) {
        scale0 = 1.0f - scalar_a;
        scale1 = scalar_a;
    } else {
        f32 omega = acosf(dot);
        f32 sin_omega = sinf(omega);
        scale0 = sinf((1.0f - scalar_a) * omega) / sin_omega;
        scale1 = sinf(scalar_a * omega) / sin_omega;
    }

    out_quat->x = scale1 * q2->x + scale0 * q1->x;
    out_quat->y = scale1 * q2->y + scale0 * q1->y;
    out_quat->z = scale1 * q2->z + scale0 * q1->z;
    out_quat->w = scale1 * q2->w + scale0 * q1->w;
    return out_quat->w;
}

s32 Camera_GetOrSetField_001(void *obj_a) {
    MichCamStreamList *list = obj_a;

    list->list_state = 0;
    list->head = NULL;
    list->tail = NULL;
    list->owner = NULL;
    list->list_state = 2;
    return 1;
}

void Camera_ProcessStep_018(void *obj_a) {
    MichCamStreamList *list = obj_a;
    MichCamStreamNode *cur;

    switch (list->list_state) {
    case 0:
        return;
    case 3:
        cur = list->head;
        while (cur != NULL) {
            Camera_ProcessStep_019(list, cur);
            cur = cur->next;
        }
        break;
    case 2:
        break;
    default:
        cur = list->head;
        while (cur != NULL) {
            Camera_ProcessStep_022(cur);
            cur = cur->next;
        }
        return;
    }

    cur = list->head;
    while (cur != NULL) {
        Camera_ProcessStep_022(cur);
        cur = cur->next;
    }

    cur = list->head;
    while (cur != NULL) {
        if (Camera_GetOrSetField_002(cur) != 0) {
            return;
        }
        cur = cur->next;
    }
    list->list_state = 0;
}

s32 Camera_GetOrSetField_002(void *obj_a) {
    MichCamStreamNode *node = obj_a;

    return node->state;
}

s32 Camera_UpdateHelper_003(void *obj_a, void *obj_b) {
    MichCamStreamList *list = obj_a;
    MichCamStreamNode *node = obj_b;

    if (list->head == NULL) {
        list->head = node;
        list->tail = node;
        node->prev = NULL;
        node->next = NULL;
        return 1;
    }

    node->prev = list->tail;
    list->tail->next = node;
    node->next = NULL;
    list->tail = node;
    return 1;
}

s32 Camera_ProcessStep_019(void *obj_a, void *obj_b) {
    MichCamStreamList *list = obj_a;
    MichCamStreamNode *node = obj_b;

    if (node->prev == NULL) {
        if (list->head == node) {
            list->head = node->next;
        }
    } else {
        node->prev->next = node->next;
    }

    if (node->next == NULL) {
        if (list->tail == node) {
            list->tail = node->prev;
        }
    } else {
        node->next->prev = node->prev;
    }

    if (list->owner != NULL) {
        Render_ProcessStep_019(list->owner, cam_pack_obj(node));
    }
    return 1;
}

s32 Camera_UpdateHelper_004(void *obj_a) {
    MichCamStreamNode *node = obj_a;

    node->state = 0;
    node->sub_state = 0;
    node->flags = 0U;
    node->archive = NULL;
    node->entry_index = -1;
    node->read_req_id = -1;
    node->data_buf = NULL;
    node->prev = NULL;
    node->next = NULL;
    return 1;
}

s32 Camera_ProcessStep_020(void *obj_a, s32 val_b) {
    MichCamStreamNode *node = obj_a;
    s32 res;

    if (node->state != 0) {
        return 0;
    }

    node->flags = (node->flags & ~1U);
    node->archive = NULL;
    node->entry_index = -1;
    node->read_req_id = -1;
    node->data_buf = cam_unpack_obj(val_b);
    node->state = 2;
    node->sub_state = 2;

    res = Camera_ProcessStep_024(node);
    if (res == 0) {
        return 1;
    }
    if (res == 1) {
        node->state = 1;
        return 1;
    }
    node->state = res;
    return 1;
}

s32 Camera_UpdateHelper_005(void *obj_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e, s32 val_f) {
    MichCamStreamNode *node = obj_a;

    (void)val_d;
    (void)val_e;
    (void)val_f;

    if (node->state != 0) {
        return 0;
    }

    node->flags = (node->flags & ~1U) | 1U;
    node->archive = cam_unpack_obj(val_b);
    node->entry_index = val_c;
    node->read_req_id = -1;
    node->data_buf = NULL;
    node->state = 4;
    node->sub_state = 0;
    return 1;
}

s32 Camera_ProcessStep_021(void *obj_a, s32 val_b) {
    MichCamStreamNode *node = obj_a;

    (void)val_b;

    switch (node->state) {
    case -3:
    case -2:
    case -1:
    case 1: {
        node->flags = (node->flags & ~2U) | 2U;
        return 1;
    }
    case 0:
        return 1;
    case 2:
    case 3:
    case 4:
        return 0;
    default:
        return 0;
    }
}

s32 Camera_ProcessStep_022(void *obj_a) {
    MichCamStreamNode *node = obj_a;
    s32 res;

    switch (node->state) {
    case -3:
    case -2:
    case -1:
    case 0:
        return 1;
    case 1:
        if ((node->flags & 2U) != 0U) {
            node->state = 3;
            node->flags = (node->flags & ~2U);
        }
        return 1;
    case 2:
        res = Camera_ProcessStep_024(node);
        if (res == 0) {
            return 1;
        }
        if (res == 1) {
            Boot_ProcessStep_009(cam_pack_obj(node->data_buf));
            node->flags = (node->flags & ~1U);
            node->state = 1;
            return 1;
        }
        node->state = res;
        Boot_ProcessStep_009(cam_pack_obj(node->data_buf));
        node->flags = (node->flags & ~1U);
        return 1;
    case 3:
        if ((node->flags & 1U) == 0U) {
            node->archive = NULL;
            node->entry_index = -1;
            node->read_req_id = -1;
            node->data_buf = NULL;
            node->state = 0;
        }
        return 1;
    case 4:
        switch (node->sub_state) {
        case 0:
            if (node->archive == NULL) {
                node->state = -1;
                return 1;
            }
            node->data_buf = NULL;
            node->read_req_id = Core_ProcessStep_063(node->archive, node->entry_index, &node->data_buf, 0);
            if (node->read_req_id < 0) {
                node->state = -1;
                return 1;
            }
            node->sub_state = 1;
            return 1;
        case 1:
            if (Core_UpdateHelper_016(node->read_req_id) != 0) {
                node->state = 2;
                node->sub_state = 2;
            }
            return 1;
        case 2:
            return 1;
        default:
            return 1;
        }
    default:
        return 0;
    }
}

s32 Camera_ProcessStep_023(s32 val_a, void *obj_b) {
    MichCamArchiveHeader *hdr = obj_b;
    u16 i;

    for (i = 0U; i < hdr->child_count; i++) {
        void *child = cam_relocate_u32(hdr, &hdr->child_offsets[i]);
        s32 res = Camera_ProcessStep_023(val_a, child);
        if (res <= 0) {
            return res;
        }
    }
    return 1;
}

s32 Camera_ProcessStep_024(void *obj_a) {
    MichCamStreamNode *node = obj_a;
    MichCamArchiveRoot *root = node->data_buf;
    u16 i;

    if (root->magic != 0x464F4D47U) {
        return -2;
    }
    if (root->relocated != 0U) {
        return -3;
    }

    cam_relocate_u32(root, &root->offset_14);
    cam_relocate_u32(root, &root->offset_18);

    for (i = 0U; i < root->node_count; i++) {
        void *child = cam_relocate_u32(root, &root->node_offsets[i]);
        s32 res = Camera_ProcessStep_023(cam_pack_obj(node), child);
        if (res <= 0) {
            return res;
        }
    }
    return 1;
}

s32 Camera_ProcessStep_025(void *obj_a, s32 val_b) {
    MichCamMotionHandle *handle = obj_a;
    u64 tag_val = (u64)(u32)val_b;
    MichCamMotionData *data;
    s32 i;

    if (handle->load_state != 1) {
        return 0;
    }

    data = handle->data;
    for (i = 0; i < (s32)data->node_count; i++) {
        MichCamMotionNode *node = data->nodes[i];
        s32 found;

        if (node->tag == tag_val) {
            return cam_pack_obj(node);
        }
        found = Camera_ProcessStep_026(node, val_b, 0.0f, 0.0f, 0.0f, 0.0f);
        if (found != 0) {
            return found;
        }
    }
    return 0;
}

s32 Camera_UpdateHelper_006(void *obj_a, s32 val_b) {
    MichCamMotionHandle *handle = obj_a;
    MichCamMotionData *data;

    if (handle->load_state != 1 || val_b < 0) {
        return 0;
    }
    data = handle->data;
    if (val_b >= (s32)data->node_count) {
        return 0;
    }
    return cam_pack_obj(data->nodes[val_b]);
}

s32 Camera_UpdateHelper_007(void *obj_a) {
    MichCamMotionHandle *handle = obj_a;

    if (handle->load_state != 1) {
        return -1;
    }
    return (s32)handle->data->frame_count;
}
