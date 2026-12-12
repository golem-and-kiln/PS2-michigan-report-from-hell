/* Scene vtable callbacks for audio cue dispatch and no-op stubs. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "sdk/ee_sdk.h"
#include "game_protos.h"
#include "vtable/scene_vtable.h"

static s32 Vtable_DispatchAudioCue(s32 cue_id) {
    s32 work_addr = Field_GetOrSetField_015((s32)(uintptr_t)g_MenuRenderWork);
    MichSceneVtableWork *work = (MichSceneVtableWork *)(uintptr_t)work_addr;

    if (Audio_UpdateHelper_046(work->audio_handle, cue_id) != 0) {
        return 0;
    }
    if (Actor_UpdateHelper_035(work->audio_handle) == 0) {
        MichSceneAudioTarget *target = (MichSceneAudioTarget *)(uintptr_t)work->audio_handle;
        Audio_UpdateHelper_045(target, cue_id);
    } else {
        Audio_ProcessStep_064(work->audio_handle, cue_id);
    }
    return 1;
}

s32 Vtable_DestroyOrDispatch_028(void) {
    return Vtable_DispatchAudioCue(0x17B);
}

s32 Vtable_DestroyOrDispatch_029(void) {
    return Vtable_DispatchAudioCue(0x17C);
}

s32 Vtable_ReturnZeroOrVoid_198(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_199(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_200(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_201(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_202(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_203(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_204(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_205(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_206(void) {
    return 0;
}

s32 Vtable_DestroyOrDispatch_030(void) {
    return Vtable_DispatchAudioCue(0x17A);
}

s32 Vtable_ReturnZeroOrVoid_207(void) {
    return 0;
}

s32 Vtable_DestroyOrDispatch_031(void) {
    return Vtable_DispatchAudioCue(0x17F);
}

s32 Vtable_ReturnZeroOrVoid_208(void) {
    return 0;
}

s32 Vtable_DestroyOrDispatch_032(void) {
    return Vtable_DispatchAudioCue(0x17F);
}

s32 Vtable_ReturnZeroOrVoid_209(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_210(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_211(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_212(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_213(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_214(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_215(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_216(void) {
    return 0;
}

s32 Vtable_DestroyOrDispatch_033(void) {
    return Vtable_DispatchAudioCue(0x17F);
}

s32 Vtable_ReturnZeroOrVoid_217(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_218(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_219(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_220(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_221(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_222(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_223(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_224(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_225(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_226(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_227(void) {
    return 0;
}

s32 Vtable_DestroyOrDispatch_034(void) {
    return Vtable_DispatchAudioCue(0x17F);
}

s32 Vtable_ReturnZeroOrVoid_228(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_229(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_230(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_231(void) {
    return 0;
}

s32 Vtable_DestroyOrDispatch_035(void) {
    return Vtable_DispatchAudioCue(0x17F);
}

s32 Vtable_ReturnZeroOrVoid_232(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_233(void) {
    return 0;
}

s32 Vtable_DestroyOrDispatch_036(void) {
    return Vtable_DispatchAudioCue(0x17F);
}

s32 Vtable_ReturnZeroOrVoid_234(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_235(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_236(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_237(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_238(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_239(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_240(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_241(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_242(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_243(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_244(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_245(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_246(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_247(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_248(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_249(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_250(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_251(void) {
    return 0;
}

s32 Vtable_DestroyOrDispatch_037(void) {
    return Vtable_DispatchAudioCue(0x131);
}

s32 Vtable_ReturnZeroOrVoid_252(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_253(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_254(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_255(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_256(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_257(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_258(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_259(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_260(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_261(void) {
    return 0;
}

s32 Vtable_ReturnZeroOrVoid_262(void) {
    return 0;
}
