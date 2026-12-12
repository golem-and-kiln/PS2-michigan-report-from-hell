/* Actor vtable identity/zero stubs and actor event flag dispatcher. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "sdk/ee_sdk.h"
#include "game_protos.h"
#include "vtable/actor_vtable.h"

static s32 ActorVtable_DispatchEventFlag(s32 flag_id) {
    MichActorVtableAddr addr_conv;
    MichActorVtableWork *work;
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

s32 Vtable_ReturnSelf_001(s32 val_a) { return val_a; }
s32 Vtable_ReturnZeroOrVoid_001(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_002(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_003(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_004(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_005(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_006(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_007(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_008(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_009(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_010(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_011(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_012(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_013(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_014(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_015(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_016(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_017(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_018(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_019(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_020(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_021(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_022(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_023(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_024(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_025(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_026(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_027(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_028(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_029(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_030(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_031(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_032(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_033(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_034(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_035(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_036(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_037(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_038(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_039(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_040(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_041(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_042(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_043(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_044(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_045(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_046(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_047(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_048(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_049(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_050(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_051(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_052(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_053(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_054(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_055(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_056(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_057(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_058(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_059(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_060(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_061(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_062(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_063(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_064(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_065(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_066(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_067(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_068(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_069(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_070(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_071(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_072(void) { return 0; }

s32 Vtable_DestroyOrDispatch_001(void) {
    return ActorVtable_DispatchEventFlag(0x196);
}

s32 Vtable_ReturnZeroOrVoid_073(void) { return 0; }
