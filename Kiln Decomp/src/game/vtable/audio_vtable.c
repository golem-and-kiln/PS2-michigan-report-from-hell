/* Audio vtable zero stubs and audio event flag dispatcher. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "sdk/ee_sdk.h"
#include "game_protos.h"
#include "vtable/audio_vtable.h"

static s32 AudioVtable_DispatchEventFlag(s32 flag_id) {
    MichAudioVtableAddr addr_conv;
    MichAudioVtableWork *work;
    s32 target_handle;

    addr_conv.raw_addr = (uintptr_t)(u32)Field_GetOrSetField_015((s32)(uintptr_t)g_MenuRenderWork);
    work = addr_conv.raw_ptr;
    target_handle = work->target_handle;
    if (Audio_UpdateHelper_046(target_handle, flag_id) != 0) {
        return 0;
    }
    if (Actor_UpdateHelper_035(target_handle) == 0) {
        addr_conv.raw_addr = (uintptr_t)(u32)target_handle;
        Audio_UpdateHelper_045(addr_conv.raw_ptr, flag_id);
    } else {
        Audio_ProcessStep_064(target_handle, flag_id);
    }
    return 1;
}

s32 Vtable_ReturnZeroOrVoid_338(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_339(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_340(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_341(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_342(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_343(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_344(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_345(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_346(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_347(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_348(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_349(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_350(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_351(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_352(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_353(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_354(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_355(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_356(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_357(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_358(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_359(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_360(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_361(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_362(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_363(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_364(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_365(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_366(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_367(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_368(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_369(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_370(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_371(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_372(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_373(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_374(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_375(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_376(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_377(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_378(void) { return 0; }

s32 Vtable_DestroyOrDispatch_038(void) {
    return AudioVtable_DispatchEventFlag(0x80);
}

s32 Vtable_ReturnZeroOrVoid_379(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_380(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_381(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_382(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_383(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_384(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_385(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_386(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_387(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_388(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_389(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_390(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_391(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_392(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_393(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_394(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_395(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_396(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_397(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_398(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_399(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_400(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_401(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_402(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_403(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_404(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_405(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_406(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_407(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_408(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_409(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_410(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_411(void) { return 0; }
