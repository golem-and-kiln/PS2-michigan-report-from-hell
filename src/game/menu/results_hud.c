/* Partner/NPC HUD controller state machine and actor flag accessors. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "sdk/ee_sdk.h"
#include "game_protos.h"
#include "menu/results_hud.h"

#include <math.h>
#include <stdlib.h>

static void results_hud_trigger_player_hit_fx(MichResultsSceneState *scene, s32 use_primary) {
    MichRectConfig rect;
    s32 root_handle;
    s32 bone_handle;

    if (use_primary != 0) {
        root_handle = Render_UpdateHelper_034(scene->obj_bank_addr + 0xD40);
        bone_handle = Camera_ProcessStep_005(results_unpack_addr(root_handle), MENU_HUD_BONE_MZL);
        Render_ProcessStep_123(results_pack_addr(g_ActorWorldTable), bone_handle);
        ViewportRect_InitDefault(&rect);
        rect.origin_x = 0x4E;
        rect.origin_y = 0x2B;
        Audio_ProcessStep_007(results_pack_addr(&rect));
        return;
    }

    if (scene->action_flag_2580 != 1) {
        return;
    }

    root_handle = Render_UpdateHelper_034(scene->obj_bank_addr + 0x20);
    bone_handle = Camera_ProcessStep_005(results_unpack_addr(root_handle), MENU_HUD_BONE_MZL);

    if (scene->action_kind_2584 == 7) {
        ViewportRect_InitDefault(&rect);
        rect.origin_x = 0x4E;
        rect.origin_y = 0x2C;
        Audio_ProcessStep_007(results_pack_addr(&rect));
        Render_ProcessStep_126(results_pack_addr(g_ActorWorldTable), bone_handle);
    } else if (scene->action_kind_2584 == 6) {
        ViewportRect_InitDefault(&rect);
        rect.origin_x = 0x4E;
        rect.origin_y = 0x28 + (rand() % 3);
        Audio_ProcessStep_007(results_pack_addr(&rect));
        Render_ProcessStep_122(results_pack_addr(g_ActorWorldTable), bone_handle);
    }
}

static void results_hud_handle_follow_state(void) {
    MichResultsVec3 target_pos = { 0.0f, 0.0f, 0.0f };
    MichResultsVec3 self_pos = { 0.0f, 0.0f, 0.0f };
    MichResultsPoseData *pose;
    MichResultsSceneState *scene;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 dist_sq;
    f32 dist;
    f32 yaw;
    s32 state_idx;

    Menu_UpdateHelper_020(g_VtableBuffer_001, &target_pos);
    pose = results_unpack_addr(Menu_GetOrSetField_069(g_VtableBuffer_001));
    target_pos.x = pose->pos_x;
    pose = results_unpack_addr(Menu_GetOrSetField_069(g_VtableBuffer_001));
    target_pos.y = pose->pos_y;
    pose = results_unpack_addr(Menu_GetOrSetField_069(g_VtableBuffer_001));
    target_pos.z = pose->pos_z;

    /* TODO: game_protos.h declares Menu_GetOrSetField_031(void *obj_a); binary passes &self_pos in $a1. */
    Menu_GetOrSetField_031(g_VtableBuffer_001);
    dx = target_pos.x - self_pos.x;
    dy = target_pos.y - self_pos.y;
    dz = target_pos.z - self_pos.z;
    dist_sq = (dy * dy) + (dx * dx) + (dz * dz);
    yaw = atan2f(dx, dz);

    /* TODO: game_protos.h declares Menu_GetOrSetField_033(void *obj_a); binary passes (0.0f, yaw, 0.0f) in $f12-$f14. */
    (void)yaw;
    Menu_GetOrSetField_033(g_VtableBuffer_001);

    dist = (dist_sq == 0.0f) ? 0.0f : sqrtf(dist_sq);

    if (Menu_GetOrSetField_068(g_VtableBuffer_001) != 0) {
        if (Menu_GetOrSetField_068(g_VtableBuffer_001) == 2) {
            Menu_ProcessStep_013(g_VtableBuffer_001, 10, 1, 20);
        }
        return;
    }

    state_idx = Actor_GetOrSetField_055(g_VtableBuffer_001) & 0xFF;
    switch (state_idx) {
        case 0: {
            s32 anim_id;

            if ((Audio_GetOrSetField_091(g_VtableBuffer_001) & 0xFF) == 1) {
                anim_id = 0x1C;
            } else if (Actor_GetOrSetField_042(g_VtableBuffer_001) != 0) {
                anim_id = 0;
            } else {
                anim_id = 0x10;
            }

            Menu_ProcessStep_013(g_VtableBuffer_001, anim_id, 0, 20);
            if ((Audio_GetOrSetField_091(g_VtableBuffer_001) & 0xFF) == 1) {
                scene = results_unpack_addr(Field_GetOrSetField_015(results_pack_addr(g_MenuRenderWork)));
                Render_GetOrSetField_037(results_unpack_addr(scene->obj_bank_addr + 0xD40), 1);
            }
            Actor_GetOrSetField_053(g_VtableBuffer_001, 0);
            scene = results_unpack_addr(Field_GetOrSetField_015(results_pack_addr(g_MenuRenderWork)));
            Render_GetOrSetField_037(results_unpack_addr(scene->obj_bank_addr + 0x1A60), 0);
            Actor_GetOrSetField_054(g_VtableBuffer_001, 2);
            Menu_GetOrSetField_067(g_VtableBuffer_001, 0);
            break;
        }
        case 1:
            if (Menu_GetOrSetField_066(g_VtableBuffer_001) >= 0x5A) {
                Actor_GetOrSetField_054(g_VtableBuffer_001, 5);
                Actor_GetOrSetField_053(g_VtableBuffer_001, 0);
            }
            Menu_GetOrSetField_065(g_VtableBuffer_001);
            break;
        case 2: {
            s32 trigger_attack = 0;
            s32 attack_anim = 0x1F;

            Actor_GetOrSetField_053(g_VtableBuffer_001, 0);
            if (Menu_GetOrSetField_064(g_VtableBuffer_001) == 0x17 &&
                (Audio_GetOrSetField_091(g_VtableBuffer_001) & 0xFF) != 1) {
                scene = results_unpack_addr(Field_GetOrSetField_015(results_pack_addr(g_MenuRenderWork)));
                Render_GetOrSetField_037(results_unpack_addr(scene->obj_bank_addr + 0x20), 1);
            }
            if ((Menu_GetOrSetField_063(g_VtableBuffer_001) & 0xFF) != 1) {
                break;
            }
            if ((Audio_GetOrSetField_091(g_VtableBuffer_001) & 0xFF) == 1) {
                if (dist > 300.0f) {
                    attack_anim = (dist > 1000.0f) ? 0x21 : 0x1F;
                    trigger_attack = 1;
                } else if (Actor_GetOrSetField_042(g_VtableBuffer_001) != 0) {
                    attack_anim = 0x32;
                    trigger_attack = 1;
                } else {
                    Menu_ProcessStep_013(g_VtableBuffer_001, 0x14, 0, 0);
                    Actor_GetOrSetField_054(g_VtableBuffer_001, 5);
                }
            } else if (Actor_GetOrSetField_042(g_VtableBuffer_001) != 0) {
                attack_anim = 0x32;
                trigger_attack = 1;
            } else if (dist > 300.0f) {
                attack_anim = (dist > 1000.0f) ? 0x21 : 0x1F;
                trigger_attack = 1;
            } else {
                Menu_ProcessStep_013(g_VtableBuffer_001, 0x14, 0, 0);
                Actor_GetOrSetField_054(g_VtableBuffer_001, 5);
            }

            if (trigger_attack != 0) {
                Menu_ProcessStep_013(g_VtableBuffer_001, attack_anim, 0, 0);
                Actor_GetOrSetField_054(g_VtableBuffer_001, 3);
                Menu_UpdateHelper_019(g_VtableBuffer_001);
                if (Actor_GetOrSetField_042(g_VtableBuffer_001) == 0) {
                    scene = results_unpack_addr(Field_GetOrSetField_015(results_pack_addr(g_MenuRenderWork)));
                    results_hud_trigger_player_hit_fx(
                        scene,
                        ((Audio_GetOrSetField_091(g_VtableBuffer_001) & 0xFF) == 1) ? 1 : 0);
                }
            }
            break;
        }
        case 3:
            if ((Menu_GetOrSetField_063(g_VtableBuffer_001) & 0xFF) != 1) {
                break;
            }
            if ((Audio_GetOrSetField_091(g_VtableBuffer_001) & 0xFF) == 1) {
                if (dist > 300.0f) {
                    s32 anim = (dist > 1000.0f) ? 0x21 : 0x1F;
                    Menu_ProcessStep_013(g_VtableBuffer_001, anim, 0, 0);
                } else {
                    s32 anim = (Actor_GetOrSetField_042(g_VtableBuffer_001) != 0) ? 0x14 : 1;
                    Menu_ProcessStep_013(g_VtableBuffer_001, anim, 0, 0);
                }
            } else if (Actor_GetOrSetField_042(g_VtableBuffer_001) != 0) {
                Menu_ProcessStep_013(g_VtableBuffer_001, 0, 0, 0);
            } else if (dist > 300.0f) {
                s32 anim = (dist > 1000.0f) ? 0x21 : 0x1F;
                Menu_ProcessStep_013(g_VtableBuffer_001, anim, 0, 0);
            } else {
                Menu_ProcessStep_013(g_VtableBuffer_001, 0x14, 0, 0);
            }
            Actor_GetOrSetField_054(g_VtableBuffer_001, 5);
            break;
        case 4:
            if (Menu_GetOrSetField_064(g_VtableBuffer_001) == 0x14) {
                if ((Audio_GetOrSetField_091(g_VtableBuffer_001) & 0xFF) != 1) {
                    scene = results_unpack_addr(Field_GetOrSetField_015(results_pack_addr(g_MenuRenderWork)));
                    Render_GetOrSetField_037(results_unpack_addr(scene->obj_bank_addr + 0xD40), 0);
                } else if (Actor_GetOrSetField_042(g_VtableBuffer_001) == 0) {
                    scene = results_unpack_addr(Field_GetOrSetField_015(results_pack_addr(g_MenuRenderWork)));
                    Render_GetOrSetField_037(results_unpack_addr(scene->obj_bank_addr + 0x20), 0);
                }
            }
            if ((Menu_GetOrSetField_063(g_VtableBuffer_001) & 0xFF) == 1) {
                s16 tag = (s16)Menu_GetOrSetField_062(g_VtableBuffer_001);
                if (tag == 0x10 || tag == 0x1C || tag == 0x13 || tag == 0x1F || tag == 0x16 || tag == 0x22) {
                    if (Menu_GetOrSetField_061(g_VtableBuffer_001) != 0) {
                        Menu_ProcessStep_013(g_VtableBuffer_001, 5, 1, 20);
                    } else {
                        Menu_ProcessStep_013(g_VtableBuffer_001, tag, 1, 20);
                    }
                }
                Menu_GetOrSetField_060(g_VtableBuffer_001);
                Menu_GetOrSetField_059(g_VtableBuffer_001);
                Actor_GetOrSetField_054(g_VtableBuffer_001, 0);
            }
            break;
        case 5:
            if ((Menu_GetOrSetField_063(g_VtableBuffer_001) & 0xFF) == 1) {
                s32 anim;
                if ((Audio_GetOrSetField_091(g_VtableBuffer_001) & 0xFF) == 1) {
                    anim = 0x22;
                } else {
                    anim = (Actor_GetOrSetField_042(g_VtableBuffer_001) != 0) ? 0 : 0x16;
                }
                Menu_ProcessStep_013(g_VtableBuffer_001, anim, 0, 20);
                Actor_GetOrSetField_054(g_VtableBuffer_001, 4);
            }
            break;
        default:
            break;
    }
}

s32 Menu_UpdateHelper_015(void *obj_a, s32 val_b) {
    MichResultsActorObj *self = obj_a;
    u32 bit = (((u32)val_b & 0xFFU) == 1U) ? MENU_HUD_FLAG_BIT11 : 0U;

    self->flags_bc = (self->flags_bc & ~MENU_HUD_FLAG_BIT11) | bit;
    return 0;
}

void Menu_ProcessStep_020(void *obj_a, s32 val_b, s32 val_c) {
    MichResultsActorObj *self = obj_a;
    MichResultsGridEntry *entries = results_unpack_addr(self->grid_entries_addr);
    s32 total;
    s16 state;
    s32 i;

    if (entries == NULL) {
        return;
    }

    total = (s32)self->grid_cols * (s32)self->grid_rows;
    if (total <= 0) {
        return;
    }

    state = (s16)((((u32)val_c & 0xFFU) == 1U) ? 1 : 0);
    for (i = 0; i < total; i++) {
        entries = results_unpack_addr(self->grid_entries_addr);
        if ((s32)entries[i].tag == val_b) {
            entries[i].active = state;
        }
        total = (s32)self->grid_cols * (s32)self->grid_rows;
    }
}

void Menu_UpdateHelper_016(s32 val_a, s32 val_b) {
    void *raw = results_unpack_addr(val_a);
    MichResultsActorObj *self = raw;
    u32 bit;

    Menu_GetOrSetField_026(self);
    bit = (((u32)val_b & 0xFFU) == 1U) ? MENU_HUD_FLAG_BIT1 : 0U;
    self->flags_bc = (self->flags_bc & ~MENU_HUD_FLAG_BIT1) | bit;
}

s32 Menu_GetOrSetField_043(void) {
    /* TODO: game_protos.h declares Menu_GetOrSetField_043(void); binary passes caller $a0 (typically g_VtableBuffer_001). */
    return Field_GetOrSetField_027(g_VtableBuffer_001) & 0xFF;
}

s32 Menu_ProcessStep_021(void *obj_a, s32 val_b, s32 val_c) {
    MichResultsActorObj *self = obj_a;

    Field_UpdateHelper_011(results_unpack_addr(self->sub_obj_addr), -1);
    self->flags_bc = (self->flags_bc & ~MENU_HUD_FLAG_BIT3) | MENU_HUD_FLAG_BIT3;
    self->flags_bc = (self->flags_bc & ~MENU_HUD_FLAG_BIT1) | MENU_HUD_FLAG_BIT1;
    Menu_GetOrSetField_026(self);
    Menu_GetOrSetField_039(self, 0);
    Menu_GetOrSetField_036(self, val_b);
    Menu_ProcessStep_015(self, val_c);
    return 0;
}

s32 Menu_UpdateHelper_017(s32 val_a, s32 val_b, s32 val_c) {
    void *obj = results_unpack_addr(val_a);

    Menu_GetOrSetField_044(obj, 0);
    Menu_ProcessStep_021(obj, val_b, val_c);
    return 0;
}

void Menu_GetOrSetField_044(void *obj_a, s32 val_b) {
    MichResultsActorObj *self = obj_a;

    (void)val_b;
    self->flags_bc = (self->flags_bc & ~MENU_HUD_FLAG_BIT10) | MENU_HUD_FLAG_BIT10;
}

s32 Menu_ProcessStep_022(void *obj_a, s32 val_b, s32 val_c, void *obj_d) {
    MichResultsActorObj *self = obj_a;
    MichResultsVec3 *vec = obj_d;

    self->height_grade = (s8)(s32)vec->z;
    Menu_GetOrSetField_042(self, vec->x);
    Menu_GetOrSetField_038(self);
    Menu_GetOrSetField_045(self, 0);
    Menu_ProcessStep_021(self, val_b, val_c);
    return 0;
}

void Menu_GetOrSetField_045(void *obj_a, s32 val_b) {
    MichResultsActorObj *self = obj_a;

    (void)val_b;
    self->flags_bc = (self->flags_bc & ~MENU_HUD_FLAG_BIT14) | MENU_HUD_FLAG_BIT14;
}

s32 Menu_ProcessStep_023(s32 val_a, s32 val_b) {
    void *obj = results_unpack_addr(val_a);

    if ((Menu_GetOrSetField_046(obj) & 0xFF) == 0) {
        return 0;
    }
    if ((Field_GetOrSetField_027(obj) & 0xFF) == 1) {
        return 0;
    }
    return (Actor_GetOrSetField_057(obj) == val_b) ? 1 : 0;
}

s32 Menu_GetOrSetField_046(void *obj_a) {
    MichResultsActorObj *self = obj_a;

    return ((self->flags_bc & MENU_HUD_FLAG_ACTIVE) != 0U) ? 1 : 0;
}

void Menu_GetOrSetField_047(void *obj_a) {
    MichResultsActorObj *self = obj_a;

    /* TODO: game_protos.h declares Audio_UpdateHelper_034(void *, void *); binary passes sub_obj + caller $a1. */
    Audio_UpdateHelper_034(results_unpack_addr(self->sub_obj_addr), NULL);
}

void Menu_GetOrSetField_048(void *obj_a) {
    MichResultsActorObj *self = obj_a;

    /* TODO: game_protos.h declares Audio_UpdateHelper_036(void *, void *); binary passes sub_obj + caller $a1. */
    (void)Audio_UpdateHelper_036(results_unpack_addr(self->sub_obj_addr), NULL);
}

s32 Menu_GetOrSetField_049(s32 val_a, s32 val_b, s32 val_c) {
    void *obj = results_unpack_addr(val_a);

    return Menu_ProcessStep_013(obj, (s16)val_b, (val_c != 0) ? 1 : 0, 1);
}

void Menu_UpdateHelper_018(void *obj_a, s32 val_b) {
    MichResultsActorObj *self = obj_a;
    u32 bit = (((u32)val_b & 1U) != 0U) ? MENU_HUD_FLAG_BIT15 : 0U;

    self->flags_bc = (self->flags_bc & ~MENU_HUD_FLAG_BIT15) | bit;
}

void Menu_GetOrSetField_050(void *obj_a, s32 val_b) {
    MichResultsActorObj *self = obj_a;

    self->state_val_78 = (s16)val_b;
}

void Menu_GetOrSetField_051(void) {
}

void Menu_GetOrSetField_052(void) {
}

s32 Menu_ProcessStep_024(s32 val_a) {
    void *raw_vp = g_MenuRenderWork;
    const MichViewportBuffer *viewport = raw_vp;
    u32 primary_val = ViewportBuffer_GetPrimaryValue(viewport);

    Menu_ProcessStep_011(results_pack_addr(g_VtableBuffer_001), val_a);

    do {
        if ((Menu_GetOrSetField_046(g_VtableBuffer_001) & 0xFF) == 1) {
            if ((Render_GetOrSetField_088(g_VtableBuffer_001) & 0xFF) == 1) {
                results_hud_handle_follow_state();
            } else if ((Audio_GetOrSetField_094(g_VtableBuffer_001) & 0xFF) == 1) {
                if ((Field_GetOrSetField_027(g_VtableBuffer_001) & 0xFF) == 0) {
                    if (Audio_ProcessStep_056(results_unpack_addr((s32)primary_val)) != 0) {
                        s32 audio_val = Audio_ProcessStep_057((s32)primary_val);
                        if (Menu_ProcessStep_016(results_pack_addr(g_VtableBuffer_001), audio_val) != -1) {
                            Menu_ProcessStep_025(g_VtableBuffer_001);
                        }
                    }
                } else if ((Menu_TrigCalc_001(results_pack_addr(g_VtableBuffer_001)) & 0xFF) == 1) {
                    Menu_ProcessStep_017(results_pack_addr(g_VtableBuffer_001));
                }
            } else if ((Actor_GetOrSetField_066(g_VtableBuffer_001) & 0xFF) == 1) {
                Menu_TrigCalc_002(results_pack_addr(g_VtableBuffer_001));
            } else if ((Menu_GetOrSetField_058(g_VtableBuffer_001) & 0xFF) == 1) {
                Menu_GetOrSetField_057(g_VtableBuffer_001, 0);
            } else if ((Menu_GetOrSetField_056(g_VtableBuffer_001) & 0xFF) == 1) {
                if ((Menu_GetOrSetField_055(g_VtableBuffer_001) & 0xFF) == 1) {
                    Menu_GetOrSetField_054(g_VtableBuffer_001);
                    if (Menu_UpdateHelper_014(g_VtableBuffer_001) != -1) {
                        Menu_ProcessStep_025(g_VtableBuffer_001);
                    }
                } else if ((Field_GetOrSetField_027(g_VtableBuffer_001) & 0xFF) == 1) {
                    if ((Menu_TrigCalc_001(results_pack_addr(g_VtableBuffer_001)) & 0xFF) == 1) {
                        Menu_ProcessStep_017(results_pack_addr(g_VtableBuffer_001));
                    }
                }
            } else if ((Field_GetOrSetField_027(g_VtableBuffer_001) & 0xFF) == 0) {
                if ((Menu_GetOrSetField_040(g_VtableBuffer_001) & 0xFF) == 0) {
                    Menu_GetOrSetField_053(g_VtableBuffer_001);
                } else {
                    Menu_GetOrSetField_026(g_VtableBuffer_001);
                    Menu_ProcessStep_018(g_VtableBuffer_001);
                }
            } else if ((Menu_TrigCalc_001(results_pack_addr(g_VtableBuffer_001)) & 0xFF) == 1) {
                Menu_ProcessStep_017(results_pack_addr(g_VtableBuffer_001));
            }
        }

        results_flush_cache(0);
        Core_ProcessStep_088(results_unpack_addr(val_a), 0, 0, 0);
    } while (Menu_GetOrSetField_061(g_VtableBuffer_001) != 0);

    Menu_UpdateHelper_011(g_VtableBuffer_001);
    results_flush_cache(0);
    Core_ProcessStep_088(results_unpack_addr(val_a), 0, 0, 0);
    Core_ProcessStep_087(results_unpack_addr(val_a));
    return 0;
}

void Menu_GetOrSetField_053(void *obj_a) {
    MichResultsActorObj *self = obj_a;

    if (g_ActorBuffer_001 == 0) {
        self->timer_76 += 1;
    }
}

s32 Menu_GetOrSetField_054(void *obj_a) {
    MichResultsActorObj *self = obj_a;

    self->flags_bc &= ~MENU_HUD_FLAG_BIT3;
    return 0;
}

s32 Menu_GetOrSetField_055(void *obj_a) {
    MichResultsActorObj *self = obj_a;

    return ((self->flags_bc & MENU_HUD_FLAG_BIT3) != 0U) ? 1 : 0;
}

s32 Menu_GetOrSetField_056(void *obj_a) {
    MichResultsActorObj *self = obj_a;

    return ((self->flags_bc & MENU_HUD_FLAG_BIT1) != 0U) ? 1 : 0;
}

s32 Menu_GetOrSetField_057(void *obj_a, s32 val_b) {
    MichResultsActorObj *self = obj_a;

    (void)val_b;
    self->flags_bc = (self->flags_bc & ~MENU_HUD_FLAG_BIT13) | MENU_HUD_FLAG_BIT13;
    return 0;
}

s32 Menu_GetOrSetField_058(void *obj_a) {
    MichResultsActorObj *self = obj_a;

    return ((self->flags_bc & MENU_HUD_FLAG_BIT12) != 0U) ? 1 : 0;
}

void Menu_GetOrSetField_059(void *obj_a) {
    MichResultsActorObj *self = obj_a;

    self->flags_bc &= ~MENU_HUD_FLAG_BIT6;
}

void Menu_GetOrSetField_060(void *obj_a) {
    MichResultsActorObj *self = obj_a;

    self->flags_bc &= ~MENU_HUD_FLAG_BIT5;
}

s32 Menu_GetOrSetField_061(void *obj_a) {
    MichResultsActorObj *self = obj_a;

    return ((self->flags_bc & MENU_HUD_FLAG_EXIT_REQ) != 0U) ? 1 : 0;
}

s32 Menu_GetOrSetField_062(void *obj_a) {
    MichResultsActorObj *self = obj_a;

    return (s32)self->anim_tag;
}

s32 Menu_UpdateHelper_019(void *obj_a) {
    MichResultsActorObj *self = obj_a;
    MichResultsSub30 *sub30 = results_unpack_addr(self->sub_30_addr);

    sub30->flags_28 = (sub30->flags_28 & MENU_HUD_SUB30_ACTIVE_MASK) | MENU_HUD_SUB30_ACTIVE_BIT;
    return 0;
}

s32 Menu_GetOrSetField_063(void *obj_a) {
    MichResultsActorObj *self = obj_a;

    return Audio_UpdateHelper_038(results_unpack_addr(self->sub_obj_addr));
}

s32 Menu_GetOrSetField_064(void *obj_a) {
    MichResultsActorObj *self = obj_a;

    return Render_GetOrSetField_033(results_unpack_addr(self->sub_obj_addr));
}

void Menu_GetOrSetField_065(void *obj_a) {
    MichResultsActorObj *self = obj_a;

    self->counter_c4 += 1;
}

s32 Menu_GetOrSetField_066(void *obj_a) {
    MichResultsActorObj *self = obj_a;

    return self->counter_c4;
}

s32 Menu_GetOrSetField_067(void *obj_a, s32 val_b) {
    MichResultsActorObj *self = obj_a;

    self->counter_c4 = val_b;
    return 0;
}
