/* Results/HUD badge overlay renderer and inventory grid selection object helpers. */

#include <math.h>
#include <string.h>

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
#include "menu/results_hud_c.h"

static const u8 s_hud_slot_map[16] = {
    0U, 4U, 1U, 6U, 6U, 6U, 6U, 6U, 6U, 5U, 2U, 3U, 3U, 2U, 6U, 6U
};

static const MenuHudDimPair s_hud_badge_size[4][6] = {
    { {384, 60}, {384, 60}, {384, 80}, {384, 80}, {384, 56}, {336, 56} },
    { {384, 84}, {384, 80}, {384, 84}, {384, 84}, {384, 60}, {384, 80} },
    { {384, 84}, {384, 60}, {384, 84}, {384, 84}, {384, 60}, {384, 60} },
    { {384, 84}, {384, 80}, {384, 104}, {384, 84}, {384, 60}, {384, 80} },
};

static const MenuHudDimPair s_hud_panel_size[4][24] = {
    {
        {384, 80}, {384, 64}, {384, 84}, {172, 64}, {184, 64}, {176, 60},
        {384, 84}, {384, 80}, {384, 128}, {384, 36}, {236, 48}, {240, 60},
        {136, 32}, {176, 32}, {120, 64}, {116, 64}, {180, 64}, {384, 84},
        {384, 60}, {384, 60}, {136, 40}, {116, 48}, {116, 48}, {384, 128},
    },
    {
        {384, 84}, {384, 84}, {384, 108}, {200, 64}, {224, 60}, {204, 64},
        {384, 84}, {384, 84}, {384, 128}, {384, 40}, {384, 36}, {384, 60},
        {184, 40}, {220, 48}, {196, 64}, {196, 64}, {220, 64}, {384, 108},
        {384, 84}, {384, 84}, {184, 40}, {200, 40}, {196, 48}, {384, 128},
    },
    {
        {384, 84}, {384, 60}, {384, 84}, {200, 64}, {192, 60}, {196, 64},
        {384, 84}, {384, 108}, {384, 108}, {384, 36}, {384, 40}, {292, 64},
        {136, 40}, {176, 36}, {196, 64}, {208, 56}, {180, 64}, {384, 88},
        {384, 60}, {384, 60}, {228, 32}, {212, 48}, {200, 40}, {384, 104},
    },
    {
        {384, 84}, {384, 64}, {384, 84}, {148, 64}, {224, 60}, {304, 36},
        {384, 84}, {384, 84}, {384, 108}, {384, 60}, {384, 36}, {284, 64},
        {172, 48}, {164, 48}, {160, 60}, {152, 64}, {172, 64}, {384, 84},
        {384, 128}, {384, 64}, {180, 32}, {156, 48}, {160, 36}, {384, 108},
    },
};

static void *rhud_unpack_ptr(s32 raw) {
    u64 wide = (u64)(u32)raw;
    void *ptr = NULL;
    memcpy(&ptr, &wide, sizeof(ptr));
    return ptr;
}

static s32 rhud_pack_ptr(const void *ptr) {
    u32 raw = 0U;
    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)raw;
}

static void rhud_submit_badge_packets(s32 base_addr, s32 slot, s32 ctx) {
    s32 disp_addr = rhud_pack_ptr(g_DisplayBufferState + (ctx * 0x400) + 0x3F0);
    s32 entry_addr = base_addr + (slot * 0x160);

    Core_ProcessStep_076(disp_addr, entry_addr + (ctx * 0x60), 0);
    Core_ProcessStep_076(disp_addr, entry_addr + (ctx * 0x30) + 0x100, 0);
    Core_ProcessStep_077(disp_addr, entry_addr + (ctx * 0x20) + 0xC0, 0);
}

static void rhud_finish_grid_selection(MenuInventoryObj *self) {
    Menu_GetOrSetField_026(self);
    self->flags &= ~MENU_INV_FLAG_BIT1;
    Menu_GetOrSetField_025(self);
    Menu_GetOrSetField_038(self);
    Menu_GetOrSetField_037(self);
    if (Menu_GetOrSetField_041(self) == 1) {
        Audio_UpdateHelper_052(self, 0);
    } else {
        Menu_ProcessStep_013(self, 5, 1, 1);
    }
}

s32 Menu_ProcessStep_009(void) {
    s32 ctx = g_RenderViewContext;
    s32 hud_idx = (s32)g_MenuGpState_014;
    s32 slot;
    u32 *tex_hdr;
    u32 tex_info;
    f32 tex_w;
    f32 tex_h;
    u32 lang;
    s16 badge_w;
    s16 badge_h;
    s16 panel_h;
    void *pkt_raw;
    MenuHudQuadPacket *pkt;
    s32 base_y;

    rhud_submit_badge_packets(g_MenuBuffer_007, hud_idx, ctx);

    slot = (s32)s_hud_slot_map[hud_idx];
    if (slot == 6) {
        return 0;
    }

    tex_hdr = rhud_unpack_ptr((s32)Archive_GetEntryOffset(rhud_unpack_ptr(g_MenuState_024), slot + 7));
    tex_info = tex_hdr[2];
    tex_w = (f32)(1U << ((tex_info >> 24) & 0xFU));
    tex_h = (f32)(1U << ((tex_info >> 16) & 0xFU));

    lang = (u32)g_MenuGpState_002;
    badge_w = s_hud_badge_size[lang][slot].w;
    badge_h = s_hud_badge_size[lang][slot].h;
    panel_h = s_hud_panel_size[lang][hud_idx].h;

    pkt_raw = (u8 *)rhud_unpack_ptr(g_MenuBuffer_006) + (slot * 0x160) + (ctx * 0x60);
    pkt = pkt_raw;

    pkt->s1 = 1.0f / (tex_h / (f32)badge_w);
    pkt->t1 = 1.0f / (tex_w / (f32)badge_h);

    base_y = 0x800 - ((s32)panel_h >> 2);
    pkt->x0 = (u16)(((0x800 - ((s32)badge_w >> 1)) << 4) & 0xFFFF);
    pkt->y0 = (u16)(((base_y - ((s32)badge_h >> 1)) << 4) & 0xFFFF);
    pkt->z0 = (u32)MENU_HUD_BADGE_Z_HI;
    pkt->x1 = (u16)(((0x800 + ((s32)badge_w >> 1)) << 4) & 0xFFFF);
    pkt->y1 = (u16)((base_y << 4) & 0xFFFF);
    pkt->z1 = (u32)MENU_HUD_BADGE_Z_HI;
    pkt->rgba = MENU_HUD_BADGE_RGBA;
    pkt->q = 1.0f;

    rhud_submit_badge_packets(g_MenuBuffer_006, slot, ctx);
    return 0;
}

s32 Menu_ProcessStep_010(void *obj_a) {
    MenuInventoryObj *self = obj_a;
    s32 total = (s32)self->rows * (s32)self->cols;
    u8 *dst_base = rhud_unpack_ptr(self->active_cells_addr);
    u8 *src_base = rhud_unpack_ptr(self->default_cells_addr);
    s32 i;

    for (i = 0; i < total; i++) {
        Menu_GetOrSetField_024(dst_base + (i * 4), src_base + (i * 4));
    }
    return 0;
}

s32 Menu_GetOrSetField_024(void *obj_a, void *obj_b) {
    MenuInvCell *dst = obj_a;
    const MenuInvCell *src = obj_b;

    dst->flag = src->flag;
    dst->type = src->type;
    dst->pad_03 = src->pad_03;
    return rhud_pack_ptr(dst);
}

s32 Menu_ProcessStep_011(s32 val_a, s32 val_b) {
    MenuInventoryObj *self = rhud_unpack_ptr(val_a);
    void *task_ptr = rhud_unpack_ptr(val_b);
    MenuInvStageRef *stage;
    void *vp_raw;
    const MichViewportBuffer *vp;

    self->stage_addr = Field_GetOrSetField_015(rhud_pack_ptr(g_MenuRenderWork));
    stage = rhud_unpack_ptr(self->stage_addr);
    self->stage_val_2588 = stage->viewport_2588;
    vp_raw = g_MenuRenderWork;
    vp = vp_raw;
    self->actor_addr = (s32)ViewportBuffer_GetSecondaryValue(vp);

    while (g_FieldGpState_016 == 0U) {
        Core_ProcessStep_088(task_ptr, 0, 0, 0);
    }

    Menu_GetOrSetField_029(self);
    Actor_GetOrSetField_056(rhud_unpack_ptr(self->actor_addr), 0);

    self->step_timer = 0;
    self->flags = 0U;
    self->selected_action_id = -1;
    self->anim_state = -1;
    self->prev_anim_state = -1;
    self->saved_anim_state = -1;
    self->move_speed = 4.0f;
    self->repeat_timer = 0;
    self->repeat_limit = 8;

    stage = rhud_unpack_ptr(self->stage_addr);
    self->grid_dims_packed = (u16)(((u16)stage->grid_dim_y << 8) | (u16)stage->grid_dim_x);

    Menu_GetOrSetField_027(self, 0);
    Menu_GetOrSetField_026(self);
    self->flags &= ~MENU_INV_FLAG_BIT1;
    Menu_GetOrSetField_025(self);
    Menu_ProcessStep_013(self, 0, 1, 1);
    Audio_GetOrSetField_042(rhud_unpack_ptr(self->actor_addr), 0.0f, 0.0f, 0.0f);

    self->launch_speed_b0 = 0;
    self->anim_timer_b4 = 0;
    self->sub_mode_b6 = 0;
    self->phase_state_b7 = 0;

    Audio_UpdateHelper_048(self);
    Vtable_LeafAccessor_001(g_MenuBuffer_024);
    Menu_UpdateHelper_010(self);
    return 0;
}

void Menu_UpdateHelper_010(void *obj_a) {
    MenuInventoryObj *self = obj_a;
    self->flags |= MENU_INV_FLAG_BIT31;
}

s32 Menu_GetOrSetField_025(void *obj_a) {
    MenuInventoryObj *self = obj_a;
    self->flags &= ~MENU_INV_FLAG_BIT2;
    return 0;
}

s32 Menu_GetOrSetField_026(void *obj_a) {
    MenuInventoryObj *self = obj_a;
    self->repeat_timer = 0;
    return 0;
}

s32 Menu_GetOrSetField_027(void *obj_a, s32 val_b) {
    MenuInventoryObj *self = obj_a;
    (void)val_b;
    self->flags |= MENU_INV_FLAG_BIT0;
    return 0;
}

void Menu_GetOrSetField_028(void *obj_a) {
    MenuInventoryObj *self = obj_a;
    /* TODO: game_protos.h omits val_b on Menu_GetOrSetField_028; thunks to Actor_GetOrSetField_056. */
    Actor_GetOrSetField_056(rhud_unpack_ptr(self->actor_addr), 0);
}

void Menu_GetOrSetField_029(void *obj_a) {
    MenuInventoryObj *self = obj_a;
    Actor_GetOrSetField_040(rhud_unpack_ptr(self->actor_addr), 1);
}

void Menu_UpdateHelper_011(void *obj_a) {
    MenuInventoryObj *self = obj_a;

    if (self->active_cells_addr != 0) {
        Boot_ProcessStep_009(self->active_cells_addr);
    }
    self->flags = 0U;
    Menu_GetOrSetField_030(self);
    self->grid_dims_packed = 0U;
    self->step_timer = 0;
    self->cur_col = -1;
    self->cur_row = -1;
    g_MenuGpState_001--;
}

void Menu_GetOrSetField_030(void *obj_a) {
    MenuInventoryObj *self = obj_a;
    self->flags &= ~MENU_INV_FLAG_BIT0;
}

s32 Menu_ProcessStep_012(s32 val_a, s32 val_b) {
    MenuInventoryObj *self = rhud_unpack_ptr(val_a);
    MenuInvTargetNode *target;
    f32 cur_pos[4];
    f32 yaw;

    if (Menu_GetOrSetField_032(self) == 1) {
        return 0;
    }
    if ((u8)Actor_GetOrSetField_066(self) == 1U) {
        return 0;
    }
    if ((u8)Actor_GetOrSetField_055(self) != 1U) {
        Actor_GetOrSetField_054(self, 0);
        self->saved_anim_state = self->anim_state;
        return 0;
    }

    Actor_GetOrSetField_054(self, 2);
    self->flags |= MENU_INV_FLAG_BIT5;
    self->target_node_addr = val_b;
    target = rhud_unpack_ptr(val_b);
    self->pos[0] = target->pos[0];
    self->pos[1] = target->pos[1];
    self->pos[2] = target->pos[2];

    Audio_GetOrSetField_044(rhud_unpack_ptr(self->actor_addr), cur_pos);
    yaw = atan2f(self->pos[0] - cur_pos[0], self->pos[2] - cur_pos[2]);
    Actor_UpdateHelper_021(rhud_unpack_ptr(self->actor_addr), yaw, 5.0f);
    return 1;
}

s32 Menu_GetOrSetField_031(void *obj_a) {
    MenuInventoryObj *self = obj_a;
    f32 unused_pos[4];
    /* TODO: game_protos.h omits out_vec on Menu_GetOrSetField_031; thunks to Audio_GetOrSetField_044. */
    Audio_GetOrSetField_044(rhud_unpack_ptr(self->actor_addr), unused_pos);
    return 0;
}

s32 Menu_GetOrSetField_032(void *obj_a) {
    MenuInventoryObj *self = obj_a;
    return ((self->flags & MENU_INV_FLAG_BIT6) != 0U) ? 1 : 0;
}

s32 Menu_UpdateHelper_012(void *obj_a, s32 val_b) {
    MenuInventoryObj *self = obj_a;
    const f32 *src = rhud_unpack_ptr(val_b);

    Audio_UpdateHelper_034(rhud_unpack_ptr(self->actor_addr), rhud_unpack_ptr(val_b));
    self->vec_10[0] = src[0];
    self->vec_10[1] = src[1];
    self->vec_10[2] = src[2];
    return 0;
}

s32 Menu_GetOrSetField_033(void *obj_a) {
    MenuInventoryObj *self = obj_a;
    /* TODO: game_protos.h omits (f32, f32, f32) on Menu_GetOrSetField_033; thunks to Audio_GetOrSetField_042. */
    Audio_GetOrSetField_042(rhud_unpack_ptr(self->actor_addr), 0.0f, 0.0f, 0.0f);
    return 0;
}

void Menu_GetOrSetField_034(void *obj_a) {
    MenuInventoryObj *self = obj_a;
    /* TODO: game_protos.h omits (f32, f32) on Menu_GetOrSetField_034; thunks to Actor_UpdateHelper_021. */
    Actor_UpdateHelper_021(rhud_unpack_ptr(self->actor_addr), 0.0f, 0.0f);
}

s32 Menu_ProcessStep_013(void *obj_a, s32 val_b, s32 val_c, s32 val_d) {
    MenuInventoryObj *self = obj_a;
    s16 next_state = (s16)val_b;
    s8 prev_state = self->anim_state;

    if ((s32)next_state != (s32)prev_state) {
        self->prev_anim_state = prev_state;
        self->anim_state = (s8)val_b;
        if (val_d == 0) {
            Audio_GetOrSetField_054(rhud_unpack_ptr(self->actor_addr), (s32)next_state);
        } else {
            Audio_GetOrSetField_055(rhud_unpack_ptr(self->actor_addr), (s32)next_state, 1, val_c);
        }
    }
    return 0;
}

s32 Menu_GetOrSetField_035(void) {
    return -1;
}

s32 Menu_ProcessStep_014(void *obj_a, s32 val_b) {
    MenuInventoryObj *self = obj_a;
    MenuInvCell *cells;
    s32 col;
    s32 base;
    s32 found = 0;
    f32 pos_a[4];
    f32 pos_b[4];
    s32 node;
    f32 yaw;

    if (self->active_cells_addr == 0) {
        return 0;
    }

    self->selected_action_id = -1;
    Menu_GetOrSetField_025(self);
    Menu_GetOrSetField_026(self);
    self->flags &= ~MENU_INV_FLAG_BIT1;
    Menu_GetOrSetField_038(self);
    Menu_GetOrSetField_037(self);
    Menu_GetOrSetField_036(self, val_b);

    cells = rhud_unpack_ptr(self->active_cells_addr);
    base = self->cur_row * (s32)self->cols;
    for (col = 0; col < (s32)self->cols; col++) {
        if (cells[base + col].type != -1) {
            self->cur_col = col;
            found = 1;
            break;
        }
    }
    (void)found;

    Menu_ProcessStep_026(self, 0);
    Vtable_DestroyOrDispatch_058(g_MenuBuffer_024, pos_a);
    Menu_UpdateHelper_012(self, rhud_pack_ptr(pos_a));

    if (NavGrid_GetCurrentAttribute(obj_a) != 0) {
        node = Vtable_DestroyOrDispatch_051(g_MenuBuffer_024);
    } else {
        node = Vtable_DestroyOrDispatch_052(g_MenuBuffer_024);
    }
    Vtable_DestroyOrDispatch_057(g_MenuBuffer_024, node, pos_b);

    yaw = atan2f(pos_b[0] - pos_a[0], pos_b[2] - pos_a[2]);
    Audio_GetOrSetField_042(rhud_unpack_ptr(self->actor_addr), 0.0f, yaw, 0.0f);
    Menu_ProcessStep_013(self, 0, 1, 1);
    return 0;
}

void Menu_GetOrSetField_036(void *obj_a, s32 val_b) {
    MenuInventoryObj *self = obj_a;
    self->cur_row = val_b;
}

s32 Menu_GetOrSetField_037(void *obj_a) {
    MenuInventoryObj *self = obj_a;
    self->flags &= ~MENU_INV_FLAG_BIT14;
    return 0;
}

s32 Menu_GetOrSetField_038(void *obj_a) {
    MenuInventoryObj *self = obj_a;
    self->flags &= ~MENU_INV_FLAG_BIT10;
    return 0;
}

void Menu_ProcessStep_015(void *obj_a, s32 val_b) {
    MenuInventoryObj *self = obj_a;
    MenuInvCell *cells;
    s32 base;
    s32 col;

    if (self->active_cells_addr == 0) {
        return;
    }

    cells = rhud_unpack_ptr(self->active_cells_addr);
    base = self->cur_row * (s32)self->cols;
    for (col = 0; col < (s32)self->cols; col++) {
        if ((s32)cells[base + col].type == val_b) {
            self->cur_col = col;
            break;
        }
    }
}

s32 Menu_ProcessStep_016(s32 val_a, s32 val_b) {
    MenuInventoryObj *self = rhud_unpack_ptr(val_a);
    MenuInvItemMap *item_map;
    MenuInvAttrPair *pairs;
    s16 mapped = -1;
    s32 active_row;
    s32 i;
    s32 idx;

    if ((u8)Audio_GetOrSetField_094(self) == 0U) {
        return -1;
    }
    if (self->item_map_addr == 0 || self->cell_attrs_addr == 0 || self->map_count == 0U) {
        return -1;
    }

    item_map = rhud_unpack_ptr(self->item_map_addr);
    for (i = 0; i < (s32)self->map_count; i++) {
        if (val_b == (s32)item_map[i].key) {
            mapped = item_map[i].value;
            break;
        }
    }
    if (mapped == -1) {
        return -1;
    }

    active_row = Actor_GetOrSetField_057(self);
    pairs = rhud_unpack_ptr(self->cell_attrs_addr);
    idx = 0;
    while (1) {
        s8 r = pairs[idx].row;
        s8 c = pairs[idx].col;

        if ((s32)r == active_row && (s32)c == (s32)mapped) {
            break;
        }
        if ((s32)r == (s32)(s8)mapped && (s32)c == active_row) {
            break;
        }
        if (r == -1) {
            return -1;
        }
        idx++;
    }

    Menu_GetOrSetField_039(self, val_b);
    Menu_ProcessStep_015(self, (s32)(s8)idx);
    return 0;
}

void Menu_GetOrSetField_039(void *obj_a, s32 val_b) {
    MenuInventoryObj *self = obj_a;
    (void)val_b;
    self->flags |= MENU_INV_FLAG_BIT2;
}

s32 Menu_GetOrSetField_040(void *obj_a) {
    MenuInventoryObj *self = obj_a;
    s32 limit = (s32)self->repeat_limit * 30;
    return ((s32)self->repeat_timer >= limit) ? 1 : 0;
}

s32 Menu_UpdateHelper_013(void *obj_a) {
    MenuInventoryObj *self = obj_a;
    s32 cell_type;
    s8 *attrs;

    if (self->cell_attrs_addr == 0) {
        return 0;
    }
    cell_type = Menu_UpdateHelper_014(self);
    attrs = rhud_unpack_ptr(self->cell_attrs_addr);
    return (s32)attrs[(cell_type * 2) + NavGrid_GetCurrentAttribute(obj_a)];
}

s32 Menu_UpdateHelper_014(void *obj_a) {
    MenuInventoryObj *self = obj_a;
    MenuInvCell *cells = rhud_unpack_ptr(self->active_cells_addr);

    if (cells == NULL) {
        return -1;
    }
    return (s32)cells[(self->cur_row * (s32)self->cols) + self->cur_col].type;
}

s32 Menu_ProcessStep_017(s32 val_a) {
    void *obj_ptr = rhud_unpack_ptr(val_a);
    MenuInventoryObj *self = obj_ptr;
    MenuInvActionCallback *callbacks = rhud_unpack_ptr(self->callbacks_addr);
    s32 type_id = Menu_UpdateHelper_014(self);
    s32 slot_idx = (type_id * 2) + NavGrid_GetCurrentAttribute(obj_ptr);
    MenuInvStageRef *stage;
    void *target;

    if (callbacks == NULL || callbacks[slot_idx] == NULL) {
        return 0;
    }

    self->selected_action_id = Menu_UpdateHelper_014(self);
    if (self->cell_attrs_addr != 0) {
        s32 cur_type = Menu_UpdateHelper_014(self);
        if (cur_type != -1) {
            s8 *attrs = rhud_unpack_ptr(self->cell_attrs_addr);
            s32 next_row = (s32)attrs[(cur_type * 2) + NavGrid_GetCurrentAttribute(obj_ptr)];
            Menu_GetOrSetField_036(self, next_row);
        }
    }

    rhud_finish_grid_selection(self);
    callbacks[slot_idx]();

    stage = rhud_unpack_ptr(self->stage_addr);
    target = rhud_unpack_ptr(stage->target_2524);
    if (Audio_UpdateHelper_046(stage->target_2524, MENU_INV_INTERACT_SFX_ID) == 0) {
        if (Actor_UpdateHelper_035(stage->target_2524) == 0) {
            Audio_UpdateHelper_045(target, MENU_INV_INTERACT_SFX_ID);
        }
    } else {
        Audio_ProcessStep_064(stage->target_2524, MENU_INV_INTERACT_SFX_ID);
    }

    return 0;
}

s32 Menu_GetOrSetField_041(void *obj_a) {
    MenuInventoryObj *self = obj_a;
    return ((self->flags & MENU_INV_FLAG_BIT16) != 0U) ? 1 : 0;
}

s32 Menu_ProcessStep_018(void *obj_a) {
    MenuInventoryObj *self = obj_a;
    MenuInvCell *cells = rhud_unpack_ptr(self->active_cells_addr);
    s32 cols = (s32)self->cols;
    s32 base;
    s32 candidates[32];
    s32 count = 0;
    s32 col;

    if (cells == NULL) {
        return 0;
    }

    base = self->cur_row * cols;
    for (col = 0; col < cols; col++) {
        if (cells[base + col].type != -1 && cells[base + col].flag == 1) {
            candidates[count] = col;
            count++;
        }
    }

    if (count == 0) {
        return 0;
    }

    if (count == 1) {
        self->cur_col = candidates[0];
    } else {
        for (col = 0; col < cols; col++) {
            if (cells[base + col].type == -1 || cells[base + col].flag != 1) {
                continue;
            }
            if (self->selected_action_id == -1) {
                self->cur_col = candidates[0];
                break;
            }
            if (self->selected_action_id != (s32)cells[base + col].type) {
                self->cur_col = col;
                break;
            }
        }
    }

    Field_UpdateHelper_011(rhud_unpack_ptr(self->actor_addr), -1);
    Menu_GetOrSetField_026(self);
    self->flags &= ~MENU_INV_FLAG_BIT1;
    Menu_GetOrSetField_039(self, 0);
    Menu_GetOrSetField_042(self, 4.0f);
    return Menu_ProcessStep_025(self);
}

s32 Menu_GetOrSetField_042(void *obj_a, f32 scalar_a) {
    MenuInventoryObj *self = obj_a;
    self->move_speed = scalar_a;
    return 0;
}

s32 Menu_ProcessStep_019(void *obj_a, s32 val_b, s32 val_c) {
    MenuInventoryObj *self = obj_a;
    MenuInvCell *cells = rhud_unpack_ptr(self->active_cells_addr);
    s32 cols = (s32)self->cols;
    s32 base;
    MenuInvCell backup[32];
    MenuInvCell saved;
    s32 found_idx = -1;
    s32 b_idx = 0;
    s32 col;

    if (cells == NULL) {
        return 0;
    }

    base = val_b * cols;
    for (col = 0; col < cols; col++) {
        if ((s32)cells[base + col].type == val_c) {
            Menu_GetOrSetField_024(&saved, &cells[base + col]);
            saved.flag = 1;
            found_idx = base + col;
        } else {
            Menu_GetOrSetField_024(&backup[b_idx], &cells[base + col]);
            b_idx++;
        }
    }

    if (found_idx == -1) {
        return 0;
    }

    Menu_GetOrSetField_024(&cells[base], &saved);
    for (col = 1; col < cols; col++) {
        Menu_GetOrSetField_024(&cells[base + col], &backup[col - 1]);
    }
    return 1;
}
