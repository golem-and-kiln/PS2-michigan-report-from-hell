/* Title configuration task launcher and active state query. */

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
#include "menu/title_config.h"

s32 Menu_UpdateHelper_001(void) {
    g_MenuGpState_003 = 1U;
    AmbientGlobals_SetRgb(0U, 0U, 0U);
    /* TODO: game_protos.h declares Core_UpdateHelper_039(void); binary passes (Menu_VideoModeBootScreen_001, 0, 1, 0, 0). */
    return Core_UpdateHelper_039();
}

s32 Menu_GetOrSetField_001(void) {
    return (s32)g_MenuGpState_003;
}
