#ifndef FIELD_NAV_GRID_H
#define FIELD_NAV_GRID_H

#include "common.h"
#include "field/door_interact.h"

typedef enum MichFieldRunnerState {
    RUNNER_STATE_00 = 0,
    RUNNER_STATE_01 = 1,
    RUNNER_STATE_02 = 2,
    RUNNER_STATE_03 = 3,
    RUNNER_STATE_04 = 4,
    RUNNER_STATE_05 = 5,
    RUNNER_STATE_06 = 6,
    RUNNER_STATE_07 = 7,
    RUNNER_STATE_08 = 8,
    RUNNER_STATE_09 = 9,
    RUNNER_STATE_10 = 10,
    RUNNER_STATE_11 = 11,
    RUNNER_STATE_12 = 12,
    RUNNER_STATE_13 = 13,
    RUNNER_STATE_14 = 14,
    RUNNER_STATE_15 = 15,
    RUNNER_STATE_16 = 16,
    RUNNER_STATE_17 = 17,
    RUNNER_STATE_18 = 18,
    RUNNER_STATE_19 = 19,
    RUNNER_STATE_20 = 20,
    RUNNER_STATE_21 = 21,
    RUNNER_STATE_22 = 22,
    RUNNER_STATE_23 = 23,
    RUNNER_STATE_24 = 24,
    RUNNER_STATE_25 = 25
} MichFieldRunnerState;

typedef enum MichFieldEventCode {
    FIELD_EVENT_01 = 1,
    FIELD_EVENT_02 = 2,
    FIELD_EVENT_03 = 3,
    FIELD_EVENT_04 = 4,
    FIELD_EVENT_05 = 5,
    FIELD_EVENT_06 = 6,
    FIELD_EVENT_07 = 7,
    FIELD_EVENT_08 = 8,
    FIELD_EVENT_09 = 9,
    FIELD_EVENT_10 = 10,
    FIELD_EVENT_11 = 11,
    FIELD_EVENT_12 = 12,
    FIELD_EVENT_13 = 13,
    FIELD_EVENT_14 = 14,
    FIELD_EVENT_15 = 15
} MichFieldEventCode;

typedef enum MichStagePollResult {
    STAGE_POLL_02 = 2,
    STAGE_POLL_03 = 3,
    STAGE_POLL_04 = 4,
    STAGE_POLL_05 = 5,
    STAGE_POLL_06 = 6,
    STAGE_POLL_07 = 7,
    STAGE_POLL_08 = 8,
    STAGE_POLL_10 = 10
} MichStagePollResult;

typedef enum MichResultsSubPhase {
    RESULTS_PHASE_0 = 0,
    RESULTS_PHASE_1 = 1,
    RESULTS_PHASE_2 = 2,
    RESULTS_PHASE_3 = 3
} MichResultsSubPhase;

typedef enum MichDebugSlotMode {
    DEBUG_SLOT_MODE_1 = 1,
    DEBUG_SLOT_MODE_4 = 4,
    DEBUG_SLOT_MODE_7 = 7,
    DEBUG_SLOT_MODE_9 = 9
} MichDebugSlotMode;

typedef struct MichFieldSub0010 {
    u8 reserved_00[0x5408];
    s32 area_id_5408;
} MichFieldSub0010;

typedef struct MichFieldWorkD230 {
    u8 reserved_00[0x2524];
    s32 audio_bank_2524;
} MichFieldWorkD230;

typedef struct MichFieldNavGridCell {
    s32 words[3];
} MichFieldNavGridCell;

typedef struct MichFieldNavGrid {
    s32 grid_state_00;
    s32 grid_sub_04;
    s32 tail_count_08;
    MichFieldNavGridCell cells_0c[7][3];
    s32 tail_words_108[8];
    u8 active_128;
    u8 reserved_129[3];
} MichFieldNavGrid;

STATIC_ASSERT(offsetof(MichFieldSub0010, area_id_5408) == 0x5408, "MichFieldSub0010 area_id_5408 mismatch");
STATIC_ASSERT(offsetof(MichFieldWorkD230, audio_bank_2524) == 0x2524, "MichFieldWorkD230 audio_bank_2524 mismatch");
STATIC_ASSERT(offsetof(MichFieldNavGrid, tail_words_108) == 0x108, "MichFieldNavGrid tail_words_108 mismatch");
STATIC_ASSERT(offsetof(MichFieldNavGrid, active_128) == 0x128, "MichFieldNavGrid active_128 mismatch");
STATIC_ASSERT(sizeof(MichFieldNavGrid) == 0x12C, "MichFieldNavGrid size mismatch");

#endif
