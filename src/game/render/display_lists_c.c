/* Asynchronous GMF model, animation, and scene resource loading and unloading state machines. */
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
#include "render/display_lists_c.h"

static void *dlc_unpack_addr(s32 addr) {
    uintptr_t raw = (uintptr_t)(u32)addr;
    void *ptr = NULL;

    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static void dlc_setup_loaded_model(s32 model_addr) {
    void *model = dlc_unpack_addr(model_addr);

    Render_UpdateHelper_013(model, 0, 0x80);
    Render_ProcessStep_079(model, 1);
    Render_UpdateHelper_014(model);
    ModelHandle_SetActiveBit(model, 0U);
    Core_ProcessStep_005(g_RenderBuffer_007, model_addr);
}

static void dlc_load_anim_entry(s32 arch_header_addr, s32 entry_idx, s32 anim_addr) {
    u32 offset = Archive_GetEntryOffset(dlc_unpack_addr(arch_header_addr), entry_idx);

    if ((Anim_ProcessStep_007(dlc_unpack_addr(anim_addr), (s32)offset) & 0xFF) == 0) {
        printf(DLC_LOAD_ERR_STR);
    }
}

static void dlc_finish_unload_archive(MichDlcArchiveHolder *arch) {
    Boot_ProcessStep_009(arch->header_addr);
    arch->header_addr = 0;
    Render_UpdateHelper_061();
}

s32 Render_LoadGmfModel_002(s32 val_a, s32 val_b) {
    MichDlcArchiveHolder *arch = dlc_unpack_addr(val_a);
    MichDlcModelSlot *slots = dlc_unpack_addr(val_b);
    MichDlcActiveNode *node = dlc_unpack_addr(g_ModelActiveNode);

    switch (g_ModelLoadErrorCode) {
        case 0: {
            s32 res;

            arch->header_addr = 0;
            res = Core_ProcessStep_063(
                dlc_unpack_addr(node->archive_handle_14),
                node->slot_index_10,
                arch,
                0
            );
            if (res >= 0) {
                node->slot_index_10 = res;
                g_ModelLoadErrorCode = 4;
                Render_UpdateHelper_061();
            }
            break;
        }
        case 4:
            if (Core_UpdateHelper_016(node->slot_index_10) != 0) {
                node->slot_index_10 = 0;
                g_ModelLoadErrorCode = 5;
                Render_UpdateHelper_061();
            }
            break;
        case 5: {
            u32 offset = Archive_GetEntryOffset(dlc_unpack_addr(arch->header_addr), node->slot_index_10);
            s32 ok = Render_UpdateHelper_009(&slots[node->slot_index_10], (s32)offset);

            if ((ok & 0xFF) == 0) {
                scePrintf(DLC_LOAD_ERR_STR);
            }
            node->slot_index_10++;
            if ((u32)node->slot_index_10 >= (u32)Core_GetOrSetField_025(dlc_unpack_addr(arch->header_addr))) {
                Render_UpdateHelper_061();
            }
            break;
        }
        default:
            Render_UpdateHelper_061();
            break;
    }
    return 0;
}

s32 Render_LoadGmfModel_003(void) {
    MichDlcActiveNode *node = dlc_unpack_addr(g_ModelActiveNode);

    switch (g_ModelLoadErrorCode) {
        case 0:
            if ((Anim_UpdateHelper_003(NULL, node->archive_handle_14, node->slot_index_10, 0, 0, 0) & 0xFF) == 0) {
                printf(DLC_LOAD_ERR_STR);
            }
            g_ModelLoadErrorCode = 1;
            Render_UpdateHelper_061();
            break;
        case 1:
            if (Anim_GetOrSetField_007(NULL) == 1) {
                Render_UpdateHelper_061();
            }
            break;
        default:
            break;
    }
    return 0;
}

s32 Render_LoadGmfModel_004(void) {
    MichDlcActiveNode *node = dlc_unpack_addr(g_ModelActiveNode);

    switch (g_ModelLoadErrorCode) {
        case 0:
            if ((Camera_UpdateHelper_005(NULL, node->archive_handle_14, node->slot_index_10, 0, 0, 0) & 0xFF) == 0) {
                printf(DLC_LOAD_ERR_STR);
            }
            g_ModelLoadErrorCode = 1;
            Render_UpdateHelper_061();
            break;
        case 1:
            if (Camera_GetOrSetField_002(NULL) == 1) {
                Render_UpdateHelper_061();
            }
            break;
        default:
            break;
    }
    return 0;
}

s32 Render_LoadGmfModel_005(s32 val_a, s32 val_b) {
    MichDlcArchiveHolder *arch = dlc_unpack_addr(val_a);
    MichDlcCameraSlot *slots = dlc_unpack_addr(val_b);
    MichDlcActiveNode *node = dlc_unpack_addr(g_ModelActiveNode);

    switch (g_ModelLoadErrorCode) {
        case 0: {
            s32 res;

            arch->header_addr = 0;
            res = Core_ProcessStep_063(
                dlc_unpack_addr(node->archive_handle_14),
                node->slot_index_10,
                arch,
                0
            );
            if (res >= 0) {
                node->slot_index_10 = res;
                g_ModelLoadErrorCode = 4;
                Render_UpdateHelper_061();
            }
            break;
        }
        case 4:
            if (Core_UpdateHelper_016(node->slot_index_10) != 0) {
                node->slot_index_10 = Core_GetOrSetField_025(dlc_unpack_addr(arch->header_addr));
                g_ModelLoadErrorCode = 5;
                Render_UpdateHelper_061();
            }
            break;
        case 5: {
            s32 i;

            for (i = 0; i < node->slot_index_10; i++) {
                u32 offset = Archive_GetEntryOffset(dlc_unpack_addr(arch->header_addr), i);
                s32 ok = Camera_ProcessStep_020(&slots[i], (s32)offset);

                if ((ok & 0xFF) == 0) {
                    printf(DLC_LOAD_ERR_STR);
                    i--;
                    continue;
                }
                if (Camera_GetOrSetField_002(&slots[i]) != 1) {
                    i--;
                }
            }
            Render_UpdateHelper_061();
            break;
        }
        default:
            Render_UpdateHelper_061();
            break;
    }
    return 0;
}

s32 Render_ProcessStep_138(s32 val_a) {
    MichDlcActiveNode *node = dlc_unpack_addr(g_ModelActiveNode);

    if (g_ModelLoadErrorCode == 0) {
        Actor_ProcessStep_107(NULL, node->archive_handle_14, node->slot_index_10);
        g_ModelLoadErrorCode = 1;
        Render_UpdateHelper_061();
    } else if (g_ModelLoadErrorCode == 1) {
        Actor_ProcessStep_107(NULL, node->archive_handle_14, node->slot_index_10);
        if (Render_GetOrSetField_047(dlc_unpack_addr(val_a)) == 3) {
            Render_UpdateHelper_061();
        }
    }
    return 0;
}

s32 Render_GetOrSetField_047(void *obj_a) {
    MichDlcFieldState5BC *self = obj_a;

    return self->state_5bc;
}

s32 Render_ProcessStep_139(s32 val_a) {
    MichDlcArchiveHolder *arch = dlc_unpack_addr(val_a);
    MichDlcActiveNode *node = dlc_unpack_addr(g_ModelActiveNode);

    if (g_ModelLoadErrorCode == 0) {
        s32 res;

        arch->header_addr = 0;
        res = Core_ProcessStep_063(
            dlc_unpack_addr(node->archive_handle_14),
            node->slot_index_10,
            arch,
            0
        );
        if (res >= 0) {
            node->slot_index_10 = res;
            g_ModelLoadErrorCode = 1;
            Render_UpdateHelper_061();
        }
    } else if (g_ModelLoadErrorCode == 1) {
        if (Core_UpdateHelper_016(node->slot_index_10) != 0) {
            if (node->flag_ptr_04 != 0) {
                s32 *flag = dlc_unpack_addr(node->flag_ptr_04);
                *flag = 1;
            }
            Render_UpdateHelper_061();
        }
    }
    return 0;
}

s32 Render_LoadGmfModel_006(s32 val_a) {
    MichDlcRigBundle *bundle = dlc_unpack_addr(val_a);
    MichDlcActiveNode *node = dlc_unpack_addr(g_ModelActiveNode);
    MichDlcSceneRigRef *scene_ref = dlc_unpack_addr(g_RenderGpState_019);

    switch (g_ModelLoadErrorCode) {
        case 0: {
            s32 res = Core_ProcessStep_063(
                dlc_unpack_addr(node->archive_handle_14),
                node->slot_index_10,
                bundle,
                0
            );
            if (res >= 0) {
                g_ModelLoadErrorCode = 4;
                node->slot_index_10 = res;
            }
            Camera_GetOrSetField_007(dlc_unpack_addr(bundle->model_addr), 1);
            Render_UpdateHelper_061();
            break;
        }
        case 1:
        case 2:
        case 3:
            Render_UpdateHelper_061();
            break;
        case 4:
            if (Core_UpdateHelper_016(node->slot_index_10) != 0) {
                Core_ProcessStep_004(g_RenderBuffer_007, bundle->arch_header_addr, 6, 7, bundle->load_param_20);
                g_ModelLoadErrorCode = 5;
                Render_UpdateHelper_061();
            }
            break;
        case 5:
            Core_ProcessStep_004(g_RenderBuffer_007, bundle->arch_header_addr, 6, 7, bundle->load_param_20);
            if (Camera_GetOrSetField_008(g_RenderBuffer_007) == 5) {
                u32 offset = Archive_GetEntryOffset(dlc_unpack_addr(bundle->arch_header_addr), 0);
                if ((Render_UpdateHelper_009(dlc_unpack_addr(bundle->model_addr), (s32)offset) & 0xFF) == 0) {
                    printf(DLC_LOAD_ERR_STR);
                }
                g_ModelLoadErrorCode = 6;
                Render_UpdateHelper_061();
            }
            break;
        case 6:
            if (Anim_GetOrSetField_013(dlc_unpack_addr(bundle->model_addr)) == 1) {
                dlc_setup_loaded_model(bundle->model_addr);
                dlc_load_anim_entry(bundle->arch_header_addr, 1, bundle->anim_addrs[0]);
                Render_ProcessStep_184(scene_ref->rig_mgr_addr);
                g_ModelLoadErrorCode = 7;
                Render_UpdateHelper_061();
            }
            break;
        case 7:
            if (Anim_GetOrSetField_007(dlc_unpack_addr(bundle->anim_addrs[0])) == 1) {
                dlc_load_anim_entry(bundle->arch_header_addr, 2, bundle->anim_addrs[1]);
                Render_ProcessStep_181(scene_ref->rig_mgr_addr);
                g_ModelLoadErrorCode = 8;
                Render_UpdateHelper_061();
            }
            break;
        case 8:
            if (Anim_GetOrSetField_007(dlc_unpack_addr(bundle->anim_addrs[1])) == 1) {
                dlc_load_anim_entry(bundle->arch_header_addr, 3, bundle->anim_addrs[2]);
                g_ModelLoadErrorCode = 9;
                Render_UpdateHelper_061();
            }
            break;
        case 9:
            if (Anim_GetOrSetField_007(dlc_unpack_addr(bundle->anim_addrs[2])) == 1) {
                dlc_load_anim_entry(bundle->arch_header_addr, 4, bundle->anim_addrs[3]);
                g_ModelLoadErrorCode = 10;
                Render_UpdateHelper_061();
            }
            break;
        case 10:
            if (Anim_GetOrSetField_007(dlc_unpack_addr(bundle->anim_addrs[3])) == 1) {
                dlc_load_anim_entry(bundle->arch_header_addr, 5, bundle->anim_addrs[4]);
                g_ModelLoadErrorCode = 11;
                Render_UpdateHelper_061();
            }
            break;
        case 11:
            if (Anim_GetOrSetField_007(dlc_unpack_addr(bundle->anim_addrs[4])) == 1) {
                Render_UpdateHelper_061();
            }
            break;
        default:
            break;
    }
    return 0;
}

s32 Render_LoadGmfModel_007(s32 val_a) {
    MichDlcAltBundle *bundle = dlc_unpack_addr(val_a);
    MichDlcActiveNode *node = dlc_unpack_addr(g_ModelActiveNode);

    switch (g_ModelLoadErrorCode) {
        case 0: {
            s32 res = Core_ProcessStep_063(
                dlc_unpack_addr(node->archive_handle_14),
                node->slot_index_10,
                bundle,
                0
            );
            if (res >= 0) {
                g_ModelLoadErrorCode = 4;
                node->slot_index_10 = res;
            }
            Camera_GetOrSetField_007(dlc_unpack_addr(bundle->model_addr), 1);
            Render_UpdateHelper_061();
            break;
        }
        case 1:
        case 2:
        case 3:
            Render_UpdateHelper_061();
            break;
        case 4:
            if (Core_UpdateHelper_016(node->slot_index_10) != 0) {
                Core_ProcessStep_004(g_RenderBuffer_007, bundle->arch_header_addr, 4, 5, bundle->load_param_18);
                g_ModelLoadErrorCode = 5;
                Render_UpdateHelper_061();
            }
            break;
        case 5:
            Core_ProcessStep_004(g_RenderBuffer_007, bundle->arch_header_addr, 4, 5, bundle->load_param_18);
            if (Camera_GetOrSetField_008(g_RenderBuffer_007) == 5) {
                u32 offset = Archive_GetEntryOffset(dlc_unpack_addr(bundle->arch_header_addr), 0);
                if ((Render_UpdateHelper_009(dlc_unpack_addr(bundle->model_addr), (s32)offset) & 0xFF) == 0) {
                    printf(DLC_LOAD_ERR_STR);
                }
                g_ModelLoadErrorCode = 6;
                Render_UpdateHelper_061();
            }
            break;
        case 6:
            if (Anim_GetOrSetField_013(dlc_unpack_addr(bundle->model_addr)) == 1) {
                dlc_setup_loaded_model(bundle->model_addr);
                dlc_load_anim_entry(bundle->arch_header_addr, 1, bundle->anim_addrs[0]);
                g_ModelLoadErrorCode = 7;
                Render_UpdateHelper_061();
            }
            break;
        case 7:
            if (Anim_GetOrSetField_007(dlc_unpack_addr(bundle->anim_addrs[0])) == 1) {
                g_ModelLoadErrorCode = 8;
                Render_UpdateHelper_061();
            }
            break;
        case 8: {
            u32 offset = Archive_GetEntryOffset(dlc_unpack_addr(bundle->arch_header_addr), 3);

            Anim_ProcessStep_007(dlc_unpack_addr(bundle->anim_addrs[1]), (s32)offset);
            g_ModelLoadErrorCode = 9;
            Render_UpdateHelper_061();
            break;
        }
        case 9:
            if (Anim_GetOrSetField_007(dlc_unpack_addr(bundle->anim_addrs[1])) == 1) {
                u32 offset = Archive_GetEntryOffset(dlc_unpack_addr(bundle->arch_header_addr), 2);

                Anim_ProcessStep_007(dlc_unpack_addr(bundle->anim_addrs[2]), (s32)offset);
                g_ModelLoadErrorCode = 10;
                Render_UpdateHelper_061();
            }
            break;
        case 10:
            if (Anim_GetOrSetField_007(dlc_unpack_addr(bundle->anim_addrs[2])) == 1) {
                Render_UpdateHelper_061();
            }
            break;
        default:
            break;
    }
    return 0;
}

s32 Render_UpdateHelper_059(void) {
    MichDlcActiveNode *node = dlc_unpack_addr(g_ModelActiveNode);

    if (g_ModelLoadErrorCode == 0) {
        /* TODO: game_protos.h declares Audio_GetOrSetField_004(void); binary passes (slot_index_10, 0, 0x3FFF). */
        (void)node;
        Audio_GetOrSetField_004();
        g_ModelLoadErrorCode = 1;
        Render_UpdateHelper_061();
    } else if (g_ModelLoadErrorCode == 1) {
        Render_UpdateHelper_061();
    }
    return 0;
}

s32 Render_ProcessStep_140(s32 val_a) {
    MichDlcActiveNode *node = dlc_unpack_addr(g_ModelActiveNode);

    if (g_ModelLoadErrorCode == 0) {
        Actor_ProcessStep_085(NULL, node->archive_handle_14, node->slot_index_10);
        g_ModelLoadErrorCode = 1;
        Render_UpdateHelper_061();
    } else if (g_ModelLoadErrorCode == 1) {
        Actor_ProcessStep_085(NULL, node->archive_handle_14, node->slot_index_10);
        if (Render_GetOrSetField_048(dlc_unpack_addr(val_a)) == 3) {
            Render_UpdateHelper_061();
        }
    }
    return 0;
}

s32 Render_GetOrSetField_048(void *obj_a) {
    MichDlcFieldStateF84 *self = obj_a;

    return self->state_f84;
}

s32 Render_ProcessStep_141(s32 val_a) {
    MichDlcActiveNode *node = dlc_unpack_addr(g_ModelActiveNode);

    if (g_ModelLoadErrorCode == 0) {
        Actor_ProcessStep_094(NULL, node->archive_handle_14, node->slot_index_10);
        g_ModelLoadErrorCode = 1;
        Render_UpdateHelper_061();
    } else if (g_ModelLoadErrorCode == 1) {
        Actor_ProcessStep_094(NULL, node->archive_handle_14, node->slot_index_10);
        if (Render_GetOrSetField_049(dlc_unpack_addr(val_a)) == 3) {
            Render_UpdateHelper_061();
        }
    }
    return 0;
}

s32 Render_GetOrSetField_049(void *obj_a) {
    MichDlcFieldState4F4 *self = obj_a;

    return self->state_4f4;
}

s32 Render_ProcessStep_142(s32 val_a) {
    MichDlcActiveNode *node = dlc_unpack_addr(g_ModelActiveNode);

    if (g_ModelLoadErrorCode == 0) {
        Actor_ProcessStep_012(NULL, node->archive_handle_14, node->slot_index_10);
        g_ModelLoadErrorCode = 1;
        Render_UpdateHelper_061();
    } else if (g_ModelLoadErrorCode == 1) {
        Actor_ProcessStep_012(NULL, node->archive_handle_14, node->slot_index_10);
        if (Actor_GetOrSetField_011(dlc_unpack_addr(val_a)) == 2) {
            Render_UpdateHelper_061();
        }
    }
    return 0;
}

s32 Render_ProcessStep_143(s32 val_a) {
    MichDlcActiveNode *node = dlc_unpack_addr(g_ModelActiveNode);

    if (g_ModelLoadErrorCode == 0) {
        Actor_ProcessStep_026(NULL, node->archive_handle_14, node->slot_index_10);
        g_ModelLoadErrorCode = 1;
        Render_UpdateHelper_061();
    } else if (g_ModelLoadErrorCode == 1) {
        Actor_ProcessStep_026(NULL, node->archive_handle_14, node->slot_index_10);
        if (Actor_GetOrSetField_023(dlc_unpack_addr(val_a)) == 2) {
            Render_UpdateHelper_061();
        }
    }
    return 0;
}

s32 Render_ProcessStep_144(s32 val_a) {
    MichDlcActiveNode *node = dlc_unpack_addr(g_ModelActiveNode);

    if (g_ModelLoadErrorCode == 0) {
        Actor_ProcessStep_016(NULL, node->archive_handle_14, node->slot_index_10);
        g_ModelLoadErrorCode = 1;
        Render_UpdateHelper_061();
    } else if (g_ModelLoadErrorCode == 1) {
        Actor_ProcessStep_016(NULL, node->archive_handle_14, node->slot_index_10);
        if (Actor_GetOrSetField_018(dlc_unpack_addr(val_a)) == 2) {
            Render_UpdateHelper_061();
        }
    }
    return 0;
}

s32 Render_ProcessStep_145(s32 val_a) {
    MichDlcActiveNode *node = dlc_unpack_addr(g_ModelActiveNode);

    if (g_ModelLoadErrorCode == 0) {
        Actor_ProcessStep_023(NULL, node->archive_handle_14, node->slot_index_10);
        g_ModelLoadErrorCode = 1;
        Render_UpdateHelper_061();
    } else if (g_ModelLoadErrorCode == 1) {
        Actor_ProcessStep_023(NULL, node->archive_handle_14, node->slot_index_10);
        if (Actor_GetOrSetField_020(dlc_unpack_addr(val_a)) == 2) {
            Render_UpdateHelper_061();
        }
    }
    return 0;
}

s32 Render_ProcessStep_146(void) {
    MichDlcActiveNode *node = dlc_unpack_addr(g_ModelActiveNode);

    if (g_ModelLoadErrorCode == 0) {
        Core_GetOrSetField_006(NULL, node->archive_handle_14, node->slot_index_10);
        g_ModelLoadErrorCode = 1;
        Render_UpdateHelper_061();
    } else if (g_ModelLoadErrorCode == 1) {
        /* TODO: game_protos.h declares Render_GetOrSetField_046(void *obj_a); binary passes val_a ($a0). */
        if (Render_GetOrSetField_046(NULL) == 3) {
            Render_UpdateHelper_061();
        }
    }
    return 0;
}

s32 Render_ProcessStep_147(s32 val_a) {
    MichDlcArchiveHolder *arch = dlc_unpack_addr(val_a);
    MichDlcActiveNode *node = dlc_unpack_addr(g_ModelActiveNode);
    /* TODO: game_protos.h omits item_array ($a1) from Render_ProcessStep_147. */
    u8 *item_bytes = NULL;

    switch (g_ModelLoadErrorCode) {
        case 0: {
            s32 res;

            arch->header_addr = 0;
            res = Core_ProcessStep_063(
                dlc_unpack_addr(node->archive_handle_14),
                node->slot_index_10,
                arch,
                0
            );
            if (res >= 0) {
                node->slot_index_10 = res;
                g_ModelLoadErrorCode = 4;
                Render_UpdateHelper_061();
            }
            break;
        }
        case 4:
            if (Core_UpdateHelper_016(node->slot_index_10) != 0) {
                node->slot_index_10 = Core_GetOrSetField_025(dlc_unpack_addr(arch->header_addr));
                g_ModelLoadErrorCode = 5;
                Render_UpdateHelper_061();
            }
            break;
        case 5: {
            s32 count = node->slot_index_10;
            s32 ready_count = 0;
            s32 i;

            for (i = 0; i < count; i++) {
                void *item = item_bytes + (i * 0x60);
                u32 offset = Archive_GetEntryOffset(dlc_unpack_addr(arch->header_addr), i);

                if (Render_GetOrSetField_046(item) == 0) {
                    Core_GetOrSetField_007(item, (s32)offset);
                } else if (Render_GetOrSetField_046(item) != 3) {
                    continue;
                }
                ready_count++;
            }
            if (ready_count == count) {
                Render_UpdateHelper_061();
            }
            break;
        }
        default:
            break;
    }
    return 0;
}

s32 Render_ProcessStep_148(void) {
    MichDlcActiveNode *node = dlc_unpack_addr(g_ModelActiveNode);

    if (g_ModelLoadErrorCode == 0) {
        if (Audio_GetOrSetField_002(node->slot_index_10) != 0) {
            g_ModelLoadErrorCode = 1;
            Render_UpdateHelper_061();
        }
    } else if (g_ModelLoadErrorCode == 1) {
        if (Audio_UpdateHelper_002(node->slot_index_10) != 0) {
            Render_UpdateHelper_061();
        }
    }
    return 0;
}

void Render_ProcessStep_149(s32 val_a) {
    if (g_ModelLoadErrorCode == 0) {
        if (Anim_GetOrSetField_013(dlc_unpack_addr(val_a)) != 0) {
            Render_ProcessStep_021(dlc_unpack_addr(val_a), 0);
        }
        g_ModelLoadErrorCode = 2;
        Render_UpdateHelper_061();
    } else if (g_ModelLoadErrorCode == 2) {
        if (Anim_GetOrSetField_013(dlc_unpack_addr(val_a)) == 0) {
            Render_UpdateHelper_061();
        }
    }
}

void Render_ProcessStep_150(s32 val_a, s32 val_b) {
    MichDlcArchiveHolder *arch = dlc_unpack_addr(val_a);
    MichDlcModelSlot *slots = dlc_unpack_addr(val_b);

    if (g_ModelLoadErrorCode == 0) {
        s32 count = Core_GetOrSetField_025(dlc_unpack_addr(arch->header_addr));
        s32 i;

        if (count > 0) {
            for (i = 0; i < count; i++) {
                if (Anim_GetOrSetField_013(&slots[i]) != 0) {
                    Render_ProcessStep_021(&slots[i], 0);
                }
            }
            g_ModelLoadErrorCode = 4;
            Render_UpdateHelper_061();
        } else {
            dlc_finish_unload_archive(arch);
        }
    } else if (g_ModelLoadErrorCode == 4) {
        s32 count = Core_GetOrSetField_025(dlc_unpack_addr(arch->header_addr));
        s32 done_count = 0;
        s32 i;

        for (i = 0; i < count; i++) {
            if (Anim_GetOrSetField_013(&slots[i]) == 0) {
                done_count++;
            }
        }
        if (count == done_count) {
            dlc_finish_unload_archive(arch);
        }
    }
}

void Render_ProcessStep_151(s32 val_a) {
    if (g_ModelLoadErrorCode == 0) {
        if (Anim_GetOrSetField_007(dlc_unpack_addr(val_a)) != 0) {
            Anim_ProcessStep_008(dlc_unpack_addr(val_a), 0);
        }
        g_ModelLoadErrorCode = 2;
        Render_UpdateHelper_061();
    } else if (g_ModelLoadErrorCode == 2) {
        if (Anim_GetOrSetField_007(dlc_unpack_addr(val_a)) == 0) {
            Render_UpdateHelper_061();
        }
    }
}

void Render_ProcessStep_152(s32 val_a) {
    if (g_ModelLoadErrorCode == 0) {
        if (Camera_GetOrSetField_002(dlc_unpack_addr(val_a)) != 0) {
            Camera_ProcessStep_021(dlc_unpack_addr(val_a), 0);
        }
        g_ModelLoadErrorCode = 2;
        Render_UpdateHelper_061();
    } else if (g_ModelLoadErrorCode == 2) {
        if (Camera_GetOrSetField_002(dlc_unpack_addr(val_a)) == 0) {
            Render_UpdateHelper_061();
        }
    }
}

void Render_ProcessStep_153(s32 val_a, s32 val_b) {
    MichDlcArchiveHolder *arch = dlc_unpack_addr(val_a);
    MichDlcCameraSlot *slots = dlc_unpack_addr(val_b);

    if (g_ModelLoadErrorCode == 0) {
        s32 count = Core_GetOrSetField_025(dlc_unpack_addr(arch->header_addr));
        s32 i;

        if (count > 0) {
            for (i = 0; i < count; i++) {
                if (Camera_GetOrSetField_002(&slots[i]) != 0) {
                    Camera_ProcessStep_021(&slots[i], 0);
                }
            }
            g_ModelLoadErrorCode = 4;
            Render_UpdateHelper_061();
        } else {
            dlc_finish_unload_archive(arch);
        }
    } else if (g_ModelLoadErrorCode == 4) {
        s32 count = Core_GetOrSetField_025(dlc_unpack_addr(arch->header_addr));
        s32 done_count = 0;
        s32 i;

        for (i = 0; i < count; i++) {
            if (Camera_GetOrSetField_002(&slots[i]) == 0) {
                done_count++;
            }
        }
        if (count == done_count) {
            dlc_finish_unload_archive(arch);
        }
    }
}

void Render_ProcessStep_154(s32 val_a) {
    if (g_ModelLoadErrorCode == 0) {
        if (Render_GetOrSetField_047(dlc_unpack_addr(val_a)) == 3) {
            Actor_ProcessStep_106(dlc_unpack_addr(val_a));
        }
        if (Render_GetOrSetField_047(dlc_unpack_addr(val_a)) == 0) {
            g_ModelLoadErrorCode = 2;
            Render_UpdateHelper_061();
        }
    } else if (g_ModelLoadErrorCode == 2) {
        if (Render_GetOrSetField_047(dlc_unpack_addr(val_a)) == 0) {
            Render_UpdateHelper_061();
        }
    }
}

void Render_ProcessStep_155(s32 val_a) {
    MichDlcArchiveHolder *arch = dlc_unpack_addr(val_a);

    if (g_ModelLoadErrorCode == 0) {
        if (arch->header_addr != 0) {
            Boot_ProcessStep_009(arch->header_addr);
            arch->header_addr = 0;
        }
        g_ModelLoadErrorCode = 2;
        Render_UpdateHelper_061();
    } else if (g_ModelLoadErrorCode == 2) {
        Render_UpdateHelper_061();
    }
}

s32 Render_ProcessStep_156(s32 val_a) {
    MichDlcRigBundle *bundle = dlc_unpack_addr(val_a);
    MichDlcArchiveHolder *arch = dlc_unpack_addr(val_a);

    switch (g_ModelLoadErrorCode) {
        case 0:
            if (Anim_GetOrSetField_013(dlc_unpack_addr(bundle->model_addr)) != 0) {
                Render_ProcessStep_021(dlc_unpack_addr(bundle->model_addr), 0);
            }
            g_ModelLoadErrorCode = 4;
            Render_UpdateHelper_061();
            break;
        case 1:
        case 2:
        case 3:
            Render_UpdateHelper_061();
            break;
        case 4:
            if (Anim_GetOrSetField_013(dlc_unpack_addr(bundle->model_addr)) == 0) {
                if (Anim_GetOrSetField_007(dlc_unpack_addr(bundle->anim_addrs[0])) != 0) {
                    Anim_ProcessStep_008(dlc_unpack_addr(bundle->anim_addrs[0]), 0);
                }
                g_ModelLoadErrorCode = 5;
                Render_UpdateHelper_061();
            }
            break;
        case 5:
            if (Anim_GetOrSetField_007(dlc_unpack_addr(bundle->anim_addrs[0])) == 0) {
                if (Anim_GetOrSetField_007(dlc_unpack_addr(bundle->anim_addrs[1])) != 0) {
                    Anim_ProcessStep_008(dlc_unpack_addr(bundle->anim_addrs[1]), 0);
                }
                g_ModelLoadErrorCode = 6;
                Render_UpdateHelper_061();
            }
            break;
        case 6:
            if (Anim_GetOrSetField_007(dlc_unpack_addr(bundle->anim_addrs[1])) == 0) {
                if (Anim_GetOrSetField_007(dlc_unpack_addr(bundle->anim_addrs[2])) != 0) {
                    Anim_ProcessStep_008(dlc_unpack_addr(bundle->anim_addrs[2]), 0);
                }
                g_ModelLoadErrorCode = 7;
                Render_UpdateHelper_061();
            }
            break;
        case 7:
            if (Anim_GetOrSetField_007(dlc_unpack_addr(bundle->anim_addrs[2])) == 0) {
                if (Anim_GetOrSetField_007(dlc_unpack_addr(bundle->anim_addrs[3])) != 0) {
                    Anim_ProcessStep_008(dlc_unpack_addr(bundle->anim_addrs[3]), 0);
                }
                g_ModelLoadErrorCode = 8;
                Render_UpdateHelper_061();
            }
            break;
        case 8:
            if (Anim_GetOrSetField_007(dlc_unpack_addr(bundle->anim_addrs[3])) == 0) {
                Core_ProcessStep_003(g_RenderBuffer_007);
                if (Camera_GetOrSetField_008(g_RenderBuffer_007) == 0) {
                    g_ModelLoadErrorCode = 9;
                    if (Anim_GetOrSetField_007(dlc_unpack_addr(bundle->anim_addrs[4])) != 0) {
                        Anim_ProcessStep_008(dlc_unpack_addr(bundle->anim_addrs[4]), 0);
                        Render_UpdateHelper_061();
                    } else {
                        g_ModelLoadErrorCode = 10;
                        dlc_finish_unload_archive(arch);
                    }
                }
            }
            break;
        case 9:
            if (Anim_GetOrSetField_007(dlc_unpack_addr(bundle->anim_addrs[4])) == 0) {
                g_ModelLoadErrorCode = 10;
                dlc_finish_unload_archive(arch);
            }
            break;
        case 10:
            dlc_finish_unload_archive(arch);
            break;
        default:
            break;
    }
    return 0;
}

void Render_ProcessStep_157(s32 val_a) {
    MichDlcAltBundle *bundle = dlc_unpack_addr(val_a);
    MichDlcArchiveHolder *arch = dlc_unpack_addr(val_a);

    switch (g_ModelLoadErrorCode) {
        case 0:
            if (Anim_GetOrSetField_013(dlc_unpack_addr(bundle->model_addr)) != 0) {
                Render_ProcessStep_021(dlc_unpack_addr(bundle->model_addr), 0);
            }
            g_ModelLoadErrorCode = 4;
            Render_UpdateHelper_061();
            break;
        case 1:
        case 2:
        case 3:
            Render_UpdateHelper_061();
            break;
        case 4:
            if (Anim_GetOrSetField_013(dlc_unpack_addr(bundle->model_addr)) == 0) {
                if (Anim_GetOrSetField_007(dlc_unpack_addr(bundle->anim_addrs[0])) != 0) {
                    Anim_ProcessStep_008(dlc_unpack_addr(bundle->anim_addrs[0]), 0);
                }
                g_ModelLoadErrorCode = 5;
                Render_UpdateHelper_061();
            }
            break;
        case 5:
            if (Anim_GetOrSetField_007(dlc_unpack_addr(bundle->anim_addrs[0])) == 0) {
                Core_ProcessStep_003(g_RenderBuffer_007);
                if (Camera_GetOrSetField_008(g_RenderBuffer_007) == 0) {
                    if (Anim_GetOrSetField_007(dlc_unpack_addr(bundle->anim_addrs[1])) != 0) {
                        Anim_ProcessStep_008(dlc_unpack_addr(bundle->anim_addrs[1]), 0);
                    }
                    g_ModelLoadErrorCode = 6;
                    Render_UpdateHelper_061();
                }
            }
            break;
        case 6:
            if (Anim_GetOrSetField_007(dlc_unpack_addr(bundle->anim_addrs[1])) == 0) {
                if (Anim_GetOrSetField_007(dlc_unpack_addr(bundle->anim_addrs[2])) != 0) {
                    Anim_ProcessStep_008(dlc_unpack_addr(bundle->anim_addrs[2]), 0);
                }
                g_ModelLoadErrorCode = 7;
                Render_UpdateHelper_061();
            }
            break;
        case 7:
            if (Anim_GetOrSetField_007(dlc_unpack_addr(bundle->anim_addrs[2])) == 0) {
                g_ModelLoadErrorCode = 8;
                dlc_finish_unload_archive(arch);
            }
            break;
        case 8:
            dlc_finish_unload_archive(arch);
            break;
        default:
            break;
    }
}

void Render_ProcessStep_158(s32 val_a) {
    if (g_ModelLoadErrorCode == 0) {
        if (Render_GetOrSetField_048(dlc_unpack_addr(val_a)) == 3) {
            Actor_ProcessStep_084(val_a);
        }
        g_ModelLoadErrorCode = 2;
        Render_UpdateHelper_061();
    } else if (g_ModelLoadErrorCode == 2) {
        if (Render_GetOrSetField_048(dlc_unpack_addr(val_a)) == 0) {
            Render_UpdateHelper_061();
        }
    }
}

void Render_ProcessStep_159(s32 val_a) {
    if (g_ModelLoadErrorCode == 0) {
        if (Render_GetOrSetField_049(dlc_unpack_addr(val_a)) == 3) {
            Actor_ProcessStep_093(val_a);
        }
        g_ModelLoadErrorCode = 2;
        Render_UpdateHelper_061();
    } else if (g_ModelLoadErrorCode == 2) {
        if (Render_GetOrSetField_049(dlc_unpack_addr(val_a)) == 0) {
            Render_UpdateHelper_061();
        }
    }
}

void Render_ProcessStep_160(s32 val_a) {
    if (g_ModelLoadErrorCode == 0) {
        if (Actor_GetOrSetField_011(dlc_unpack_addr(val_a)) >= 2) {
            Actor_ProcessStep_011(val_a);
        }
        g_ModelLoadErrorCode = 2;
        Render_UpdateHelper_061();
    } else if (g_ModelLoadErrorCode == 2) {
        if (Actor_GetOrSetField_011(dlc_unpack_addr(val_a)) == 0) {
            Render_UpdateHelper_061();
        }
    }
}

void Render_ProcessStep_161(s32 val_a) {
    if (g_ModelLoadErrorCode == 0) {
        if (Actor_GetOrSetField_023(dlc_unpack_addr(val_a)) >= 2) {
            Actor_UpdateHelper_009(val_a);
        }
        g_ModelLoadErrorCode = 2;
        Render_UpdateHelper_061();
    } else if (g_ModelLoadErrorCode == 2) {
        if (Actor_GetOrSetField_023(dlc_unpack_addr(val_a)) == 0) {
            Render_UpdateHelper_061();
        }
    }
}

void Render_ProcessStep_162(s32 val_a) {
    if (g_ModelLoadErrorCode == 0) {
        if (Actor_GetOrSetField_018(dlc_unpack_addr(val_a)) >= 2) {
            Actor_ProcessStep_015(dlc_unpack_addr(val_a));
        }
        g_ModelLoadErrorCode = 2;
        Render_UpdateHelper_061();
    } else if (g_ModelLoadErrorCode == 2) {
        if (Actor_GetOrSetField_018(dlc_unpack_addr(val_a)) == 0) {
            Render_UpdateHelper_061();
        }
    }
}
