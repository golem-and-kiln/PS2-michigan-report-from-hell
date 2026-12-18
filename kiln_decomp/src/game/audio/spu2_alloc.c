/* Scene audio state accessors, bitset helpers, and focus/score update wrappers. */

#include <math.h>
#include <stddef.h>
#include <string.h>

#include "common.h"
#include "types/all_types.h"
#include "types/anim.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "audio/spu2_alloc.h"
#include "sdk/ee_sdk.h"
#include "game_protos.h"

STATIC_ASSERT(offsetof(Spu2AnimRecordFields, flags_28) == 0x28, "spu2_animrec_flags");
STATIC_ASSERT(offsetof(Spu2AnimRecordFields, scale_74) == 0x74, "spu2_animrec_74");
STATIC_ASSERT(offsetof(Spu2AnimRecordFields, scale_7c) == 0x7C, "spu2_animrec_7c");
STATIC_ASSERT(sizeof(Spu2AnimRecordFields) == 0x90, "spu2_animrec_size");
STATIC_ASSERT(offsetof(Spu2AnimContainer, anim_bank) == 0xD0, "spu2_animcont_bank");
STATIC_ASSERT(sizeof(Spu2ActorSlot) == 0x1460, "spu2_actor_slot_size");
STATIC_ASSERT(offsetof(Spu2ActorSlot, state_13fc) == 0x13FC, "spu2_actor_slot_state");
STATIC_ASSERT(offsetof(Spu2ScoreState, last_index) == 0x120, "spu2_score_last");
STATIC_ASSERT(offsetof(Spu2ScoreState, repeat_count) == 0x124, "spu2_score_rep");
STATIC_ASSERT(offsetof(Spu2ScoreState, active_flag) == 0x128, "spu2_score_act");
STATIC_ASSERT(offsetof(Spu2NodeFlags, flags_0c) == 0x0C, "spu2_node_0c");
STATIC_ASSERT(offsetof(Spu2NodeFlags, flags_bc) == 0xBC, "spu2_node_bc");
STATIC_ASSERT(offsetof(Spu2NodeFlags, flags_110) == 0x110, "spu2_node_110");
STATIC_ASSERT(offsetof(Spu2NodeFlags, bitset_d0c) == 0xD0C, "spu2_node_d0c");
STATIC_ASSERT(offsetof(Spu2NodeFlags, toggle_flag_548c) == 0x548C, "spu2_node_548c");
STATIC_ASSERT(offsetof(Spu2SceneObj, state_2d80) == 0x2D80, "spu2_scene_2d80");
STATIC_ASSERT(offsetof(Spu2SceneObj, aim_pitch_3040) == 0x3040, "spu2_scene_3040");
STATIC_ASSERT(offsetof(Spu2SceneObj, zoom_idx_3090) == 0x3090, "spu2_scene_3090");
STATIC_ASSERT(offsetof(Spu2SceneObj, cam_slot_30a8) == 0x30A8, "spu2_scene_30a8");
STATIC_ASSERT(offsetof(Spu2SceneObj, cam_param_a_30c8) == 0x30C8, "spu2_scene_30c8");
STATIC_ASSERT(offsetof(Spu2SceneObj, player_state_3128) == 0x3128, "spu2_scene_3128");
STATIC_ASSERT(offsetof(Spu2SceneObj, turn_mode_3140) == 0x3140, "spu2_scene_3140");
STATIC_ASSERT(offsetof(Spu2SceneObj, talk_mode_3154) == 0x3154, "spu2_scene_3154");
STATIC_ASSERT(offsetof(Spu2SceneObj, fade_mode_32e0) == 0x32E0, "spu2_scene_32e0");
STATIC_ASSERT(offsetof(Spu2FocusObj, anim_container_ptr) == 0xD38, "spu2_focus_d38");
STATIC_ASSERT(offsetof(Spu2FocusObj, target_id_d68) == 0xD68, "spu2_focus_d68");
STATIC_ASSERT(offsetof(Spu2FocusObj, timer_dc0) == 0xDC0, "spu2_focus_dc0");
STATIC_ASSERT(offsetof(Spu2CameraObj, target_handle_d50) == 0xD50, "spu2_cam_d50");
STATIC_ASSERT(offsetof(Spu2LargeMemObj, hud_param_a_a86c) == 0xA86C, "spu2_mem_a86c");
STATIC_ASSERT(offsetof(Spu2LargeMemObj, hud_flag_a878) == 0xA878, "spu2_mem_a878");
STATIC_ASSERT(offsetof(Spu2LargeMemObj, cdc_work_f748) == 0xF748, "spu2_mem_f748");

static void *spu2_ptr_from_s32(s32 addr_val) {
    uintptr_t raw_addr = (uintptr_t)(u32)addr_val;
    void *ptr = NULL;
    memcpy(&ptr, &raw_addr, sizeof(ptr));
    return ptr;
}

static s32 spu2_s32_from_ptr(const void *ptr) {
    uintptr_t raw_addr = 0U;
    memcpy(&raw_addr, &ptr, sizeof(ptr));
    return (s32)raw_addr;
}

static s32 spu2_map_score_cmd(s32 mode, s32 base_cmd) {
    if (mode == 2) {
        return base_cmd + 2;
    }
    if (mode == 1) {
        return base_cmd + 1;
    }
    if (mode == 0) {
        return base_cmd;
    }
    return mode;
}

static void spu2_update_record_visibility(void *container_ptr, s32 record_tag, s32 enable) {
    Spu2AnimContainer *cont = container_ptr;
    s32 count = AnimationBank_GetRecordCount(&cont->anim_bank);
    s32 i;

    for (i = 0; i < count; i++) {
        void *rec_raw = AnimationBank_GetRecord(&cont->anim_bank, i);
        Spu2AnimRecordFields *rec = rec_raw;
        u32 tag = (rec->flags_28 >> 3) & 0xFFFFU;
        u32 state_bits = (rec->flags_28 >> 27) & 0x1FU;

        if ((s32)tag != record_tag) {
            continue;
        }
        if (enable != 0) {
            if (state_bits == 0U) {
                rec->flags_28 = (rec->flags_28 & 0x07FFFFFFU) | 0x08000000U;
                rec->scale_74 = rec->scale_7c;
                rec->scale_7c = 1.0f;
            }
        } else if (state_bits == 1U) {
            rec->flags_28 = rec->flags_28 & 0x07FFFFFFU;
            rec->scale_7c = rec->scale_74;
            rec->scale_74 = 100000.0f;
        }
    }
}

void Audio_GetOrSetField_068(void *obj_a) {
    Spu2SceneObj *obj = obj_a;
    obj->state_2d84 = obj->state_2d80;
}

s32 Audio_GetOrSetField_069(void *obj_a, s32 val_b, s32 val_c) {
    Spu2SceneObj *obj = obj_a;
    obj->cam_param_a_30c8 = val_b;
    obj->cam_param_b_30cc = val_c;
    return 0;
}

s32 Audio_GetOrSetField_070(void *obj_a) {
    Spu2SceneObj *obj = obj_a;
    return obj->cam_slot_30a8;
}

s32 Audio_GetOrSetField_071(void *obj_a, s32 val_b) {
    Spu2SceneObj *obj = obj_a;
    return (obj->talk_mode_3154 == val_b) ? 1 : 0;
}

s32 Audio_GetOrSetField_072(void *obj_a) {
    Spu2SceneObj *obj = obj_a;
    return (obj->turn_mode_3140 == 4) ? 1 : 0;
}

s32 Audio_GetOrSetField_073(void *obj_a, s32 val_b) {
    Spu2SceneObj *obj = obj_a;
    obj->fade_mode_32e0 = (s8)val_b;
    return 0;
}

void Audio_GetOrSetField_074(void *obj_a, s32 val_b) {
    Spu2SceneObj *obj = obj_a;
    obj->fade_param_32e1 = (s8)val_b;
}

void Audio_UpdateHelper_048(void *obj_a) {
    Spu2NodeFlags *obj = obj_a;
    obj->flags_bc &= 0xFFFDFFFFU;
}

void Audio_GetOrSetField_075(void *obj_a) {
    Spu2NodeFlags *obj = obj_a;
    obj->flags_bc = (obj->flags_bc & 0xFFFDFFFFU) | 0x00020000U;
}

s32 Audio_GetOrSetField_076(s32 val_a, s32 val_b) {
    (void)val_a;
    return (val_b == g_ActorBuffer_004) ? 1 : 0;
}

s32 Audio_GetOrSetField_077(s32 val_a, s32 val_b) {
    Spu2LargeMemObj *obj = spu2_ptr_from_s32(val_a);
    obj->hud_flag_a878 = val_b;
    return 0;
}

void Audio_UpdateHelper_049(s32 val_a, s32 val_b, void *obj_c) {
    (void)val_a;
    if (val_b < 10) {
        void *dst_raw = g_RenderBuffer_016;
        Spu2QuadSlot *dst = dst_raw;
        Spu2QuadSlot *src = obj_c;
        dst[val_b] = *src;
    }
}

void Audio_UpdateHelper_050(s32 val_a, s32 val_b, void *obj_c) {
    (void)val_a;
    if (val_b < 10) {
        void *dst_raw = g_RenderBuffer_013;
        Spu2QuadSlot *dst = dst_raw;
        Spu2QuadSlot *src = obj_c;
        dst[val_b] = *src;
        if (val_b >= (s32)g_ActorGpState_007) {
            g_ActorGpState_007 = (u32)val_b;
        }
    }
}

void Audio_GetOrSetField_078(void *obj_a, s32 val_b) {
    Spu2SceneObj *obj = obj_a;
    obj->player_state_3128 = val_b;
}

void Audio_ProcessStep_068(void *obj_a, s32 val_b) {
    Spu2CursorState *cur = obj_a;
    s32 step_score;

    cur->cells[cur->row][cur->col]++;
    cur->move_count++;

    switch (val_b) {
        case 0:
            step_score = Audio_ProcessStep_069(obj_a, val_b, 0, 0);
            Render_UpdateHelper_083(obj_a, step_score);
            break;
        case 1:
            step_score = Audio_ProcessStep_069(obj_a, val_b, 0, 0);
            Render_UpdateHelper_084(obj_a, step_score);
            break;
        case 2:
            step_score = Audio_ProcessStep_069(obj_a, val_b, 0, 0);
            Render_UpdateHelper_085(obj_a, step_score);
            break;
        default:
            break;
    }
}

s32 Audio_ProcessStep_069(void *obj_a, s32 val_b, s32 val_c, s32 val_d) {
    Spu2ScoreState *state = obj_a;
    s32 score = val_d;
    s32 cmd;

    if (state->active_flag == 0U) {
        return 0;
    }

    if ((val_c - state->last_index) == 1) {
        state->repeat_count++;
        score *= state->repeat_count * 10;
        state->last_index = val_c;
        cmd = spu2_map_score_cmd(val_b, 0x81);
        Audio_ProcessStep_112(g_MenuBuffer_023, cmd, score);
        Audio_UpdateHelper_073(3);
        Audio_UpdateHelper_074(0xFF, 3);
        return score;
    }

    if (val_c < 0) {
        cmd = spu2_map_score_cmd(val_b, 1);
        Audio_ProcessStep_112(g_MenuBuffer_023, cmd, score);
        Audio_UpdateHelper_074(0x64, 1);
        return score;
    }

    if (state->repeat_count > 0) {
        state->repeat_count = -1;
        cmd = spu2_map_score_cmd(val_b, 1);
        Audio_ProcessStep_112(g_MenuBuffer_023, cmd, score);
        Audio_UpdateHelper_074(0xA0, 2);
        return score;
    }

    if (state->repeat_count == 0) {
        state->last_index = val_c;
        cmd = spu2_map_score_cmd(val_b, 1);
        Audio_ProcessStep_112(g_MenuBuffer_023, cmd, score);
        Audio_UpdateHelper_074(0x78, 2);
    }

    return score;
}

s32 Audio_GetOrSetField_079(void *obj_a) {
    Spu2SceneObj *obj = obj_a;
    return obj->zoom_idx_3090;
}

s32 Audio_GetOrSetField_080(void *obj_a, s32 val_b) {
    Spu2SceneObj *obj = obj_a;
    obj->voice_skip_lock_5f4 = val_b;
    return 0;
}

s32 Audio_GetOrSetField_081(void *obj_a) {
    Spu2SceneObj *obj = obj_a;
    return obj->voice_skip_lock_5f4;
}

s32 Audio_GetOrSetField_082(s32 val_a, s32 val_b) {
    Spu2LargeMemObj *obj = spu2_ptr_from_s32(val_a);
    obj->hud_param_b_a870 = val_b;
    return 0;
}

void Audio_GetOrSetField_083(s32 val_a, s32 val_b) {
    Spu2LargeMemObj *obj = spu2_ptr_from_s32(val_a);
    obj->hud_param_a_a86c = val_b;
}

s32 Audio_ProcessStep_070(s32 val_a, void *obj_b, f32 scalar_a) {
    Spu2SceneObj *scene = spu2_ptr_from_s32(val_a);
    Spu2Vec3 *target = obj_b;
    f32 dx = target->x - g_FieldBuffer_008[0];
    f32 dy = target->y - g_FieldBuffer_009[0];
    f32 dz = target->z - g_FieldBuffer_010[0];
    f32 horiz_dist = sqrtf((dz * dz) + (dx * dx));
    f32 pitch_angle = -atan2f(dy, horiz_dist);
    f32 yaw_angle = atan2f(dx, dz);

    scene->aim_pitch_3040 = pitch_angle;
    return Audio_ProcessStep_071(scene, scalar_a, yaw_angle);
}

s32 Audio_GetOrSetField_084(void *obj_a) {
    Spu2FocusObj *obj = obj_a;
    /* Prototype in game_protos.h omits val_b record tag; defaults to tag 0. */
    spu2_update_record_visibility(spu2_ptr_from_s32(obj->anim_container_ptr), 0, 1);
    return 0;
}

void Audio_GetOrSetField_085(void *obj_a) {
    Spu2FocusObj *obj = obj_a;
    /* Prototype in game_protos.h omits val_b record tag; defaults to tag 0. */
    spu2_update_record_visibility(spu2_ptr_from_s32(obj->anim_container_ptr), 0, 0);
}

s32 Audio_GetOrSetField_086(s32 val_a) {
    Spu2LargeMemObj *obj = spu2_ptr_from_s32(val_a);
    return obj->cdc_work_f748;
}

s32 Audio_GetOrSetField_087(void *obj_a, s32 val_b) {
    Spu2NodeFlags *obj = obj_a;
    obj->flags_0c = (obj->flags_0c & 0xFFFFFFFEU) | ((u32)val_b & 1U);
    return (s32)obj->flags_0c;
}

s32 Audio_UpdateHelper_051(s32 val_a, s32 val_b) {
    Spu2NodeFlags *obj = spu2_ptr_from_s32(val_a);

    if (val_b < 0x4650) {
        s32 byte_idx = (val_b >= 0) ? (val_b >> 3) : ((val_b + 7) >> 3);
        s32 bit_idx = val_b & 7;
        if ((val_b < 0) && (bit_idx != 0)) {
            bit_idx -= 8;
        }
        obj->bitset_d0c[byte_idx] |= (u8)((1U << bit_idx) & 0xFFU);
    }
    return 0;
}

s32 Audio_GetOrSetField_088(s32 val_a, s32 val_b) {
    Spu2ActorTable *tbl = spu2_ptr_from_s32(val_a);
    tbl->slots[val_b].state_13fc = 2;
    return 2;
}

void Audio_GetOrSetField_089(void *obj_a) {
    Spu2NodeFlags *obj = obj_a;
    obj->toggle_flag_548c ^= 1;
}

s32 Audio_GetOrSetField_090(void *obj_a) {
    Spu2NodeFlags *obj = obj_a;
    return (s32)((obj->flags_110 >> 12) & 1U);
}

void Audio_UpdateHelper_052(void *obj_a, s32 val_b) {
    Spu2NodeFlags *obj = obj_a;
    obj->flags_bc = (obj->flags_bc & 0xFFFEFFFFU) | (((u32)val_b & 1U) << 16);
}

void Audio_UpdateHelper_053(s32 val_a, s32 val_b) {
    Spu2CameraObj *cam = spu2_ptr_from_s32(val_a);

    Audio_UpdateHelper_005(spu2_s32_from_ptr(&cam->target_handle_d50));
    cam->mode_30b8 = 0xC;
    cam->active_hit_3004 = val_b;
}

f32 Audio_UpdateHelper_054(void *obj_a, f32 scalar_a, f32 scalar_b) {
    Spu2FocusObj *obj = obj_a;

    if (obj->target_id_d68 == -1) {
        obj->mode_2d88 = 5;
        obj->timer_dc0 = 0;
        obj->speed_3144 = scalar_b;
        return scalar_a;
    }

    Actor_UpdateHelper_021(obj_a, scalar_b, scalar_a);
    return scalar_a;
}

s32 Audio_GetOrSetField_091(void *obj_a) {
    Spu2NodeFlags *obj = obj_a;
    return (((obj->flags_bc >> 7) & 3U) == 1U) ? 1 : 0;
}

s32 Audio_GetOrSetField_092(void *obj_a) {
    Spu2NodeFlags *obj = obj_a;
    obj->flags_bc &= 0xFFFFFE7FU;
    return (s32)obj->flags_bc;
}
