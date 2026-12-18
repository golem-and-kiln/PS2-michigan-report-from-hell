/* Speech/event tracking, line-of-sight cone visibility checks, and script flag management. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "audio/gvg_speech.h"
#include "game_protos.h"

#define GVG_PI       3.1415927410125732f
#define GVG_TWO_PI   6.2831854820251465f
#define GVG_DEG_1    0.01745329238474369f
#define GVG_DEG_10   0.1745329201221466f
#define GVG_DEG_50   0.8726646304130554f
#define GVG_BONE_BAST 0x54534142

static void *gvg_unpack_ptr(u32 raw_addr) {
    uintptr_t raw = (uintptr_t)raw_addr;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static s32 gvg_pack_ptr(void *ptr) {
    uintptr_t raw = 0;

    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)(u32)raw;
}

static f32 gvg_wrap_angle_pi(f32 angle) {
    if (angle > GVG_PI) {
        angle -= GVG_TWO_PI;
    }
    if (angle < -GVG_PI) {
        angle += GVG_TWO_PI;
    }
    return angle;
}

static void gvg_set_node_matrix_pos(void *anim_slot, MichGvgNodePos *node) {
    f32 pos[4];
    f32 rot[4];

    if (node != NULL) {
        pos[0] = node->x;
        pos[1] = node->y;
        pos[2] = node->z;
        pos[3] = 1.0f;
    } else {
        pos[0] = 0.0f;
        pos[1] = -1000000.0f;
        pos[2] = 0.0f;
        pos[3] = 1.0f;
    }

    rot[0] = 0.0f;
    rot[1] = 0.0f;
    rot[2] = 0.0f;
    rot[3] = 1.0f;

    Core_GetOrSetField_037();
    Anim_ProcessStep_029(gvg_pack_ptr(anim_slot), gvg_pack_ptr(pos), gvg_pack_ptr(rot), 1);
    Core_GetOrSetField_038();
}

static void gvg_clear_all_flags(MichGvgState *self) {
    void *raw = self;
    MichFlagBitset *bitset = raw;
    s32 i;

    for (i = 0; i < 0x4650; i++) {
        Audio_UpdateHelper_041(gvg_pack_ptr(self), i);
        FlagBitset_ClearBit(bitset, i);
    }
}

s32 Audio_ProcessStep_057(s32 val_a) {
    MichGvgTrackObj *self = gvg_unpack_ptr((u32)val_a);
    MichGvgTargetObj *target;
    u32 sub_kind;

    if ((Audio_ProcessStep_056(self) & 0xFF) != 1) {
        return 0;
    }
    target = gvg_unpack_ptr((u32)self->target_2ff8);
    if (target == NULL || target->type_2c != 0xE) {
        return 0;
    }
    sub_kind = (target->flags_28 >> 19) & 0xFFU;
    if (sub_kind == 2U || sub_kind == 4U) {
        return (s32)((target->flags_28 >> 3) & 0xFFFFU);
    }
    return 0;
}

void Audio_GetOrSetField_058(void *obj_a) {
    MichGvgTrackObj *self = obj_a;
    self->mode_30b8 = 10;
}

s32 Audio_TrigCalc_002(s32 val_a, void *obj_b) {
    MichGvgTrackObj *self = gvg_unpack_ptr((u32)val_a);
    MichGvgVec3 *target = obj_b;
    f32 dx = target->x - g_FieldBuffer_008[0];
    f32 dy = target->y - g_FieldBuffer_009[0];
    f32 dz = target->z - g_FieldBuffer_010[0];
    f32 yaw = atan2f(dx, dz);
    f32 horiz = sqrtf(dz * dz + dx * dx);
    f32 pitch = atan2f(dy, horiz);
    f32 dist3d = sqrtf(dx * dx + dz * dz + dy * dy);
    f32 yaw_diff = gvg_wrap_angle_pi(yaw - g_RenderState_001);
    f32 pitch_diff;
    f32 ray_len;
    f32 horiz_proj;
    f32 ray_dir[4];
    f32 ray_origin[4];
    f32 out_vec[4];
    f32 hit_t;
    f32 hit_dist;

    if (fabs((f64)yaw_diff) > (f64)self->turn_scale) {
        return 0;
    }

    pitch_diff = gvg_wrap_angle_pi(pitch - g_RenderBuffer_009[0]);
    if (fabs((f64)pitch_diff) > (f64)((3.0f * self->turn_scale) / 4.0f)) {
        return 0;
    }

    ray_origin[0] = g_FieldBuffer_008[0];
    ray_origin[1] = g_FieldBuffer_009[0];
    ray_origin[2] = g_FieldBuffer_010[0];
    ray_origin[3] = 1.0f;

    out_vec[0] = 0.0f;
    out_vec[1] = 0.0f;
    out_vec[2] = 0.0f;
    out_vec[3] = 1.0f;

    ray_len = 100.0f + dist3d;
    ray_dir[1] = ray_len * sinf(pitch);
    horiz_proj = ray_len * cosf(pitch);
    ray_dir[0] = horiz_proj * sinf(yaw);
    ray_dir[2] = horiz_proj * cosf(yaw);
    ray_dir[3] = 0.0f;

    self->col_2f90 = 0x3F800000;
    self->col_2f94 = 0x3F800000;
    self->col_2f98 = 0x3F800000;
    self->col_2fd0 = 0;
    self->col_2fd4 = 0;
    self->col_2fd8 = 0;

    Render_ProcessStep_171(
        self->world_col_addr,
        gvg_pack_ptr(ray_dir),
        gvg_pack_ptr(ray_origin),
        gvg_pack_ptr(out_vec),
        gvg_pack_ptr(self->col_result_2f60)
    );
    hit_t = Render_GetOrSetField_056(gvg_unpack_ptr((u32)self->world_col_addr));
    ray_dir[0] *= hit_t;
    ray_dir[1] *= hit_t;
    ray_dir[2] *= hit_t;
    hit_dist = sqrtf(ray_dir[1] * ray_dir[1] + ray_dir[0] * ray_dir[0] + ray_dir[2] * ray_dir[2]);

    return (dist3d <= hit_dist) ? 1 : 0;
}

void Audio_UpdateHelper_040(s32 val_a, s32 val_b, s32 val_c) {
    u8 *base = gvg_unpack_ptr((u32)val_a);

    Render_GetOrSetField_036(val_a, val_b, val_c);
    Audio_GetOrSetField_059(base + 0xDD0, val_b, val_c);
}

void Audio_GetOrSetField_059(void *obj_a, s32 val_b, s32 val_c) {
    MichGvgOffsetSub *sub = obj_a;

    sub->val_1f9c = val_b;
    sub->val_1fa0 = val_c;
}

void Audio_GetOrSetField_060(void *obj_a) {
    MichGvgTrackObj *self = obj_a;
    self->cam_tag_2efc = (s16)0xFF02;
}

void Audio_GetOrSetField_061(void *obj_a) {
    MichGvgTrackObj *self = obj_a;
    self->cam_tag_2efc = (s16)0xFF03;
}

void Audio_GetOrSetField_062(void *obj_a) {
    MichGvgTrackObj *self = obj_a;
    self->cam_tag_2efc = (s16)0xFF04;
}

s32 Audio_ProcessStep_058(void *obj_a) {
    MichGvgState *self = obj_a;
    u8 *raw_bytes = obj_a;
    MichGvgTrackObj *track = obj_a;
    s32 obj_handle;

    track->cam_tag_2efc = (s16)0xFF01;
    obj_handle = Render_UpdateHelper_034(gvg_pack_ptr(self));
    if (obj_handle != 0 && track->state_0d68 != 10) {
        s32 root_handle = Render_UpdateHelper_034(gvg_pack_ptr(self));
        s32 bone_handle = Camera_ProcessStep_005(gvg_unpack_ptr((u32)root_handle), GVG_BONE_BAST);
        MichGvgNodePos *bone = gvg_unpack_ptr((u32)bone_handle);
        MichGvgNodePos *root_node;

        gvg_set_node_matrix_pos(raw_bytes + 0x31C0, bone);
        root_node = gvg_unpack_ptr((u32)Render_UpdateHelper_034(gvg_pack_ptr(self)));
        gvg_set_node_matrix_pos(raw_bytes + 0x3250, root_node);
    }
    return 0;
}

f32 Audio_ProcessStep_059(s32 val_a, s32 val_b) {
    MichGvgTrackObj *self = gvg_unpack_ptr((u32)val_a);
    MichGvgSceneCtx *scene;
    s32 *ptr_table;
    MichGvgVec3 pos_a;
    MichGvgVec3 pos_b;
    f32 angle;

    Actor_GetOrSetField_046(self, 4);
    self->talk_mode_3154 = val_b;

    switch (val_b) {
        case 0:
            Audio_GetOrSetField_055(self, 6, 1, 0);
            break;
        case 1:
            Audio_GetOrSetField_055(self, 8, 0, 0);
            break;
        case 2:
            Audio_GetOrSetField_055(self, 7, 0, 0);
            break;
        default:
            break;
    }

    scene = gvg_unpack_ptr((u32)self->scene_ctx_addr);
    ptr_table = gvg_unpack_ptr((u32)scene->ptr_table_addr);
    Audio_GetOrSetField_043(gvg_unpack_ptr((u32)ptr_table[2]), &pos_a);
    Audio_GetOrSetField_043(gvg_unpack_ptr((u32)ptr_table[0]), &pos_b);

    angle = atan2f(pos_b.x - pos_a.x, pos_b.z - pos_a.z);
    self->rot.y = angle;
    return angle;
}

s32 Audio_ProcessStep_060(s32 val_a) {
    MichGvgTrackObj *self = gvg_unpack_ptr((u32)val_a);
    void *raw_pad = g_ActivePadState;
    MichGvgPadData *pad = raw_pad;
    MichGvgSceneCtx *scene;
    s32 *ptr_table;
    u32 held_lr = (u32)pad->held_buttons & 0xCU;
    u32 combo;

    if (held_lr == 8U) {
        f32 next = self->turn_scale - GVG_DEG_1;

        self->turn_scale = (next < GVG_DEG_10) ? GVG_DEG_10 : next;
    } else if (held_lr == 4U) {
        f32 next = self->turn_scale + GVG_DEG_1;

        self->turn_scale = (next > GVG_DEG_50) ? GVG_DEG_50 : next;
    }

    scene = gvg_unpack_ptr((u32)self->scene_ctx_addr);
    ptr_table = gvg_unpack_ptr((u32)scene->ptr_table_addr);
    if (ScenarioProgress_IsPhaseActive(gvg_unpack_ptr((u32)ptr_table[1])) != 0) {
        self->turn_scale = GVG_DEG_50;
    }

    pad = raw_pad;
    if (((u32)pad->held_buttons & 0xCU) == 0xCU) {
        self->pad_state_3088 = 1;
        self->pad_combo_308c = 0U;
    } else {
        if (self->pad_state_3088 != 0) {
            self->pad_combo_308c = (u32)pad->held_buttons & 0xCU;
        } else {
            self->pad_combo_308c = 0U;
        }
        self->pad_state_3088 = 0;
    }

    pad = raw_pad;
    combo = (u32)pad->edge_buttons | self->pad_combo_308c;
    if ((combo & 8U) != 0U) {
        if (self->turn_scale == GVG_DEG_10) {
            return 0;
        }
        Audio_UpdateHelper_005(gvg_pack_ptr(&self->sfx_id_0d3c));
        self->sfx_id_0d3c = 0x4E;
        self->sfx_sub_0d40 = 0x1E;
        Audio_ProcessStep_007(gvg_pack_ptr(&self->sfx_id_0d3c));
    } else if ((combo & 4U) != 0U) {
        if (self->turn_scale == GVG_DEG_50) {
            return 0;
        }
        Audio_UpdateHelper_005(gvg_pack_ptr(&self->sfx_id_0d3c));
        self->sfx_id_0d3c = 0x4E;
        self->sfx_sub_0d40 = 0x1E;
        Audio_ProcessStep_007(gvg_pack_ptr(&self->sfx_id_0d3c));
        return 0;
    }

    if (((u32)pad->held_buttons & 8U) != 0U || ((u32)pad->held_buttons & 4U) != 0U) {
        if (((u32)pad->held_buttons & 0xCU) == 0xCU) {
            return 0;
        }
        if (((u32)pad->held_buttons & 8U) != 0U) {
            if (self->turn_scale == GVG_DEG_10) {
                Audio_UpdateHelper_005(gvg_pack_ptr(&self->sfx_id_0d3c));
            }
        } else if (((u32)pad->held_buttons & 4U) != 0U) {
            if (self->turn_scale == GVG_DEG_50) {
                Audio_UpdateHelper_005(gvg_pack_ptr(&self->sfx_id_0d3c));
            }
        }
    }
    return 0;
}

s32 Audio_ProcessStep_061(void *obj_a) {
    MichGvgState *self = obj_a;
    s32 id_a = self->owner_actor_0004;
    s32 id_b = self->render_arg_0008;
    MichGvgSceneCtx *scene = gvg_unpack_ptr((u32)Actor_GetOrSetField_065(gvg_unpack_ptr((u32)id_a)));

    if (Render_GetOrSetField_087(gvg_unpack_ptr((u32)scene->render_obj_addr)) != 0) {
        MichRectConfig rect;
        s32 i;

        for (i = 0; i < 10; i++) {
            Render_GetOrSetField_086(gvg_pack_ptr(g_StageEntityState), 1);
            Core_ProcessStep_088(self, 0, 0, 0);
        }
        ViewportRect_InitDefault(&rect);
        rect.origin_x = 0x4E;
        rect.origin_y = 0x78;
        Audio_ProcessStep_007(gvg_pack_ptr(&rect));
    }

    scene = gvg_unpack_ptr((u32)Actor_GetOrSetField_065(gvg_unpack_ptr((u32)id_a)));
    Render_UpdateHelper_085(gvg_unpack_ptr((u32)scene->render_obj_addr), id_b);
    Core_ProcessStep_087(self);
    return 0;
}

s32 Audio_ThreadSemaManage_001(void *obj_a, void *obj_b, s32 val_c, s32 val_d, s32 val_e, s32 val_f) {
    MichGvgState *self = obj_a;
    u32 *src_words = obj_b;
    MichGvgSemaParam sema_param;
    s32 i;

    self->init_0cd0 = (s32)src_words[0];
    self->init_0cd4 = (s32)src_words[1];
    self->init_0cd8 = (s32)src_words[2];
    self->init_0cdc = val_e;
    self->render_ctx_0ce0 = (s32)src_words[3];
    self->ptr_array_0ce4 = (s32)src_words[4];
    self->init_param_0cf0 = (s32)src_words[7];
    self->init_param_0cf4 = (s32)src_words[8];
    self->hud_target_0cf8 = (s32)src_words[9];
    self->slot_hdr_0cfc = val_c;
    self->stage_param_0d04 = val_f;
    (void)val_d;

    Actor_ProcessStep_105(self);

    memset(&sema_param, 0, sizeof(sema_param));
    sema_param.max_count = 1;
    sema_param.init_count = 1;
    self->sema_id = CreateSema(&sema_param);

    for (i = 0; i < 0x4650; i++) {
        void *raw = self;
        MichFlagBitset *bitset = raw;

        Audio_UpdateHelper_041(gvg_pack_ptr(self), i);
        FlagBitset_ClearBit(bitset, i);
    }

    self->now_pos_30ac = 0;
    self->track_slots[0] = -1;
    self->prev_scene_id_3108 = -1;
    self->no_clear_flags_310c = 0U;
    return 0;
}

void Audio_UpdateHelper_041(s32 val_a, s32 val_b) {
    MichGvgState *self = gvg_unpack_ptr((u32)val_a);
    s32 shift;
    s32 byte_idx;
    u8 mask;

    if (val_b >= 0x4650) {
        return;
    }

    shift = val_b & 7;
    if (val_b < 0 && shift != 0) {
        shift -= 8;
    }
    byte_idx = (val_b >= 0) ? (val_b >> 3) : ((val_b + 7) >> 3);
    mask = (u8)(~(1U << (u32)(shift & 7)));
    self->bitset_0d0c[byte_idx] &= mask;
}

s32 Audio_ProcessStep_062(s32 val_a, s32 val_b) {
    MichGvgState *self = gvg_unpack_ptr((u32)val_a);

    Audio_GetOrSetField_063(self, 0);
    if (self->no_clear_flags_310c != 0U) {
        scePrintf("===== SCRIPT  Flags NoClear!! =====\n");
        self->no_clear_flags_310c = 0U;
        return 0;
    }

    if (self->prev_scene_id_3108 == val_b) {
        return 0;
    }

    self->prev_scene_id_3108 = val_b;
    scePrintf("====== SCRIPT  Flags Clear!! ======\n");
    gvg_clear_all_flags(self);
    self->clear_state_3120 = 0;
    self->track_slots[0] = -1;
    self->track_slots[1] = -1;
    self->track_slots[2] = -1;
    self->now_pos_30ac = 0;
    self->night_vision_05a4 = 0;

    if (val_b >= 0) {
        scePrintf("===== SCRIPT  Flags NoClear!! =====\n");
        Audio_UpdateHelper_041(gvg_pack_ptr(self), 0x3B6);
        Audio_ProcessStep_067(self);
    } else {
        scePrintf("===== SCRIPT  Flags NoClear!! =====\n");
        self->no_clear_flags_310c = 0U;
    }
    return 0;
}

s32 Audio_GetOrSetField_063(void *obj_a, s32 val_b) {
    MichGvgState *self = obj_a;

    self->is_pal_05f8 = (u8)val_b;
    return 0;
}

s32 Audio_UpdateHelper_042(s32 val_a, s32 val_b) {
    MichGvgState *self = gvg_unpack_ptr((u32)val_a);

    Audio_UpdateHelper_005(gvg_pack_ptr(self->sfx_30c8));
    Audio_UpdateHelper_005(gvg_pack_ptr(self->sfx_30dc));
    Render_UpdateHelper_049(val_a, self->hud_target_0cf8, val_b);
    return 0;
}

s32 Audio_UpdateHelper_043(s32 val_a) {
    MichGvgState *self = gvg_unpack_ptr((u32)val_a);

    Audio_UpdateHelper_005(gvg_pack_ptr(self->sfx_30c8));
    Audio_UpdateHelper_005(gvg_pack_ptr(self->sfx_30dc));
    Render_UpdateHelper_055(val_a);
    return 0;
}

s32 Audio_ProcessStep_063(void *obj_a) {
    MichGvgState *self = obj_a;
    s16 event_buf[16];
    s32 disp_addr;

    WaitSema(self->sema_id);
    Actor_UpdateStateMachine_003(gvg_pack_ptr(self));
    disp_addr = gvg_pack_ptr(g_DisplayBufferState) + (g_RenderViewContext << 12) + 0x140;
    Event_ProcessStep_009(gvg_pack_ptr(self), disp_addr);

    while (1) {
        Event_ProcessStep_012(self, gvg_pack_ptr(event_buf));
        if (event_buf[0] == -1) {
            break;
        }
        Audio_UpdateStateMachine_001(
            gvg_pack_ptr(self),
            event_buf[0],
            event_buf[1],
            event_buf[2],
            gvg_pack_ptr(&event_buf[8])
        );
    }

    if (Audio_GetOrSetField_064(self) != 0) {
        s32 *ptr_table = gvg_unpack_ptr((u32)self->ptr_array_0ce4);

        Audio_UpdateHelper_044(gvg_unpack_ptr((u32)ptr_table[0]));
        Audio_UpdateHelper_044(gvg_unpack_ptr((u32)ptr_table[1]));
        Audio_UpdateHelper_044(gvg_unpack_ptr((u32)ptr_table[2]));
        if (Actor_GetOrSetField_035(gvg_unpack_ptr((u32)ptr_table[3])) != -1) {
            Audio_UpdateHelper_044(gvg_unpack_ptr((u32)ptr_table[3]));
        }
        if (Actor_GetOrSetField_035(gvg_unpack_ptr((u32)ptr_table[4])) != -1) {
            Audio_UpdateHelper_044(gvg_unpack_ptr((u32)ptr_table[4]));
        }
    }

    if (Audio_GetOrSetField_110(g_MenuBuffer_023) == 0) {
        self->menu_state_3110 = -1;
        SignalSema(self->sema_id);
        return 0;
    }

    SignalSema(self->sema_id);
    if (Actor_UpdateHelper_035(gvg_pack_ptr(self)) == 0) {
        Audio_ProcessStep_065(self);
    }
    return 0;
}

s32 Audio_UpdateHelper_044(void *obj_a) {
    MichGvgTrackObj *track = obj_a;

    if (track->mode_2d88 == 4) {
        track->reset_flag_0dc0 = 1;
        track->pos = track->reset_pos;
    }
    return 0;
}

s32 Audio_GetOrSetField_064(void *obj_a) {
    MichGvgState *self = obj_a;
    return self->skipping_05c0;
}

s32 Audio_ProcessStep_064(s32 val_a, s32 val_b) {
    MichGvgState *self = gvg_unpack_ptr((u32)val_a);
    s32 i;

    if (Audio_UpdateHelper_046(val_a, val_b) != 0) {
        return 1;
    }
    if (val_b == Audio_GetOrSetField_065(self)) {
        return 1;
    }
    if (self->track_count < 3) {
        for (i = 0; i < self->track_count; i++) {
            if (self->track_slots[i] == val_b) {
                return 0;
            }
        }
        self->track_slots[self->track_count] = val_b;
        self->track_count++;
    }
    return 0;
}

s32 Audio_GetOrSetField_065(void *obj_a) {
    MichGvgState *self = obj_a;
    return self->current_event_id_05c8;
}

void Audio_ProcessStep_065(void *obj_a) {
    MichGvgState *self = obj_a;

    if (self->track_slots[0] == -1) {
        return;
    }
    if (Audio_UpdateHelper_046(gvg_pack_ptr(self), self->track_slots[0]) == 0) {
        Audio_UpdateHelper_045(self, self->track_slots[0]);
        return;
    }
    if (self->track_count - 1 > 0) {
        s32 i;

        for (i = 0; i < self->track_count - 1; i++) {
            self->track_slots[i] = self->track_slots[i + 1];
        }
    }
    self->track_count--;
    if (self->track_count >= 0) {
        self->track_slots[self->track_count] = -1;
    } else {
        self->track_count = 0;
    }
}

s32 Audio_UpdateHelper_045(void *obj_a, s32 val_b) {
    MichGvgState *self = obj_a;

    WaitSema(self->sema_id);
    Actor_ProcessStep_108(self);
    Actor_ProcessStep_109(self, (s16)val_b);
    Actor_GetOrSetField_033(self);
    SignalSema(self->sema_id);
    return 0;
}

s32 Audio_UpdateHelper_046(s32 val_a, s32 val_b) {
    if (val_b >= 0x4650 || val_b < 0) {
        return 0;
    }
    return Audio_UpdateHelper_047(val_a, val_b);
}

s32 Audio_UpdateHelper_047(s32 val_a, s32 val_b) {
    MichGvgState *self = gvg_unpack_ptr((u32)val_a);
    s32 byte_idx;
    s32 shift;

    if (val_b >= 0x4650) {
        return 0;
    }
    byte_idx = (val_b >= 0) ? (val_b >> 3) : ((val_b + 7) >> 3);
    shift = val_b & 7;
    if (val_b < 0 && shift != 0) {
        shift -= 8;
    }
    return ((self->bitset_0d0c[byte_idx] & (1U << (u32)(shift & 7))) != 0U) ? 1 : 0;
}

s32 Audio_ProcessStep_066(s32 val_a, s32 val_b) {
    MichGvgState *self = gvg_unpack_ptr((u32)val_a);

    if (Audio_UpdateHelper_046(val_a, val_b) != 0) {
        return 0;
    }
    if (Actor_UpdateHelper_035(val_a) == 0) {
        Audio_UpdateHelper_045(self, val_b);
    } else {
        Audio_ProcessStep_064(val_a, val_b);
    }
    return 1;
}

s32 Audio_ProcessStep_067(void *obj_a) {
    MichGvgState *self = obj_a;
    s32 *ptr_table = gvg_unpack_ptr((u32)self->ptr_array_0ce4);
    MichGvgSlotHeader *slot_cfc;

    Audio_GetOrSetField_043(gvg_unpack_ptr((u32)ptr_table[0]), &self->saved_pos[0]);
    Audio_GetOrSetField_043(gvg_unpack_ptr((u32)ptr_table[1]), &self->saved_pos[1]);
    Audio_GetOrSetField_043(gvg_unpack_ptr((u32)ptr_table[2]), &self->saved_pos[2]);
    Audio_GetOrSetField_045(gvg_unpack_ptr((u32)ptr_table[3]), &self->saved_rot[3]);
    Audio_GetOrSetField_045(gvg_unpack_ptr((u32)ptr_table[4]), &self->saved_rot[4]);
    Audio_GetOrSetField_045(gvg_unpack_ptr((u32)ptr_table[0]), &self->saved_rot[0]);
    Audio_GetOrSetField_045(gvg_unpack_ptr((u32)ptr_table[1]), &self->saved_rot[1]);
    Audio_GetOrSetField_045(gvg_unpack_ptr((u32)ptr_table[2]), &self->saved_rot[2]);
    Audio_GetOrSetField_045(gvg_unpack_ptr((u32)ptr_table[3]), &self->saved_rot[3]);
    Audio_GetOrSetField_045(gvg_unpack_ptr((u32)ptr_table[4]), &self->saved_rot[4]);

    self->now_pos_30ac = Actor_GetOrSetField_057(g_VtableBuffer_001);
    memcpy(self->bitset_backup_1ea0, self->bitset_0d0c, 0x8CAU);
    memcpy(self->bitset_backup_276a, self->bitset_15d6, 0x8CAU);

    Render_ProcessStep_183(self->render_ctx_0ce0);
    Render_ProcessStep_186(self->render_ctx_0ce0);

    slot_cfc = gvg_unpack_ptr((u32)self->slot_hdr_0cfc);
    self->slot_toggle_30b0 = Audio_GetOrSetField_067(slot_cfc);
    Audio_GetOrSetField_066(self->slot_hdr_0cfc);
    return 0;
}

void Audio_GetOrSetField_066(s32 val_a) {
    /* Tail-jumps to secondary entry point inside Actor_ProcessStep_080 with val_a + 0x170. */
    (void)val_a;
}

s32 Audio_GetOrSetField_067(void *obj_a) {
    MichGvgSlotHeader *slot = obj_a;
    return slot->toggle_flag_548c;
}
