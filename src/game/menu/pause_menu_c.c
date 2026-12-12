/* Pause menu task registration and state flag accessors. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "sdk/ee_sdk.h"
#include "game_protos.h"
#include "menu/pause_menu_c.h"

s32 Menu_UpdateHelper_002(void) {
    g_MenuGpState_004 = 1;
    AmbientGlobals_SetRgb(0, 0, 0);
    /* TODO: game_protos.h declares Core_UpdateHelper_039(void); binary passes (Menu_ConfigMenuLoop_001, 0, 4, 0, 0). */
    g_MenuGpState_006 = Core_UpdateHelper_039();
    return g_MenuGpState_006;
}

s32 Menu_GetOrSetField_002(void) {
    return (s32)g_MenuGpState_004;
}

s32 Menu_GetOrSetField_003(void) {
    return (s32)g_MenuGpState_005;
}

s32 Menu_GetOrSetField_004(void) {
    g_MenuGpState_005 = 0;
    return 0;
}
