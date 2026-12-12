/* Field inventory menu, YOSHI prompt panel, and stage UI overlay loader helpers. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#include "sdk/ee_sdk.h"
#pragma clang diagnostic pop
#include "game_protos.h"
#include "field/stage_loader.h"

#include <string.h>

static void *stage_loader_unpack_ptr(s32 addr) {
    u64 raw = (u32)addr;
    void *ptr = NULL;
    memcpy(&ptr, &raw, sizeof(ptr));
    return ptr;
}

static s32 stage_loader_pack_ptr(void *ptr) {
    u64 raw = 0;
    memcpy(&raw, &ptr, sizeof(ptr));
    return (s32)(u32)raw;
}

static u16 s_GlyphStr_000[] = { 0x0001U, 0x0002U, 0x0003U, 0x0004U, 0x0004U, 0x0005U, 0x0006U, 0x0007U, 0x0000U };
static u16 s_GlyphStr_001[] = { 0x0001U, 0x0002U, 0x0008U, 0x0006U, 0x0007U, 0x0000U };
static u16 s_GlyphStr_002[] = { 0x0009U, 0x000AU, 0x000BU, 0x000CU, 0x000DU, 0x000EU, 0x000FU, 0x0000U };
static u16 s_GlyphStr_003[] = { 0x0010U, 0x0011U, 0x0012U, 0x0013U, 0x0012U, 0x0014U, 0x0015U, 0x0012U, 0x0016U, 0x0000U };
static u16 s_GlyphStr_004[] = { 0x0010U, 0x0011U, 0x0012U, 0x0013U, 0x0012U, 0x0014U, 0x0015U, 0x0012U, 0x0017U, 0x0000U };
static u16 s_GlyphStr_005[] = { 0x0010U, 0x0011U, 0x0012U, 0x0013U, 0x0012U, 0x0014U, 0x0015U, 0x0012U, 0x0018U, 0x0000U };
static u16 s_GlyphStr_006[] = { 0x0010U, 0x0011U, 0x0012U, 0x0013U, 0x0012U, 0x0014U, 0x0015U, 0x0012U, 0x0019U, 0x0000U };
static u16 s_GlyphStr_007[] = { 0x0010U, 0x0011U, 0x0012U, 0x0013U, 0x0012U, 0x0014U, 0x0015U, 0x0012U, 0x001AU, 0x0000U };
static u16 s_GlyphStr_008[] = { 0x0010U, 0x0011U, 0x0012U, 0x0013U, 0x0012U, 0x0014U, 0x0015U, 0x0012U, 0x001BU, 0x0000U };
static u16 s_GlyphStr_009[] = { 0x0010U, 0x0011U, 0x0012U, 0x0013U, 0x0012U, 0x0014U, 0x0015U, 0x0012U, 0x001CU, 0x001DU, 0x0000U };
static u16 s_GlyphStr_010[] = { 0x0010U, 0x0011U, 0x0012U, 0x0013U, 0x0012U, 0x0014U, 0x0015U, 0x0012U, 0x001CU, 0x001CU, 0x0000U };
static u16 s_GlyphStr_011[] = { 0x0010U, 0x0011U, 0x0012U, 0x0013U, 0x0012U, 0x0014U, 0x0015U, 0x0012U, 0x001CU, 0x001EU, 0x0000U };
static u16 s_GlyphStr_012[] = { 0x0010U, 0x0011U, 0x0012U, 0x0013U, 0x0012U, 0x0014U, 0x0015U, 0x0012U, 0x001CU, 0x001FU, 0x0000U };
static u16 s_GlyphStr_013[] = { 0x0010U, 0x0011U, 0x0012U, 0x0013U, 0x0012U, 0x0014U, 0x0015U, 0x0012U, 0x001CU, 0x0016U, 0x0000U };
static u16 s_GlyphStr_014[] = { 0x0010U, 0x0011U, 0x0012U, 0x0013U, 0x0012U, 0x0014U, 0x0015U, 0x0012U, 0x001CU, 0x0017U, 0x0000U };
static u16 s_GlyphStr_015[] = { 0x0010U, 0x0011U, 0x0012U, 0x0013U, 0x0012U, 0x0014U, 0x0015U, 0x0012U, 0x001CU, 0x0018U, 0x0000U };
static u16 s_GlyphStr_016[] = { 0x0010U, 0x0011U, 0x0012U, 0x0013U, 0x0012U, 0x0014U, 0x0015U, 0x0012U, 0x001CU, 0x0019U, 0x0000U };
static u16 s_GlyphStr_017[] = { 0x0010U, 0x0011U, 0x0012U, 0x0013U, 0x0012U, 0x0014U, 0x0015U, 0x0012U, 0x001CU, 0x001AU, 0x0000U };
static u16 s_GlyphStr_018[] = { 0x0010U, 0x0011U, 0x0012U, 0x0013U, 0x0012U, 0x0014U, 0x0015U, 0x0012U, 0x001CU, 0x001BU, 0x0000U };
static u16 s_GlyphStr_019[] = { 0x0020U, 0x000EU, 0x0021U, 0x0022U, 0x0023U, 0x0000U };
static u16 s_GlyphStr_020[] = { 0x0024U, 0x0025U, 0x0026U, 0x000EU, 0x0027U, 0x000AU, 0x0028U, 0x0029U, 0x000AU, 0x002AU, 0x0000U };
static u16 s_GlyphStr_021[] = { 0x002BU, 0x002CU, 0x002DU, 0x000AU, 0x002AU, 0x0000U };
static u16 s_GlyphStr_022[] = { 0x002EU, 0x002FU, 0x0000U };
static u16 s_GlyphStr_023[] = { 0x0030U, 0x0031U, 0x0032U, 0x0033U, 0x0034U, 0x0010U, 0x0035U, 0x0036U, 0x0037U, 0x0038U, 0x000AU, 0x002AU, 0x0000U };
static u16 s_GlyphStr_024[] = { 0x0039U, 0x003AU, 0x003BU, 0x0023U, 0x003CU, 0x0000U };
static u16 s_GlyphStr_025[] = { 0x003DU, 0x003AU, 0x003BU, 0x0023U, 0x003CU, 0x0000U };
static u16 s_GlyphStr_026[] = { 0x003EU, 0x003AU, 0x003BU, 0x0023U, 0x003CU, 0x0000U };
static u16 s_GlyphStr_027[] = { 0x003FU, 0x0040U, 0x000AU, 0x0041U, 0x0042U, 0x0000U };
static u16 s_GlyphStr_028[] = { 0x0010U, 0x0011U, 0x0012U, 0x0013U, 0x0012U, 0x0014U, 0x0015U, 0x0012U, 0x001EU, 0x001BU, 0x0000U };
static u16 s_GlyphStr_029[] = { 0x0010U, 0x0011U, 0x0012U, 0x0013U, 0x0012U, 0x0014U, 0x0015U, 0x0012U, 0x001FU, 0x001DU, 0x0000U };
static u16 s_GlyphStr_030[] = { 0x002CU, 0x002DU, 0x000AU, 0x0041U, 0x0042U, 0x0000U };
static u16 s_GlyphStr_031[] = { 0x0009U, 0x000AU, 0x0041U, 0x0042U, 0x0000U };
static u16 s_GlyphStr_032[] = { 0x0010U, 0x0011U, 0x0012U, 0x0013U, 0x0012U, 0x0014U, 0x0015U, 0x0012U, 0x001FU, 0x001FU, 0x0000U };
static u16 s_GlyphStr_033[] = { 0x0010U, 0x0011U, 0x0012U, 0x0013U, 0x0012U, 0x0014U, 0x0015U, 0x0012U, 0x001FU, 0x0016U, 0x0000U };
static u16 s_GlyphStr_034[] = { 0x0010U, 0x0011U, 0x0012U, 0x0013U, 0x0012U, 0x0014U, 0x0015U, 0x0012U, 0x001FU, 0x0017U, 0x0000U };
static u16 s_GlyphStr_035[] = { 0x0010U, 0x0011U, 0x0012U, 0x0013U, 0x0012U, 0x0014U, 0x0015U, 0x0012U, 0x001FU, 0x0018U, 0x0000U };
static u16 s_GlyphStr_036[] = { 0x0010U, 0x0011U, 0x0012U, 0x0013U, 0x0012U, 0x0014U, 0x0015U, 0x0012U, 0x001FU, 0x0019U, 0x0000U };
static u16 s_GlyphStr_037[] = { 0x0010U, 0x0011U, 0x0012U, 0x0013U, 0x0012U, 0x0014U, 0x0015U, 0x0012U, 0x001FU, 0x001AU, 0x0000U };
static u16 s_GlyphStr_038[] = { 0x0010U, 0x0011U, 0x0012U, 0x0013U, 0x0012U, 0x0014U, 0x0015U, 0x0012U, 0x001FU, 0x001BU, 0x0000U };
static u16 s_GlyphStr_039[] = { 0x0010U, 0x0011U, 0x0012U, 0x0013U, 0x0012U, 0x0014U, 0x0015U, 0x0012U, 0x0016U, 0x001DU, 0x0000U };
static u16 s_GlyphStr_040[] = { 0x0020U, 0x0043U, 0x0000U };
static u16 s_GlyphStr_041[] = { 0x0010U, 0x0011U, 0x0012U, 0x0013U, 0x0012U, 0x0014U, 0x0015U, 0x0012U, 0x0016U, 0x001EU, 0x0000U };
static u16 s_GlyphStr_042[] = { 0x0010U, 0x0011U, 0x0012U, 0x0013U, 0x0012U, 0x0014U, 0x0015U, 0x0012U, 0x0016U, 0x001FU, 0x0000U };
static u16 s_GlyphStr_043[] = { 0x0044U, 0x002DU, 0x000AU, 0x0041U, 0x0042U, 0x0000U };
static u16 s_GlyphStr_044[] = { 0x0010U, 0x0011U, 0x0012U, 0x0013U, 0x0012U, 0x0014U, 0x0015U, 0x0012U, 0x0016U, 0x0018U, 0x0000U };
static u16 s_GlyphStr_045[] = { 0x0010U, 0x0011U, 0x0012U, 0x0013U, 0x0012U, 0x0014U, 0x0015U, 0x0012U, 0x0016U, 0x0019U, 0x0000U };
static u16 s_GlyphStr_046[] = { 0x0010U, 0x0011U, 0x0012U, 0x0013U, 0x0012U, 0x0014U, 0x0015U, 0x0012U, 0x0016U, 0x001AU, 0x0000U };
static u16 s_GlyphStr_047[] = { 0x0010U, 0x0011U, 0x0012U, 0x0013U, 0x0012U, 0x0014U, 0x0015U, 0x0012U, 0x0016U, 0x001BU, 0x0000U };
static u16 s_GlyphStr_048[] = { 0x0045U, 0x0046U, 0x0047U, 0x0048U, 0x000AU, 0x0041U, 0x0042U, 0x0000U };
static u16 s_GlyphStr_049[] = { 0x0049U, 0x004AU, 0x000AU, 0x004BU, 0x0000U };
static u16 s_GlyphStr_050[] = { 0x004CU, 0x004DU, 0x000AU, 0x004BU, 0x0000U };
static u16 s_GlyphStr_051[] = { 0x004EU, 0x0048U, 0x000AU, 0x0041U, 0x0042U, 0x0000U };
static u16 s_GlyphStr_052[] = { 0x004FU, 0x0050U, 0x002DU, 0x000AU, 0x0041U, 0x0023U, 0x0051U, 0x000DU, 0x0023U, 0x0000U };
static u16 s_GlyphStr_053[] = { 0x0010U, 0x0011U, 0x0012U, 0x0013U, 0x0012U, 0x0014U, 0x0015U, 0x0012U, 0x0017U, 0x0017U, 0x0000U };
static u16 s_GlyphStr_054[] = { 0x0010U, 0x0011U, 0x0012U, 0x0013U, 0x0012U, 0x0014U, 0x0015U, 0x0012U, 0x0017U, 0x0018U, 0x0000U };
static u16 s_GlyphStr_055[] = { 0x0010U, 0x0011U, 0x0012U, 0x0013U, 0x0012U, 0x0014U, 0x0015U, 0x0012U, 0x0017U, 0x0019U, 0x0000U };
static u16 s_GlyphStr_056[] = { 0x0010U, 0x0011U, 0x0012U, 0x0013U, 0x0012U, 0x0014U, 0x0015U, 0x0012U, 0x0017U, 0x001AU, 0x0000U };
static u16 s_GlyphStr_057[] = { 0x0010U, 0x0011U, 0x0012U, 0x0013U, 0x0012U, 0x0014U, 0x0015U, 0x0012U, 0x0017U, 0x001BU, 0x0000U };
static u16 s_GlyphStr_058[] = { 0x0010U, 0x0011U, 0x0012U, 0x0013U, 0x0012U, 0x0014U, 0x0015U, 0x0012U, 0x0018U, 0x001DU, 0x0000U };
static u16 s_GlyphStr_059[] = { 0x0052U, 0x0053U, 0x0010U, 0x0054U, 0x0055U, 0x0000U };
static u16 s_GlyphStr_060[] = { 0x0052U, 0x0053U, 0x0010U, 0x0056U, 0x0057U, 0x0058U, 0x0059U, 0x005AU, 0x005BU, 0x0057U, 0x0000U };
static u16 s_GlyphStr_061[] = { 0x0052U, 0x0053U, 0x0010U, 0x005CU, 0x0054U, 0x005DU, 0x005DU, 0x0057U, 0x0000U };
static u16 s_GlyphStr_062[] = { 0x0052U, 0x0053U, 0x0010U, 0x005EU, 0x0057U, 0x005AU, 0x0057U, 0x005DU, 0x0059U, 0x005EU, 0x0057U, 0x0000U };
static u16 s_GlyphStr_063[] = { 0x005FU, 0x0060U, 0x0061U, 0x0039U, 0x0062U, 0x0063U, 0x0064U, 0x0065U, 0x0066U, 0x0067U, 0x0000U };
static u16 s_GlyphStr_064[] = { 0x0010U, 0x0000U };
static u16 s_GlyphStr_065[] = { 0x005FU, 0x0060U, 0x0061U, 0x0068U, 0x0069U, 0x0066U, 0x0067U, 0x0000U };
static u16 s_GlyphStr_066[] = { 0x0009U, 0x006AU, 0x000BU, 0x000CU, 0x0066U, 0x0067U, 0x0000U };
static u16 s_GlyphStr_067[] = { 0x0009U, 0x000AU, 0x0020U, 0x000EU, 0x0021U, 0x0022U, 0x0023U, 0x006BU, 0x0000U };
static u16 s_GlyphStr_068[] = { 0x006CU, 0x006DU, 0x006EU, 0x000AU, 0x0028U, 0x0029U, 0x006AU, 0x006FU, 0x0070U, 0x0000U };
static u16 s_GlyphStr_069[] = { 0x002AU, 0x000AU, 0x0071U, 0x0072U, 0x006BU, 0x0000U };
static u16 s_GlyphStr_070[] = { 0x0073U, 0x0022U, 0x0074U, 0x0023U, 0x0051U, 0x000AU, 0x002FU, 0x0000U };
static u16 s_GlyphStr_071[] = { 0x003FU, 0x0040U, 0x000AU, 0x0075U, 0x0076U, 0x0052U, 0x006AU, 0x0000U };
static u16 s_GlyphStr_072[] = { 0x006FU, 0x0077U, 0x0067U, 0x0041U, 0x0042U, 0x006BU, 0x0000U };
static u16 s_GlyphStr_073[] = { 0x002CU, 0x002DU, 0x006AU, 0x006FU, 0x0077U, 0x0067U, 0x0041U, 0x0042U, 0x000AU, 0x0071U, 0x0072U, 0x006BU, 0x0000U };
static u16 s_GlyphStr_074[] = { 0x0009U, 0x000AU, 0x0041U, 0x0042U, 0x000AU, 0x0071U, 0x0072U, 0x006BU, 0x0000U };
static u16 s_GlyphStr_075[] = { 0x0078U, 0x000AU, 0x0071U, 0x0072U, 0x0079U, 0x0000U };
static u16 s_GlyphStr_076[] = { 0x007AU, 0x007BU, 0x007CU, 0x007DU, 0x007EU, 0x006AU, 0x007FU, 0x0080U, 0x0081U, 0x0067U, 0x0000U };
static u16 s_GlyphStr_077[] = { 0x0045U, 0x0046U, 0x0047U, 0x0048U, 0x000AU, 0x0041U, 0x0042U, 0x006AU, 0x0000U };
static u16 s_GlyphStr_078[] = { 0x000AU, 0x0071U, 0x0072U, 0x006BU, 0x0000U };
static u16 s_GlyphStr_079[] = { 0x0082U, 0x0083U, 0x0084U, 0x0085U, 0x000AU, 0x0039U, 0x0086U, 0x000AU, 0x0071U, 0x0072U, 0x006BU, 0x0000U };
static u16 s_GlyphStr_080[] = { 0x0087U, 0x0000U };
static u16 s_GlyphStr_081[] = { 0x006CU, 0x006DU, 0x006EU, 0x000AU, 0x004EU, 0x0048U, 0x000AU, 0x0041U, 0x0042U, 0x0079U, 0x0000U };
static u16 s_GlyphStr_082[] = { 0x0088U, 0x0089U, 0x0067U, 0x0000U };
static u16 s_GlyphStr_083[] = { 0x006CU, 0x006DU, 0x006EU, 0x000AU, 0x0041U, 0x0023U, 0x0051U, 0x000DU, 0x0023U, 0x0000U };
static u16 s_GlyphStr_084[] = { 0x008AU, 0x008BU, 0x003CU, 0x008CU, 0x0000U };
static u16 s_GlyphStr_085[] = { 0x0004U, 0x0000U };
static u16 s_GlyphStr_086[] = { 0x0039U, 0x0000U };
static u16 s_GlyphStr_087[] = { 0x0008U, 0x0000U };
static u16 s_GlyphStr_088[] = { 0x008DU, 0x0000U };
static u16 s_GlyphStr_089[] = { 0x0063U, 0x0000U };
static u16 s_GlyphStr_090[] = { 0x0003U, 0x0000U };
static u16 s_GlyphStr_091[] = { 0x008EU, 0x0000U };
static u16 s_GlyphStr_092[] = { 0x003DU, 0x0000U };
static u16 s_GlyphStr_093[] = { 0x008FU, 0x0000U };
static u16 s_GlyphStr_094[] = { 0x003EU, 0x0000U };
static u16 s_GlyphStr_095[] = { 0x0090U, 0x0072U, 0x0000U };
static u16 s_GlyphStr_096[] = { 0x000DU, 0x0091U, 0x0092U, 0x0093U, 0x003CU, 0x0000U };

static u16 * const s_ItemNameGlyphs[64] = {
    s_GlyphStr_000, s_GlyphStr_001, s_GlyphStr_002, s_GlyphStr_003,
    s_GlyphStr_004, s_GlyphStr_005, s_GlyphStr_006, s_GlyphStr_007,
    s_GlyphStr_008, s_GlyphStr_009, s_GlyphStr_010, s_GlyphStr_011,
    s_GlyphStr_012, s_GlyphStr_013, s_GlyphStr_014, s_GlyphStr_015,
    s_GlyphStr_016, s_GlyphStr_017, s_GlyphStr_018, s_GlyphStr_019,
    s_GlyphStr_020, s_GlyphStr_021, s_GlyphStr_022, s_GlyphStr_023,
    s_GlyphStr_024, s_GlyphStr_025, s_GlyphStr_026, s_GlyphStr_027,
    s_GlyphStr_028, s_GlyphStr_029, s_GlyphStr_030, s_GlyphStr_031,
    s_GlyphStr_032, s_GlyphStr_033, s_GlyphStr_034, s_GlyphStr_035,
    s_GlyphStr_036, s_GlyphStr_037, s_GlyphStr_038, s_GlyphStr_039,
    s_GlyphStr_040, s_GlyphStr_041, s_GlyphStr_042, s_GlyphStr_043,
    s_GlyphStr_030, s_GlyphStr_044, s_GlyphStr_045, s_GlyphStr_046,
    s_GlyphStr_047, s_GlyphStr_048, s_GlyphStr_049, s_GlyphStr_050,
    s_GlyphStr_051, s_GlyphStr_052, s_GlyphStr_053, s_GlyphStr_054,
    s_GlyphStr_055, s_GlyphStr_056, s_GlyphStr_057, s_GlyphStr_058,
    s_GlyphStr_059, s_GlyphStr_060, s_GlyphStr_061, s_GlyphStr_062
};

static const MichGlyphTextPair s_ItemDescGlyphs[64] = {
    { s_GlyphStr_063, s_GlyphStr_064 },
    { s_GlyphStr_065, s_GlyphStr_064 },
    { s_GlyphStr_066, s_GlyphStr_064 },
    { s_GlyphStr_064, s_GlyphStr_064 },
    { s_GlyphStr_064, s_GlyphStr_064 },
    { s_GlyphStr_064, s_GlyphStr_064 },
    { s_GlyphStr_064, s_GlyphStr_064 },
    { s_GlyphStr_064, s_GlyphStr_064 },
    { s_GlyphStr_064, s_GlyphStr_064 },
    { s_GlyphStr_064, s_GlyphStr_064 },
    { s_GlyphStr_064, s_GlyphStr_064 },
    { s_GlyphStr_064, s_GlyphStr_064 },
    { s_GlyphStr_064, s_GlyphStr_064 },
    { s_GlyphStr_064, s_GlyphStr_064 },
    { s_GlyphStr_064, s_GlyphStr_064 },
    { s_GlyphStr_064, s_GlyphStr_064 },
    { s_GlyphStr_064, s_GlyphStr_064 },
    { s_GlyphStr_064, s_GlyphStr_064 },
    { s_GlyphStr_064, s_GlyphStr_064 },
    { s_GlyphStr_067, s_GlyphStr_064 },
    { s_GlyphStr_068, s_GlyphStr_069 },
    { s_GlyphStr_068, s_GlyphStr_069 },
    { s_GlyphStr_064, s_GlyphStr_064 },
    { s_GlyphStr_064, s_GlyphStr_064 },
    { s_GlyphStr_070, s_GlyphStr_064 },
    { s_GlyphStr_070, s_GlyphStr_064 },
    { s_GlyphStr_070, s_GlyphStr_064 },
    { s_GlyphStr_071, s_GlyphStr_072 },
    { s_GlyphStr_064, s_GlyphStr_064 },
    { s_GlyphStr_064, s_GlyphStr_064 },
    { s_GlyphStr_073, s_GlyphStr_064 },
    { s_GlyphStr_074, s_GlyphStr_064 },
    { s_GlyphStr_064, s_GlyphStr_064 },
    { s_GlyphStr_064, s_GlyphStr_064 },
    { s_GlyphStr_064, s_GlyphStr_064 },
    { s_GlyphStr_064, s_GlyphStr_064 },
    { s_GlyphStr_064, s_GlyphStr_064 },
    { s_GlyphStr_064, s_GlyphStr_064 },
    { s_GlyphStr_064, s_GlyphStr_064 },
    { s_GlyphStr_064, s_GlyphStr_064 },
    { s_GlyphStr_075, s_GlyphStr_076 },
    { s_GlyphStr_064, s_GlyphStr_064 },
    { s_GlyphStr_064, s_GlyphStr_064 },
    { s_GlyphStr_068, s_GlyphStr_069 },
    { s_GlyphStr_068, s_GlyphStr_069 },
    { s_GlyphStr_064, s_GlyphStr_064 },
    { s_GlyphStr_064, s_GlyphStr_064 },
    { s_GlyphStr_064, s_GlyphStr_064 },
    { s_GlyphStr_064, s_GlyphStr_064 },
    { s_GlyphStr_077, s_GlyphStr_078 },
    { s_GlyphStr_079, s_GlyphStr_080 },
    { s_GlyphStr_079, s_GlyphStr_080 },
    { s_GlyphStr_081, s_GlyphStr_082 },
    { s_GlyphStr_083, s_GlyphStr_078 },
    { s_GlyphStr_064, s_GlyphStr_064 },
    { s_GlyphStr_064, s_GlyphStr_064 },
    { s_GlyphStr_064, s_GlyphStr_064 },
    { s_GlyphStr_064, s_GlyphStr_064 },
    { s_GlyphStr_064, s_GlyphStr_064 },
    { s_GlyphStr_064, s_GlyphStr_064 },
    { s_GlyphStr_084, s_GlyphStr_064 },
    { s_GlyphStr_084, s_GlyphStr_064 },
    { s_GlyphStr_084, s_GlyphStr_064 },
    { s_GlyphStr_084, s_GlyphStr_064 }
};

static u16 * const s_DigitGlyphs[10] = {
    s_GlyphStr_085, s_GlyphStr_086, s_GlyphStr_087, s_GlyphStr_088, s_GlyphStr_089, s_GlyphStr_090, s_GlyphStr_091, s_GlyphStr_092, s_GlyphStr_093, s_GlyphStr_094
};
static u16 * const s_PromptYesGlyphs = s_GlyphStr_095;
static u16 * const s_PromptNoGlyphs = s_GlyphStr_096;

static s32 stage_loader_clamp_u8(f32 value) {
    s32 truncated = (s32)value;
    return truncated & 0xFF;
}

s32 Field_ProcessStep_001(s32 val_a) {
    MichStageMenuSubpanel *panel = stage_loader_unpack_ptr(val_a);
    MichStageUiSlot *slots = stage_loader_unpack_ptr(panel->ui_slots_addr);
    s32 i;
    f32 pos_x;
    f32 pos_y;

    if (g_FieldGpState_001 != 0) {
        g_FieldGpState_002 += 10;
        if (g_FieldGpState_002 >= 0x100) {
            g_FieldGpState_002 = 0xFF;
            g_FieldGpState_001 = 0;
        }
    } else {
        g_FieldGpState_002 -= 10;
        if (g_FieldGpState_002 < 0x60) {
            g_FieldGpState_002 = 0x60;
            g_FieldGpState_001 = 1;
        }
    }

    if (panel->mode == 0) {
        Math_ProcessStep_029(&slots[18], g_FieldGpState_002);
        Math_ProcessStep_018(&slots[18], 0);
        Math_ProcessStep_029(&slots[19], g_FieldGpState_002);
        Math_ProcessStep_018(&slots[19], 0);
    } else {
        Math_ProcessStep_029(&slots[20], g_FieldGpState_002);
        Math_ProcessStep_018(&slots[20], 0);
        Math_ProcessStep_029(&slots[21], g_FieldGpState_002);
        Math_ProcessStep_018(&slots[21], 0);
        for (i = 12; i < 18; i++) {
            Math_ProcessStep_018(&slots[i], 0);
        }
    }

    if (panel->mode != panel->prev_mode) {
        panel->prev_mode = panel->mode;
        if (panel->mode == 0) {
            Math_ProcessStep_031(&slots[6], 2, 0, 1);
            Math_ProcessStep_029(&slots[7], 0);
        } else {
            Math_ProcessStep_029(&slots[6], 0);
            Math_ProcessStep_031(&slots[7], 2, 0, 1);
        }
        g_FieldBuffer_001[0] = 0.0f;
    }

    Math_ProcessStep_022(&slots[6]);
    Math_ProcessStep_022(&slots[7]);
    Math_ProcessStep_018(&slots[6], 0);
    Math_ProcessStep_018(&slots[7], 0);

    g_FieldBuffer_001[0] += 0.7f;
    if (g_FieldBuffer_001[0] > 640.0f) {
        g_FieldBuffer_001[0] = 0.0f;
    }

    pos_x = g_FieldBuffer_001[0];
    pos_y = (panel->mode == 0) ? 320.0f : 96.0f;
    (void)pos_y;
    /* Note: Math_ProcessStep_019 omits $f13 (pos_y) in game_protos.h. */
    Math_ProcessStep_019(&slots[8], pos_x);
    Math_ProcessStep_019(&slots[9], 512.0f + pos_x);
    Math_ProcessStep_019(&slots[10], pos_x - 640.0f);
    Math_ProcessStep_019(&slots[11], 512.0f + (pos_x - 640.0f));

    for (i = 0; i < 6; i++) {
        Math_ProcessStep_018(&slots[i], 0);
    }
    return 0;
}

s32 Field_ProcessStep_002(s32 val_a) {
    MichStageMenuSubpanel *panel = stage_loader_unpack_ptr(val_a);
    s32 i;

    for (i = 0; i < 2; i++) {
        Audio_UpdateHelper_005(stage_loader_pack_ptr(&panel->sound_rects[i]));
    }
    Audio_GetOrSetField_003(0x4A);
    Boot_ProcessStep_009(panel->ui_slots_addr);
    Boot_ProcessStep_009(panel->alloc_primary_addr);
    return 0;
}

s32 Field_GetOrSetField_001(void *obj_a) {
    MichStagePromptPanel *panel = obj_a;

    panel->phase = 0;
    panel->cursor_choice = 0;
    panel->display_timer = 0;
    panel->yoshi_archive = NULL;
    return 0;
}

s32 Field_ProcessStep_003(void *obj_a) {
    MichStagePromptPanel *panel = obj_a;

    switch (panel->phase) {
        case 0: {
            /* game_protos.h declares Core_GetOrSetField_022(void); binary passes (panel->load_request, "YOSHI\\YOSHI_E.BIN"). */
            if (Core_GetOrSetField_022() >= 0) {
                panel->phase = 1;
            }
            break;
        }
        case 1: {
            s32 handle = Core_ProcessStep_063(panel->load_request, 7, &panel->yoshi_archive, 0);
            panel->load_handle = handle;
            if (handle >= 0) {
                panel->phase = 2;
            }
            break;
        }
        case 2: {
            if (Core_UpdateHelper_016(panel->load_handle) != 0) {
                u32 offset2 = Archive_GetEntryOffset(panel->yoshi_archive, 2);
                u32 offset1 = Archive_GetEntryOffset(panel->yoshi_archive, 1);
                u32 offset0 = Archive_GetEntryOffset(panel->yoshi_archive, 0);
                Actor_UpdateStateMachine_001(panel->actor_primary, 0x16, (s32)offset2, 0, 0);
                Actor_UpdateStateMachine_001(panel->actor_tertiary, 0x16, (s32)offset1, 0, 0);
                Actor_UpdateStateMachine_001(panel->actor_secondary, 0x16, (s32)offset0, 0, 0);
                Actor_ProcessStep_070(panel->actor_primary, 0, 0x7F, 0x7F, 0x7F, 0x7F);
                Actor_ProcessStep_070(panel->actor_tertiary, 0, 0x7F, 0x7F, 0x7F, 0x7F);
                Actor_ProcessStep_070(panel->actor_secondary, 0, 0x7F, 0x7F, 0x7F, 0x7F);
                panel->phase = 3;
                Menu_UpdateHelper_023();
            }
            break;
        }
        case 3: {
            if (Core_GsDisplaySetup_001(stage_loader_pack_ptr(panel->load_request), 0) >= 0) {
                panel->display_timer = 0;
                panel->phase = 4;
            }
            break;
        }
        case 4: {
            void *cam_raw = g_MathFieldWork;
            const MichCameraUnit *cam = cam_raw;
            if (CameraUnit_IsFlagBit3Set(cam) != 0) {
                Audio_ProcessStep_096(stage_loader_pack_ptr(g_MathFieldWork), 0xCC, 0x30FF, 0x30FF, 1);
                panel->phase = 0;
                return 1;
            }
            break;
        }
        default:
            break;
    }
    return 0;
}

s32 Field_ProcessStep_004(s32 val_a) {
    MichStagePromptPanel *panel = stage_loader_unpack_ptr(val_a);
    void *pad_raw = g_ActivePadState;
    MichPadButtonView *pad = pad_raw;
    s32 dir = PadInput_ReadMenuDirection();
    s32 prev_timer;

    switch (panel->phase) {
        case 0: {
            if (Field_GetOrSetField_002(g_ActorEventPool) == 0) {
                panel->phase = 1;
                panel->wait_timer = 0;
            }
            break;
        }
        case 1: {
            if (((pad->curr_buttons & 0x1000U) != 0 || dir == 3) && panel->cursor_choice != 0) {
                ViewportRect_InitDefault(&panel->sound_rect);
                panel->sound_rect.origin_x = 0x4E;
                panel->sound_rect.origin_y = 0;
                Audio_ProcessStep_007(stage_loader_pack_ptr(&panel->sound_rect));
                panel->cursor_choice = 0;
            }
            if (((pad->curr_buttons & 0x4000U) != 0 || dir == 4) && panel->cursor_choice == 0) {
                ViewportRect_InitDefault(&panel->sound_rect);
                panel->sound_rect.origin_x = 0x4E;
                panel->sound_rect.origin_y = 0;
                Audio_ProcessStep_007(stage_loader_pack_ptr(&panel->sound_rect));
                panel->cursor_choice = 1;
            }
            if (pad->curr_buttons == g_RenderConst_001) {
                ViewportRect_InitDefault(&panel->sound_rect);
                panel->sound_rect.origin_x = 0x4E;
                panel->sound_rect.origin_y = 2;
                Audio_ProcessStep_007(stage_loader_pack_ptr(&panel->sound_rect));
                panel->phase = 2;
            }
            break;
        }
        case 2: {
            void *equip_raw = g_MathFieldWork;
            const MichEquipSlots *equip = equip_raw;
            if (EquipSlots_HasAnyAssigned(equip) != 0) {
                /* game_protos.h declares Audio_GetOrSetField_102(void); binary passes g_MathFieldWork. */
                Audio_GetOrSetField_102();
            }
            return 0;
        }
        default:
            break;
    }

    prev_timer = panel->display_timer;
    panel->display_timer = prev_timer + 1;
    if (prev_timer == 0x1C2) {
        /* game_protos.h declares Audio_GetOrSetField_102(void); binary passes g_MathFieldWork. */
        Audio_GetOrSetField_102();
    }
    return 1;
}

s32 Field_GetOrSetField_002(void *obj_a) {
    MichActorEventHeader *actor = obj_a;
    return actor->event_flag;
}

s32 Field_ProcessStep_005(s32 val_a) {
    MichStagePromptPanel *panel = stage_loader_unpack_ptr(val_a);

    Actor_GetOrSetField_064(panel->actor_primary, 0x64);
    Actor_ProcessStep_069(stage_loader_pack_ptr(panel->actor_primary), 0x00FFFFFF, 320.0f, 112.0f);
    Actor_UpdateStateMachine_002(panel->actor_primary);

    if (panel->cursor_choice != 0) {
        Actor_GetOrSetField_064(panel->actor_tertiary, 0x64);
        Actor_ProcessStep_069(stage_loader_pack_ptr(panel->actor_tertiary), 0x00FFFFFF, 320.0f, 112.0f);
        Actor_UpdateStateMachine_002(panel->actor_tertiary);
    } else {
        Actor_GetOrSetField_064(panel->actor_secondary, 0x64);
        Actor_ProcessStep_069(stage_loader_pack_ptr(panel->actor_secondary), 0x00FFFFFF, 320.0f, 112.0f);
        Actor_UpdateStateMachine_002(panel->actor_secondary);
    }
    return 0;
}

s32 Field_UpdateHelper_001(s32 val_a) {
    MichStagePromptPanel *panel = stage_loader_unpack_ptr(val_a);
    void *cam_raw = g_MathFieldWork;
    const MichCameraUnit *cam = cam_raw;
    s32 prev;

    if (CameraUnit_IsFlagBit3Set(cam) != 0) {
        return 0;
    }
    prev = panel->wait_timer;
    panel->wait_timer = prev + 1;
    return (prev >= 0x3D) ? 1 : 0;
}

void Field_UpdateHelper_002(s32 val_a) {
    MichStagePromptPanel *panel = stage_loader_unpack_ptr(val_a);

    Actor_UpdateHelper_027(panel->actor_primary);
    Actor_UpdateHelper_027(panel->actor_tertiary);
    Actor_UpdateHelper_027(panel->actor_secondary);
    Boot_ProcessStep_009(stage_loader_pack_ptr(panel->yoshi_archive));
}

s32 Field_ProcessStep_006(s32 val_a) {
    MichInventoryMenu *inv = stage_loader_unpack_ptr(val_a);
    s32 i;

    for (i = 0; i < 2; i++) {
        Audio_UpdateHelper_005(stage_loader_pack_ptr(&inv->sound_rects[i]));
    }
    Boot_ProcessStep_009(inv->ui_slots_addr);
    Boot_ProcessStep_009(stage_loader_pack_ptr(inv->archive));
    return 0;
}

s32 Field_ProcessStep_007(void *obj_a) {
    MichInventoryMenu *inv = obj_a;
    MichStageUiSlot *ui_slots = stage_loader_unpack_ptr(inv->ui_slots_addr);
    MichStageActorBridge *bridge = stage_loader_unpack_ptr(inv->actor_ctx_addr);
    void *actor_tint = stage_loader_unpack_ptr(bridge->child_actor_addr);
    void *disp_raw = g_DisplayBufferState;
    u8 *disp_bytes = disp_raw;
    s32 target_pct = Field_UpdateHelper_003(inv);
    s32 hp_pct;
    f32 hp_blue_f;
    f32 hp_red_f;
    f32 hp_bar_inv;
    f32 hp_bar_width;
    s32 i;

    if (inv->displayed_hp_pct != target_pct) {
        if (inv->displayed_hp_pct < target_pct) {
            inv->hp_interp_rem += 0.4f;
            inv->displayed_hp_pct += (s8)(s32)inv->hp_interp_rem;
            target_pct = Field_UpdateHelper_003(inv);
            if (inv->displayed_hp_pct > target_pct) {
                inv->displayed_hp_pct = target_pct;
                inv->hp_interp_rem = 0.0f;
            }
        } else if (inv->displayed_hp_pct > target_pct) {
            inv->hp_interp_rem -= 0.4f;
            inv->displayed_hp_pct += (s8)(s32)inv->hp_interp_rem;
            target_pct = Field_UpdateHelper_003(inv);
            if (inv->displayed_hp_pct < target_pct) {
                inv->displayed_hp_pct = target_pct;
                inv->hp_interp_rem = 0.0f;
            }
        }
    }

    Math_ProcessStep_018(&ui_slots[75], 0);

    hp_pct = (s8)inv->displayed_hp_pct;
    hp_blue_f = 2.56f * (f32)hp_pct;
    hp_red_f = 256.0f - hp_blue_f;
    Math_UpdateHelper_006(&ui_slots[74], stage_loader_clamp_u8(hp_red_f), 0, stage_loader_clamp_u8(hp_blue_f));

    hp_bar_inv = 242.0f - 2.42f * (f32)hp_pct;
    hp_bar_width = 242.0f - hp_bar_inv;
    ui_slots[74].bar_width_top = hp_bar_width;
    ui_slots[74].bar_width_bottom = hp_bar_width;
    Math_ProcessStep_029(&ui_slots[74], 0x2F);
    /* Note: Math_ProcessStep_019 omits $f13 (pos_y = 155.0f + hp_bar_inv) in game_protos.h. */
    Math_ProcessStep_019(&ui_slots[74], 80.0f);

    if (inv->item_count > 0) {
        s32 sel_item = inv->slots[inv->selected_idx].item_id;
        s32 row_y;

        Math_ProcessStep_018(&ui_slots[sel_item + 6], 0);
        inv->frame_counter++;

        if (inv->menu_state == 0) {
            if (inv->scroll_offset != 0) {
                Math_ProcessStep_019(&ui_slots[70], 520.0f);
            }
            if (inv->item_count >= 8 && inv->selected_idx != inv->item_count - 1 &&
                inv->scroll_offset < inv->item_count - 8) {
                Math_ProcessStep_019(&ui_slots[71], 520.0f);
            }
        } else if (inv->menu_state == 1) {
            if ((u32)(s32)inv->slots[inv->selected_idx].category < 2U) {
                if (inv->sub_timer > 0) {
                    Math_ProcessStep_019(&ui_slots[72], 495.0f);
                } else if (inv->sub_timer < 2) {
                    Math_ProcessStep_019(&ui_slots[73], 495.0f);
                }
            }
        }

        row_y = 0x1C;
        for (i = 0; i < inv->visible_count; i++) {
            MichInvSlot *slot = &inv->slots[inv->scroll_offset + i];
            if (slot->count != 0) {
                switch (slot->category) {
                    case 0:
                        if (i == inv->cursor_row) {
                            Field_GetOrSetField_005(actor_tint, 0x80, 0x20, 0x20, 0x80);
                        } else {
                            Field_GetOrSetField_005(actor_tint, 0x80, 0x80, 0x80, 0x80);
                        }
                        break;
                    case 1:
                        if (i == inv->cursor_row) {
                            Field_GetOrSetField_005(actor_tint, 0x80, 0x80, 0x40, 0x80);
                        } else {
                            Field_GetOrSetField_005(actor_tint, 0x40, 0x40, 0x20, 0x80);
                        }
                        break;
                    case 3:
                    case 4:
                        if (i == inv->cursor_row) {
                            Field_GetOrSetField_005(actor_tint, 0x80, 0x20, 0x20, 0x80);
                        } else {
                            Field_GetOrSetField_005(actor_tint, 0x40, 0x40, 0x40, 0x80);
                        }
                        break;
                    default:
                        break;
                }
                Actor_ProcessStep_101(inv->actor_ctx_addr + 0x80, s_ItemNameGlyphs[slot->item_id], 0xBE, row_y);
                Actor_ProcessStep_101(inv->actor_ctx_addr + 0x80, s_DigitGlyphs[slot->count], 0x1EA, row_y);
            }
            row_y += 0x0C;
        }

        if (inv->menu_state == 1) {
            if (inv->slots[inv->selected_idx].item_id < 0x14) {
                if (inv->sub_choice == 0) {
                    Field_GetOrSetField_005(actor_tint, 0x20, 0x80, 0x20, 0x80);
                    Actor_ProcessStep_101(inv->actor_ctx_addr + 0x80, s_PromptYesGlyphs, 0xEA, 0xA0);
                    Field_GetOrSetField_005(actor_tint, 0x40, 0x40, 0x40, 0x80);
                    Actor_ProcessStep_101(inv->actor_ctx_addr + 0x80, s_PromptNoGlyphs, 0x180, 0xA0);
                } else {
                    Field_GetOrSetField_005(actor_tint, 0x40, 0x40, 0x40, 0x80);
                    Actor_ProcessStep_101(inv->actor_ctx_addr + 0x80, s_PromptYesGlyphs, 0xEA, 0xA0);
                    Field_GetOrSetField_005(actor_tint, 0x20, 0x80, 0x20, 0x80);
                    Actor_ProcessStep_101(inv->actor_ctx_addr + 0x80, s_PromptNoGlyphs, 0x180, 0xA0);
                }
            }
        } else {
            s32 desc_idx = inv->slots[inv->selected_idx].item_id;
            Field_GetOrSetField_005(actor_tint, 0x80, 0x80, 0x80, 0x80);
            Actor_ProcessStep_101(inv->actor_ctx_addr + 0x80, s_ItemDescGlyphs[desc_idx].line1, 0xD2, 0x99);
            Actor_ProcessStep_101(inv->actor_ctx_addr + 0x80, s_ItemDescGlyphs[desc_idx].line2, 0xD2, 0xA9);
        }
    }

    for (i = 0; i < 6; i++) {
        Math_ProcessStep_018(&ui_slots[i], 0);
    }

    Event_UpdateHelper_005(inv->actor_ctx_addr,
                           stage_loader_pack_ptr(disp_bytes + (g_RenderViewContext << 12) + 0x7F0));
    return 0;
}

s32 Field_GetOrSetField_003(s32 val_a) {
    /* game_protos.h declares 1 arg; forwards val_a + 0x80 to Actor_ProcessStep_101(a0, text, x, y). */
    return (s32)Actor_ProcessStep_101(val_a + 0x80, NULL, 0, 0);
}

s32 Field_GetOrSetField_004(void *obj_a) {
    MichStageActorBridge *bridge = obj_a;
    /* game_protos.h declares 1 arg; forwards child_actor to Field_GetOrSetField_005(obj, r, g, b, a). */
    return Field_GetOrSetField_005(stage_loader_unpack_ptr(bridge->child_actor_addr), 0, 0, 0, 0);
}

s32 Field_GetOrSetField_005(void *obj_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e) {
    MichStageActorTint *tint = obj_a;

    tint->red = (u8)val_b;
    tint->green = (u8)val_c;
    tint->blue = (u8)val_d;
    tint->alpha = (u8)val_e;
    return 0;
}

s32 Field_UpdateHelper_003(void *obj_a) {
    MichInventoryMenu *inv = obj_a;
    s32 step = inv->max_hp / 100;

    if (step == 0) {
        return 0;
    }
    return inv->health / step;
}

s32 Field_ProcessStep_008(void *obj_a, s32 val_b, s32 val_c) {
    MichInventoryMenu *inv = obj_a;
    MichInvSlot *source_slots = stage_loader_unpack_ptr(inv->source_slots_addr);
    s8 new_count = (s8)(source_slots[val_b].count + (s8)val_c);

    source_slots[val_b].count = new_count;
    if (new_count < 0) {
        source_slots[val_b].count = 0;
        return 0;
    }
    if (new_count >= 10) {
        source_slots[val_b].count = 9;
        return 0;
    }
    return 1;
}

s32 Field_GetOrSetField_006(void *obj_a) {
    MichInventoryMenu *inv = obj_a;
    return inv->result;
}

s32 Field_ProcessStep_009(s32 val_a, s32 val_b, s32 val_c, s32 val_d, s32 val_e,
                          f32 scalar_a, f32 scalar_b, f32 scalar_c, f32 scalar_d) {
    MichInventoryMenu *inv = stage_loader_unpack_ptr(val_a);
    void *archive_path = stage_loader_unpack_ptr(val_b);
    s32 handle;
    MichStageUiSlot *ui_slots;
    s32 i;

    AmbientGlobals_SetRgb(0, 0, 0);
    Field_UpdateHelper_004(inv->actor_ctx_addr);

    for (i = 0; i < 2; i++) {
        ViewportRect_InitDefault(&inv->sound_rects[i]);
    }

    memcpy(inv->slots, stage_loader_unpack_ptr(inv->source_slots_addr), sizeof(inv->slots));
    inv->frame_counter = 0;
    inv->state_08 = 0;
    inv->menu_state = 0;
    inv->item_count = 0;
    inv->scroll_offset = 0;
    inv->visible_count = 0;
    inv->selected_idx = 0;
    inv->sub_choice = 0;
    inv->sub_flag = 0;
    inv->sub_timer = 0;
    inv->max_hp = val_c;
    inv->health = val_d;
    inv->displayed_hp_pct = Field_UpdateHelper_003(inv);
    inv->result = val_e;
    inv->pos_x = scalar_a;
    inv->pos_y = scalar_b;
    inv->target_x = scalar_c;
    inv->target_y = scalar_d;
    inv->hp_interp_rem = 0.0f;
    inv->cursor_row = 0;
    Field_ProcessStep_013(stage_loader_pack_ptr(inv));

    inv->archive = NULL;
    do {
        handle = Core_ProcessStep_063(archive_path, 5, inv, 0);
    } while (handle < 0);

    while (Core_UpdateHelper_016(handle) == 0) {
    }

    inv->ui_slots_addr = Boot_ProcessStep_007(0x204C0);
    ui_slots = stage_loader_unpack_ptr(inv->ui_slots_addr);

    for (i = 0; i < 78; i++) {
        f32 pos_x = 0.0f;
        f32 pos_y = 0.0f;
        f32 width = 0.0f;
        f32 height = 0.0f;
        s32 entry_idx = 0;

        switch (i) {
            case 0:
                width = 512.0f;
                height = 256.0f;
                entry_idx = 0;
                break;
            case 1:
                pos_x = 512.0f;
                width = 128.0f;
                height = 256.0f;
                entry_idx = 1;
                break;
            case 2:
                pos_y = 256.0f;
                width = 512.0f;
                height = 128.0f;
                entry_idx = 2;
                break;
            case 3:
                pos_x = 512.0f;
                pos_y = 256.0f;
                width = 128.0f;
                height = 128.0f;
                entry_idx = 3;
                break;
            case 4:
                pos_y = 384.0f;
                width = 512.0f;
                height = 64.0f;
                entry_idx = 4;
                break;
            case 5:
                pos_x = 512.0f;
                pos_y = 384.0f;
                width = 128.0f;
                height = 64.0f;
                entry_idx = 5;
                break;
            case 70:
            case 71:
            case 72:
            case 73:
                width = 32.0f;
                height = 32.0f;
                entry_idx = 0x26;
                break;
            case 74:
                pos_x = 80.0f;
                pos_y = 147.0f;
                width = 64.0f;
                height = 242.0f;
                entry_idx = 0x29;
                break;
            case 75:
                pos_x = 80.0f;
                pos_y = 147.0f;
                width = 64.0f;
                height = 256.0f;
                entry_idx = 0x2A;
                break;
            case 76:
                pos_x = 143.0f;
                pos_y = 160.0f;
                width = 256.0f;
                height = 128.0f;
                entry_idx = 0x27;
                break;
            case 77:
                pos_x = 399.0f;
                pos_y = 160.0f;
                width = 128.0f;
                height = 128.0f;
                entry_idx = 0x28;
                break;
            default:
                if (i >= 6 && i < 70) {
                    pos_x = 80.0f;
                    pos_y = 56.0f;
                    width = 64.0f;
                    height = 64.0f;
                    entry_idx = ((i - 6) / 2) + 6;
                }
                break;
        }

        Math_ProcessStep_026(&ui_slots[i], 1, width, height);
        ui_slots[i].entry_offset = Archive_GetEntryOffset(inv->archive, entry_idx);
        ui_slots[i].entry_handle = Core_UpdateHelper_032(stage_loader_unpack_ptr((s32)ui_slots[i].entry_offset));

        if (i >= 6 && i < 70) {
            if ((i % 2) == 0) {
                Math_ProcessStep_028(stage_loader_pack_ptr(&ui_slots[i]), 0.0f, 0.0f, 0.5f);
            } else {
                Math_ProcessStep_028(stage_loader_pack_ptr(&ui_slots[i]), 0.5f, 0.0f, 1.0f);
            }
        } else if (i >= 70 && i < 74) {
            if ((i % 2) == 0) {
                Math_ProcessStep_028(stage_loader_pack_ptr(&ui_slots[i]), 0.5f, 0.0f, 1.0f);
            } else {
                Math_ProcessStep_028(stage_loader_pack_ptr(&ui_slots[i]), 0.0f, 0.0f, 0.5f);
            }
        } else {
            Math_ProcessStep_027(stage_loader_pack_ptr(&ui_slots[i]));
        }

        Math_ProcessStep_025(stage_loader_pack_ptr(&ui_slots[i]), 1, 0.0f);
        (void)pos_x;
        (void)pos_y;
    }
    return 0;
}

s32 Field_UpdateHelper_004(s32 val_a) {
    void *disp_raw = g_DisplayBufferState;
    u8 *disp_bytes = disp_raw;
    return Audio_GetOrSetField_008(val_a + 0x90,
                                   stage_loader_pack_ptr(disp_bytes + (g_RenderViewContext << 12) + 0x140));
}

void Field_ProcessStep_010(void *obj_a, s32 val_b, s32 val_c) {
    MichInventoryMenu *inv = obj_a;
    MichInvSlot *source_slots;
    s32 i;

    inv->source_slots_addr = val_c;
    memset(inv->slots, 0, sizeof(inv->slots));
    inv->actor_ctx_addr = val_b;
    source_slots = stage_loader_unpack_ptr(inv->source_slots_addr);

    for (i = 0; i < 64; i++) {
        source_slots[i].item_id = (s8)i;
        source_slots[i].count = 0;
        if (i == 1) {
            source_slots[i].category = 1;
        } else if (i == 0) {
            source_slots[i].category = 0;
        } else if (i < 0x14) {
            source_slots[i].category = 3;
        } else {
            source_slots[i].category = 4;
        }
    }
}

static void stage_play_menu_se(MichInventoryMenu *inv, s32 sound_y) {
    ViewportRect_InitDefault(&inv->sound_rects[0]);
    inv->sound_rects[0].origin_x = 0x4E;
    inv->sound_rects[0].origin_y = sound_y;
    Audio_ProcessStep_007(stage_loader_pack_ptr(&inv->sound_rects[0]));
}

static s32 stage_apply_item_use(MichInventoryMenu *inv) {
    MichInvSlot *source_slots = stage_loader_unpack_ptr(inv->source_slots_addr);
    s32 item_id = inv->slots[inv->selected_idx].item_id;
    s32 category = inv->slots[inv->selected_idx].category;

    stage_play_menu_se(inv, 0x16);

    if (category == 0) {
        stage_play_menu_se(inv, 0x14);
        inv->displayed_hp_pct = Field_UpdateHelper_003(inv);
        inv->health += inv->max_hp >> 2;
        if (inv->health > inv->max_hp) {
            stage_play_menu_se(inv, 0x15);
            inv->displayed_hp_pct = Field_UpdateHelper_003(inv);
            inv->health = inv->max_hp;
        }
        inv->hp_interp_rem = 0.0f;
    } else if (category == 1) {
        stage_play_menu_se(inv, 0x15);
        inv->displayed_hp_pct = Field_UpdateHelper_003(inv);
        inv->health = inv->max_hp;
        inv->hp_interp_rem = 0.0f;
    }

    if (inv->slots[inv->selected_idx].item_id == 0x13) {
        stage_play_menu_se(inv, 0x16);
        inv->result = 4;
    }

    source_slots[item_id].count--;
    Field_ProcessStep_013(stage_loader_pack_ptr(inv));
    inv->menu_state = 0;
    inv->sub_choice = 0;
    inv->sub_flag = 0;
    return 1;
}

s32 Field_ProcessStep_011(s32 val_a) {
    MichInventoryMenu *inv = stage_loader_unpack_ptr(val_a);
    void *pad_raw = g_ActivePadState;
    MichPadButtonView *pad = pad_raw;
    s32 dir = PadInput_ReadMenuDirection();
    u16 curr_combined;
    u16 trig_combined;

    if (inv->menu_state == 0) {
        curr_combined = (u16)(pad->curr_buttons | pad->sub_curr_buttons);
        if ((curr_combined & g_RenderConst_002) != 0) {
            stage_play_menu_se(inv, 4);
            return 0;
        }
        if (inv->item_count == 0) {
            return 1;
        }

        if ((curr_combined & g_RenderConst_001) != 0 &&
            inv->slots[inv->selected_idx].count > 0 &&
            inv->slots[inv->selected_idx].item_id < 0x14) {
            stage_play_menu_se(inv, 2);
            if (inv->slots[inv->selected_idx].item_id == 0x13) {
                if ((inv->target_x - 350.0f) < inv->pos_x &&
                    inv->pos_x < (inv->target_x + 350.0f) &&
                    (inv->target_y - 350.0f) < inv->pos_y &&
                    inv->pos_y < (inv->target_y + 350.0f)) {
                    inv->menu_state = 1;
                }
            } else {
                inv->menu_state = 1;
            }
        }

        trig_combined = (u16)(pad->trig_buttons | pad->sub_trig_buttons);
        if ((trig_combined & 0x1000U) != 0 || dir == 3) {
            stage_play_menu_se(inv, 0);
            if (inv->cursor_row > 0) {
                inv->cursor_row--;
                inv->selected_idx--;
            } else if (inv->selected_idx > 0) {
                inv->selected_idx--;
                inv->scroll_offset--;
            }
        } else if ((trig_combined & 0x4000U) != 0 || dir == 4) {
            stage_play_menu_se(inv, 0);
            if (inv->cursor_row < inv->visible_count - 1) {
                inv->cursor_row++;
                inv->selected_idx++;
            } else if (inv->cursor_row == inv->visible_count - 1 && inv->selected_idx < inv->item_count - 1) {
                inv->selected_idx++;
                inv->scroll_offset++;
            }
        }
        return 1;
    }

    if (inv->menu_state == 1) {
        curr_combined = (u16)(pad->curr_buttons | pad->sub_curr_buttons);
        if ((curr_combined & g_RenderConst_002) != 0) {
            stage_play_menu_se(inv, 4);
            inv->menu_state = 0;
            inv->sub_choice = 0;
            inv->sub_flag = 0;
            inv->sub_timer = 0;
        }
        if (inv->slots[inv->selected_idx].item_id < 0x14) {
            curr_combined = (u16)(pad->curr_buttons | pad->sub_curr_buttons);
            if (((curr_combined & 0x8000U) != 0 || dir == 1) && inv->sub_choice > 0) {
                stage_play_menu_se(inv, 0);
                inv->sub_choice--;
            }
            curr_combined = (u16)(pad->curr_buttons | pad->sub_curr_buttons);
            if (((curr_combined & 0x2000U) != 0 || dir == 2) && inv->sub_choice <= 0) {
                stage_play_menu_se(inv, 0);
                inv->sub_choice++;
            }
            curr_combined = (u16)(pad->curr_buttons | pad->sub_curr_buttons);
            if ((curr_combined & g_RenderConst_001) != 0) {
                if (inv->sub_choice != 0) {
                    inv->menu_state = 0;
                    inv->sub_choice = 0;
                    inv->sub_flag = 0;
                    return 1;
                }
                return stage_apply_item_use(inv);
            }
        }
        return 1;
    }

    return 1;
}

s32 Field_UpdateHelper_005(void *obj_a, s32 val_b) {
    MichInventoryMenu *inv = obj_a;
    MichInvSlot *source_slots = stage_loader_unpack_ptr(inv->source_slots_addr);

    if (source_slots[val_b].count <= 0) {
        return 0;
    }
    return stage_loader_pack_ptr(&source_slots[val_b]);
}

s32 Field_ProcessStep_012(void) {
    if (Field_ProcessStep_011(0) == 0) {
        g_FieldGpState_007 = 0;
        return 0;
    }
    if (g_FieldGpState_007 < 5U) {
        g_FieldGpState_007++;
        return 1;
    }
    if (g_FieldGpState_007 == 5U) {
        Audio_UpdateHelper_019(g_ActorEventPool, 0x80, 0, 0);
        g_FieldGpState_007 = 6;
    }
    return 1;
}

s32 Field_GetOrSetField_007(void) {
    return 0;
}

s32 Field_ProcessStep_013(s32 val_a) {
    MichInventoryMenu *inv = stage_loader_unpack_ptr(val_a);
    MichInvSlot *source_slots = stage_loader_unpack_ptr(inv->source_slots_addr);
    s32 i;
    s32 j;

    memcpy(inv->slots, source_slots, sizeof(inv->slots));
    inv->item_count = 0;

    for (i = 0; i < 64; i++) {
        if (inv->slots[i].count == 0) {
            for (j = i; j < 64; j++) {
                if (inv->slots[j].count > 0) {
                    inv->slots[i] = inv->slots[j];
                    memset(&inv->slots[j], 0, sizeof(inv->slots[j]));
                    break;
                }
            }
        }
        if (source_slots[i].count != 0) {
            inv->item_count++;
        }
    }

    if (inv->item_count < 8) {
        inv->visible_count = inv->item_count;
    } else {
        inv->visible_count = 8;
    }
    return 0;
}

s32 Field_GetOrSetField_008(void *obj_a) {
    MichInventoryMenu *inv = obj_a;
    return inv->health;
}
