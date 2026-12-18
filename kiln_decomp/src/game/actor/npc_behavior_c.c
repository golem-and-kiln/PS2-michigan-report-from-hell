/* Weather/rain/snow particle volumes, streak layers, and UV sprite packet helpers. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "sdk/ee_sdk.h"
#include "game_protos.h"
#include "actor/npc_behavior_c.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

static u8 *npcc_offset(void *base, s32 off) {
    u8 *p = base;
    return p + off;
}

static void *npcc_unpack_ptr(s32 raw) {
    u32 addr = (u32)raw;
    u64 addr64 = (u64)addr;
    void *ptr = NULL;

    if (sizeof(ptr) == 4) {
        memcpy(&ptr, &addr, sizeof(addr));
    } else {
        memcpy(&ptr, &addr64, sizeof(addr64));
    }
    return ptr;
}

static s32 npcc_pack_ptr(void *ptr) {
    u32 addr = 0;

    if (sizeof(ptr) == 4) {
        memcpy(&addr, &ptr, sizeof(addr));
    } else {
        u64 addr64 = 0;
        memcpy(&addr64, &ptr, sizeof(addr64));
        addr = (u32)addr64;
    }
    return (s32)addr;
}

s32 Actor_Vu0Transform_002(s32 val_a, s32 val_b) {
    MichNpcWeatherSystem *self = npcc_unpack_ptr(val_a);
    MichMat44 mat_a;
    MichMat44 mat_b;
    MichVec4 center_local;
    MichNpcWeatherParticle *particles;
    f32 half_ext;
    f32 cur_half;
    s32 i;
    s32 count;

    Actor_ProcessStep_084(val_a);
    if (self->is_snow_mode_f88 != 0) {
        Camera_ProcessStep_027(npcc_pack_ptr(self->frustum_3d0), NPC_C_FOV_RAD, 0.7f, 64.0f, 400.0f, 100.0f);
    } else {
        Camera_ProcessStep_027(npcc_pack_ptr(self->frustum_3d0), NPC_C_FOV_RAD, 0.7f, 100.0f, 400.0f, 100.0f);
    }

    half_ext = Actor_GetOrSetField_070(self->frustum_3d0) / 2.0f;
    self->half_extent = half_ext;
    cur_half = Actor_GetOrSetField_069(self->frustum_3d0) / 2.0f;
    if (self->half_extent < cur_half) {
        self->half_extent = cur_half;
    }
    cur_half = Actor_GetOrSetField_068(self->frustum_3d0) / 2.0f;
    if (self->half_extent < cur_half) {
        self->half_extent = cur_half;
    }

    sceVu0UnitMatrix(&mat_a);
    sceVu0RotMatrixZ(&mat_b, &mat_a, self->rot_z);
    sceVu0RotMatrixX(&mat_a, &mat_b, self->rot_x);
    sceVu0RotMatrixY(&self->rot_mat, &mat_a, self->rot_y);
    sceVu0TransMatrix(&mat_a, &self->rot_mat, self->cam_pos);

    Camera_GetOrSetField_005(&center_local, 0.0f, 0.0f, -(Actor_GetOrSetField_070(self->frustum_3d0) / 2.0f));
    Camera_Vu0Transform_005(npcc_pack_ptr(self->box_center), npcc_pack_ptr(&center_local), npcc_pack_ptr(&mat_a));

    Actor_GetOrSetField_067(self->rng_state);
    Camera_ProcessStep_031(self->rng_state, 10);

    self->particle_count = val_b;
    self->particles_ptr = (u32)Boot_ProcessStep_007(self->particle_count * (s32)sizeof(MichNpcWeatherParticle));
    particles = npcc_unpack_ptr((s32)self->particles_ptr);
    count = self->particle_count;

    for (i = 0; i < count; i++) {
        u32 span_xz = (u32)(s32)(2.0f * self->half_extent);
        u32 span_y = (u32)(s32)self->half_extent;
        u32 rx = (u32)Camera_ProcessStep_032(self->rng_state) % span_xz;
        u32 ry = (u32)Camera_ProcessStep_032(self->rng_state) % span_y;
        u32 rz = (u32)Camera_ProcessStep_032(self->rng_state) % span_xz;

        particles[i].pos.x = self->box_center[0] + ((f32)rx - self->half_extent);
        particles[i].pos.y = 100.0f + (self->box_center[1] + (f32)ry);
        particles[i].pos.z = self->box_center[2] + ((f32)rz - self->half_extent);
        particles[i].pos.w = 1.0f;
        particles[i].vel.x = 0.2f;
        particles[i].vel.y = 0.0f;
        particles[i].vel.z = 0.0f;
        particles[i].vel.w = 1.0f;
        particles[i].corner_idx = (s8)(i & 3);
    }

    self->wind_angle = 0.0f;
    self->wind_timer = (s32)(((u32)Camera_ProcessStep_032(self->rng_state) % 60U) * 5U);
    self->wind_speed = (f32)((u32)Camera_ProcessStep_032(self->rng_state) % 5U);
    self->wind_dir = 0;
    self->particle_alpha = 0;

    Audio_GetOrSetField_024(npcc_offset(self, 0x300));
    Audio_ProcessStep_020(val_a + 0x300, self->particle_count, 0);
    Audio_ProcessStep_021(npcc_offset(self, 0x300), self->particle_count);
    self->draw_count = 0;
    /* TODO: game_protos.h declares 7 args for Audio_ProcessStep_011; binary passes 1 ptr in $a0. */
    Audio_ProcessStep_011(npcc_offset(self, 0x290), 0, 0, 0, 0, 0, 0);
    Audio_UpdateHelper_011(val_a);
    Audio_ProcessStep_013(self, 0);
    Audio_UpdateHelper_012(val_a + 0xC0);
    Audio_ProcessStep_014(npcc_offset(self, 0xC0), 0);
    Audio_UpdateHelper_012(val_a + 0x120);
    Audio_ProcessStep_014(npcc_offset(self, 0x120), 1);
    Audio_UpdateHelper_013(val_a + 0x180);
    Audio_UpdateHelper_013(val_a + 0x1E0);
    if (self->is_snow_mode_f88 != 0) {
        Audio_ProcessStep_015(npcc_offset(self, 0x180), 1);
        Audio_ProcessStep_015(npcc_offset(self, 0x1E0), 1);
    } else {
        Audio_ProcessStep_015(npcc_offset(self, 0x180), 0);
        Audio_ProcessStep_015(npcc_offset(self, 0x1E0), 1);
    }
    return 0;
}

f32 Actor_GetOrSetField_068(void *obj_a) {
    MichNpcFrustumView *view = obj_a;

    return 2.0f * view->half_w_c4;
}

f32 Actor_GetOrSetField_069(void *obj_a) {
    MichNpcFrustumView *view = obj_a;

    return 2.0f * view->half_h_e0;
}

f32 Actor_GetOrSetField_070(void *obj_a) {
    MichNpcFrustumView *view = obj_a;

    return -view->neg_depth_c8;
}

s32 Actor_Vu0Transform_003(void *obj_a) {
    MichNpcWeatherSystem *self = obj_a;
    MichMat44 mat_a;
    MichMat44 mat_b;
    MichVec4 center_local;
    MichNpcWeatherParticle *particles;
    s32 i;
    s32 prev_timer;

    if (self->state_f84 != NPC_C_STATE_ACTIVE) {
        return 0;
    }

    self->rot_y += NPC_C_PI;
    if (self->rot_y > NPC_C_PI) {
        self->rot_y -= NPC_C_TWO_PI;
    } else if (self->rot_y < -NPC_C_PI) {
        self->rot_y += NPC_C_TWO_PI;
    }

    Core_GetOrSetField_037();
    sceVu0UnitMatrix(&mat_a);
    sceVu0RotMatrixZ(&mat_b, &mat_a, -self->rot_z);
    sceVu0RotMatrixX(&mat_a, &mat_b, self->rot_x);
    sceVu0RotMatrixY(&self->rot_mat, &mat_a, self->rot_y);
    sceVu0TransMatrix(&mat_a, &self->rot_mat, self->cam_pos);

    /* TODO: game_protos.h omits matrix ptr arg $a1 for Camera_Vu0Transform_001. */
    Camera_Vu0Transform_001(npcc_pack_ptr(self->frustum_3d0));
    Camera_GetOrSetField_005(&center_local, 0.0f, 0.0f, -(Actor_GetOrSetField_070(self->frustum_3d0) / 2.0f));
    Camera_Vu0Transform_005(npcc_pack_ptr(self->box_center), npcc_pack_ptr(&center_local), npcc_pack_ptr(&mat_a));

    prev_timer = self->wind_timer;
    self->wind_timer = prev_timer - 1;
    if (prev_timer <= 0) {
        if (self->wind_dir == 0) {
            self->wind_angle += NPC_C_WIND_STEP;
            if (self->wind_angle >= NPC_C_WIND_LIMIT) {
                self->wind_timer = (s32)(((u32)Camera_ProcessStep_032(self->rng_state) % 60U) * 10U) + 60;
                self->wind_dir = 1;
                self->wind_speed = (f32)((u32)Camera_ProcessStep_032(self->rng_state) % 10U) * 0.01f;
            }
        } else {
            self->wind_angle -= NPC_C_WIND_STEP;
            if (self->wind_angle <= -NPC_C_WIND_LIMIT) {
                self->wind_timer = (s32)(((u32)Camera_ProcessStep_032(self->rng_state) % 60U) * 10U) + 60;
                self->wind_dir = 0;
                self->wind_speed = (f32)((u32)Camera_ProcessStep_032(self->rng_state) % 10U) * 0.01f;
            }
        }
    }

    particles = npcc_unpack_ptr((s32)self->particles_ptr);
    for (i = 0; i < self->particle_count; i++) {
        MichNpcWeatherParticle *pt = &particles[i];
        f32 half_ext;

        sceVu0AddVector(&pt->pos, &pt->pos, &pt->vel);
        pt->pos.x += self->wind_speed * cosf(self->wind_angle);
        pt->pos.z += self->wind_speed * sinf(self->wind_angle);

        half_ext = self->half_extent;
        if (pt->pos.x < self->box_center[0] - half_ext) {
            pt->pos.x += 2.0f * half_ext;
        } else if (pt->pos.x > self->box_center[0] + half_ext) {
            pt->pos.x -= 2.0f * half_ext;
        }

        half_ext = self->half_extent;
        if (pt->pos.y < self->box_center[1] - half_ext) {
            pt->pos.y += 2.0f * half_ext;
        } else if (pt->pos.y > self->box_center[1] + half_ext) {
            pt->pos.y -= 2.0f * half_ext;
        }

        half_ext = self->half_extent;
        if (pt->pos.z < self->box_center[2] - half_ext) {
            pt->pos.z += 2.0f * half_ext;
        } else if (pt->pos.z > self->box_center[2] + half_ext) {
            pt->pos.z -= 2.0f * half_ext;
        }
    }

    Core_GetOrSetField_038();
    return 0;
}

s32 Actor_ProcessStep_086(void *obj_a) {
    MichNpcWeatherSystem *self = obj_a;
    MichNpcWeatherParticle *particles;
    s32 i;
    s32 frustum_addr;
    u8 *disp_base;

    if (self->state_f84 != NPC_C_STATE_ACTIVE) {
        return 0;
    }

    Core_GetOrSetField_037();
    MichMat44_SetIdentity(npcc_unpack_ptr(g_RenderMatrixDepth));
    /* TODO: game_protos.h declares 0-arg Core_Vu0Transform_006; binary passes &self->proj_mat. */
    Core_Vu0Transform_006();

    particles = npcc_unpack_ptr((s32)self->particles_ptr);
    frustum_addr = npcc_pack_ptr(self->frustum_3d0);
    for (i = 0; i < self->particle_count; i++) {
        if (Camera_ProcessStep_029(frustum_addr, npcc_pack_ptr(&particles[i])) != 0) {
            Actor_ProcessStep_087(self, npcc_pack_ptr(&particles[i]));
        }
    }

    disp_base = npcc_offset(g_DisplayBufferState, (g_RenderViewContext << 12)) + 0x50;
    Actor_ProcessStep_088(npcc_pack_ptr(self), npcc_pack_ptr(disp_base));
    Core_GetOrSetField_038();
    return 0;
}

s32 Actor_ProcessStep_087(void *obj_a, s32 val_b) {
    MichNpcWeatherSystem *self = obj_a;
    MichNpcBillboardEntry *slots = npcc_unpack_ptr((s32)self->draw_buf_ptrs[g_RenderViewContext]);
    MichNpcBillboardEntry *entry = &slots[self->draw_count];

    entry->rgba_r = 0x32U;
    entry->rgba_g = 0x32U;
    entry->rgba_b = 0x32U;
    entry->rgba_a = (u32)(Actor_ProcessStep_089(npcc_pack_ptr(self), val_b) & 0xFF);
    Actor_Vu0Transform_004(npcc_pack_ptr(self), npcc_pack_ptr(entry), npcc_unpack_ptr(val_b));
    self->draw_count++;
    return self->draw_count;
}

void Actor_ProcessStep_088(s32 val_a, s32 val_b) {
    MichNpcWeatherSystem *self = npcc_unpack_ptr(val_a);

    Audio_GetOrSetField_016(val_a + 0x120, val_b);
    Audio_GetOrSetField_018(val_a + 0x1E0, val_b);
    Audio_UpdateHelper_018(npcc_offset(self, 0x300), self->draw_count);
    Audio_GetOrSetField_025(val_a + 0x300, val_b);
    self->draw_count = 0;
    Audio_GetOrSetField_014(val_a, val_b);
    Audio_GetOrSetField_012(val_a + 0x290, val_b);
    Audio_GetOrSetField_016(val_a + 0xC0, val_b);
    Audio_GetOrSetField_018(val_a + 0x180, val_b);
}

s32 Actor_ProcessStep_089(s32 val_a, s32 val_b) {
    MichNpcWeatherSystem *self = npcc_unpack_ptr(val_a);
    MichNpcFrustumView *frustum = npcc_unpack_ptr(val_a + 0x3D0);
    void *pt = npcc_unpack_ptr(val_b);
    f32 dist;

    /* TODO: game_protos.h declares void Camera_GetOrSetField_003/004(s32); binary returns distance via Camera_UpdateHelper_009 on world_planes[1] / world_planes[0]. */
    Camera_GetOrSetField_004(val_a + 0x3D0);
    dist = Camera_UpdateHelper_009(&frustum->world_planes[1], pt);
    if (dist < 128.0f) {
        return (s32)((u64)(((f64)self->particle_alpha * (2.0 * (f64)dist)) / 255.0) & 0xFFULL);
    }

    Camera_GetOrSetField_003(val_a + 0x3D0);
    dist = Camera_UpdateHelper_009(&frustum->world_planes[0], pt);
    if (dist < 128.0f) {
        return (s32)((u32)(((f32)self->particle_alpha * (2.0f * dist)) / 255.0f) & 0xFFU);
    }

    return (s32)((u32)self->particle_alpha & 0xFFU);
}

s32 Actor_Vu0Transform_004(s32 val_a, s32 val_b, void *obj_c) {
    MichNpcWeatherSystem *self = npcc_unpack_ptr(val_a);
    MichNpcBillboardEntry *entry = npcc_unpack_ptr(val_b);
    MichNpcWeatherParticle *pt = obj_c;
    MichVec4 local_off;
    MichVec4 world_pt;
    MichVec4 clip_pt;
    f32 u0;
    f32 v0;
    f32 u1;
    f32 v1;
    f32 inv_w;
    f32 scale_xy;

    Actor_ProcessStep_090(val_a, (s32)pt->corner_idx, &u0, &v0, &u1, &v1);

    Camera_GetOrSetField_005(&local_off, -100.0f, 100.0f, 0.0f);
    Camera_Vu0Transform_005(npcc_pack_ptr(&world_pt), npcc_pack_ptr(&local_off), npcc_pack_ptr(&self->rot_mat));
    world_pt.x += pt->pos.x;
    world_pt.y += pt->pos.y;
    world_pt.z += pt->pos.z;
    world_pt.w = 1.0f;
    sceVu0ApplyMatrix(&clip_pt, &self->proj_mat, &world_pt);

    inv_w = 1.0f / clip_pt.w;
    entry->stq0_q = inv_w;
    entry->stq0_s = u0 * inv_w;
    entry->stq0_t = v0 * inv_w;
    scale_xy = 16.0f * inv_w;
    entry->xyz0_x = (u16)(u32)(clip_pt.x * scale_xy);
    entry->xyz0_y = (u16)(u32)(clip_pt.y * scale_xy);
    entry->xyz0_z = (u32)(clip_pt.z * inv_w);

    Camera_GetOrSetField_005(&local_off, 100.0f, -100.0f, 0.0f);
    Camera_Vu0Transform_005(npcc_pack_ptr(&world_pt), npcc_pack_ptr(&local_off), npcc_pack_ptr(&self->rot_mat));
    world_pt.x += pt->pos.x;
    world_pt.y += pt->pos.y;
    world_pt.z += pt->pos.z;
    world_pt.w = 1.0f;
    sceVu0ApplyMatrix(&clip_pt, &self->proj_mat, &world_pt);

    inv_w = 1.0f / clip_pt.w;
    entry->stq1_q = inv_w;
    entry->stq1_s = u1 * inv_w;
    entry->stq1_t = v1 * inv_w;
    scale_xy = 16.0f * inv_w;
    entry->xyz1_x = (u16)(u32)(clip_pt.x * scale_xy);
    entry->xyz1_y = (u16)(u32)(clip_pt.y * scale_xy);
    entry->xyz1_z = (u32)(clip_pt.z * inv_w);
    return 0;
}

void Actor_ProcessStep_090(s32 val_a, s32 val_b, void *obj_c, void *obj_d, void *obj_e, void *obj_f) {
    f32 *u0 = obj_c;
    f32 *v0 = obj_d;
    f32 *u1 = obj_e;
    f32 *v1 = obj_f;
    s8 corner = (s8)val_b;

    (void)val_a;
    switch (corner) {
    case 0:
        *u0 = 0.0f;
        *v0 = 0.0f;
        *u1 = 1.0f;
        *v1 = 1.0f;
        break;
    case 1:
        *u0 = 1.0f;
        *v0 = 0.0f;
        *u1 = 0.0f;
        *v1 = 1.0f;
        break;
    case 2:
        *u0 = 1.0f;
        *v0 = 1.0f;
        *u1 = 0.0f;
        *v1 = 0.0f;
        break;
    case 3:
    default:
        *u0 = 0.0f;
        *v0 = 1.0f;
        *u1 = 1.0f;
        *v1 = 0.0f;
        break;
    }
}

s32 Actor_GetOrSetField_071(void *obj_a, s32 val_b) {
    MichNpcWeatherSystem *self = obj_a;

    self->particle_alpha = val_b;
    return val_b;
}

void Actor_GetOrSetField_072(void *obj_a) {
    MichNpcLayerSlot *slot = obj_a;

    slot->draw_state_18 = 2;
    slot->life_timer_10 = 0;
}

s32 Actor_UpdateHelper_030(s32 val_a) {
    MichNpcEffectLayer *layer = npcc_unpack_ptr(val_a);

    Camera_GetOrSetField_005(layer->offset_vec, 0.0f, 0.0f, 0.0f);
    layer->height_20 = 256.0f;
    layer->height_24 = 512.0f;
    layer->rand_kind = rand() % 7;
    layer->slots_ptr = 0;
    layer->slot_count = 0;
    return 0;
}

s32 Actor_UpdateHelper_031(void *obj_a) {
    MichNpcEffectLayer *layer = obj_a;

    if (layer->slots_ptr != 0U) {
        Boot_ProcessStep_009((s32)layer->slots_ptr);
        layer->slots_ptr = 0;
    }
    layer->slot_count = 0;
    return 0;
}

s32 Actor_ProcessStep_091(s32 val_a, s32 val_b) {
    MichNpcEffectLayer *layer = npcc_unpack_ptr(val_a);
    MichNpcLayerSlot *slots;
    s32 i;

    Actor_UpdateHelper_031(layer);
    layer->slot_count = val_b;
    layer->slots_ptr = (u32)Boot_ProcessStep_007(layer->slot_count << 5);
    slots = npcc_unpack_ptr((s32)layer->slots_ptr);

    for (i = 0; i < layer->slot_count; i++) {
        Actor_GetOrSetField_072(&slots[i]);
        slots[i].corner_19 = (s8)(i % 4);
    }
    return 0;
}

s32 Actor_ProcessStep_092(void *obj_a) {
    MichNpcEffectController *self = obj_a;
    s32 i;

    self->archive_buf_ptr = 0;
    for (i = 0; i < 4; i++) {
        Actor_UpdateHelper_030(npcc_pack_ptr(&self->layers[i]));
    }

    Audio_GetOrSetField_024(npcc_offset(self, 0x240));
    /* TODO: game_protos.h declares 0-arg Audio_GetOrSetField_011/013/015/017; binary passes section ptrs. */
    Audio_GetOrSetField_013();
    Audio_GetOrSetField_015();
    Audio_GetOrSetField_017();
    Audio_GetOrSetField_007(npcc_offset(self, 0x180));
    Audio_GetOrSetField_011();
    Actor_ProcessStep_093(npcc_pack_ptr(self));
    return 0;
}

s32 Actor_ProcessStep_093(s32 val_a) {
    MichNpcEffectController *self = npcc_unpack_ptr(val_a);
    s32 i;

    Camera_GetOrSetField_005(self->vec_2f0, 0.0f, 0.0f, 0.0f);
    Camera_GetOrSetField_005(self->vec_300, 0.0f, 0.0f, 0.0f);
    Camera_GetOrSetField_005(self->vec_4e0, 0.0f, 0.0f, 0.0f);
    Audio_GetOrSetField_010(npcc_offset(self, 0x180));
    if (self->archive_buf_ptr != 0U) {
        Boot_ProcessStep_009((s32)self->archive_buf_ptr);
        self->archive_buf_ptr = 0;
    }
    for (i = 0; i < 4; i++) {
        Actor_UpdateHelper_031(&self->layers[i]);
    }
    self->load_state = 0;
    Audio_UpdateHelper_017(npcc_offset(self, 0x240));
    self->active_count = 0;
    return 0;
}

s32 Actor_ProcessStep_094(void *obj_a, s32 val_b, s32 val_c) {
    MichNpcEffectController *self = obj_a;

    if (self->load_state == 1) {
        if (Core_UpdateHelper_016(self->load_task_id) != 0) {
            u8 *disp_base = npcc_offset(g_DisplayBufferState, (g_RenderViewContext << 12)) + 0x50;

            Audio_UpdateHelper_009(npcc_offset(self, 0x180), (s32)self->archive_buf_ptr);
            Audio_ProcessStep_012(npcc_offset(self, 0x1D0), npcc_offset(self, 0x180));
            Audio_GetOrSetField_008(npcc_pack_ptr(npcc_offset(self, 0x180)), npcc_pack_ptr(disp_base));
            self->load_state = NPC_C_STATE_ACTIVE;
        }
    } else if (self->load_state == 0) {
        Actor_ProcessStep_095(npcc_pack_ptr(self));
        self->load_task_id = Core_ProcessStep_063(npcc_unpack_ptr(val_b), val_c, &self->archive_buf_ptr, 0);
        self->load_state = 1;
    }
    return 0;
}

s32 Actor_ProcessStep_095(s32 val_a) {
    MichNpcEffectController *self = npcc_unpack_ptr(val_a);
    s32 i;
    s32 seed_off = 0;

    Actor_ProcessStep_093(val_a);
    Camera_ProcessStep_027(npcc_pack_ptr(self->frustum_310), NPC_C_FOV_RAD, 0.7f, 60.0f, 2000.0f, 128.0f);

    for (i = 0; i < 4; i++) {
        Actor_ProcessStep_091(npcc_pack_ptr(&self->layers[i]), 0x180);
        Camera_ProcessStep_031(self->layers[i].rng_state, seed_off);
        Actor_GetOrSetField_073(npcc_pack_ptr(&self->layers[i]));
        self->layers[i].height_24 = 128.0f * (f32)i;
        seed_off += 13;
    }

    Audio_GetOrSetField_024(npcc_offset(self, 0x240));
    Audio_ProcessStep_020(val_a + 0x240, 0x600, 0);
    Audio_ProcessStep_021(npcc_offset(self, 0x240), 0x600);
    self->active_count = 0;
    /* TODO: game_protos.h declares 7 args for Audio_ProcessStep_011; binary passes 1 ptr in $a0. */
    Audio_ProcessStep_011(npcc_offset(self, 0x1D0), 0, 0, 0, 0, 0, 0);
    Audio_UpdateHelper_011(val_a);
    Audio_ProcessStep_013(self, 1);
    Audio_UpdateHelper_012(val_a + 0xC0);
    Audio_ProcessStep_014(npcc_offset(self, 0xC0), 0);
    Audio_UpdateHelper_013(val_a + 0x120);
    Audio_ProcessStep_015(npcc_offset(self, 0x120), 1);
    return 0;
}

void Actor_GetOrSetField_073(s32 val_a) {
    u8 *layer_base = npcc_unpack_ptr(val_a);

    /* TODO: game_protos.h omits the 3 f32 vector arguments forwarded in $f12-$f14 by Actor_ProcessStep_095. */
    Camera_GetOrSetField_005(layer_base + 0x10, 0.0f, 0.0f, 0.0f);
}

s32 Actor_ProcessStep_096(void *obj_a) {
    MichNpcUvSprite *self = obj_a;

    self->uv_data_ptr = 0;
    self->anim_frame = 0;
    self->frame_count = 0;
    self->anim_timer = 0;
    self->load_state = 0;
    self->scale_x = NPC_C_UV_SCALE;
    self->scale_y = NPC_C_UV_SCALE;
    self->cur_scale_x = self->scale_x;
    self->cur_scale_y = self->scale_y;
    self->rgba[0] = 0x80U;
    self->rgba[1] = 0x80U;
    self->rgba[2] = 0x80U;
    self->rgba[3] = 0x80U;
    self->cur_rgba[0] = self->rgba[0];
    self->cur_rgba[1] = self->rgba[1];
    self->cur_rgba[2] = self->rgba[2];
    self->cur_rgba[3] = self->rgba[3];
    self->flip_u_88 = 0;
    self->flip_v_89 = self->flip_u_88;

    Audio_GetOrSetField_019(npcc_offset(self, 0x90));
    Audio_ProcessStep_016(npcc_pack_ptr(npcc_offset(self, 0x90)), 0x3C0, 0);
    Audio_ProcessStep_017(npcc_offset(self, 0x90), 0x1E0);
    /* TODO: game_protos.h declares 0-arg Audio_GetOrSetField_011/013/015/017; binary passes section ptrs. */
    Audio_GetOrSetField_011();
    Audio_ProcessStep_011(npcc_offset(self, 0xB0), 0, 0, 0, 0, 0, 0);
    Audio_GetOrSetField_015();
    Audio_UpdateHelper_012(npcc_pack_ptr(npcc_offset(self, 0x110)));
    Audio_ProcessStep_014(npcc_offset(self, 0x110), 0);
    Audio_GetOrSetField_017();
    Audio_UpdateHelper_013(npcc_pack_ptr(npcc_offset(self, 0x170)));
    Audio_ProcessStep_015(npcc_offset(self, 0x170), 0);
    Audio_GetOrSetField_013();
    Audio_UpdateHelper_011(npcc_pack_ptr(npcc_offset(self, 0x1D0)));
    Audio_ProcessStep_013(npcc_offset(self, 0x1D0), 0);
    Actor_ProcessStep_097(self, 0x3840, 8, 8, 0x329E);
    return 0;
}

static u64 npcc_update_tex0_fields(u64 reg, s32 tbp0, s32 tw, s32 th, s32 cbp) {
    u64 cpsm = (u64)((u32)g_AudioSystemState[0] & 0xFU);

    reg = (reg & NPC_C_TEX0_MASK_TBP0) | (u64)((u32)tbp0 & 0x3FFFU);
    reg = (reg & NPC_C_TEX0_MASK_TBW) | ((u64)0x14U << 14);
    reg = (reg & NPC_C_TEX0_MASK_PSM) | ((u64)0x14U << 20);
    reg = (reg & NPC_C_TEX0_MASK_TW) | ((u64)((u32)tw & 0xFU) << 26);
    reg = (reg & NPC_C_TEX0_MASK_TH) | ((u64)((u32)th & 0xFU) << 30);
    reg = (reg & NPC_C_TEX0_MASK_TCC) | ((u64)1U << 34);
    reg = (reg & NPC_C_TEX0_MASK_TFX) | ((u64)0U << 35);
    reg = (reg & NPC_C_TEX0_MASK_CBP) | ((u64)((u32)cbp & 0x3FFFU) << 37);
    reg = (reg & NPC_C_TEX0_MASK_CPSM) | (cpsm << 51);
    reg = (reg & NPC_C_TEX0_MASK_CSM) | ((u64)0U << 55);
    reg = (reg & NPC_C_TEX0_MASK_CSA) | ((u64)0U << 56);
    reg = (reg & NPC_C_TEX0_MASK_CLD) | ((u64)1U << 61);
    return reg;
}

void Actor_ProcessStep_097(void *obj_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e) {
    MichNpcUvSprite *self = obj_a;

    self->tex0_reg_a = npcc_update_tex0_fields(self->tex0_reg_a, val_b, val_c, val_d, val_e);
    self->tex0_reg_b = npcc_update_tex0_fields(self->tex0_reg_b, val_b, val_c, val_d, val_e);
}

void Actor_UpdateHelper_032(void *obj_a) {
    MichNpcUvSprite *self = obj_a;

    self->uv_data_ptr = 0;
    self->anim_frame = 0;
    self->frame_count = 0;
    self->anim_timer = 0;
    self->load_state = 0;
    self->rgba[0] = 0x80U;
    self->rgba[1] = 0x80U;
    self->rgba[2] = 0x80U;
    self->rgba[3] = 0x80U;
}

s32 Actor_ProcessStep_098(void *obj_a, s32 val_b, s32 val_c, s32 val_d) {
    MichNpcUvSprite *self = obj_a;
    const MichArchiveHeader *archive = npcc_unpack_ptr(val_b);
    u32 uv_off;
    u8 *uv_header;

    if (self->load_state != 0) {
        return 0;
    }

    uv_off = Archive_GetEntryOffset(archive, val_c);
    uv_header = npcc_unpack_ptr((s32)uv_off);
    if (uv_header[0] == NPC_C_UV_MAGIC_0 && uv_header[1] == NPC_C_UV_MAGIC_1) {
        u32 tex_off;
        s32 frame_cnt = 0;
        s32 timer_val = 0;

        memcpy(&frame_cnt, uv_header + 4, sizeof(frame_cnt));
        memcpy(&timer_val, uv_header + 8, sizeof(timer_val));
        self->frame_count = frame_cnt;
        self->anim_frame = timer_val;
        self->uv_data_ptr = uv_off + 0x0C;

        tex_off = Archive_GetEntryOffset(archive, val_d);
        Audio_GetOrSetField_007(npcc_offset(self, 0x10));
        Audio_UpdateHelper_009(npcc_offset(self, 0x10), (s32)tex_off);
        self->load_state = NPC_C_TEX_READY;
    } else {
        self->load_state = NPC_C_TEX_INVALID;
    }
    return 0;
}

s32 Actor_ProcessStep_099(void *obj_a, s32 val_b, s32 val_c) {
    MichNpcUvSprite *self = obj_a;
    u64 *pkt0 = npcc_unpack_ptr((s32)self->tex_pkt0_ptr);
    u64 *pkt1 = npcc_unpack_ptr((s32)self->tex_pkt1_ptr);
    u8 *disp_base;

    pkt0[4] = (pkt0[4] & NPC_C_TEX_DIM_MASK) | ((u64)((u32)val_b & 0x3FFFU) << 32);
    pkt1[2] = (pkt1[2] & NPC_C_TEX_DIM_MASK) | ((u64)((u32)val_c & 0x3FFFU) << 32);

    disp_base = npcc_offset(g_DisplayBufferState, (g_RenderViewContext << 12)) + 0x140;
    Audio_GetOrSetField_008(npcc_pack_ptr(npcc_offset(self, 0x10)), npcc_pack_ptr(disp_base));
    return 0;
}
