/* Core input navigation, scene grid, task queue, and voice slot helpers. */
#include "common.h"
#include "subsystems.h"

s32 PadInput_ReadMenuDirection(void) {
    s32 axis_x = g_ActivePadState->stick_axis_x;
    s32 axis_y = g_ActivePadState->stick_axis_y;

    if (axis_x >= -64 && axis_x <= 64 && axis_y >= -64 && axis_y <= 64) {
        g_MenuStickHeldX = 0;
        g_MenuStickHeldY = 0;
        return 0;
    }
    if (axis_x < -64) {
        if (g_MenuStickHeldX != 0) {
            return 5;
        }
        g_MenuStickHeldX = axis_x;
        return 1;
    }
    if (axis_x > 64) {
        if (g_MenuStickHeldX != 0) {
            return 6;
        }
        g_MenuStickHeldX = axis_x;
        return 2;
    }
    if (axis_y > 64) {
        if (g_MenuStickHeldY != 0) {
            return 8;
        }
        g_MenuStickHeldY = axis_y;
        return 4;
    }
    if (axis_y < -64) {
        if (g_MenuStickHeldY != 0) {
            return 7;
        }
        g_MenuStickHeldY = axis_y;
        return 3;
    }
    return 0;
}

s32 SceneGrid_SetChannelEnabled(s32 group_index, s32 channel_index, u8 enabled_flag) {
    MichSceneChannel *channel = &g_SceneGrid.groups[group_index].channels[channel_index];

    if (enabled_flag == 1) {
        channel->is_enabled = 1;
    } else {
        channel->is_enabled = 0;
        channel->state_primary = 0;
        channel->state_secondary = 0;
    }
    return 1;
}

void TaskQueue_MarkCompletedLists(void) {
    MichTaskNode *node;

    if (g_TaskQueueActiveFlag == 0) {
        return;
    }
    node = g_TaskActiveListHead;
    while (node != NULL) {
        if (node->task_state >= 4) {
            node->task_state = 5;
            node = node->next_node;
        }
    }
    if (g_TaskQueueActiveFlag == 0) {
        return;
    }
    node = g_TaskDeferredListHead;
    while (node != NULL) {
        if (node->task_state >= 4) {
            node->task_state = 5;
            node = node->next_node;
        }
    }
}

void SubtitleGlobals_ResetState(void) {
    g_SaveFlowChannelD = 0;
    g_SaveFlowChannelE = 0;
    g_SaveFlowChannelF = 0;
    g_SaveFlowChannelC = 0;
    g_SaveFlowChannelA = 0;
    g_SaveFlowChannelB = 0;
    g_SaveSubtitleActiveFlag = 0;
}

void TaskList_PushFront(MichTaskNode *node) {
    if (g_TaskFreeListHead != NULL) {
        node->prev_node = NULL;
        node->next_node = g_TaskFreeListHead;
        g_TaskFreeListHead = node;
    } else {
        g_TaskFreeListHead = node;
        node->prev_node = NULL;
        g_TaskFreeListHead->next_node = NULL;
    }
}

void RenderModeFlags_SetGroup(s32 enabled) {
    u32 mask = 0x00034001U;

    if (enabled != 0) {
        g_RenderModeFlags |= mask;
    } else {
        g_RenderModeFlags &= ~mask;
    }
}

s32 VoiceSlot_IsActive(s32 slot_index) {
    return g_VoiceSlots[slot_index].is_active;
}

void QueueLink_PushBack(MichQueueLinkNode *node) {
    if (g_QueueLinkHead != NULL) {
        g_QueueLinkTail->next_node = node;
        node->prev_node = g_QueueLinkTail;
        g_QueueLinkTail = node;
    } else {
        g_QueueLinkHead = node;
        g_QueueLinkTail = node;
    }
}

void EffectList_PushFront(MichEffectNode *node) {
    if (g_EffectListHead != NULL) {
        node->prev_node = NULL;
        node->next_node = g_EffectListHead;
        g_EffectListHead = node;
    } else {
        g_EffectListHead = node;
        node->prev_node = NULL;
        g_EffectListHead->next_node = NULL;
    }
}

s32 VoiceSlot_Activate(s32 slot_index, s32 primary_param, s32 secondary_param) {
    if (g_VoiceSlotLocks[slot_index] != 0) {
        return -1;
    }
    g_VoiceSlots[slot_index].is_active = 1;
    g_VoiceSlots[slot_index].secondary_param = secondary_param;
    g_VoiceSlots[slot_index].primary_param = primary_param;
    return 0;
}
