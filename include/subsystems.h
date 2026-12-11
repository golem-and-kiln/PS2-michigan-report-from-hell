#ifndef SUBSYSTEMS_H
#define SUBSYSTEMS_H

#include "common.h"
#include "types/all_types.h"
#include "globals.h"

s32 PadInput_ReadMenuDirection(void);
s32 SceneGrid_SetChannelEnabled(s32 group_index, s32 channel_index, u8 enabled_flag);
void TaskQueue_MarkCompletedLists(void);
void SubtitleGlobals_ResetState(void);
void TaskList_PushFront(MichTaskNode *node);
void RenderModeFlags_SetGroup(s32 enabled);
s32 VoiceSlot_IsActive(s32 slot_index);
void QueueLink_PushBack(MichQueueLinkNode *node);
void EffectList_PushFront(MichEffectNode *node);
s32 VoiceSlot_Activate(s32 slot_index, s32 primary_param, s32 secondary_param);

#endif /* SUBSYSTEMS_H */
