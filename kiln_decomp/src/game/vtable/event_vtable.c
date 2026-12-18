/* Event vtable callbacks for audio cue dispatch and menu step handling. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "sdk/ee_sdk.h"
#include "game_protos.h"
#include "vtable/event_vtable.h"

static s32 Vtable_DispatchAudioCue(s32 cue_id) {
    s32 work_addr = Field_GetOrSetField_015((s32)(uintptr_t)g_MenuRenderWork);
    MichEventVtableWork *work = (MichEventVtableWork *)(uintptr_t)work_addr;

    if (Audio_UpdateHelper_046(work->audio_handle, cue_id) != 0) {
        return 0;
    }
    if (Actor_UpdateHelper_035(work->audio_handle) == 0) {
        MichEventAudioTarget *target = (MichEventAudioTarget *)(uintptr_t)work->audio_handle;
        Audio_UpdateHelper_045(target, cue_id);
    } else {
        Audio_ProcessStep_064(work->audio_handle, cue_id);
    }
    return 1;
}

s32 Vtable_ReturnZeroOrVoid_074(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_075(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_076(void) {
    return 0;
}

s32 Vtable_DestroyOrDispatch_002(void) {
    return Vtable_DispatchAudioCue(0x19F);
}

s32 Vtable_DestroyOrDispatch_003(void) {
    Menu_ProcessStep_019(g_VtableBuffer_001, 0xA, 0x7);
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_077(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_078(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_079(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_080(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_081(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_082(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_083(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_084(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_085(void) {
    return 0;
}

s32 Vtable_DestroyOrDispatch_004(void) {
    Menu_ProcessStep_019(g_VtableBuffer_001, 0xA, 0xD);
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_086(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_087(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_088(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_089(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_090(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_091(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_092(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_093(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_094(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_095(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_096(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_097(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_098(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_099(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_100(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_101(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_102(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_103(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_104(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_105(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_106(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_107(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_108(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_109(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_110(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_111(void) {
    return 0;
}

s32 Vtable_DestroyOrDispatch_005(void) {
    return Vtable_DispatchAudioCue(0x137);
}

s32 Vtable_ReturnZeroOrVoid_112(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_113(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_114(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_115(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_116(void) {
    return 0;
}

s32 Vtable_DestroyOrDispatch_006(void) {
    return Vtable_DispatchAudioCue(0x147);
}

s32 Vtable_ReturnZeroOrVoid_117(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_118(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_119(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_120(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_121(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_122(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_123(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_124(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_125(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_126(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_127(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_128(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_129(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_130(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_131(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_132(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_133(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_134(void) {
    return 0;
}

s32 Vtable_DestroyOrDispatch_007(void) {
    return Vtable_DispatchAudioCue(0x6F);
}

s32 Vtable_ReturnZeroOrVoid_135(void) {
    return 0;
}

s32 Vtable_DestroyOrDispatch_008(void) {
    return Vtable_DispatchAudioCue(0xC2);
}

s32 Vtable_ReturnZeroOrVoid_136(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_137(void) {
    return 0;
}

s32 Vtable_DestroyOrDispatch_009(void) {
    return Vtable_DispatchAudioCue(0x84);
}

s32 Vtable_ReturnZeroOrVoid_138(void) {
    return 0;
}

s32 Vtable_DestroyOrDispatch_010(void) {
    return Vtable_DispatchAudioCue(0x73);
}

s32 Vtable_ReturnZeroOrVoid_139(void) {
    return 0;
}
