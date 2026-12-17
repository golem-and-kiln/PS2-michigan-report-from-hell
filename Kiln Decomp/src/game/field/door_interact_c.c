/* Door interaction state machine, camera cut triggers, and camera parameter setters. */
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
#include "field/door_interact_c.h"

static void *field_dc_unpack_obj(s32 handle) {
    uintptr_t raw = (uintptr_t)(u32)handle;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static s32 field_dc_pack_obj(void *obj) {
    uintptr_t raw = 0;

    memcpy(&raw, &obj, sizeof(raw));
    return (s32)(u32)raw;
}

static MichFieldDoorWork *field_dc_get_work(MichFieldDoorCtrl *ctrl) {
    return field_dc_unpack_obj(ctrl->work_ptr);
}

static MichFieldActorSlots *field_dc_get_slots(MichFieldDoorWork *work) {
    return field_dc_unpack_obj(work->actor_slots_ptr);
}

static void field_dc_sync_pose_globals(void) {
    g_FieldBuffer_008[0] = g_RenderGpState_015;
    g_FieldBuffer_009[0] = g_RenderGpState_016;
    g_FieldBuffer_010[0] = g_RenderGpState_017;
    g_RenderBuffer_009[0] = g_FieldGpState_003;
    g_RenderState_001 = g_FieldGpState_008;
    g_FieldState_003 = g_FieldGpState_009;
}

static void field_dc_reset_door_flags(MichDoorFlagState *flags) {
    flags->state_flag_68 = 0U;
    flags->active_slot_6c = -1;
    flags->timer_70 = 0;
    /* game_protos.h declares Field_GetOrSetField_059(void); binary passes (flags, slot 0..4, 0). */
    Field_GetOrSetField_059();
    Field_GetOrSetField_059();
    Field_GetOrSetField_059();
    Field_GetOrSetField_059();
    Field_GetOrSetField_059();
}

static void field_dc_trigger_rect_sound(s32 x, s32 y) {
    MichRectConfig rect;

    ViewportRect_InitDefault(&rect);
    rect.origin_x = x;
    rect.origin_y = y;
    Audio_ProcessStep_007(field_dc_pack_obj(&rect));
}

static void field_dc_finish_if_ready(MichFieldDoorCtrl *ctrl, s32 min_frames) {
    void *equip_raw = g_MathFieldWork;
    const MichEquipSlots *equip = equip_raw;
    MichFieldDoorWork *work = field_dc_get_work(ctrl);

    if (ctrl->frame_timer_53f0 < min_frames) {
        return;
    }
    if (Actor_UpdateHelper_035(work->door_flags_ptr) != 0) {
        return;
    }
    ctrl->door_state_53e4 = DOOR_CUT_STATE_DONE;
    if (EquipSlots_HasAnyAssigned(equip) != 0) {
        /* game_protos.h declares Audio_GetOrSetField_102(void); binary passes g_MathFieldWork. */
        Audio_GetOrSetField_102();
    }
}

s32 Field_ProcessStep_059(void *obj_a, s32 val_b) {
    MichFieldDoorCtrl *ctrl = obj_a;
    void *router_raw = g_StageEntityState;
    MichAudioRouter *router = router_raw;
    const f32 pi_val = 3.1415927f;
    const f32 two_pi = 6.2831855f;

    switch (ctrl->door_state_53e4) {
    case DOOR_CUT_STATE_INIT: {
        f32 pos_buf[4];
        f32 rot_buf[4];
        MichFieldDoorWork *work = field_dc_get_work(ctrl);
        MichFieldActorSlots *slots = field_dc_get_slots(work);
        MichDoorFlagState *flags = field_dc_unpack_obj(work->door_flags_ptr);
        void *player = field_dc_unpack_obj(slots->actor_ptrs[0]);
        void *vtable_raw = g_VtableBuffer_001;

        Audio_GetOrSetField_043(player, pos_buf);
        Audio_GetOrSetField_045(player, rot_buf);
        rot_buf[1] += pi_val;
        while (rot_buf[1] > pi_val) {
            rot_buf[1] -= two_pi;
        }
        if (rot_buf[1] < -pi_val) {
            rot_buf[1] += two_pi;
        }

        g_FieldBuffer_009[0] = 165.0f;
        field_dc_reset_door_flags(flags);
        Field_UpdateHelper_014(slots->actor_ptrs[0]);
        Actor_UpdateHelper_022(vtable_raw);

        if (Field_GetOrSetField_070(&ctrl->actor_mgr_5490) != 0 ||
            work->stage_id != 4 ||
            work->room_id != 1) {
            Anim_UpdateHelper_010(
                work->anim_0x1180,
                g_FieldBuffer_008[0],
                g_FieldBuffer_009[0],
                g_FieldBuffer_010[0]
            );
            Anim_UpdateHelper_016(work->anim_0x1f10, 0x2E);
            Anim_GetOrSetField_010(
                field_dc_pack_obj(work->anim_0x1180),
                field_dc_pack_obj(&ctrl->anim_slots_5390[val_b]),
                0,
                0x3C
            );
            Anim_ProcessStep_035(work->anim_0x1f10, 0);
        }

        /* game_protos.h declares 1 arg; original call passes (player, 0x64). */
        Audio_ProcessStep_054(player);
        ctrl->frame_timer_53f0 = 0;
        Audio_ProcessStep_066(work->door_flags_ptr, 0x3B9);
        field_dc_trigger_rect_sound(0x4E, 0x15);
        AudioRouter_SetActiveChannel(router, 3);
        ctrl->door_state_53e4 = DOOR_CUT_STATE_WAIT;
        break;
    }
    case DOOR_CUT_STATE_WAIT: {
        MichFieldDoorWork *work = field_dc_get_work(ctrl);
        MichFieldActorSlots *slots = field_dc_get_slots(work);
        void *player = field_dc_unpack_obj(slots->actor_ptrs[0]);
        s32 timer = ctrl->frame_timer_53f0;

        if (timer == 30 || timer == 60) {
            s32 stage_id = work->stage_id;
            s32 room_id = work->room_id;

            if (stage_id == 4 && room_id == 1) {
                field_dc_trigger_rect_sound(0x08, 0x7E);
            } else if (stage_id == 5 && room_id == 1) {
                field_dc_trigger_rect_sound(0x42, 0x7E);
            } else if (stage_id == 1 && room_id == 2) {
                field_dc_trigger_rect_sound(0x38, 0x7E);
            }
        }

        ctrl->frame_timer_53f0++;
        Anim_ProcessStep_031(
            work->anim_0x1180,
            g_FieldBuffer_008,
            g_FieldBuffer_009,
            g_FieldBuffer_010
        );
        Anim_UpdateHelper_013(
            work->anim_0x1180,
            g_RenderBuffer_009,
            &g_RenderState_001,
            &g_FieldState_003
        );
        field_dc_sync_pose_globals();
        /* game_protos.h declares 1 arg; original call passes (player, 0x64). */
        Audio_ProcessStep_054(player);

        if (work->stage_id == 4 && work->room_id == 1) {
            field_dc_finish_if_ready(ctrl, 0x12D);
        } else {
            field_dc_finish_if_ready(ctrl, 0x52);
        }
        break;
    }
    case DOOR_CUT_STATE_DONE: {
        MichFieldDoorWork *work = field_dc_get_work(ctrl);
        MichFieldActorSlots *slots = field_dc_get_slots(work);
        void *player = field_dc_unpack_obj(slots->actor_ptrs[0]);

        /* game_protos.h declares 1 arg; original call passes (player, 0x64). */
        Audio_ProcessStep_054(player);
        AudioRouter_SetActiveChannel(router, 1);
        ctrl->active_flag_53fc = 1;
        break;
    }
    default:
        break;
    }

    return 0;
}

s32 Field_GetOrSetField_070(void *obj_a) {
    MichDoorActorMgrTail *mgr = obj_a;

    return mgr->state_7a80;
}

s32 Field_ProcessStep_060(s32 val_a, s32 val_b, s32 val_c) {
    MichFieldDoorCtrl *ctrl = field_dc_unpack_obj(val_a);
    MichFieldDoorWork *work = field_dc_get_work(ctrl);
    MichFieldActorSlots *slots = field_dc_get_slots(work);
    void *cam = &ctrl->cam_sub_170;

    if (Render_GetOrSetField_016(cam) == 0) {
        Render_GetOrSetField_015(cam, work->stage_id, work->room_id);
        Render_GetOrSetField_014(cam, slots->actor_ptrs[0]);
        Render_GetOrSetField_013(cam, slots->actor_ptrs[1]);
        Field_GetOrSetField_075(cam, slots->actor_ptrs[0]);
        Field_GetOrSetField_074(cam, field_dc_pack_obj(work->anim_0x1180));
        Field_GetOrSetField_073(cam, slots->actor_ptrs[2]);
        Field_GetOrSetField_072(cam, slots->actor_ptrs[1]);
        Field_GetOrSetField_071(cam, ctrl->work_ptr);
        Camera_ProcessStep_035(cam, val_b, val_c);
    }

    if (g_ActorBuffer_001 == 0) {
        Camera_ProcessStep_036(cam);
    }

    field_dc_sync_pose_globals();

    Render_UpdateHelper_035(field_dc_unpack_obj(slots->actor_ptrs[1]));
    if (Actor_GetOrSetField_035(field_dc_unpack_obj(slots->actor_ptrs[3])) != -1) {
        Render_UpdateHelper_035(field_dc_unpack_obj(slots->actor_ptrs[3]));
    }
    if (Actor_GetOrSetField_035(field_dc_unpack_obj(slots->actor_ptrs[4])) != -1) {
        Render_UpdateHelper_035(field_dc_unpack_obj(slots->actor_ptrs[4]));
    }

    if (Render_GetOrSetField_016(cam) == 8) {
        void *player = field_dc_unpack_obj(slots->actor_ptrs[0]);
        f32 pos_src[4];
        f32 rot_src[4];
        f32 pos_dst[4];
        f32 rot_dst[4];

        Render_UpdateHelper_028(field_dc_pack_obj(pos_src), slots->actor_ptrs[0]);
        Actor_GetOrSetField_022(pos_dst, pos_src);
        Render_UpdateHelper_030(field_dc_pack_obj(rot_src), slots->actor_ptrs[0]);
        Actor_GetOrSetField_022(rot_dst, rot_src);
        Audio_UpdateHelper_035(player, pos_dst);
        Audio_UpdateHelper_037(player, rot_dst);
        Actor_ProcessStep_079(slots->actor_ptrs[0], 2);
        Render_GetOrSetField_037(field_dc_unpack_obj(slots->actor_ptrs[2]), 0);
        Anim_ProcessStep_031(work->anim_0x1180, &pos_dst[0], &pos_dst[1], &pos_dst[2]);
        Anim_UpdateHelper_013(work->anim_0x1180, &rot_dst[0], &rot_dst[1], &rot_dst[2]);
        Actor_GetOrSetField_022(g_FieldBuffer_008, pos_dst);
        Actor_GetOrSetField_022(g_RenderBuffer_009, rot_dst);
        Actor_GetOrSetField_022(&g_FieldBuffer_008[8], pos_dst);
        Actor_GetOrSetField_022(&g_FieldBuffer_008[12], rot_dst);
        Camera_GetOrSetField_010(cam);
        ctrl->mode_53dc = 0;
    }

    return 0;
}

void Field_GetOrSetField_071(void *obj_a, s32 val_b) {
    MichFieldDoorCamParam *cam = obj_a;

    cam->work_ptr_24 = val_b;
}

void Field_GetOrSetField_072(void *obj_a, s32 val_b) {
    MichFieldDoorCamParam *cam = obj_a;

    cam->actor_slot1_18 = val_b;
}

void Field_GetOrSetField_073(void *obj_a, s32 val_b) {
    MichFieldDoorCamParam *cam = obj_a;

    cam->actor_slot2_08 = val_b;
}

void Field_GetOrSetField_074(void *obj_a, s32 val_b) {
    MichFieldDoorCamParam *cam = obj_a;

    cam->anim_state_1c = val_b;
}

void Field_GetOrSetField_075(void *obj_a, s32 val_b) {
    MichFieldDoorCamParam *cam = obj_a;

    cam->actor_slot0_14 = val_b;
}
