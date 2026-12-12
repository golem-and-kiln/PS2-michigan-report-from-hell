/* Core engine state, registry, model handle, and navigation grid helpers. */
#include "common.h"
#include "engine_helpers.h"

void AmbientGlobals_SetRgb(u8 red, u8 green, u8 blue) {
    g_AmbientColorR = red;
    g_AmbientColorG = green;
    g_AmbientColorB = blue;
}

void GlobalBuffers_SwapActivePair(void) {
    u32 previous_primary = g_ActiveBufferPrimary;

    g_ActiveBufferPrimary = g_ActiveBufferSecondary;
    g_ActiveBufferSecondary = previous_primary;
}

void *RegistrySlot_FindById(u32 entry_id) {
    s32 i;

    for (i = 0; i < 16; i++) {
        if (g_RegistrySlots[i].entry_id == entry_id) {
            return &g_RegistrySlots[i];
        }
    }
    return NULL;
}

s32 ModelHandle_SetActiveBit(MichModelHandle *handle, u32 active_flag) {
    MichModelSlotTable *table;
    u32 updated_flags;

    if (handle->load_status != 1) {
        return -1;
    }
    table = handle->slot_table;
    updated_flags = (table->table_flags & ~1U) | (active_flag & 1U);
    table->table_flags = updated_flags;
    return (s32)(updated_flags & 1U);
}

void DrawColorGlobals_SetRgba(u8 red, u8 green, u8 blue, u8 alpha) {
    g_DrawColorR = red;
    g_DrawColorG = green;
    g_DrawColorB = blue;
    g_DrawColorA = alpha;
}

void DrawOriginGlobals_SetSubpixelPos(s32 pos_x, s32 pos_y) {
    g_DrawOriginX = (s32)((u32)pos_x << 4);
    g_DrawOriginY = (s32)((u32)pos_y << 4);
}

s32 AnimationBank_GetRecordCount(const MichAnimationBank *bank) {
    if (bank->load_status != 1) {
        return -1;
    }
    return (s32)bank->anim_set->record_count;
}

s32 ZoneGateList_IsGateLocked(const MichZoneGateList *gate_list, u32 gate_index) {
    if (gate_index >= gate_list->gate_count) {
        return 1;
    }
    return gate_list->gates[gate_index].is_locked != 0;
}

s32 NavGrid_GetCurrentAttribute(const MichNavGrid *grid) {
    s32 cell_index;

    if (grid->cells == NULL) {
        return -1;
    }
    cell_index = grid->cursor_col + (grid->row_stride * (s32)grid->cursor_row);
    return grid->cells[cell_index].cell_attribute;
}

void *AnimationBank_GetRecord(const MichAnimationBank *bank, s32 record_index) {
    MichAnimationSet *anim_set;

    if (bank->load_status != 1) {
        return NULL;
    }
    if (record_index < 0) {
        return NULL;
    }
    anim_set = bank->anim_set;
    if (record_index >= (s32)anim_set->record_count) {
        return NULL;
    }
    return &anim_set->records[record_index];
}

void FrameRange_InitDefault(MichFrameRange *range, u32 target_id) {
    range->target_id = target_id;
    range->start_frame = 0;
    range->end_frame = 31;
    range->active_flag = 1;
}

s32 EquipSlots_HasAnyAssigned(const MichEquipSlots *equip_slots) {
    return (equip_slots->primary_slot != -2) || (equip_slots->secondary_slot != -2);
}
