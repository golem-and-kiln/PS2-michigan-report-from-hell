/* Core matrix, bitset, resource handle, and data accessor helpers. */
#include "common.h"
#include "math_and_data.h"

u32 ResourceHandle_GetSlotValue(const MichResourceHandle *handle, s32 slot_index) {
    const MichSlotTable *table;

    if (handle->load_status != 1) {
        return 0;
    }
    if (slot_index < 0) {
        return 0;
    }
    table = handle->slot_table;
    if (slot_index >= (s32)table->slot_count) {
        return 0;
    }
    return table->slot_values[slot_index];
}

void MichMat44_SetIdentity(MichMat44 *matrix) {
    matrix->cells[0][0] = 1.0f;
    matrix->cells[0][1] = 0.0f;
    matrix->cells[0][2] = 0.0f;
    matrix->cells[0][3] = 0.0f;
    matrix->cells[1][0] = 0.0f;
    matrix->cells[1][1] = 1.0f;
    matrix->cells[1][2] = 0.0f;
    matrix->cells[1][3] = 0.0f;
    matrix->cells[2][0] = 0.0f;
    matrix->cells[2][1] = 0.0f;
    matrix->cells[2][2] = 1.0f;
    matrix->cells[2][3] = 0.0f;
    matrix->cells[3][0] = 0.0f;
    matrix->cells[3][1] = 0.0f;
    matrix->cells[3][2] = 0.0f;
    matrix->cells[3][3] = 1.0f;
}

s32 FlagBitset_TestBit(const MichFlagBitset *bitset, s32 bit_index) {
    s32 byte_index;
    u32 bit_shift;
    u32 bit_mask;

    if (bit_index >= 0x4650) {
        return 0;
    }
    byte_index = bit_index / 8;
    bit_shift = (u32)(bit_index % 8) & 0x1FU;
    bit_mask = 1U << bit_shift;
    return (bitset->flag_bits[byte_index] & bit_mask) != 0;
}

void AudioRouter_SetActiveChannel(MichAudioRouter *router, s32 channel_id) {
    router->active_channel_id = channel_id;
}

s32 ScenarioProgress_IsPhaseActive(const MichScenarioProgress *progress) {
    return progress->current_phase == 1;
}

void TintChannel_SetRgb(MichTintChannel *channel, u8 red, u8 green, u8 blue) {
    channel->color_red = red;
    channel->color_green = green;
    channel->color_blue = blue;
}

s32 CameraUnit_IsFlagBit3Set(const MichCameraUnit *camera) {
    return (camera->status_flags & 0x8U) != 0;
}

s32 EventTrack_SetTargetId(MichEventTrack *track, s16 target_id) {
    track->target_id = target_id;
    track->dirty_flag = 1;
    return 1;
}

u32 ViewportBuffer_GetPrimaryValue(const MichViewportBuffer *viewport) {
    return viewport->primary_value;
}

void FlagBitset_ClearBit(MichFlagBitset *bitset, s32 bit_index) {
    s32 byte_index;
    u32 bit_shift;
    u8 clear_mask;

    if (bit_index >= 0x4650) {
        return;
    }
    byte_index = bit_index / 8;
    bit_shift = (u32)(bit_index % 8) & 0x1FU;
    clear_mask = (u8)(~(1U << bit_shift));
    bitset->flag_bits[byte_index] &= clear_mask;
}

u32 ViewportBuffer_GetSecondaryValue(const MichViewportBuffer *viewport) {
    return viewport->secondary_value;
}

void EventTrack_SetEnabledFlag(MichEventTrack *track, u32 enabled) {
    track->track_flags = (u16)(((u32)track->track_flags & ~0x0002U) | ((enabled & 1U) << 1));
}
