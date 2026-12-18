/* Path-following navigation, knockback/recovery physics, raycast clamping, and audio zone tables. */

#include <math.h>
#include <string.h>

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
#include "menu/subtitle_ui_c.h"

static MenuSuiZoneEmitter s_zone_emitters[80] = {
    { 110.0f, 80.0f, -1520.0f, 610.0f, 0x0030U, 0U, 0U, 1500, 1500, 0, 0, {0} },
    { -1480.0f, 80.0f, -960.0f, 640.0f, 0x0030U, 0U, 0U, 1500, 1500, 0, 0, {0} },
    { -720.0f, 80.0f, 870.0f, 500.0f, 0x0030U, 0U, 0U, 1500, 1500, 0, 0, {0} },
    { -900.0f, 80.0f, 50.0f, 200.0f, 0x0029U, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { -1400.0f, 80.0f, 230.0f, 270.0f, 0x0034U, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { 700.0f, 80.0f, -380.0f, 480.0f, 0x002BU, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { 680.0f, 120.0f, 725.0f, 320.0f, 0x003DU, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { 0.0f, 140.0f, -410.0f, 700.0f, 0x0038U, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { -720.0f, 480.0f, 400.0f, 280.0f, 0x002EU, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { -840.0f, 80.0f, -880.0f, 360.0f, 0x0029U, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { -2160.0f, 80.0f, -690.0f, 240.0f, 0x0045U, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { 900.0f, 80.0f, -300.0f, 215.0f, 0x0038U, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { -240.0f, 80.0f, -920.0f, 340.0f, 0x0042U, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { -1280.0f, 80.0f, 75.0f, 350.0f, 0x0038U, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { 200.0f, 560.0f, 400.0f, 300.0f, 0x0043U, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { 300.0f, 560.0f, 950.0f, 300.0f, 0x002CU, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { -900.0f, 80.0f, -1785.0f, 580.0f, 0x0033U, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { 1600.0f, 80.0f, -2300.0f, 740.0f, 0x0039U, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { 2580.0f, 80.0f, -2260.0f, 560.0f, 0x002CU, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { 3330.0f, 80.0f, 460.0f, 1050.0f, 0x002CU, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { 4000.0f, 80.0f, -2100.0f, 900.0f, 0x0029U, 0U, 0U, 7500, 7500, 0, 0, {0} },
    { -840.0f, 250.0f, 750.0f, 550.0f, 0x002AU, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { -830.0f, 250.0f, -650.0f, 700.0f, 0x0033U, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { 960.0f, 80.0f, 0.0f, 815.0f, 0x002CU, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { 3300.0f, 80.0f, 2840.0f, 650.0f, 0x002DU, 0U, 0U, 3500, 3500, 0, 0, {0} },
    { 1170.0f, 250.0f, 2680.0f, 270.0f, 0x0034U, 0U, 0U, 3500, 3500, 0, 0, {0} },
    { 867.0f, 80.0f, -1382.0f, 240.0f, 0x0033U, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { 131.0f, 80.0f, -1385.0f, 240.0f, 0x0033U, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { 1290.0f, 80.0f, -1080.0f, 285.0f, 0x0040U, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { -698.0f, 80.0f, -185.0f, 780.0f, 0x002AU, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { 0.0f, 240.0f, 0.0f, 400.0f, 0x003AU, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { -210.0f, 240.0f, -380.0f, 180.0f, 0x003BU, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { -260.0f, 120.0f, -900.0f, 300.0f, 0x0038U, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { 380.0f, 120.0f, -860.0f, 270.0f, 0x0043U, 0U, 0U, 8000, 8000, 0, 0, {0} },
    { -140.0f, 80.0f, 530.0f, 350.0f, 0x0043U, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { -220.0f, 620.0f, 320.0f, 250.0f, 0x0045U, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { 0.0f, -690.0f, -2360.0f, 200.0f, 0x0029U, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { 600.0f, -690.0f, -1600.0f, 200.0f, 0x0037U, 0U, 0U, 6144, 6144, 0, 0, {0} },
    { -740.0f, -690.0f, -1600.0f, 200.0f, 0x002EU, 0U, 0U, 6144, 6144, 0, 0, {0} },
    { -24.0f, 120.0f, -300.0f, 320.0f, 0x002CU, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { 281.0f, 80.0f, 348.0f, 346.0f, 0x0029U, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { -1132.0f, 120.0f, 67.0f, 235.0f, 0x0032U, 0U, 0U, 5000, 5000, 0, 0, {0} },
    { -754.0f, 80.0f, -627.0f, 266.0f, 0x0044U, 0U, 0U, 3000, 3000, 0, 0, {0} },
    { -24.0f, 120.0f, -300.0f, 320.0f, 0x002CU, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { 281.0f, 80.0f, 348.0f, 346.0f, 0x0029U, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { 973.0f, 80.0f, 560.0f, 324.0f, 0x0029U, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { 400.0f, 120.0f, 30.0f, 260.0f, 0x0033U, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { -380.0f, 120.0f, 30.0f, 290.0f, 0x0033U, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { 110.0f, 120.0f, -570.0f, 360.0f, 0x0040U, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { -3230.0f, 80.0f, -240.0f, 180.0f, 0x0039U, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { -3230.0f, 80.0f, 180.0f, 180.0f, 0x0039U, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { -535.0f, 80.0f, 0.0f, 500.0f, 0x0033U, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { 1025.0f, 80.0f, 0.0f, 700.0f, 0x0032U, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { 19050.0f, 80.0f, 0.0f, 550.0f, 0x0033U, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { 202180.0f, 80.0f, 0.0f, 850.0f, 0x002FU, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { 17300.0f, 80.0f, 2300.0f, 1200.0f, 0x002DU, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { 19150.0f, 80.0f, 1450.0f, 560.0f, 0x0032U, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { 19600.0f, 0.0f, -2800.0f, 1700.0f, 0x0026U, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { 1150.0f, 80.0f, -1730.0f, 330.0f, 0x003DU, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { 1515.0f, 120.0f, 860.0f, 850.0f, 0x0033U, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { -1640.0f, 300.0f, 780.0f, 500.0f, 0x003BU, 0U, 0U, 5000, 5000, 0, 0, {0} },
    { 955.0f, 80.0f, 515.0f, 500.0f, 0x002FU, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { -240.0f, 80.0f, 650.0f, 615.0f, 0x0033U, 0U, 0U, 3000, 3000, 0, 0, {0} },
    { -130.0f, 250.0f, -390.0f, 1000.0f, 0x002AU, 0U, 0U, 1000, 1000, 0, 0, {0} },
    { 840.0f, 250.0f, -175.0f, 500.0f, 0x0035U, 0U, 0U, 900, 900, 0, 0, {0} },
    { -900.0f, 80.0f, -1785.0f, 580.0f, 0x0033U, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { 1600.0f, 80.0f, -2300.0f, 740.0f, 0x0039U, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { -840.0f, 250.0f, 750.0f, 550.0f, 0x002AU, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { -830.0f, 250.0f, -650.0f, 700.0f, 0x0033U, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { 960.0f, 80.0f, 0.0f, 815.0f, 0x002CU, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { 3300.0f, 80.0f, 2840.0f, 650.0f, 0x002DU, 0U, 0U, 3500, 3500, 0, 0, {0} },
    { 1170.0f, 250.0f, 2680.0f, 270.0f, 0x0034U, 0U, 0U, 3500, 3500, 0, 0, {0} },
    { 826.0f, 80.0f, 35.0f, 822.0f, 0x0030U, 0U, 0U, 2500, 2500, 0, 0, {0} },
    { -460.0f, 80.0f, 524.0f, 285.0f, 0x003DU, 0U, 0U, 5000, 5000, 0, 0, {0} },
    { -297.0f, 80.0f, 3579.0f, 252.0f, 0x0037U, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { -255.0f, 80.0f, -140.0f, 347.0f, 0x0041U, 0U, 0U, 12000, 12000, 0, 0, {0} },
    { 29380.0f, 200.0f, -8551.0f, 4462.0f, 0x003EU, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { -260.0f, 80.0f, 600.0f, 360.0f, 0x0033U, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { -535.0f, 80.0f, 0.0f, 500.0f, 0x003BU, 0U, 0U, 10000, 10000, 0, 0, {0} },
    { 0.0f, 772.0f, -512.0f, 450.0f, 0x002FU, 0U, 0U, 10000, 10000, 0, 0, {0} },
};

static const MenuSuiZoneDesc s_zone_descs[66] = {
    { 170.0f, -1180.0f, 510.0f, 1000.0f, 0, 1 },
    { -1160.0f, 900.0f, 1000.0f, 600.0f, 1, 1 },
    { -510.0f, 830.0f, 920.0f, 540.0f, 2, 1 },
    { -1090.0f, 180.0f, 340.0f, 730.0f, 3, 2 },
    { 480.0f, 360.0f, 710.0f, 480.0f, 5, 1 },
    { 660.0f, 760.0f, 660.0f, 540.0f, 6, 1 },
    { 0.0f, -280.0f, 256.0f, 1400.0f, 7, 1 },
    { -620.0f, 420.0f, 350.0f, 300.0f, 8, 1 },
    { -940.0f, -720.0f, 430.0f, 420.0f, 9, 1 },
    { -2170.0f, -660.0f, 120.0f, 480.0f, 10, 1 },
    { 840.0f, -300.0f, 360.0f, 230.0f, 11, 1 },
    { -180.0f, -900.0f, 367.0f, 610.0f, 12, 1 },
    { -1280.0f, 0.0f, 500.0f, 400.0f, 13, 1 },
    { 200.0f, 420.0f, 340.0f, 550.0f, 14, 1 },
    { 220.0f, 960.0f, 540.0f, 550.0f, 15, 1 },
    { -770.0f, -1820.0f, 890.0f, 935.0f, 16, 1 },
    { 1790.0f, -2100.0f, 1230.0f, 960.0f, 17, 1 },
    { 2545.0f, -2190.0f, 1120.0f, 480.0f, 18, 1 },
    { 3320.0f, 30.0f, 1950.0f, 570.0f, 19, 1 },
    { 3480.0f, -1845.0f, 800.0f, 1300.0f, 20, 1 },
    { -830.0f, 180.0f, 3000.0f, 1600.0f, 21, 2 },
    { 570.0f, 170.0f, 2160.0f, 1035.0f, 23, 1 },
    { 3150.0f, 2830.0f, 745.0f, 610.0f, 24, 1 },
    { 1110.0f, 2675.0f, 330.0f, 635.0f, 25, 1 },
    { 593.0f, -1390.0f, 560.0f, 845.0f, 26, 2 },
    { 1280.0f, -1100.0f, 560.0f, 400.0f, 28, 1 },
    { -656.0f, -175.0f, 1020.0f, 1100.0f, 29, 1 },
    { 40.0f, 90.0f, 400.0f, 700.0f, 30, 1 },
    { -230.0f, -360.0f, 250.0f, 480.0f, 31, 1 },
    { -230.0f, -840.0f, 400.0f, 500.0f, 32, 1 },
    { 350.0f, -780.0f, 550.0f, 270.0f, 33, 1 },
    { -120.0f, 550.0f, 380.0f, 550.0f, 34, 1 },
    { -220.0f, 360.0f, 356.0f, 323.0f, 35, 1 },
    { -60.0f, -1700.0f, 1350.0f, 1350.0f, 36, 3 },
    { 4932.0f, 400.0f, 538.0f, 282.0f, 39, 1 },
    { 1176.0f, -990.0f, 526.0f, 287.0f, 40, 1 },
    { -1000.0f, 61.0f, 477.0f, 300.0f, 41, 1 },
    { -760.0f, -576.0f, 423.0f, 396.0f, 42, 1 },
    { 17.0f, -296.0f, 433.0f, 527.0f, 43, 1 },
    { 630.0f, 476.0f, 895.0f, 1250.0f, 44, 2 },
    { 50.0f, 70.0f, 400.0f, 1100.0f, 46, 2 },
    { 70.0f, 520.0f, 420.0f, 550.0f, 48, 1 },
    { -3230.0f, 0.0f, 550.0f, 480.0f, 49, 2 },
    { 0.0f, 600.0f, 3000.0f, 6000.0f, 51, 2 },
    { 19730.0f, 600.0f, 1700.0f, 2700.0f, 53, 2 },
    { 18150.0f, 1950.0f, 1900.0f, 3000.0f, 55, 2 },
    { 19600.0f, -2415.0f, 700.0f, 3200.0f, 57, 1 },
    { 1130.0f, -1660.0f, 316.0f, 825.0f, 58, 1 },
    { 1145.0f, 786.0f, 1550.0f, 790.0f, 59, 1 },
    { -1388.0f, 660.0f, 920.0f, 560.0f, 60, 1 },
    { 265.0f, 830.0f, 1000.0f, 2830.0f, 61, 2 },
    { -275.0f, 450.0f, 1500.0f, 1730.0f, 63, 1 },
    { 1130.0f, 450.0f, 1450.0f, 1050.0f, 64, 1 },
    { -770.0f, -1820.0f, 890.0f, 935.0f, 65, 1 },
    { 1790.0f, -2100.0f, 1230.0f, 960.0f, 66, 1 },
    { -830.0f, 180.0f, 3000.0f, 1600.0f, 67, 2 },
    { 570.0f, 170.0f, 2160.0f, 1035.0f, 69, 1 },
    { 3150.0f, 2830.0f, 745.0f, 610.0f, 70, 1 },
    { 1110.0f, 2675.0f, 330.0f, 635.0f, 71, 1 },
    { 600.0f, 50.0f, 1650.0f, 675.0f, 72, 1 },
    { -454.0f, 633.0f, 544.0f, 338.0f, 73, 1 },
    { -288.0f, 3580.0f, 235.0f, 356.0f, 74, 1 },
    { -170.0f, 134.0f, 640.0f, 500.0f, 75, 1 },
    { 28058.0f, -8431.0f, 3437.0f, 6225.0f, 76, 1 },
    { 17.0f, 630.0f, 725.0f, 457.0f, 77, 2 },
    { -12.0f, 500.0f, 770.0f, 586.0f, 79, 1 },
};

static MenuSuiAudioZone s_zones[66];
static s32 s_zone_ptrs[66];
static s32 s_zones_initialized = 0;

static void *sui_unpack_ptr(s32 raw) {
    u64 wide = (u64)(u32)raw;
    void *ptr = NULL;
    memcpy(&ptr, &wide, sizeof(ptr));
    return ptr;
}

static s32 sui_pack_ptr(const void *ptr) {
    u32 raw = 0U;
    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)raw;
}

static void sui_ensure_zones_init(void) {
    s32 i;

    if (s_zones_initialized != 0) {
        return;
    }
    for (i = 0; i < 66; i++) {
        s_zones[i].center_x = s_zone_descs[i].center_x;
        s_zones[i].center_z = s_zone_descs[i].center_z;
        s_zones[i].size_z = s_zone_descs[i].size_z;
        s_zones[i].size_x = s_zone_descs[i].size_x;
        s_zones[i].emitter_ptr = sui_pack_ptr(&s_zone_emitters[s_zone_descs[i].emitter_start]);
        s_zones[i].emitter_count = s_zone_descs[i].emitter_count;
        s_zone_ptrs[i] = sui_pack_ptr(&s_zones[i]);
    }
    s_zones_initialized = 1;
}

static void sui_play_ui_sfx(s32 sfx_sub_id) {
    MichRectConfig rect;
    ViewportRect_InitDefault(&rect);
    rect.origin_x = 0x4E;
    rect.origin_y = sfx_sub_id;
    Audio_ProcessStep_007(sui_pack_ptr(&rect));
}

static void sui_apply_nav_speed(MenuSuiActorObj *self) {
    if (Menu_GetOrSetField_041(self) == 1) {
        Menu_GetOrSetField_042(self, 12.0f);
        Menu_ProcessStep_013(self, 9, 1, 2);
    } else {
        Menu_GetOrSetField_042(self, 4.0f);
        Menu_ProcessStep_013(self, 10, 1, 2);
    }
}

static void sui_read_nav_target(void *obj_ptr, f32 out_target[4]) {
    s32 node;

    if (NavGrid_GetCurrentAttribute(obj_ptr) == 0) {
        node = Vtable_DestroyOrDispatch_051(g_MenuBuffer_024);
        Vtable_DestroyOrDispatch_057(g_MenuBuffer_024, node, out_target);
        Vtable_DestroyOrDispatch_055(g_MenuBuffer_024);
    } else {
        node = Vtable_DestroyOrDispatch_052(g_MenuBuffer_024);
        Vtable_DestroyOrDispatch_057(g_MenuBuffer_024, node, out_target);
        Vtable_DestroyOrDispatch_056(g_MenuBuffer_024);
    }
}

static s32 sui_step_nav_turn_in_place(MenuSuiActorObj *self) {
    f32 rot[4];
    f32 diff;

    Audio_GetOrSetField_046(sui_unpack_ptr(self->actor_addr), rot);
    diff = g_MenuGpState_016 - rot[1];
    if (diff > MENU_SUI_PI) {
        rot[1] += MENU_SUI_TWO_PI;
    } else if (diff < -MENU_SUI_PI) {
        rot[1] -= MENU_SUI_TWO_PI;
    }

    rot[1] += 0.1f * (g_MenuGpState_016 - rot[1]);
    if (fabs((f64)(rot[1] - g_MenuGpState_016)) < MENU_SUI_TURN_SNAP_RAD) {
        g_MenuGpState_015 = 0U;
        Audio_GetOrSetField_042(sui_unpack_ptr(self->actor_addr), 0.0f, rot[1], 0.0f);
        return 1;
    }

    Audio_GetOrSetField_042(sui_unpack_ptr(self->actor_addr), 0.0f, rot[1], 0.0f);
    return 0;
}

static void sui_handle_nav_finished(MenuSuiActorObj *self) {
    if (Menu_GetOrSetField_073(self) == 1) {
        Menu_GetOrSetField_042(self, 12.0f);
        Menu_ProcessStep_013(self, 9, 1, 2);
    } else if (Menu_GetOrSetField_072(self) == 1) {
        if (self->stored_anim_state >= 0) {
            Menu_ProcessStep_013(self, (s32)self->stored_anim_state, 1, 2);
        } else {
            Menu_ProcessStep_013(self, 10, 1, 2);
        }
    } else {
        Menu_GetOrSetField_042(self, 4.0f);
        Menu_ProcessStep_013(self, 10, 1, 2);
    }
}

static void sui_advance_knockback_phase(MenuSuiActorObj *self) {
    if (self->sub_mode_b6 == 1U) {
        if (self->timer_b4 < 0x11U) {
            self->timer_b4++;
            self->knockback_vel_a4 -= self->knockback_drag_a8;
            self->knockback_drag_a8 += 0.02f;
        } else {
            self->state_b7 = 2U;
        }
    } else if (self->sub_mode_b6 == 2U) {
        if (self->timer_b4 < 0x10U) {
            self->timer_b4++;
            self->knockback_vel_a4 -= self->knockback_drag_a8;
            self->knockback_drag_a8 += 0.02f;
        } else {
            self->state_b7 = 2U;
        }
    }

    if (self->anim_state == 0x2B && self->timer_b4 == 0xCU) {
        sui_play_ui_sfx(0x60);
    } else if (self->anim_state == 0xD && self->timer_b4 == 0xDU) {
        sui_play_ui_sfx(0x5F);
    }
}

s32 Menu_GetOrSetField_068(void *obj_a) {
    MenuSuiActorObj *self = obj_a;
    return Render_GetOrSetField_079(sui_unpack_ptr(self->actor_addr));
}

s32 Menu_GetOrSetField_069(void *obj_a) {
    MenuSuiActorObj *self = obj_a;
    return self->actor_kind_30;
}

s32 Menu_UpdateHelper_020(void *obj_a, void *obj_b) {
    const MenuSuiActorObj *src = obj_a;
    f32 *dst = obj_b;

    dst[0] = src->vec_20[0];
    dst[1] = src->vec_20[1];
    dst[2] = src->vec_20[2];
    dst[3] = src->vec_20[3];
    return 0;
}

s32 Menu_ProcessStep_025(void *obj_a) {
    MenuSuiActorObj *self = obj_a;

    if (self->dialog_entries_4c != 0 && Menu_UpdateHelper_014(obj_a) != -1) {
        s32 *entries = sui_unpack_ptr(self->dialog_entries_4c);
        s32 idx = Menu_UpdateHelper_014(obj_a);

        Vtable_DestroyOrDispatch_050(g_MenuBuffer_024, sui_unpack_ptr(entries[idx]));
        Vtable_DestroyOrDispatch_059(g_MenuBuffer_024);
        if (NavGrid_GetCurrentAttribute(obj_a) == 0) {
            Menu_GetOrSetField_070(g_MenuBuffer_024, 0);
        } else {
            s16 count = (s16)Field_GetOrSetField_024(g_MenuBuffer_024);
            Menu_GetOrSetField_070(g_MenuBuffer_024, (s32)(count - 1));
        }
    }
    return 0;
}

s32 Menu_GetOrSetField_070(void *obj_a, s32 val_b) {
    MenuShortHead *head = obj_a;
    head->val_00 = (s16)val_b;
    return 0;
}

s32 Menu_ProcessStep_026(void *obj_a, s32 val_b) {
    MenuSuiActorObj *self = obj_a;

    if (self->dialog_entries_4c != 0 && Menu_UpdateHelper_014(obj_a) != -1) {
        s32 *entries = sui_unpack_ptr(self->dialog_entries_4c);
        s32 idx = Menu_UpdateHelper_014(obj_a);

        Vtable_DestroyOrDispatch_050(g_MenuBuffer_024, sui_unpack_ptr(entries[idx]));
        Vtable_DestroyOrDispatch_059(g_MenuBuffer_024);
        if (NavGrid_GetCurrentAttribute(obj_a) == 0) {
            Menu_GetOrSetField_070(g_MenuBuffer_024, val_b);
        } else {
            s16 count = (s16)Field_GetOrSetField_024(g_MenuBuffer_024);
            Menu_GetOrSetField_070(g_MenuBuffer_024, (s32)((count - (s16)val_b) - 1));
        }
    }
    return 0;
}

s32 Menu_TrigCalc_001(s32 val_a) {
    void *obj_ptr = sui_unpack_ptr(val_a);
    MenuSuiActorObj *self = obj_ptr;
    void *vp_raw = g_MenuRenderWork;
    const MichViewportBuffer *vp = vp_raw;
    f32 cur_pos[4];
    f32 target_pos[4];
    f32 prev_pos[4];
    f32 rot[4];

    if (g_ActorBuffer_001 != 0) {
        return 0;
    }

    (void)ViewportBuffer_GetPrimaryValue(vp);

    if (g_MenuGpState_015 == 1U) {
        sui_step_nav_turn_in_place(self);
        return 0;
    }

    if ((u8)Menu_GetOrSetField_056(self) == 1U) {
        sui_handle_nav_finished(self);
    } else {
        sui_apply_nav_speed(self);
    }

    for (;;) {
        f32 dx;
        f32 dy;
        f32 dz;
        f32 yaw;
        f32 horiz;
        f32 pitch;
        f32 dist_sq;
        f32 dist;
        f32 diff;

        Audio_GetOrSetField_044(sui_unpack_ptr(self->actor_addr), cur_pos);
        sui_read_nav_target(obj_ptr, target_pos);

        dx = target_pos[0] - cur_pos[0];
        dy = target_pos[1] - cur_pos[1];
        dz = target_pos[2] - cur_pos[2];

        yaw = atan2f(dx, dz);
        horiz = sqrtf((dx * dx) + (dz * dz));
        pitch = atan2f(dy, horiz);
        dist_sq = (dx * dx) + (dy * dy) + (dz * dz);
        dist = (dist_sq == 0.0f) ? 0.0f : sqrtf(dist_sq);

        Audio_GetOrSetField_046(sui_unpack_ptr(self->actor_addr), rot);
        diff = yaw - rot[1];
        if (diff > MENU_SUI_PI) {
            rot[1] += MENU_SUI_TWO_PI;
        } else if (diff < -MENU_SUI_PI) {
            rot[1] -= MENU_SUI_TWO_PI;
        }

        if (dist < 100.0f && fabs((f64)(rot[1] - yaw)) > MENU_SUI_TURN_TRIG_RAD) {
            g_MenuGpState_015 = 1U;
            g_MenuGpState_016 = yaw;
            Menu_ProcessStep_013(self, 0, 1, 2);
            return 0;
        }

        for (;;) {
            if (dist <= Menu_GetOrSetField_071(self)) {
                if (NavGrid_GetCurrentAttribute(obj_ptr) == 0) {
                    Vtable_DestroyOrDispatch_053(g_MenuBuffer_024);
                } else {
                    Vtable_DestroyOrDispatch_054(g_MenuBuffer_024);
                }
                Vtable_DestroyOrDispatch_058(g_MenuBuffer_024, cur_pos);
                if ((u8)Vtable_LeafAccessor_002(g_MenuBuffer_024) == 0U) {
                    break;
                }
            } else {
                f32 speed = Menu_GetOrSetField_071(self);
                f32 cos_pitch = cosf(pitch);
                cur_pos[0] += (speed * cos_pitch) * sinf(yaw);
                cur_pos[1] += speed * sinf(pitch);
                cur_pos[2] += (speed * cos_pitch) * cosf(yaw);
            }

            Menu_UpdateHelper_021(self, prev_pos);
            Menu_UpdateHelper_012(self, sui_pack_ptr(cur_pos));

            {
                f32 sx = cur_pos[0] - prev_pos[0];
                f32 sz = cur_pos[2] - prev_pos[2];
                f32 step_sq = (sx * sx) + (sz * sz);
                f32 step_dist = (step_sq == 0.0f) ? 0.0f : sqrtf(step_sq);
                u8 at_end = (u8)Vtable_LeafAccessor_002(g_MenuBuffer_024);

                if (at_end != 0U) {
                    sui_handle_nav_finished(self);
                    break;
                }
                if (step_dist >= 0.1f) {
                    if (g_MenuGpState_015 == 0U) {
                        Audio_GetOrSetField_042(sui_unpack_ptr(self->actor_addr), 0.0f, yaw, 0.0f);
                    }
                    return 0;
                }
            }
        }
    }
}

f32 Menu_UpdateHelper_021(void *obj_a, void *obj_b) {
    const MenuSuiActorObj *src = obj_a;
    f32 *dst = obj_b;

    dst[0] = src->vec_10[0];
    dst[1] = src->vec_10[1];
    dst[2] = src->vec_10[2];
    dst[3] = src->vec_10[3];
    return src->vec_10[3];
}

f32 Menu_GetOrSetField_071(void *obj_a) {
    MenuSuiActorObj *self = obj_a;
    return self->move_speed;
}

s32 Menu_GetOrSetField_072(void *obj_a) {
    MenuSuiActorObj *self = obj_a;
    return ((self->flags_bc & MENU_SUI_FLAG_BIT14) != 0U) ? 1 : 0;
}

s32 Menu_GetOrSetField_073(void *obj_a) {
    MenuSuiActorObj *self = obj_a;
    return ((self->flags_bc & MENU_SUI_FLAG_BIT10) != 0U) ? 1 : 0;
}

s32 Menu_GetOrSetField_074(void *obj_a) {
    MenuSuiActorObj *self = obj_a;
    f32 unused_rot[4];
    /* TODO: game_protos.h omits out_vec on Menu_GetOrSetField_074; thunks to Audio_GetOrSetField_046. */
    Audio_GetOrSetField_046(sui_unpack_ptr(self->actor_addr), unused_rot);
    return 0;
}

f32 Menu_ProcessStep_027(void *obj_a, f32 scalar_a) {
    MenuSuiActorObj *self = obj_a;
    f32 clamped = scalar_a;

    if ((self->flags_bc & MENU_SUI_FLAG_BIT17) == 0U) {
        MenuSuiStageRef *stage = sui_unpack_ptr(self->stage_addr);

        if (Actor_UpdateHelper_035(stage->event_2524) != 0 ||
            Menu_GetOrSetField_058(self) != 0 ||
            Actor_GetOrSetField_066(self) != 0) {
            return scalar_a;
        }
    }

    if (clamped > 1.0f) {
        clamped = 1.0f;
    } else if (clamped < 0.0f) {
        clamped = 0.0f;
    }
    self->knockback_power_a0 = clamped;

    switch (self->anim_state) {
        case 0x10:
        case 0x1C:
        case 0x13:
        case 0x1F:
        case 0x16:
        case 0x22:
            if (Menu_GetOrSetField_061(g_MenuBuffer_023) == 0) {
                self->saved_anim_b8 = self->anim_state;
            } else {
                self->saved_anim_b8 = 5;
            }
            break;
        default:
            self->saved_anim_b8 = self->anim_state;
            break;
    }

    Menu_GetOrSetField_075(self, 0);
    return clamped;
}

void Menu_GetOrSetField_075(void *obj_a, s32 val_b) {
    MenuSuiActorObj *self = obj_a;
    (void)val_b;
    self->flags_bc |= MENU_SUI_FLAG_BIT12;
}

s32 Menu_TrigCalc_002(s32 val_a) {
    MenuSuiActorObj *self = sui_unpack_ptr(val_a);
    void *vp_raw = g_MenuRenderWork;
    const MichViewportBuffer *vp = vp_raw;
    void *player_actor;
    f32 cur_pos[4];
    f32 player_pos[4];
    f32 rot[4];
    s32 wall_hit = 0;

    Menu_GetOrSetField_077(self);
    player_actor = sui_unpack_ptr((s32)ViewportBuffer_GetPrimaryValue(vp));
    Audio_GetOrSetField_044(sui_unpack_ptr(self->actor_addr), cur_pos);

    if (self->state_b7 == 0U) {
        f32 val = self->knockback_power_a0;

        Audio_GetOrSetField_044(sui_unpack_ptr(self->actor_addr), self->pos_90);
        Audio_GetOrSetField_044(player_actor, player_pos);
        self->yaw_ac = atan2f(cur_pos[0] - player_pos[0], cur_pos[2] - player_pos[2]);

        if (val > 0.0f && val < 0.4f) {
            self->sub_mode_b6 = 0U;
            self->timer_b4 = 0x5AU;
            Menu_ProcessStep_013(self, 3, 0, 2);
            self->state_b7 = 4U;
        } else if (val >= 0.4f && val < 0.8f) {
            self->sub_mode_b6 = 1U;
            Menu_ProcessStep_013(self, 0x2B, 0, 2);
            self->timer_b4 = 0U;
            self->state_b7 = 1U;
        } else {
            self->sub_mode_b6 = 2U;
            Menu_ProcessStep_013(self, 0xD, 0, 4);
            self->timer_b4 = 0U;
            self->state_b7 = 1U;
        }
    }

    switch (self->state_b7) {
        case 1U:
            self->knockback_vel_a4 = 30.0f * self->knockback_power_a0;
            self->knockback_drag_a8 = self->knockback_power_a0 / 1.6f;
            Audio_GetOrSetField_046(sui_unpack_ptr(self->actor_addr), rot);
            {
                f32 opp_yaw = MENU_SUI_PI + self->yaw_ac;
                if (opp_yaw > MENU_SUI_PI) {
                    opp_yaw -= MENU_SUI_TWO_PI;
                }
                Audio_GetOrSetField_042(sui_unpack_ptr(self->actor_addr), 0.0f, opp_yaw, 0.0f);
            }
            wall_hit = Menu_TrigCalc_003(val_a, sui_pack_ptr(cur_pos), self->yaw_ac);
            if (wall_hit == 0) {
                cur_pos[0] += self->knockback_vel_a4 * sinf(self->yaw_ac);
                cur_pos[2] += self->knockback_vel_a4 * cosf(self->yaw_ac);
            }
            sui_advance_knockback_phase(self);
            break;

        case 2U:
            if (self->sub_mode_b6 == 1U) {
                if (self->timer_b4 < 0x100U) {
                    self->timer_b4++;
                } else {
                    self->launch_speed_b0 = 45.91f;
                    self->state_b7 = 3U;
                }
            } else if (self->sub_mode_b6 == 2U) {
                if (self->timer_b4 < 0x13DU) {
                    self->timer_b4++;
                } else {
                    self->launch_speed_b0 = 51.43f;
                    self->state_b7 = 3U;
                }
            }
            break;

        case 3U: {
            f32 dx = self->pos_90[0] - cur_pos[0];
            f32 dy = self->pos_90[1] - cur_pos[1];
            f32 dz = self->pos_90[2] - cur_pos[2];
            f32 yaw = atan2f(dx, dz);
            f32 horiz = sqrtf((dx * dx) + (dz * dz));
            f32 pitch = atan2f(dy, horiz);
            f32 speed = 4.0f + self->launch_speed_b0;
            f32 cos_pitch = cosf(pitch);

            Menu_ProcessStep_013(self, 10, 1, 4);
            Audio_GetOrSetField_042(sui_unpack_ptr(self->actor_addr), 0.0f, yaw, 0.0f);
            cur_pos[0] += (speed * cos_pitch) * sinf(yaw);
            cur_pos[1] += speed * sinf(pitch);
            cur_pos[2] += (speed * cos_pitch) * cosf(yaw);

            if (self->launch_speed_b0 != 0.0f) {
                self->launch_speed_b0 = 0.0f;
            }
            {
                f32 d3_sq = (dx * dx) + (dy * dy) + (dz * dz);
                f32 d3 = (d3_sq == 0.0f) ? 0.0f : sqrtf(d3_sq);
                if (d3 <= 5.0f) {
                    self->state_b7 = 5U;
                }
            }
            break;
        }

        case 4U:
            if (self->timer_b4 != 0U) {
                self->timer_b4--;
            } else {
                self->state_b7 = 5U;
            }
            break;

        case 5U:
            Menu_ProcessStep_013(self, (s32)self->saved_anim_b8, 1, 2);
            Menu_GetOrSetField_026(self);
            Menu_GetOrSetField_076(self);
            self->state_b7 = 0U;
            break;

        default:
            return 0;
    }

    if (wall_hit == 0) {
        Audio_UpdateHelper_034(sui_unpack_ptr(self->actor_addr), cur_pos);
    }
    return 1;
}

s32 Menu_GetOrSetField_076(void *obj_a) {
    MenuSuiActorObj *self = obj_a;
    self->flags_bc &= ~MENU_SUI_FLAG_BIT13;
    return 0;
}

s32 Menu_GetOrSetField_077(void *obj_a) {
    MenuSuiActorObj *self = obj_a;
    self->flags_bc &= ~MENU_SUI_FLAG_BIT12;
    return 0;
}

s32 Menu_TrigCalc_003(s32 val_a, s32 val_b, f32 scalar_a) {
    MenuSuiActorObj *self = sui_unpack_ptr(val_a);
    const f32 *base_pos = sui_unpack_ptr(val_b);
    void *vp_raw = g_MenuRenderWork;
    const MichViewportBuffer *vp = vp_raw;
    MenuSuiStageRef *stage = sui_unpack_ptr(self->stage_addr);
    f32 opp_angle = MENU_SUI_PI + scalar_a;
    s32 cfg_addr = Actor_GetOrSetField_026((s32)ViewportBuffer_GetSecondaryValue(vp));
    MenuSuiActorCfg *cfg = sui_unpack_ptr(cfg_addr);
    f32 ray_end[4];
    f32 ray_start[4];
    f32 ray_dir[4];
    f32 hit_raw;
    u32 hit_val = 0U;

    if (opp_angle > MENU_SUI_PI) {
        opp_angle -= MENU_SUI_TWO_PI;
    }

    ray_end[0] = base_pos[0] + (80.0f * sinf(opp_angle));
    ray_end[1] = 2.0f + base_pos[1] + cfg->height_34;
    ray_end[2] = base_pos[2] + (80.0f * cosf(opp_angle));
    ray_end[3] = 1.0f;

    ray_start[0] = 80.0f * sinf(scalar_a);
    ray_start[1] = 2.0f;
    ray_start[2] = 80.0f * cosf(scalar_a);
    ray_start[3] = 1.0f;

    ray_dir[0] = 0.0f;
    ray_dir[1] = 0.0f;
    ray_dir[2] = 0.0f;
    ray_dir[3] = 1.0f;

    for (;;) {
        s32 next_cfg = Actor_GetOrSetField_026((s32)ViewportBuffer_GetSecondaryValue(vp));
        f32 hit_t;

        hit_raw = Render_ProcessStep_171(
            stage->scene_251c,
            sui_pack_ptr(ray_start),
            sui_pack_ptr(ray_end),
            sui_pack_ptr(ray_dir),
            next_cfg
        );
        memcpy(&hit_val, &hit_raw, sizeof(hit_val));
        if (hit_val == 0U) {
            break;
        }

        hit_t = Render_GetOrSetField_056(sui_unpack_ptr(stage->scene_251c));
        if (hit_t == -1.0f) {
            return 1;
        }
        hit_t *= 0.8f;
        ray_end[0] += ray_start[0] * hit_t;
        ray_end[1] += ray_start[1] * hit_t;
        ray_end[2] += ray_start[2] * hit_t;
        Audio_UpdateHelper_034(sui_unpack_ptr(self->actor_addr), ray_end);
    }

    return 0;
}

s32 Menu_UpdateHelper_022(s32 val_a, s32 val_b) {
    if (val_a != 0 && (s16)val_b > 0) {
        SCE__RunGlobalCtors();
    }
    return val_a;
}

s32 Menu_GetOrSetField_078(s32 val_a) {
    return val_a;
}

s32 Menu_UpdateHelper_023(void) {
    Menu_UpdateHelper_024(g_MenuBuffer_023);
    /* TODO: game_protos.h declares Core_UpdateHelper_039(void); binary passes (Audio_UpdateHelper_078, 0, 5, g_MenuBuffer_023, 0). */
    return Core_UpdateHelper_039();
}

void Menu_UpdateHelper_024(void *obj_a) {
    MenuSuiAudioTaskState *state = obj_a;
    state->flags_110 |= MENU_SUI_FLAG_LOOP_RUN;
}

s32 Menu_UpdateHelper_025(void) {
    void *raw = g_MenuBuffer_023;
    MenuSuiAudioTaskState *state = raw;
    state->flags_110 &= ~MENU_SUI_FLAG_LOOP_RUN;
    return 0;
}

static void sui_set_zones(MenuSuiAudioTaskState *state, s32 zone_start, s32 count, u16 bank, s16 track) {
    state->zone_list_ptr = sui_pack_ptr(&s_zone_ptrs[zone_start]);
    state->zone_count = count;
    state->bank_id_a = bank;
    state->track_id_a = track;
}

s32 Menu_ProcessStep_028(void *obj_a) {
    MenuSuiAudioTaskState *state = obj_a;
    MenuSuiStageRef *ctx;
    u32 area;

    sui_ensure_zones_init();

    state->zone_list_ptr = 0;
    state->bank_id_a = 0xE4U;
    state->track_id_a = 0x4B0;
    state->zone_count = 0;

    ctx = sui_unpack_ptr(state->game_ctx_ptr);
    area = ctx->area_id;

    switch (ctx->group_id) {
        case 0U:
            if (area == 0U) {
                sui_set_zones(state, 0, 6, 0xE4U, 0x4B0);
            } else if (area == 1U) {
                state->bank_id_a = 0x14U;
                state->track_id_a = 0x1E78;
            }
            break;
        case 1U:
            if (area == 0U) {
                state->bank_id_a = 0xAU;
                state->track_id_a = 0xE10;
            } else if (area == 1U) {
                sui_set_zones(state, 6, 4, 0x18U, 0xBB8);
            } else if (area == 2U) {
                sui_set_zones(state, 10, 1, 0x18U, 0xBB8);
            } else if (area == 3U) {
                sui_set_zones(state, 11, 4, 0x20U, 0x960);
            } else if (area == 4U) {
                state->bank_id_a = 0x10U;
                state->track_id_a = 0xE10;
            } else if (area == 5U) {
                state->bank_id_a = 0xB2U;
                state->track_id_a = 0x1B58;
            } else if (area == 6U) {
                sui_set_zones(state, 15, 5, 0x24U, 0x960);
            } else if (area == 7U) {
                sui_set_zones(state, 20, 4, 0x24U, 0xBB8);
            } else if (area == 8U) {
                sui_set_zones(state, 24, 3, 0U, 0x13EC);
            }
            break;
        case 2U:
            if (area == 1U) {
                sui_set_zones(state, 27, 4, 0xCU, 0x12C0);
            } else if (area == 4U) {
                sui_set_zones(state, 31, 3, 0U, 0x960);
            } else if (area == 5U) {
                sui_set_zones(state, 34, 4, 0U, 0xBF4);
            }
            break;
        case 3U:
            if (area == 4U) {
                sui_set_zones(state, 38, 2, 0U, 0x13EC);
            } else if (area == 5U) {
                sui_set_zones(state, 40, 3, 0U, 0xFF0);
            } else if (area == 7U) {
                state->bank_id_a = 0xEU;
                state->track_id_a = 0xE10;
            }
            break;
        case 4U:
            if (area == 1U) {
                sui_set_zones(state, 43, 4, 0x10U, 0xE10);
            } else if (area == 2U) {
                sui_set_zones(state, 47, 3, 2U, 0xE10);
            } else if (area == 3U) {
                sui_set_zones(state, 50, 3, 0xAU, 0xE10);
            } else if (area == 4U) {
                sui_set_zones(state, 53, 2, 0x24U, 0x960);
            } else if (area == 5U) {
                sui_set_zones(state, 55, 4, 0x24U, 0xBB8);
            }
            break;
        case 5U:
            if (area == 1U) {
                sui_set_zones(state, 59, 4, 0x20U, 0xBB8);
            }
            /* fall through */
        case 6U:
            if (area == 0U) {
                sui_set_zones(state, 63, 1, 0x10U, 0xBB8);
            } else if (area == 1U) {
                state->bank_id_a = 2U;
                state->track_id_a = 0xE10;
            } else if (area == 2U) {
                sui_set_zones(state, 64, 2, 0x1CU, 0x1770);
            }
            break;
        default:
            break;
    }

    return 0;
}
