#ifndef TYPES_AUDIO_H
#define TYPES_AUDIO_H

#include "common.h"

typedef struct MichAudioRouter {
    u8 channel_storage[0xA854];
    s32 active_channel_id;
} MichAudioRouter;

typedef struct MichVoiceSlot {
    s16 is_active;
    u16 slot_padding;
    s32 secondary_param;
    s32 primary_param;
    u8 slot_payload[0x20];
} MichVoiceSlot;

STATIC_ASSERT(offsetof(MichAudioRouter, active_channel_id) == 0xA854, "MichAudioRouter active_channel_id mismatch");
STATIC_ASSERT(sizeof(MichAudioRouter) == 0xA858, "MichAudioRouter size mismatch");
STATIC_ASSERT(offsetof(MichVoiceSlot, secondary_param) == 0x04, "MichVoiceSlot secondary_param mismatch");
STATIC_ASSERT(offsetof(MichVoiceSlot, primary_param) == 0x08, "MichVoiceSlot primary_param mismatch");
STATIC_ASSERT(sizeof(MichVoiceSlot) == 0x2C, "MichVoiceSlot size mismatch");

#endif /* TYPES_AUDIO_H */
