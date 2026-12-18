#ifndef MATH_AND_DATA_H
#define MATH_AND_DATA_H

#include "common.h"
#include "types/all_types.h"
#include "globals.h"

u32 ResourceHandle_GetSlotValue(const MichResourceHandle *handle, s32 slot_index);
void MichMat44_SetIdentity(MichMat44 *matrix);
s32 FlagBitset_TestBit(const MichFlagBitset *bitset, s32 bit_index);
void AudioRouter_SetActiveChannel(MichAudioRouter *router, s32 channel_id);
s32 ScenarioProgress_IsPhaseActive(const MichScenarioProgress *progress);
void TintChannel_SetRgb(MichTintChannel *channel, u8 red, u8 green, u8 blue);
s32 CameraUnit_IsFlagBit3Set(const MichCameraUnit *camera);
s32 EventTrack_SetTargetId(MichEventTrack *track, s16 target_id);
u32 ViewportBuffer_GetPrimaryValue(const MichViewportBuffer *viewport);
void FlagBitset_ClearBit(MichFlagBitset *bitset, s32 bit_index);
u32 ViewportBuffer_GetSecondaryValue(const MichViewportBuffer *viewport);
void EventTrack_SetEnabledFlag(MichEventTrack *track, u32 enabled);

#endif /* MATH_AND_DATA_H */
