/* Effect vtable zero stubs and effect event flag dispatchers. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "sdk/ee_sdk.h"
#include "game_protos.h"
#include "vtable/effect_vtable.h"

static s32 EffectVtable_DispatchEventFlag(s32 flag_id) {
    MichEffectVtableAddr addr_conv;
    MichEffectVtableWork *work;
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

s32 Vtable_ReturnZeroOrVoid_140(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_141(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_142(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_143(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_144(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_145(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_146(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_147(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_148(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_149(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_150(void) { return 0; }
s32 Vtable_DestroyOrDispatch_011(void) { return EffectVtable_DispatchEventFlag(0xA4); }
s32 Vtable_ReturnZeroOrVoid_151(void) { return 0; }
s32 Vtable_DestroyOrDispatch_012(void) { return EffectVtable_DispatchEventFlag(0xA4); }
s32 Vtable_ReturnZeroOrVoid_152(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_153(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_154(void) { return 0; }
s32 Vtable_DestroyOrDispatch_013(void) { return EffectVtable_DispatchEventFlag(0xB1); }
s32 Vtable_DestroyOrDispatch_014(void) { return EffectVtable_DispatchEventFlag(0x73); }
s32 Vtable_ReturnZeroOrVoid_155(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_156(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_157(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_158(void) { return 0; }
s32 Vtable_DestroyOrDispatch_015(void) { return EffectVtable_DispatchEventFlag(0xC7); }
s32 Vtable_ReturnZeroOrVoid_159(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_160(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_161(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_162(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_163(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_164(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_165(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_166(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_167(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_168(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_169(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_170(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_171(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_172(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_173(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_174(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_175(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_176(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_177(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_178(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_179(void) { return 0; }
s32 Vtable_DestroyOrDispatch_016(void) { return EffectVtable_DispatchEventFlag(0x2BD); }
s32 Vtable_ReturnZeroOrVoid_180(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_181(void) { return 0; }
s32 Vtable_DestroyOrDispatch_017(void) { return EffectVtable_DispatchEventFlag(0x2BE); }
s32 Vtable_DestroyOrDispatch_018(void) { return EffectVtable_DispatchEventFlag(0x2BE); }
s32 Vtable_DestroyOrDispatch_019(void) { return EffectVtable_DispatchEventFlag(0x2BD); }
s32 Vtable_DestroyOrDispatch_020(void) { return EffectVtable_DispatchEventFlag(0x2BE); }
s32 Vtable_DestroyOrDispatch_021(void) { return EffectVtable_DispatchEventFlag(0x2BC); }
s32 Vtable_DestroyOrDispatch_022(void) { return EffectVtable_DispatchEventFlag(0x2BC); }
s32 Vtable_DestroyOrDispatch_023(void) { return EffectVtable_DispatchEventFlag(0x2BD); }
s32 Vtable_ReturnZeroOrVoid_182(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_183(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_184(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_185(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_186(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_187(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_188(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_189(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_190(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_191(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_192(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_193(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_194(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_195(void) { return 0; }
s32 Vtable_DestroyOrDispatch_024(void) { return EffectVtable_DispatchEventFlag(0x17F); }
s32 Vtable_ReturnZeroOrVoid_196(void) { return 0; }
s32 Vtable_DestroyOrDispatch_025(void) { return EffectVtable_DispatchEventFlag(0x17F); }
s32 Vtable_DestroyOrDispatch_026(void) { return EffectVtable_DispatchEventFlag(0x17E); }
s32 Vtable_ReturnZeroOrVoid_197(void) { return 0; }
s32 Vtable_DestroyOrDispatch_027(void) { return EffectVtable_DispatchEventFlag(0x17D); }
