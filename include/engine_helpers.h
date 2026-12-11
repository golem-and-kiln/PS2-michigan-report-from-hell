#ifndef ENGINE_HELPERS_H
#define ENGINE_HELPERS_H

#include "common.h"
#include "types/all_types.h"
#include "globals.h"

void AmbientGlobals_SetRgb(u8 red, u8 green, u8 blue);
void GlobalBuffers_SwapActivePair(void);
void *RegistrySlot_FindById(u32 entry_id);
s32 ModelHandle_SetActiveBit(MichModelHandle *handle, u32 active_flag);
void DrawColorGlobals_SetRgba(u8 red, u8 green, u8 blue, u8 alpha);
void DrawOriginGlobals_SetSubpixelPos(s32 pos_x, s32 pos_y);
s32 AnimationBank_GetRecordCount(const MichAnimationBank *bank);
s32 ZoneGateList_IsGateLocked(const MichZoneGateList *gate_list, u32 gate_index);
s32 NavGrid_GetCurrentAttribute(const MichNavGrid *grid);
void *AnimationBank_GetRecord(const MichAnimationBank *bank, s32 record_index);
void FrameRange_InitDefault(MichFrameRange *range, u32 target_id);
s32 EquipSlots_HasAnyAssigned(const MichEquipSlots *equip_slots);

#endif /* ENGINE_HELPERS_H */
