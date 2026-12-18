/* GS scene buffer, HUD counter, and status flag accessor helpers. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "render/gs_setup_d.h"
#include "sdk/ee_sdk.h"
#include "game_protos.h"

static void *gs_setup_d_unpack_ptr(s32 addr_val) {
    uintptr_t raw = (uintptr_t)(u32)addr_val;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

s32 Render_GetOrSetField_080(void *obj_a) {
    MichGsHudTarget *target = obj_a;

    return (s32)target->visible_flag_32ea;
}

f32 Render_GetOrSetField_081(s32 val_a, s32 val_b) {
    MichGsSceneBuffer *scene = gs_setup_d_unpack_ptr(val_a);
    f32 value = (f32)val_b;

    scene->float_a838 = value;
    return value;
}

s32 Render_GetOrSetField_082(s32 val_a, s32 val_b) {
    MichGsSceneBuffer *scene = gs_setup_d_unpack_ptr(val_a);

    scene->float_a834 = (f32)val_b;
    return 0;
}

s32 Render_GetOrSetField_083(void *obj_a, s32 val_b) {
    MichGsHudTarget *target = obj_a;

    target->talk_mode_3154 = val_b;
    return 0;
}

s32 Render_GetOrSetField_084(void *obj_a, s32 val_b) {
    MichGsHudTarget *target = obj_a;

    target->cond_flag_7d0 = (u8)val_b;
    return 0;
}

s32 Render_UpdateHelper_083(void *obj_a, s32 val_b) {
    MichGsCounterObj *counter = obj_a;

    if (counter->enabled != 0U) {
        counter->count_a += val_b;
    }
    return 0;
}

s32 Render_GetOrSetField_085(void *obj_a) {
    MichGsHudTarget *target = obj_a;

    return target->menu_state_3110;
}

s32 Render_UpdateHelper_084(void *obj_a, s32 val_b) {
    MichGsCounterObj *counter = obj_a;

    if (counter->enabled != 0U) {
        counter->count_b += val_b;
    }
    return 0;
}

s32 Render_GetOrSetField_086(s32 val_a, s32 val_b) {
    MichGsSceneBuffer *scene = gs_setup_d_unpack_ptr(val_a);

    scene->render_lock_a8d4 = val_b;
    return 0;
}

s32 Render_GetOrSetField_087(void *obj_a) {
    MichGsCounterObj *counter = obj_a;

    return (s32)counter->enabled;
}

void Render_UpdateHelper_085(void *obj_a, s32 val_b) {
    MichGsCounterObj *counter = obj_a;

    if (counter->enabled != 0U) {
        counter->count_c += val_b;
    }
}

s32 Render_UpdateHelper_086(s32 val_a, s32 val_b) {
    MichGsSceneBuffer *scene = gs_setup_d_unpack_ptr(val_a);

    scene->state_a83c = val_b;
    if (val_b == 0) {
        scene->sub_state_a840 = 0;
    }
    return 0;
}

s32 Render_GetOrSetField_088(void *obj_a) {
    MichGsFlagObj *flag_obj = obj_a;

    return (s32)((flag_obj->flags_bc >> GS_SETUP_D_FLAG_BIT5_SHIFT) & 1U);
}

f32 Render_UpdateHelper_087(void *obj_a, s32 val_b) {
    MichGsHudTarget *target = obj_a;
    f32 ratio = 1.0f - ((f32)val_b / 100.0f);

    target->state_30b8 = 3;
    target->alpha_3094 = ratio;
    return ratio;
}
