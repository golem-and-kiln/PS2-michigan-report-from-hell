/* Object vtable callbacks for menu step dispatch and audio cue handling. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "sdk/ee_sdk.h"
#include "game_protos.h"
#include "vtable/object_vtable.h"

static s32 Vtable_DispatchAudioCue(s32 cue_id) {
    s32 work_addr = Field_GetOrSetField_015((s32)(uintptr_t)g_MenuRenderWork);
    MichObjectVtableWork *work = (MichObjectVtableWork *)(uintptr_t)work_addr;

    if (Audio_UpdateHelper_046(work->audio_handle, cue_id) != 0) {
        return 0;
    }
    if (Actor_UpdateHelper_035(work->audio_handle) == 0) {
        MichObjectAudioTarget *target = (MichObjectAudioTarget *)(uintptr_t)work->audio_handle;
        Audio_UpdateHelper_045(target, cue_id);
    } else {
        Audio_ProcessStep_064(work->audio_handle, cue_id);
    }
    return 1;
}

s32 Vtable_ReturnZeroOrVoid_485(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_486(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_487(void) {
    return 0;
}

s32 Vtable_DestroyOrDispatch_041(void) {
    Menu_ProcessStep_019(g_VtableBuffer_001, 5, 4);
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_488(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_489(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_490(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_491(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_492(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_493(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_494(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_495(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_496(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_497(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_498(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_499(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_500(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_501(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_502(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_503(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_504(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_505(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_506(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_507(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_508(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_509(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_510(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_511(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_512(void) {
    return 0;
}

s32 Vtable_DestroyOrDispatch_042(void) {
    return Vtable_DispatchAudioCue(0x329);
}

s32 Vtable_ReturnZeroOrVoid_513(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_514(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_515(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_516(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_517(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_518(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_519(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_520(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_521(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_522(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_523(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_524(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_525(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_526(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_527(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_528(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_529(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_530(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_531(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_532(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_533(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_534(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_535(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_536(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_537(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_538(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_539(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_540(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_541(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_542(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_543(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_544(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_545(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_546(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_547(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_548(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_549(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_550(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_551(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_552(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_553(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_554(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_555(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_556(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_557(void) {
    return 0;
}
