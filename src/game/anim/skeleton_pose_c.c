/* Scene animation worker state machine, frustum grid culling, zone gates, and alpha sort list. */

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
#include "anim/skeleton_pose_c.h"

static void *anim_pose_c_decode_ptr(s32 raw)
{
    uintptr_t addr = (uintptr_t)(u32)raw;
    void *ptr = NULL;

    memcpy(&ptr, &addr, sizeof(ptr));
    return ptr;
}

static s32 anim_pose_c_encode_ptr(void *ptr)
{
    uintptr_t addr = 0;

    memcpy(&addr, &ptr, sizeof(addr));
    return (s32)addr;
}

static void anim_pose_c_step_lists(MichAnimPoseCWorld *world)
{
    Anim_ProcessStep_039(world->list_a);
    Anim_ProcessStep_001(world->list_b);
    Anim_ProcessStep_005(world->list_c);
}

s32 Anim_ProcessStep_048(void *obj_a)
{
    MichAnimPoseCWorld *world = obj_a;
    MichAnimPoseCActor *actor = NULL;

    WaitSema(world->sema_id);

    switch (world->active) {
        case 0:
            anim_pose_c_step_lists(world);
            break;

        case 1:
            world->boot_buf = 0;
            world->req_id = Core_ProcessStep_063(
                g_BootBuffer_019, ANIM_POSEC_BOOT_RES_A, &world->boot_buf, 1);
            if (world->req_id >= 0) {
                world->active = 4;
            }
            break;

        case 2:
            actor = world->actor_head;
            while (actor != NULL) {
                Render_ProcessStep_022(actor);
                actor = actor->next;
            }
            anim_pose_c_step_lists(world);
            break;

        case 3:
            if (world->status >= 0) {
                return SignalSema(world->sema_id);
            }
            actor = world->actor_head;
            while (actor != NULL) {
                if ((Render_ProcessStep_021(actor, 0) & 0xFF) == 0) {
                    break;
                }
                actor = actor->next;
            }
            if (actor == NULL) {
                actor = world->actor_head;
                while (actor != NULL) {
                    if (Anim_GetOrSetField_013(actor) != 0) {
                        break;
                    }
                    actor = actor->next;
                }
                if (actor == NULL) {
                    world->active = 0;
                }
            }
            anim_pose_c_step_lists(world);
            break;

        case 4:
            if (Core_UpdateHelper_016(world->req_id) != 0) {
                Core_ProcessStep_079(world->boot_buf, 0, 0, 0, 0, 0, 0, 0);
                world->req_id = -1;
                world->active = 5;
            }
            break;

        case 5:
            if (world->boot_buf != 0) {
                Boot_ProcessStep_009(world->boot_buf);
                world->boot_buf = 0;
            }
            world->boot_buf = 0;
            world->req_id = Core_ProcessStep_063(
                g_BootBuffer_019, ANIM_POSEC_BOOT_RES_B, &world->boot_buf, 1);
            if (world->req_id >= 0) {
                world->active = 6;
            }
            break;

        case 6:
            if (Core_UpdateHelper_016(world->req_id) != 0) {
                Core_ProcessStep_079(world->boot_buf, 0, 0, 0, 0, 0, 0, 0);
                world->req_id = -1;
                world->active = 7;
            }
            break;

        case 7:
            if (world->boot_buf != 0) {
                Boot_ProcessStep_009(world->boot_buf);
                world->boot_buf = 0;
            }
            world->active = 2;
            break;

        default:
            anim_pose_c_step_lists(world);
            break;
    }

    return SignalSema(world->sema_id);
}

s32 Anim_GetOrSetField_013(void *obj_a)
{
    MichAnimPoseCActor *actor = obj_a;

    return actor->state;
}

void Anim_ProcessStep_049(void *obj_a)
{
    MichAnimPoseCWorld *world = obj_a;
    MichAnimPoseCActor *actor = NULL;

    if (world->active != 2) {
        return;
    }

    WaitSema(world->sema_id);

    if (world->cam_ctx_34 != NULL) {
        Camera_ProcessStep_018(world->cam_ctx_34);
    }

    actor = world->actor_head;
    while (actor != NULL) {
        Render_ProcessStep_023(actor);
        actor = actor->next;
    }

    Anim_ProcessStep_032(anim_pose_c_encode_ptr(world->cam_follow), 0, 0, 0, 0);
    SignalSema(world->sema_id);
}

void Anim_ProcessStep_050(void *obj_a)
{
    MichAnimPoseCWorld *world = obj_a;
    MichAnimPoseCActor *actor = NULL;

    if (world->active != 2) {
        return;
    }

    WaitSema(world->sema_id);

    actor = world->actor_head;
    while (actor != NULL) {
        Render_ProcessStep_029(actor);
        actor = actor->next;
    }

    SignalSema(world->sema_id);
}

s32 Anim_ProcessStep_051(void *obj_a)
{
    MichAnimPoseCWorld *world = obj_a;
    MichAnimPoseCActor *actor = NULL;
    MichAnimPoseCCallback cb;
    f32 vx = 0.0f;
    f32 vy = 0.0f;
    f32 vz = 0.0f;

    if (world->active != 2) {
        return 0;
    }

    WaitSema(world->sema_id);

    world->alpha_head = NULL;
    Anim_Vu0Transform_002(world->cam_follow);

    Anim_GetOrSetField_017(world->cam_follow, &vx, &vy, &vz);
    /* TODO: game_protos.h omits float args on Anim_GetOrSetField_016; call Camera_GetOrSetField_005 directly */
    Camera_GetOrSetField_005(&g_RenderBuffer_007[0], vx, vy, vz);

    Anim_GetOrSetField_015(world->cam_follow, &vx, &vy, &vz);
    /* TODO: game_protos.h omits float args on Anim_GetOrSetField_014; call Camera_GetOrSetField_005 directly */
    Camera_GetOrSetField_005(&g_RenderBuffer_007[4], vx, vy, vz);

    Core_Vu0Transform_001(&g_RenderBuffer_007[0]);

    actor = world->actor_head;
    while (actor != NULL) {
        Render_ProcessStep_036(actor);
        Render_Vu0Transform_003(actor);
        Anim_ProcessStep_053(anim_pose_c_encode_ptr(world), actor);
        actor = actor->next;
    }

    cb.raw = world->cb_fn_80;
    if (cb.raw != 0) {
        if (cb.fn(world->cb_ctx_7c) < 0) {
            world->cb_fn_80 = 0;
        }
    } else {
        Anim_TrigCalc_001(world, world->cb_ctx_7c, 0, 0, 0);
    }

    Anim_ProcessStep_052(anim_pose_c_encode_ptr(world), world->cb_ctx_7c);
    return SignalSema(world->sema_id);
}

void Anim_GetOrSetField_014(s32 val_a)
{
    void *base_ptr = anim_pose_c_decode_ptr(val_a);
    u32 *words = base_ptr;

    /* TODO: game_protos.h omits float scalar args on Anim_GetOrSetField_014 */
    Camera_GetOrSetField_005(&words[4], 0.0f, 0.0f, 0.0f);
}

f32 Anim_GetOrSetField_015(void *obj_a, void *obj_b, void *obj_c, void *obj_d)
{
    MichAnimPoseCCamFollow *cam = obj_a;
    f32 *out_x = obj_b;
    f32 *out_y = obj_c;
    f32 *out_z = obj_d;

    *out_x = cam->out_rot_x;
    *out_y = cam->out_rot_y;
    *out_z = cam->out_rot_z;
    return cam->out_rot_z;
}

void Anim_GetOrSetField_016(void)
{
    /* TODO: game_protos.h omits obj_a and float scalar args on Anim_GetOrSetField_016 */
    Camera_GetOrSetField_005(&g_RenderBuffer_007[0], 0.0f, 0.0f, 0.0f);
}

s32 Anim_GetOrSetField_017(void *obj_a, void *obj_b, void *obj_c, void *obj_d)
{
    MichAnimPoseCCamFollow *cam = obj_a;
    f32 *out_x = obj_b;
    f32 *out_y = obj_c;
    f32 *out_z = obj_d;

    *out_x = cam->out_pos_x;
    *out_y = cam->out_pos_y;
    *out_z = cam->out_pos_z;
    return 0;
}

s32 Anim_TrigCalc_001(void *obj_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e)
{
    MichAnimPoseCWorld *world = obj_a;
    void *grid_raw = NULL;
    MichAnimPoseCGrid *grid = NULL;
    MichAnimPoseCGridCell *cell = NULL;
    f32 cell_z = 0.0f;
    f32 cell_x = 0.0f;
    s32 cur_z = 0;
    s32 cur_x = 0;
    s32 max_r = 0;
    s32 max_r_sq = 0;
    s32 cos_v = 0;
    s32 sin_v = 0;
    u16 row = 0;
    u16 col = 0;

    (void)val_c;
    (void)val_d;
    (void)val_e;

    if ((world->flags & ANIM_POSEC_FLAG_FOV_SCALE) != 0U) {
        world->near_68 = ANIM_POSEC_GRID_RANGE_SCALE * world->far_70;
    }

    if (val_b == 0) {
        return 0;
    }

    grid_raw = anim_pose_c_decode_ptr(Camera_UpdateHelper_002(anim_pose_c_decode_ptr(val_b)));
    if (grid_raw == NULL) {
        return 0;
    }

    grid = grid_raw;
    cell = grid->cells;

    cell_z = (grid->max_z - grid->min_z) / (f32)grid->cols;
    cur_z = (s32)((g_RenderGpState_017 - grid->min_z) / cell_z);

    cell_x = (grid->max_x - grid->min_x) / (f32)grid->rows;
    max_r = (s32)(world->far_70 / cell_x);
    max_r_sq = max_r * max_r;
    cur_x = (s32)((g_RenderGpState_015 - grid->min_x) / cell_x);

    cos_v = (s32)(ANIM_POSEC_GRID_TRIG_SCALE * cosf(g_FieldGpState_008));
    sin_v = (s32)(ANIM_POSEC_GRID_TRIG_SCALE * sinf(g_FieldGpState_008));

    for (row = 0; row < grid->rows; row++) {
        for (col = 0; col < grid->cols; col++) {
            s32 dx = (s32)row - cur_x;
            s32 dz = (s32)col - cur_z;
            s32 dist_sq = (dx * dx) + (dz * dz);

            if (dx >= -1 && dx <= 1 && dz >= -1 && dz <= 1) {
                cell->flags |= 1U;
            } else {
                s32 dot = (dx * sin_v) + (dz * cos_v);
                if (dot < 0 || (dot * dot) < (ANIM_POSEC_GRID_CONE_COS_SQ25 * dist_sq) ||
                    dist_sq > max_r_sq) {
                    cell->flags &= ~1U;
                } else {
                    cell->flags |= 1U;
                }
            }
            cell++;
        }
    }

    return 0;
}

void Anim_ProcessStep_052(s32 val_a, s32 val_b)
{
    void *grid_raw = NULL;
    MichAnimPoseCGrid *grid = NULL;
    MichAnimPoseCGridCell *cell = NULL;
    u16 row = 0;
    u16 col = 0;

    (void)val_a;
    if (val_b == 0) {
        return;
    }

    grid_raw = anim_pose_c_decode_ptr(Camera_UpdateHelper_002(anim_pose_c_decode_ptr(val_b)));
    if (grid_raw == NULL) {
        return;
    }

    grid = grid_raw;
    cell = grid->cells;

    for (row = 0; row < grid->rows; row++) {
        for (col = 0; col < grid->cols; col++) {
            MichAnimPoseCSceneObj *obj = cell->obj_head;
            u32 vis_bit = cell->flags & 1U;

            while (obj != NULL) {
                obj->vis_flags = (obj->vis_flags & ~1U) | vis_bit;
                obj = obj->next;
            }
            cell++;
        }
    }
}

s32 Anim_ProcessStep_053(s32 val_a, void *obj_b)
{
    MichAnimPoseCZone *zone = obj_b;
    MichAnimPoseCZoneHdr *hdr = NULL;
    void *gate_raw = g_RenderBuffer_007;
    const MichZoneGateList *gate_list = gate_raw;
    u16 i = 0;

    if (zone->type != 1) {
        return 0;
    }

    hdr = zone->hdr;
    if (hdr->mode == 3U) {
        return 0;
    }

    if (Anim_GetOrSetField_019(zone) != 0) {
        for (i = 0; i < hdr->count; i++) {
            if (ZoneGateList_IsGateLocked(gate_list, (u32)i) != 0) {
                Anim_ProcessStep_054(val_a, hdr->entries[i]);
            }
        }
        return 0;
    }

    if (Anim_GetOrSetField_018(zone) != 0) {
        for (i = 0; i < hdr->count; i++) {
            if ((hdr->entries[i]->flags & ANIM_POSEC_ENTRY_FLAG_FORCE) != 0U) {
                u16 j = 0;

                for (j = 0; j < hdr->count; j++) {
                    Anim_ProcessStep_054(val_a, hdr->entries[j]);
                }
                break;
            }
        }
    }

    return 0;
}

s32 Anim_GetOrSetField_018(void *obj_a)
{
    MichAnimPoseCZone *zone = obj_a;

    return zone->gate_flag;
}

s32 Anim_GetOrSetField_019(void *obj_a)
{
    MichAnimPoseCZone *zone = obj_a;

    return zone->ready_flag;
}

s32 Anim_ProcessStep_054(s32 val_a, void *obj_b)
{
    MichAnimPoseCWorld *world = anim_pose_c_decode_ptr(val_a);
    MichAnimPoseCZoneEntry *entry = obj_b;
    u16 i = 0;

    if (((entry->flags >> 22) & 7U) == 3U && entry->sort_id < 0) {
        MichAnimPoseCZoneEntry *cur = world->alpha_head;

        if (cur == NULL || entry->sort_key < cur->sort_key) {
            entry->next_sorted = cur;
            world->alpha_head = entry;
        } else {
            while (cur->next_sorted != NULL) {
                MichAnimPoseCZoneEntry *next = cur->next_sorted;

                if (entry->sort_key < next->sort_key) {
                    break;
                }
                cur = next;
            }
            entry->next_sorted = cur->next_sorted;
            cur->next_sorted = entry;
        }
    }

    for (i = 0; i < entry->sub_count; i++) {
        Anim_ProcessStep_054(val_a, entry->sub_entries[i]);
    }

    return 0;
}
