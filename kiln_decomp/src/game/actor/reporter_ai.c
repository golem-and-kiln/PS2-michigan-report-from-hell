/* Reporter AI trail/spark emitters, spawn tables, and collision avoidance logic. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "sdk/ee_sdk.h"
#include "game_protos.h"
#include "actor/reporter_ai.h"

#include <math.h>
#include <string.h>

static u8 *rai_offset(void *base, s32 off) {
    u8 *p = base;
    return p + off;
}

static void *rai_unpack_ptr(s32 raw) {
    u32 addr = (u32)raw;
    u64 addr64 = (u64)addr;
    void *ptr = NULL;

    if (sizeof(ptr) == 4) {
        memcpy(&ptr, &addr, sizeof(addr));
    } else {
        memcpy(&ptr, &addr64, sizeof(addr64));
    }
    return ptr;
}

static s32 rai_pack_ptr(void *ptr) {
    u32 addr = 0;

    if (sizeof(ptr) == 4) {
        memcpy(&addr, &ptr, sizeof(addr));
    } else {
        u64 addr64 = 0;
        memcpy(&addr64, &ptr, sizeof(addr64));
        addr = (u32)addr64;
    }
    return (s32)addr;
}

static f32 rai_unpack_f32(s32 bits) {
    f32 out = 0.0f;

    memcpy(&out, &bits, sizeof(out));
    return out;
}

/* Actor radii lookup table indexed by aux->size_kind_0c */
static const f32 s_rai_radii_table[16] = {
    20.0f, 20.0f, 40.0f, 40.0f,
    0.0f, 0.0f, 0.0f, 1.0f,
    290.0f, 0.0f, 1260.0f, 1.0f,
    318.0f, 0.0f, 1020.0f, 1.0f
};

/* Waypoint rings referenced by spawn entries */
static MichReporterWaypoint s_wp_ring_a[4] = {
    { 0, 0, 400.0f, 5.0f, 463.0f },
    { 0, 0, -728.0f, 5.0f, 503.0f },
    { 0, 0, 441.0f, 5.0f, 521.0f },
    { 0, 0, 1284.0f, 5.0f, 535.0f }
};

static MichReporterWaypoint s_wp_ring_b[4] = {
    { 0, 0, 19070.0f, 5.0f, 0.0f },
    { 0, 0, 18413.0f, 5.0f, 0.0f },
    { 0, 0, 18202.0f, 5.0f, -259.0f },
    { 0, 0, 18202.0f, 5.0f, -1777.0f }
};

static MichReporterWaypoint s_wp_ring_c[2] = {
    { 0, 0, 0.0f, 5.0f, -1752.0f },
    { 0, 0, 0.0f, 5.0f, 3489.0f }
};

/* Static spawn subtables */
static MichReporterSpawnEntry s_spawn_sub_040[3] = {
    { { 0xC4250000U, 0x41200000U, 0x44A8E000U, 0x00000000U, 0x00000001U, 0x40490FDBU, 0x44FA0000U, 0x403DE44EU,
        0x43960000U, 0x43480000U, 0x43FA0000U, 0x40100000U, 0x42A00000U, 0x00000003U, 0xFFFFFFFFU }, 0 },
    { { 0xC2920000U, 0x41200000U, 0x44E44000U, 0x00000000U, 0x00000001U, 0x40490FDBU, 0x44FA0000U, 0x4016CBE4U,
        0x43960000U, 0x43480000U, 0x43FA0000U, 0x40100000U, 0x42A00000U, 0x00000003U, 0xFFFFFFFFU }, 0 },
    { { 0x43868000U, 0x41200000U, 0x44D1E000U, 0x00000000U, 0x00000001U, 0x40490FDBU, 0x44FA0000U, 0x4016CBE4U,
        0x43960000U, 0x43480000U, 0x43FA0000U, 0xC0370A3DU, 0x42A00000U, 0x00000003U, 0xFFFFFFFFU }, 0 }
};

static MichReporterSpawnEntry s_spawn_sub_1d0[1] = {
    { { 0x44A08000U, 0x40A00000U, 0x4405C000U, 0x00000002U, 0x00000002U, 0x3F490FDBU, 0x447A0000U, 0x4016CBE4U,
        0x43960000U, 0x43480000U, 0x43FA0000U, 0xBFC9AA0DU, 0x43340000U, 0x00000003U, 0xFFFFFFFFU }, 0 }
};

static MichReporterSpawnEntry s_spawn_sub_2e0[3] = {
    { { 0x4694FC00U, 0x40A00000U, 0x00000000U, 0x00000003U, 0x00000003U, 0x3F060A92U, 0x43FA0000U, 0x3FC90FDBU,
        0x43960000U, 0x43480000U, 0x43FA0000U, 0xBFCCCCCDU, 0x42C80000U, 0x00000003U, 0xFFFFFFFFU }, 0 },
    { { 0xC492E000U, 0x00000000U, 0xC3180000U, 0x00000000U, 0x00000001U, 0x3F490FDBU, 0x447A0000U, 0x4016CBE4U,
        0x43960000U, 0x43480000U, 0x43FA0000U, 0x00000000U, 0x43340000U, 0x00000003U, 0x00000000U }, 0 },
    { { 0xC4A68000U, 0x00000000U, 0x42600000U, 0x00000000U, 0x00000001U, 0x3F490FDBU, 0x447A0000U, 0x4016CBE4U,
        0x43960000U, 0x43480000U, 0x43FA0000U, 0x00000000U, 0x43340000U, 0x00000003U, 0x00000000U }, 0 }
};

static MichReporterSpawnEntry s_spawn_sub_3a0[2] = {
    { { 0x441EC419U, 0x00000000U, 0x44899E25U, 0x00000004U, 0x00000000U, 0x40490FDBU, 0x447A0000U, 0x4016CBE4U,
        0x43960000U, 0x43480000U, 0x43FA0000U, 0xC0470A3DU, 0x42C80000U, 0x00000003U, 0xFFFFFFFFU }, 0 },
    { { 0x441A5000U, 0x43AC6831U, 0x44A74E6FU, 0xFFFFFFFFU, 0x00000000U, 0x40490FDBU, 0x447A0000U, 0x4016CBE4U,
        0x43960000U, 0x43480000U, 0x43FA0000U, 0xC0470A3DU, 0x42C80000U, 0x00000002U, 0x00000000U }, 0 }
};

static MichReporterSpawnEntry s_spawn_sub_420[1] = {
    { { 0x00000000U, 0x00000000U, 0xC1700000U, 0x00000005U, 0x00000000U, 0x3FC90FDBU, 0x447A0000U, 0x3FC90FDBU,
        0x447A0000U, 0x43480000U, 0x43FA0000U, 0x00000000U, 0x42C80000U, 0x00000003U, 0xFFFFFFFFU }, 0 }
};

static MichReporterSpawnEntry s_spawn_sub_460[1] = {
    { { 0xC62E6000U, 0x00000000U, 0xC40E8000U, 0x00000003U, 0x00000006U, 0x40490FDBU, 0x447A0000U, 0x40490FDBU,
        0x447A0000U, 0x43480000U, 0x43FA0000U, 0x403C28F6U, 0x42C80000U, 0x00000003U, 0x00000139U }, 0 }
};

static MichReporterSpawnEntry s_spawn_sub_520[1] = {
    { { 0x43B88000U, 0xC2C80000U, 0x438D0000U, 0x0000000BU, 0x00000000U, 0x40490FDBU, 0x447A0000U, 0x40490FDBU,
        0x447A0000U, 0x43480000U, 0x43FA0000U, 0xBF428F5CU, 0x42C80000U, 0x00000003U, 0xFFFFFFFFU }, 0 }
};

static MichReporterSpawnEntry s_spawn_sub_590[4] = {
    { { 0x00000000U, 0x00000000U, 0xC4DB0000U, 0x00000007U, 0x00000000U, 0x40490FDBU, 0x447A0000U, 0x40490FDBU,
        0x447A0000U, 0x43480000U, 0x43FA0000U, 0x00000000U, 0x44278000U, 0x00000003U, 0xFFFFFFFFU }, 0 },
    { { 0x00000000U, 0x44FA0000U, 0x455A1000U, 0x00000021U, 0x00000000U, 0x40490FDBU, 0x447A0000U, 0x40490FDBU,
        0x447A0000U, 0x43480000U, 0x43FA0000U, 0x00000000U, 0x42C80000U, 0x00000002U, 0xFFFFFFFFU }, 0 },
    { { 0x432E0000U, 0x42480000U, 0x43670000U, 0x00000000U, 0x0000000DU, 0x40490FDBU, 0x447A0000U, 0x40490FDBU,
        0x447A0000U, 0x43480000U, 0x43FA0000U, 0x4048F5C3U, 0x42C80000U, 0x00000000U, 0xFFFFFFFFU }, 0 },
    { { 0x432E0000U, 0x42480000U, 0x43670000U, 0x00000000U, 0x0000000DU, 0x40490FDBU, 0x447A0000U, 0x40490FDBU,
        0x447A0000U, 0x43480000U, 0x43FA0000U, 0x4048F5C3U, 0x42C80000U, 0x00000000U, 0xFFFFFFFFU }, 0 }
};

static MichReporterSpawnEntry s_spawn_sub_690[1] = {
    { { 0x44354000U, 0x42EC0000U, 0x43750000U, 0x00000000U, 0x00000007U, 0x40490FDBU, 0x447A0000U, 0x40490FDBU,
        0x447A0000U, 0x43480000U, 0x43FA0000U, 0xC039BA5EU, 0x42C80000U, 0x00000002U, 0xFFFFFFFFU }, 0 }
};

static MichReporterSpawnEntry s_spawn_sub_6d0[1] = {
    { { 0xC5815800U, 0x00000000U, 0xC753D000U, 0x00000002U, 0x00000008U, 0x40490FDBU, 0x447A0000U, 0x40490FDBU,
        0x447A0000U, 0x43480000U, 0x43FA0000U, 0x4048F5C3U, 0x42C80000U, 0x00000003U, 0xFFFFFFFFU }, 0 }
};

static MichReporterSpawnEntry s_spawn_sub_710[1] = {
    { { 0xC6BB2A00U, 0x00000000U, 0xC6913C00U, 0x00000004U, 0x0000000AU, 0x40490FDBU, 0x447A0000U, 0x40490FDBU,
        0x447A0000U, 0x43480000U, 0x43FA0000U, 0x3FC8F5C3U, 0x42C80000U, 0x00000003U, 0xFFFFFFFFU }, 0 }
};

static MichReporterSpawnEntry s_spawn_sub_790[1] = {
    { { 0x432B0000U, 0x00000000U, 0xC45EC000U, 0x00000008U, 0x00000001U, 0x40490FDBU, 0x447A0000U, 0x40490FDBU,
        0x447A0000U, 0x43480000U, 0x43FA0000U, 0xBE19999AU, 0x42C80000U, 0x00000002U, 0xFFFFFFFFU }, 0 }
};

static MichReporterSpawnEntry s_spawn_sub_7d0[1] = {
    { { 0xC4084000U, 0x00000000U, 0x44EC8000U, 0x00000003U, 0x0000000BU, 0x40490FDBU, 0x447A0000U, 0x40490FDBU,
        0x447A0000U, 0x43480000U, 0x43FA0000U, 0x4045C28FU, 0x42C80000U, 0x00000002U, 0xFFFFFFFFU }, 0 }
};

static MichReporterSpawnEntry s_spawn_sub_810[1] = {
    { { 0x460E6000U, 0x41A80000U, 0xC6AA7000U, 0x0000000AU, 0x00000001U, 0x40490FDBU, 0x447A0000U, 0x40490FDBU,
        0x447A0000U, 0x43480000U, 0x43FA0000U, 0xBF28F5C3U, 0x42C80000U, 0x00000002U, 0xFFFFFFFFU }, 0 }
};

static MichReporterSpawnEntry s_spawn_sub_850[5] = {
    { { 0x44548000U, 0x00000000U, 0xC4380000U, 0x0000001AU, 0x00000001U, 0x40490FDBU, 0x447A0000U, 0x40490FDBU,
        0x447A0000U, 0x43480000U, 0x43FA0000U, 0xBF8CCCCDU, 0x42C80000U, 0x00000002U, 0xFFFFFFFFU }, 0 },
    { { 0x42140000U, 0x00000000U, 0x43D70000U, 0x00000000U, 0x00000001U, 0x40490FDBU, 0x43FA0000U, 0x40490FDBU,
        0x43FA0000U, 0x43480000U, 0x43FA0000U, 0x3FC8F5C3U, 0x42C80000U, 0x00000003U, 0x0000023AU }, 0 },
    { { 0xC25C0000U, 0x00000000U, 0x43BE0000U, 0x00000000U, 0x00000001U, 0x40490FDBU, 0x43FA0000U, 0x40490FDBU,
        0x43FA0000U, 0x43480000U, 0x43FA0000U, 0x3FC8F5C3U, 0x42C80000U, 0x00000003U, 0x0000023BU }, 0 },
    { { 0xC25C0000U, 0x00000000U, 0x43F073B6U, 0x00000000U, 0x00000001U, 0x40490FDBU, 0x447A0000U, 0x40490FDBU,
        0x447A0000U, 0x43480000U, 0x43FA0000U, 0x3FC8F5C3U, 0x42C80000U, 0x00000003U, 0x0000023CU }, 0 },
    { { 0xC38C0000U, 0x433B353FU, 0x430134BCU, 0x00000000U, 0x00000001U, 0x40490FDBU, 0x447A0000U, 0x40490FDBU,
        0x447A0000U, 0x43480000U, 0x43FA0000U, 0xBFC8F5C3U, 0x42C80000U, 0x00000003U, 0x0000023DU }, 0 }
};

static MichReporterSpawnEntry s_spawn_sub_990[2] = {
    { { 0x4511A000U, 0x00000000U, 0x45590000U, 0x00000003U, 0x0000000CU, 0x40490FDBU, 0x447A0000U, 0x40490FDBU,
        0x447A0000U, 0x43480000U, 0x43FA0000U, 0x40066666U, 0x42C80000U, 0x00000003U, 0x00000A8CU }, 0 },
    { { 0x00000000U, 0x00000000U, 0x443DC000U, 0x00000003U, 0x0000000CU, 0x3E32B8C2U, 0x43FA0000U, 0x3E32B8C2U,
        0x43960000U, 0x43480000U, 0x43FA0000U, 0x3FC7AE14U, 0x42C80000U, 0x00000003U, 0x00000A8DU }, 0 }
};

static MichReporterSpawnEntry s_spawn_sub_a10[2] = {
    { { 0xC4618000U, 0x00000000U, 0xC4680000U, 0x00000003U, 0x0000000CU, 0x40490FDBU, 0x447A0000U, 0x40490FDBU,
        0x447A0000U, 0x43480000U, 0x43FA0000U, 0x4048F5C3U, 0x42C80000U, 0x00000003U, 0x00000A28U }, 0 },
    { { 0x4506B000U, 0x00000000U, 0xC39C8000U, 0x00000003U, 0x0000000CU, 0x40490FDBU, 0x447A0000U, 0x40490FDBU,
        0x447A0000U, 0x43480000U, 0x43FA0000U, 0x40066666U, 0x42C80000U, 0x00000003U, 0x00000A29U }, 0 }
};

static MichReporterSpawnEntry s_spawn_sub_a90[1] = {
    { { 0xC3BF8000U, 0x42500000U, 0xC3B48000U, 0x00000000U, 0x00000007U, 0x40490FDBU, 0x447A0000U, 0x40490FDBU,
        0x447A0000U, 0x43480000U, 0x43FA0000U, 0x3F851EB8U, 0x42C80000U, 0x00000002U, 0xFFFFFFFFU }, 0 }
};

static MichReporterSpawnEntry s_spawn_sub_ad0[3] = {
    { { 0x43200000U, 0x43E60000U, 0xC3F00000U, 0x00000000U, 0x00000007U, 0x40490FDBU, 0x447A0000U, 0x40490FDBU,
        0x447A0000U, 0x43480000U, 0x43FA0000U, 0x3FC51EB8U, 0x42C80000U, 0x00000002U, 0xFFFFFFFFU }, 0 },
    { { 0xC40C8000U, 0x43E60000U, 0xC32C0000U, 0x00000000U, 0x00000007U, 0x40490FDBU, 0x447A0000U, 0x40490FDBU,
        0x447A0000U, 0x43480000U, 0x43FA0000U, 0x3FD06C76U, 0x42C80000U, 0x00000002U, 0xFFFFFFFFU }, 0 },
    { { 0xC3E20000U, 0x43E60000U, 0xC3290000U, 0x00000000U, 0x00000007U, 0x40490FDBU, 0x447A0000U, 0x40490FDBU,
        0x447A0000U, 0x43480000U, 0x43FA0000U, 0x3FD9999AU, 0x42C80000U, 0x00000002U, 0xFFFFFFFFU }, 0 }
};

static MichReporterSpawnEntry s_spawn_sub_b90[2] = {
    { { 0xC3000000U, 0x00000000U, 0xC400C000U, 0x00000000U, 0x00000007U, 0x40490FDBU, 0x447A0000U, 0x40490FDBU,
        0x447A0000U, 0x43480000U, 0x43FA0000U, 0xBFCA3D71U, 0x42C80000U, 0x00000003U, 0xFFFFFFFFU }, 0 },
    { { 0xC5081000U, 0x00000000U, 0xC4000000U, 0x00000000U, 0x00000007U, 0x40490FDBU, 0x447A0000U, 0x40490FDBU,
        0x447A0000U, 0x43480000U, 0x43FA0000U, 0x3FCA3D71U, 0x42C80000U, 0x00000003U, 0xFFFFFFFFU }, 0 }
};

static MichReporterSceneSpawnList s_spawn_table[RAI_SPAWN_ROWS][RAI_SPAWN_COLS];
static s32 s_spawn_table_init = 0;

static void rai_init_spawn_tables(void) {
    u32 p040;

    if (s_spawn_table_init != 0) {
        return;
    }

    s_wp_ring_a[0].next_ptr = (u32)rai_pack_ptr(&s_wp_ring_a[3]);
    s_wp_ring_a[0].prev_ptr = (u32)rai_pack_ptr(&s_wp_ring_a[1]);
    s_wp_ring_a[1].next_ptr = (u32)rai_pack_ptr(&s_wp_ring_a[0]);
    s_wp_ring_a[1].prev_ptr = (u32)rai_pack_ptr(&s_wp_ring_a[2]);
    s_wp_ring_a[2].next_ptr = (u32)rai_pack_ptr(&s_wp_ring_a[1]);
    s_wp_ring_a[2].prev_ptr = (u32)rai_pack_ptr(&s_wp_ring_a[3]);
    s_wp_ring_a[3].next_ptr = (u32)rai_pack_ptr(&s_wp_ring_a[2]);
    s_wp_ring_a[3].prev_ptr = (u32)rai_pack_ptr(&s_wp_ring_a[0]);

    s_wp_ring_b[0].next_ptr = (u32)rai_pack_ptr(&s_wp_ring_b[3]);
    s_wp_ring_b[0].prev_ptr = (u32)rai_pack_ptr(&s_wp_ring_b[1]);
    s_wp_ring_b[1].next_ptr = (u32)rai_pack_ptr(&s_wp_ring_b[0]);
    s_wp_ring_b[1].prev_ptr = (u32)rai_pack_ptr(&s_wp_ring_b[2]);
    s_wp_ring_b[2].next_ptr = (u32)rai_pack_ptr(&s_wp_ring_b[1]);
    s_wp_ring_b[2].prev_ptr = (u32)rai_pack_ptr(&s_wp_ring_b[3]);
    s_wp_ring_b[3].next_ptr = (u32)rai_pack_ptr(&s_wp_ring_b[3]);
    s_wp_ring_b[3].prev_ptr = (u32)rai_pack_ptr(&s_wp_ring_b[3]);

    s_wp_ring_c[0].next_ptr = (u32)rai_pack_ptr(&s_wp_ring_c[1]);
    s_wp_ring_c[0].prev_ptr = (u32)rai_pack_ptr(&s_wp_ring_c[1]);
    s_wp_ring_c[1].next_ptr = (u32)rai_pack_ptr(&s_wp_ring_c[0]);
    s_wp_ring_c[1].prev_ptr = (u32)rai_pack_ptr(&s_wp_ring_c[0]);

    s_spawn_sub_1d0[0].wp_ptr = (u32)rai_pack_ptr(&s_wp_ring_a[0]);
    s_spawn_sub_2e0[0].wp_ptr = (u32)rai_pack_ptr(&s_wp_ring_b[0]);
    s_spawn_sub_590[0].wp_ptr = (u32)rai_pack_ptr(&s_wp_ring_c[0]);

    memset(s_spawn_table, 0, sizeof(s_spawn_table));
    p040 = (u32)rai_pack_ptr(s_spawn_sub_040);

    s_spawn_table[0][0].entries_ptr = (u32)rai_pack_ptr(s_spawn_sub_460);
    s_spawn_table[0][1].count = 1;
    s_spawn_table[0][1].entries_ptr = (u32)rai_pack_ptr(s_spawn_sub_520);

    s_spawn_table[1][1].count = 1;
    s_spawn_table[1][1].entries_ptr = (u32)rai_pack_ptr(s_spawn_sub_420);
    s_spawn_table[1][2].entries_ptr = (u32)rai_pack_ptr(s_spawn_sub_3a0);
    s_spawn_table[1][3].count = 2;
    s_spawn_table[1][3].entries_ptr = (u32)rai_pack_ptr(s_spawn_sub_3a0);
    s_spawn_table[1][4].count = 4;
    s_spawn_table[1][4].entries_ptr = (u32)rai_pack_ptr(s_spawn_sub_590);
    s_spawn_table[1][6].count = 2;
    s_spawn_table[1][6].entries_ptr = (u32)rai_pack_ptr(s_spawn_sub_a10);
    s_spawn_table[1][7].count = 2;
    s_spawn_table[1][7].entries_ptr = (u32)rai_pack_ptr(s_spawn_sub_990);

    s_spawn_table[2][0].entries_ptr = p040;
    s_spawn_table[2][1].count = 1;
    s_spawn_table[2][1].entries_ptr = (u32)rai_pack_ptr(s_spawn_sub_a90);
    s_spawn_table[2][2].entries_ptr = p040;
    s_spawn_table[2][3].entries_ptr = p040;
    s_spawn_table[2][4].count = 3;
    s_spawn_table[2][4].entries_ptr = (u32)rai_pack_ptr(s_spawn_sub_ad0);
    s_spawn_table[2][5].count = 5;
    s_spawn_table[2][5].entries_ptr = (u32)rai_pack_ptr(s_spawn_sub_850);

    s_spawn_table[3][0].entries_ptr = p040;
    s_spawn_table[3][1].entries_ptr = p040;
    s_spawn_table[3][2].count = 1;
    s_spawn_table[3][2].entries_ptr = (u32)rai_pack_ptr(s_spawn_sub_6d0);
    s_spawn_table[3][3].entries_ptr = p040;
    s_spawn_table[3][4].count = 1;
    s_spawn_table[3][4].entries_ptr = (u32)rai_pack_ptr(s_spawn_sub_710);
    s_spawn_table[3][5].count = 1;
    s_spawn_table[3][5].entries_ptr = (u32)rai_pack_ptr(s_spawn_sub_690);
    s_spawn_table[3][6].entries_ptr = p040;
    s_spawn_table[3][7].count = 2;
    s_spawn_table[3][7].entries_ptr = (u32)rai_pack_ptr(s_spawn_sub_b90);

    s_spawn_table[4][0].entries_ptr = p040;
    s_spawn_table[4][1].count = 3;
    s_spawn_table[4][1].entries_ptr = (u32)rai_pack_ptr(s_spawn_sub_2e0);
    s_spawn_table[4][2].count = 1;
    s_spawn_table[4][2].entries_ptr = (u32)rai_pack_ptr(s_spawn_sub_790);
    s_spawn_table[4][3].count = 1;
    s_spawn_table[4][3].entries_ptr = (u32)rai_pack_ptr(s_spawn_sub_1d0);
    s_spawn_table[4][4].count = 3;
    s_spawn_table[4][4].entries_ptr = p040;
    s_spawn_table[4][5].entries_ptr = p040;

    s_spawn_table[5][0].entries_ptr = p040;
    s_spawn_table[5][1].count = 1;
    s_spawn_table[5][1].entries_ptr = (u32)rai_pack_ptr(s_spawn_sub_7d0);

    s_spawn_table[6][0].count = 1;
    s_spawn_table[6][0].entries_ptr = (u32)rai_pack_ptr(s_spawn_sub_810);
    s_spawn_table[6][1].entries_ptr = p040;
    s_spawn_table[6][2].entries_ptr = p040;

    s_spawn_table[7][0].entries_ptr = p040;
    s_spawn_table[7][1].entries_ptr = p040;

    s_spawn_table_init = 1;
}

void Actor_GetOrSetField_013(void *obj_a, f32 scalar_a) {
    MichReporterTrailElem *elem = obj_a;

    elem->scalar_10 = scalar_a;
}

void Actor_GetOrSetField_014(void *obj_a, f32 scalar_a) {
    MichReporterTrailElem *elem = obj_a;

    elem->scalar_14 = scalar_a;
}

void Actor_GetOrSetField_015(void *obj_a, s32 val_b) {
    MichReporterTrailElem *elem = obj_a;

    elem->blend_mode_18 = val_b;
}

s32 Actor_ProcessStep_015(void *obj_a) {
    MichReporterEmitter *self = obj_a;
    MichReporterTrailElem *elems = rai_unpack_ptr((s32)self->elem_buf_ptr);
    s32 i;

    for (i = 0; i < self->elem_count; i++) {
        Actor_UpdateHelper_008(&elems[i]);
    }
    Audio_UpdateHelper_008(rai_offset(self, 0x20));
    if (self->elem_buf_ptr != 0U) {
        Boot_ProcessStep_009((s32)self->elem_buf_ptr);
    }
    self->zero_14 = 0.0f;
    self->elem_buf_ptr = 0;
    self->elem_count = 0;
    self->state_a_0c = 0;
    self->task_a_10 = 0;
    return 0;
}

s32 Actor_ProcessStep_016(void *obj_a, s32 val_b, s32 val_c) {
    MichReporterEmitter *self = obj_a;

    if (self->state_a_0c == 1) {
        if (Core_UpdateHelper_016(self->task_a_10) != 0) {
            u8 *disp_base = rai_offset(g_DisplayBufferState, (g_RenderViewContext << 12));

            Audio_UpdateHelper_009(rai_offset(self, 0x20), (s32)self->zero_14);
            Audio_ProcessStep_012(rai_offset(self, 0x70), rai_offset(self, 0x20));
            Audio_GetOrSetField_008(rai_pack_ptr(rai_offset(self, 0x20)), rai_pack_ptr(disp_base));
            self->state_a_0c = 2;
            Actor_ProcessStep_019(self, Actor_GetOrSetField_016((s32)self->aux_2bc_ptr), 10, 40.0f, 10.0f);
            Actor_GetOrSetField_017(rai_pack_ptr(self), 1);
        }
    } else if (self->state_a_0c == 0) {
        self->task_a_10 = Core_ProcessStep_063(rai_unpack_ptr(val_b), val_c, &self->zero_14, 0);
        self->state_a_0c = 1;
    }
    return 0;
}

s32 Actor_GetOrSetField_016(s32 val_a) {
    return val_a + 0x20;
}

s32 Actor_ProcessStep_017(s32 val_a, void *obj_b) {
    MichReporterModelNode *node = obj_b;
    s32 total = (s32)node->child_count;
    s32 sum = 0;
    s32 i;

    for (i = 0; i < total; i++) {
        sum += Actor_ProcessStep_017(val_a, rai_unpack_ptr((s32)node->children_ptr[i]));
    }
    return total + sum;
}

s32 Actor_ProcessStep_018(void *obj_a, s32 val_b, void *obj_c) {
    MichReporterEmitter *self = obj_a;
    MichReporterModelNode *node = rai_unpack_ptr(val_b);
    s32 *idx_ptr = obj_c;
    MichReporterTrailElem *elems = rai_unpack_ptr((s32)self->elem_buf_ptr);
    s32 idx = *idx_ptr;
    s32 i;

    Actor_GetOrSetField_012(&elems[idx]);
    Actor_GetOrSetField_013(&elems[idx], self->param_2b0);
    Actor_GetOrSetField_014(&elems[idx], self->param_2b4);
    Actor_GetOrSetField_015(&elems[idx], self->param_2b8);
    Actor_ProcessStep_014(&elems[idx], val_b, rai_pack_ptr(rai_offset(self, 0x20)));
    *idx_ptr = idx + 1;

    for (i = 0; i < (s32)node->child_count; i++) {
        Actor_ProcessStep_018(self, (s32)node->children_ptr[i], idx_ptr);
    }
    return *idx_ptr;
}

s32 Actor_ProcessStep_019(void *obj_a, s32 val_b, s32 val_c, f32 scalar_a, f32 scalar_b) {
    MichReporterEmitter *self = obj_a;
    const MichResourceHandle *handle;
    void *root_node;
    s32 slot_idx = 0;
    s32 root_count;
    s32 total_elems;
    s32 i;

    self->model_handle_ptr = (u32)val_b;
    self->param_2b0 = scalar_a;
    self->param_2b4 = scalar_b;
    self->param_2b8 = val_c;

    handle = rai_unpack_ptr(val_b);
    root_count = Render_UpdateHelper_017(rai_unpack_ptr(val_b));
    root_node = rai_unpack_ptr((s32)ResourceHandle_GetSlotValue(handle, 0));

    total_elems = root_count;
    for (i = 0; i < root_count; i++) {
        total_elems += Actor_ProcessStep_017(rai_pack_ptr(self), root_node);
    }
    self->elem_count = total_elems;
    self->elem_buf_ptr = (u32)Boot_ProcessStep_007(self->elem_count << 5);

    for (i = 0; i < root_count; i++) {
        slot_idx = Actor_ProcessStep_018(self, rai_pack_ptr(root_node), &slot_idx);
    }

    Actor_UpdateHelper_006(rai_pack_ptr(rai_offset(self, 0xD0)));
    Actor_ProcessStep_005(rai_offset(self, 0xD0), 0);
    Audio_UpdateHelper_012(rai_pack_ptr(rai_offset(self, 0x190)));
    Audio_ProcessStep_014(rai_offset(self, 0x190), 0);
    Audio_UpdateHelper_012(rai_pack_ptr(rai_offset(self, 0x1F0)));
    Audio_ProcessStep_014(rai_offset(self, 0x1F0), 1);
    Audio_UpdateHelper_013(rai_pack_ptr(rai_offset(self, 0x250)));
    Audio_ProcessStep_015(rai_offset(self, 0x250), 1);
    return 0;
}

void Actor_GetOrSetField_017(s32 val_a, s32 val_b) {
    u8 *base = rai_unpack_ptr(val_a);

    Actor_ProcessStep_005(base + 0xD0, val_b & 0xFF);
}

s32 Actor_GetOrSetField_018(void *obj_a) {
    MichReporterEmitter *self = obj_a;

    return self->state_a_0c;
}

f32 Actor_ProcessStep_020(s32 val_a, void *obj_b, f32 scalar_a) {
    f32 half = scalar_a / 2.0f;
    f32 neg_half = -half;
    MichVec4 *quad = obj_b;

    (void)val_a;
    quad[0].x = neg_half;
    quad[0].y = neg_half;
    quad[0].z = 0.0f;
    quad[0].w = 1.0f;
    quad[1].x = 0.0f;
    quad[1].y = 1.0f;
    quad[1].z = 1.0f;

    quad[2].x = half;
    quad[2].y = neg_half;
    quad[2].z = 0.0f;
    quad[2].w = 1.0f;
    quad[3].x = 0.0f;
    quad[3].y = 0.0f;
    quad[3].z = 1.0f;

    quad[4].x = neg_half;
    quad[4].y = half;
    quad[4].z = 0.0f;
    quad[4].w = 1.0f;
    quad[5].x = 1.0f;
    quad[5].y = 1.0f;
    quad[5].z = 1.0f;

    quad[6].x = half;
    quad[6].y = half;
    quad[6].z = 0.0f;
    quad[6].w = 1.0f;
    quad[7].x = 1.0f;
    quad[7].y = 0.0f;
    quad[7].z = 1.0f;
    return 0.0f;
}

s32 Actor_ProcessStep_021(void *obj_a, s32 val_b) {
    MichReporterEmitter *self = obj_a;
    u8 *big_arr;
    MichReporterSparkSlotA *slots;
    s32 i;

    self->count_2f8 = val_b;
    self->big_350_ptr = (u32)Boot_ProcessStep_007(self->count_2f8 << 9);
    self->sub_34c_ptr = (u32)Boot_ProcessStep_007(self->count_2f8 << 8);
    big_arr = rai_unpack_ptr((s32)self->big_350_ptr);
    slots = rai_unpack_ptr((s32)self->sub_34c_ptr);

    for (i = 0; i < self->count_2f8; i++) {
        u8 *big_slot = big_arr + (i * RAI_PARTICLE_STRIDE_LARGE);
        MichReporterSparkSlotA *slot = &slots[i];
        s32 j;

        Actor_GetOrSetField_006(big_slot);
        Actor_ProcessStep_007(rai_pack_ptr(big_slot));
        Actor_ProcessStep_008(big_slot, 0);
        Actor_GetOrSetField_007(big_slot, rai_pack_ptr(slot->quad_60));

        slot->vec0.x = 0.0f;
        slot->vec0.y = 0.0f;
        slot->vec0.z = 0.0f;
        slot->vec0.w = 1.0f;
        slot->vec1.x = 0.0f;
        slot->vec1.y = 0.0f;
        slot->vec1.z = 0.0f;
        slot->vec1.w = 1.0f;

        for (j = 0; j < 4; j++) {
            slot->col[j].x = 40.0f;
            slot->col[j].y = 0.0f;
            slot->col[j].z = 0.0f;
            slot->col[j].w = 0.0f;
        }

        Actor_ProcessStep_020(rai_pack_ptr(self), slot->quad_60, 1.0f);
        slot->active_fc = 0;
        slot->rand_0 = rai_unpack_f32(Actor_UpdateHelper_005());
        slot->rand_1 = rai_unpack_f32(Actor_UpdateHelper_005());
        slot->rand_2 = rai_unpack_f32(Actor_UpdateHelper_005());
        slot->rand_3 = rai_unpack_f32(Actor_UpdateHelper_005());
        slot->rand_4 = rai_unpack_f32(Actor_UpdateHelper_005());
        slot->group_idx = i % (self->count_2f8 / 5);
    }

    Actor_GetOrSetField_019(rai_pack_ptr(self), 0, 0.0f, 0.0f, 0.0f);
    Actor_GetOrSetField_019(rai_pack_ptr(self), 1, 0.0f, 0.0f, 0.0f);
    self->emit_a_timer_320 = 0;
    self->emit_a_scale_328 = 15.0f;
    self->emit_a_mode_324 = 0;
    self->emit_a_sub_timer_334 = 0;
    self->emit_a_sub_state_338 = 0;
    self->emit_a_active_33c = 0;
    /* TODO: game_protos.h declares 5 args for Anim_ProcessStep_028; binary passes 2 args ($a0, $a1). */
    Anim_ProcessStep_028(rai_offset(self, 0x360), (s32)RAI_ANIM_ID_DEFAULT, 0, 0, 0);

    self->color_390[0] = 50.0f;
    self->color_390[1] = 95.0f;
    self->color_390[2] = 50.0f;
    self->color_3d0[0] = 0.0f;
    self->color_3d0[1] = 95.0f;
    self->color_3d0[2] = 0.0f;

    /* TODO: game_protos.h declares 7 args for Audio_ProcessStep_011; binary passes 1 ptr in $a0. */
    Audio_ProcessStep_011(rai_offset(self, 0x230), 0, 0, 0, 0, 0, 0);
    Actor_UpdateHelper_006(rai_pack_ptr(self));
    Actor_ProcessStep_005(self, 1);
    Audio_UpdateHelper_012(rai_pack_ptr(rai_offset(self, 0xC0)));
    Audio_ProcessStep_014(rai_offset(self, 0xC0), 0);
    Audio_UpdateHelper_012(rai_pack_ptr(rai_offset(self, 0x120)));
    Audio_ProcessStep_014(rai_offset(self, 0x120), 1);
    Audio_UpdateHelper_013(rai_pack_ptr(rai_offset(self, 0x180)));
    Audio_ProcessStep_015(rai_offset(self, 0x180), 1);
    return 0;
}

void Actor_ProcessStep_022(s32 val_a) {
    MichReporterEmitter *self = rai_unpack_ptr(val_a);

    Audio_UpdateHelper_008(rai_offset(self, 0x1E0));
    if (self->big_350_ptr != 0U) {
        Boot_ProcessStep_009((s32)self->big_350_ptr);
    }
    if (self->sub_34c_ptr != 0U) {
        Boot_ProcessStep_009((s32)self->sub_34c_ptr);
    }
    self->big_350_ptr = 0;
    self->sub_34c_ptr = 0;
    self->buf_2f0_ptr = 0;
    self->task_c_2f4 = 0;
    self->state_c_2fc = 0;
}

s32 Actor_ProcessStep_023(void *obj_a, s32 val_b, s32 val_c) {
    MichReporterEmitter *self = obj_a;

    if (self->state_c_2fc == 1) {
        if (Core_UpdateHelper_016(self->task_c_2f4) != 0) {
            u8 *disp_base = rai_offset(g_DisplayBufferState, (g_RenderViewContext << 12));

            Audio_UpdateHelper_009(rai_offset(self, 0x1E0), (s32)self->buf_2f0_ptr);
            Audio_ProcessStep_012(rai_offset(self, 0x230), rai_offset(self, 0x1E0));
            Audio_GetOrSetField_008(rai_pack_ptr(rai_offset(self, 0x1E0)), rai_pack_ptr(disp_base));
            self->state_c_2fc = 2;
        }
    } else if (self->state_c_2fc == 0) {
        Actor_ProcessStep_021(self, 200);
        self->task_c_2f4 = Core_ProcessStep_063(rai_unpack_ptr(val_b), val_c, &self->buf_2f0_ptr, 0);
        self->state_c_2fc = 1;
    }
    return 0;
}

s32 Actor_GetOrSetField_019(s32 val_a, s32 val_b, f32 scalar_a, f32 scalar_b, f32 scalar_c) {
    MichReporterEmitter *self = rai_unpack_ptr(val_a);

    self->vec_300[val_b][0] = scalar_a;
    self->vec_300[val_b][1] = scalar_b;
    self->vec_300[val_b][2] = scalar_c;
    return 0;
}

s32 Actor_GetOrSetField_020(void *obj_a) {
    MichReporterEmitter *self = obj_a;

    return self->state_c_2fc;
}

f32 Actor_ProcessStep_024(s32 val_a, void *obj_b, s32 val_c) {
    f32 half = (f32)val_c / 2.0f;
    f32 neg_half = -half;
    MichVec4 *quad = obj_b;

    (void)val_a;
    quad[0].x = neg_half;
    quad[0].y = neg_half;
    quad[0].z = 0.0f;
    quad[0].w = 1.0f;
    quad[1].x = 0.0f;
    quad[1].y = 0.0f;
    quad[1].z = 1.0f;

    quad[2].x = half;
    quad[2].y = neg_half;
    quad[2].z = 0.0f;
    quad[2].w = 1.0f;
    quad[3].x = 1.0f;
    quad[3].y = 0.0f;
    quad[3].z = 1.0f;

    quad[4].x = neg_half;
    quad[4].y = half;
    quad[4].z = 0.0f;
    quad[4].w = 1.0f;
    quad[5].x = 0.0f;
    quad[5].y = 1.0f;
    quad[5].z = 1.0f;

    quad[6].x = half;
    quad[6].y = half;
    quad[6].z = 0.0f;
    quad[6].w = 1.0f;
    quad[7].x = 1.0f;
    quad[7].y = 1.0f;
    quad[7].z = 1.0f;
    return 0.0f;
}

s32 Actor_ProcessStep_025(void *obj_a, s32 val_b) {
    MichReporterEmitter *self = obj_a;
    u8 *big_arr;
    MichReporterSparkSlotB *slots;
    s32 i;

    self->count_298 = val_b;
    self->big_36c_ptr = (u32)Boot_ProcessStep_007(self->count_298 << 9);
    self->sub_368_ptr = (u32)Boot_ProcessStep_007(self->count_298 * (s32)sizeof(MichReporterSparkSlotB));
    big_arr = rai_unpack_ptr((s32)self->big_36c_ptr);
    slots = rai_unpack_ptr((s32)self->sub_368_ptr);

    for (i = 0; i < self->count_298; i++) {
        u8 *big_slot = big_arr + (i * RAI_PARTICLE_STRIDE_LARGE);
        MichReporterSparkSlotB *slot = &slots[i];
        f32 r3;
        f32 ang;
        s32 j;

        Actor_GetOrSetField_006(big_slot);
        Actor_ProcessStep_007(rai_pack_ptr(big_slot));
        Actor_ProcessStep_008(big_slot, 1);
        Actor_GetOrSetField_007(big_slot, rai_pack_ptr(slot->quad_70));

        slot->vec0.x = 0.0f;
        slot->vec0.y = 0.0f;
        slot->vec0.z = 0.0f;
        slot->vec0.w = 1.0f;
        slot->vec1.x = 0.0f;
        slot->vec1.y = 0.0f;
        slot->vec1.z = 0.0f;
        slot->vec1.w = 1.0f;
        slot->vec2.x = 0.0f;
        slot->vec2.y = 0.0f;
        slot->vec2.z = 0.0f;
        slot->vec2.w = 1.0f;

        for (j = 0; j < 4; j++) {
            slot->col[j].x = 33.0f;
            slot->col[j].y = 33.0f;
            slot->col[j].z = 49.0f;
            slot->col[j].w = 0.0f;
        }

        Actor_ProcessStep_024(rai_pack_ptr(self), slot->quad_70, 500);
        slot->active_104 = 0;
        slot->rand_0 = rai_unpack_f32(Actor_UpdateHelper_005());
        slot->rand_1 = rai_unpack_f32(Actor_UpdateHelper_005());
        slot->rand_2 = rai_unpack_f32(Actor_UpdateHelper_005());
        r3 = rai_unpack_f32(Actor_UpdateHelper_005());
        slot->rand_3 = r3;
        ang = RAI_TWO_PI * (r3 - 1.0f);
        slot->vec2.y = ang;
        slot->angle_100 = ang;
    }

    Actor_GetOrSetField_021(self, 0.0f, 0.0f, 0.0f);
    self->aux_2bc_ptr = 0;
    self->emit_b_scale_2cc = 50.0f;
    self->emit_b_active_348 = 0;
    self->emit_b_timer_2c0 = 0;
    self->emit_b_mode_2c4 = 0;
    self->emit_b_alpha_2c8 = 1.0f;
    /* TODO: game_protos.h declares 5 args for Anim_ProcessStep_028; binary passes 2 args ($a0, $a1). */
    Anim_ProcessStep_028(rai_offset(self, 0x380), (s32)RAI_ANIM_ID_DEFAULT, 0, 0, 0);

    self->color_3b0[0] = 50.0f;
    self->color_3b0[1] = 95.0f;
    self->color_3b0[2] = 50.0f;
    self->color_3f0[0] = 0.0f;
    self->color_3f0[1] = 95.0f;
    self->color_3f0[2] = 0.0f;

    Audio_UpdateHelper_011(rai_pack_ptr(self));
    Audio_ProcessStep_013(self, 0);
    Audio_UpdateHelper_012(rai_pack_ptr(rai_offset(self, 0xC0)));
    Audio_ProcessStep_014(rai_offset(self, 0xC0), 0);
    Audio_UpdateHelper_012(rai_pack_ptr(rai_offset(self, 0x120)));
    Audio_ProcessStep_014(rai_offset(self, 0x120), 0);
    Audio_UpdateHelper_013(rai_pack_ptr(rai_offset(self, 0x180)));
    Audio_ProcessStep_015(rai_offset(self, 0x180), 1);
    return 0;
}

void Actor_UpdateHelper_009(s32 val_a) {
    MichReporterEmitter *self = rai_unpack_ptr(val_a);

    Audio_UpdateHelper_008(rai_offset(self, 0x1E0));
    if (self->big_36c_ptr != 0U) {
        Boot_ProcessStep_009((s32)self->big_36c_ptr);
    }
    if (self->sub_368_ptr != 0U) {
        Boot_ProcessStep_009((s32)self->sub_368_ptr);
    }
    self->state_b_29c = 0;
    self->big_36c_ptr = 0;
    self->sub_368_ptr = 0;
    self->buf_290_ptr = 0;
}

s32 Actor_ProcessStep_026(void *obj_a, s32 val_b, s32 val_c) {
    MichReporterEmitter *self = obj_a;

    if (self->state_b_29c == 1) {
        if (Core_UpdateHelper_016(self->task_b_294) != 0) {
            u8 *disp_base = rai_offset(g_DisplayBufferState, (g_RenderViewContext << 12));

            Audio_UpdateHelper_009(rai_offset(self, 0x1E0), (s32)self->buf_290_ptr);
            Audio_ProcessStep_012(rai_offset(self, 0x230), rai_offset(self, 0x1E0));
            Audio_GetOrSetField_008(rai_pack_ptr(rai_offset(self, 0x1E0)), rai_pack_ptr(disp_base));
            self->state_b_29c = 2;
        }
    } else if (self->state_b_29c == 0) {
        Actor_ProcessStep_025(self, 100);
        self->task_b_294 = Core_ProcessStep_063(rai_unpack_ptr(val_b), val_c, &self->buf_290_ptr, 0);
        self->state_b_29c = 1;
    }
    return 0;
}

s32 Actor_GetOrSetField_021(void *obj_a, f32 scalar_a, f32 scalar_b, f32 scalar_c) {
    MichReporterEmitter *self = obj_a;

    self->vec_2a0[0] = scalar_a;
    self->vec_2a0[1] = scalar_b;
    self->vec_2a0[2] = scalar_c;
    return 0;
}

s32 Actor_GetOrSetField_022(void *obj_a, void *obj_b) {
    f32 *dst = obj_a;
    const f32 *src = obj_b;

    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
    return rai_pack_ptr(dst);
}

s32 Actor_GetOrSetField_023(void *obj_a) {
    MichReporterEmitter *self = obj_a;

    return self->state_b_29c;
}

s32 Actor_ProcessStep_027(void *obj_a, void *obj_b) {
    MichReporterManager *self = obj_a;
    MichReporterWorldCtx *world = obj_b;
    s32 i;

    self->world_root_7a68 = world->world_root_000;
    self->player_pair_7a98 = world->player_pair_ptr;
    self->world_sub_000 = world->world_sub_251c;
    self->world_ctx_ptr = (u32)rai_pack_ptr(world);

    for (i = 0; i < RAI_MAX_SLOTS; i++) {
        self->slot_active[i] = 0;
        /* TODO: game_protos.h omits 3rd ptr arg $a2 (shared_7aa4) for Actor_UpdateHelper_015. */
        Actor_UpdateHelper_015(rai_pack_ptr(self->slots[i].body), rai_pack_ptr(world));
    }
    ViewportRect_InitDefault(&self->rect_7a84);
    return 0;
}

static void rai_step28_update_gp_state(MichReporterManager *self) {
    MichReporterSceneSpawnList *spawn = rai_unpack_ptr((s32)self->spawn_list_ptr);
    void *equip_raw = g_MathFieldWork;
    const MichEquipSlots *equip = equip_raw;
    MichReporterWorldCtx *world;
    s32 i;

    switch (g_ActorGpState_001) {
    case 0:
        for (i = 0; i < spawn->count; i++) {
            if (self->slot_active[i] == 1) {
                MichReporterSubState *sub = rai_unpack_ptr(Actor_GetOrSetField_025(rai_pack_ptr(self->slots[i].body)));
                if ((sub->flags_28 >> 27) == 1U) {
                    /* TODO: game_protos.h declares Audio_GetOrSetField_102(void); binary passes g_MathFieldWork. */
                    Audio_GetOrSetField_102();
                    g_ActorGpState_001 = 1;
                }
            }
        }
        break;
    case 1:
        if (EquipSlots_HasAnyAssigned(equip) != 0) {
            break;
        }
        world = rai_unpack_ptr((s32)self->world_ctx_ptr);
        if (Actor_UpdateHelper_035(world->audio_handle_2524) != 0) {
            break;
        }
        if (world->state_2580 != 1 || world->state_2584 != 1) {
            Audio_ProcessStep_096(
                rai_pack_ptr(g_MathFieldWork),
                RAI_AUDIO_BG_PARAM,
                RAI_AUDIO_VOL_MAX,
                RAI_AUDIO_VOL_MAX,
                1
            );
        }
        g_ActorGpState_001 = 2;
        break;
    case 2:
        if (EquipSlots_HasAnyAssigned(equip) != 0) {
            g_ActorGpState_002 = 0;
            g_ActorGpState_001 = 3;
        }
        break;
    default:
        break;
    }
}

static void rai_step28_update_slots(MichReporterManager *self, s32 val_b) {
    MichReporterSceneSpawnList *spawn = rai_unpack_ptr((s32)self->spawn_list_ptr);
    s32 i;

    for (i = 0; i < spawn->count; i++) {
        if (self->slot_active[i] == 1) {
            Actor_ProcessStep_039(self->slots[i].body, val_b);
        }
    }

    for (i = 0; i < spawn->count; i++) {
        s32 j;
        s32 ai_state;
        MichReporterWorldCtx *world;
        s32 *pair;

        if (self->slot_active[i] != 1) {
            continue;
        }

        for (j = i + 1; j < spawn->count; j++) {
            if (self->slot_active[j] == 1) {
                Actor_TrigCalc_003(
                    rai_pack_ptr(self),
                    rai_pack_ptr(self->slots[i].body),
                    rai_pack_ptr(self->slots[j].body)
                );
            }
        }

        ai_state = Actor_GetOrSetField_061(self->slots[i].body);
        if (ai_state != 0 && ai_state != 2 && ai_state != 3 && ai_state != 8) {
            continue;
        }

        world = rai_unpack_ptr((s32)self->world_ctx_ptr);
        pair = rai_unpack_ptr((s32)world->player_pair_ptr);
        Actor_TrigCalc_002(rai_pack_ptr(self), pair[0], rai_pack_ptr(self->slots[i].body));
        if (world->state_2580 != 4 || world->state_2584 != 2) {
            Actor_TrigCalc_002(rai_pack_ptr(self), pair[2], rai_pack_ptr(self->slots[i].body));
        }
    }
}

static void rai_step28_check_clear(MichReporterManager *self) {
    MichReporterSceneSpawnList *spawn = rai_unpack_ptr((s32)self->spawn_list_ptr);
    void *equip_raw = g_MathFieldWork;
    const MichEquipSlots *equip = equip_raw;
    const MichCameraUnit *cam = equip_raw;
    s32 alive_cnt = 0;
    s32 cleared_cnt = 0;
    s32 i;

    for (i = 0; i < spawn->count; i++) {
        MichReporterAuxState *aux = rai_unpack_ptr(Actor_GetOrSetField_024(self->slots[i].body));
        if (aux->active_flag_38 != 0) {
            alive_cnt++;
            if (Actor_GetOrSetField_061(self->slots[i].body) == 8) {
                cleared_cnt++;
            } else {
                (void)Actor_GetOrSetField_061(self->slots[i].body);
            }
        }
    }

    if (alive_cnt != 0 && cleared_cnt == alive_cnt) {
        MichReporterWorldCtx *world = rai_unpack_ptr((s32)self->world_ctx_ptr);
        Audio_ProcessStep_066(world->audio_handle_2524, RAI_AUDIO_SFX_CLEAR);
    }

    if (Actor_ProcessStep_029(self) != 0) {
        return;
    }

    if (EquipSlots_HasAnyAssigned(equip) == 0) {
        g_ActorGpState_002 = 0;
        return;
    }

    if (g_ActorGpState_002 == 0) {
        if (CameraUnit_IsFlagBit3Set(cam) != 0) {
            /* TODO: game_protos.h declares Audio_GetOrSetField_102(void); binary passes g_MathFieldWork. */
            Audio_GetOrSetField_102();
            self->active_flag_7a80 = 0;
            g_ActorGpState_002 = 1;
            g_ActorGpState_001 = 0;
        }
    } else if (g_ActorGpState_002 == 1) {
        g_ActorGpState_003++;
        if (g_ActorGpState_003 >= 0x1F) {
            g_ActorGpState_002 = 0;
            g_ActorGpState_003 = 0;
        }
    }
}

s32 Actor_ProcessStep_028(void *obj_a, s32 val_b) {
    MichReporterManager *self = obj_a;

    if (self->active_flag_7a80 == 1) {
        rai_step28_update_gp_state(self);
    }
    rai_step28_update_slots(self, val_b);
    if (self->active_flag_7a80 == 1) {
        rai_step28_check_clear(self);
    } else {
        g_ActorGpState_001 = 0;
    }
    return 0;
}

s32 Actor_GetOrSetField_024(void *obj_a) {
    u8 *base = obj_a;
    s32 val = 0;

    memcpy(&val, base + 0xDB0, sizeof(val));
    return val;
}

s32 Actor_GetOrSetField_025(s32 val_a) {
    return val_a + 0xD20;
}

s32 Actor_ProcessStep_029(void *obj_a) {
    MichReporterManager *self = obj_a;
    MichReporterSceneSpawnList *spawn = rai_unpack_ptr((s32)self->spawn_list_ptr);
    s32 i;

    for (i = 0; i < spawn->count; i++) {
        s32 state = Actor_GetOrSetField_061(self->slots[i].body);
        if (state != 0 && state != 2 && state != 8) {
            return 1;
        }
    }
    return 0;
}

s32 Actor_TrigCalc_002(s32 val_a, s32 val_b, s32 val_c) {
    MichReporterManager *self = rai_unpack_ptr(val_a);
    MichReporterSubState *sub = rai_unpack_ptr(Actor_GetOrSetField_025(val_c));
    MichVec4 pos_b;
    MichVec4 pos_c;
    MichVec4 pos_work;
    MichVec4 delta;
    MichVec4 probe;
    MichVec4 hit_norm;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 dist;
    f32 thresh;
    f32 ang;
    f32 push;

    Audio_GetOrSetField_043(rai_unpack_ptr(val_b), &pos_b);
    Actor_GetOrSetField_031(rai_unpack_ptr(val_c), &pos_c);
    Actor_GetOrSetField_022(&pos_work, &pos_b);

    dx = pos_b.x - pos_c.x;
    dy = pos_b.y - pos_c.y;
    dz = pos_b.z - pos_c.z;
    dist = sqrtf((dy * dy) + (dx * dx) + (dz * dz));
    thresh = 0.5f * (sub->radius_30 + sub->depth_38);
    if (!(dist < thresh)) {
        return 0;
    }

    ang = atan2f(dx, dz);
    push = RAI_RAD_SCALE * (thresh - dist);
    pos_work.x += push * sinf(ang);
    pos_work.z += push * cosf(ang);

    delta.x = pos_work.x - pos_b.x;
    delta.y = pos_work.y - pos_b.y;
    delta.z = pos_work.z - pos_b.z;
    delta.w = 1.0f;

    probe.x = pos_b.x;
    probe.y = pos_b.y + sub->height_34 + RAI_PROBE_EPS;
    probe.z = pos_b.z;
    probe.w = 1.0f;

    hit_norm.x = 0.0f;
    hit_norm.y = 0.0f;
    hit_norm.z = 0.0f;
    hit_norm.w = 1.0f;

    /* TODO: game_protos.h types Render_ProcessStep_171 as f32; binary returns s32 hit boolean. */
    if ((s32)Render_ProcessStep_171(
            (s32)self->world_sub_000,
            rai_pack_ptr(&delta),
            rai_pack_ptr(&probe),
            rai_pack_ptr(&hit_norm),
            Actor_GetOrSetField_026(val_b)
        ) != 0) {
        f32 hit_t = Render_GetOrSetField_056(rai_unpack_ptr((s32)self->world_sub_000));
        pos_work.x = pos_b.x + (delta.x * hit_t);
        pos_work.z = pos_b.z + (delta.z * hit_t);
    }

    Audio_UpdateHelper_035(rai_unpack_ptr(val_b), &pos_work);
    return 1;
}

s32 Actor_GetOrSetField_026(s32 val_a) {
    return val_a + 0x2DB0;
}

s32 Actor_TrigCalc_003(s32 val_a, s32 val_b, s32 val_c) {
    MichReporterAuxState *aux_b;
    MichReporterAuxState *aux_c;
    MichVec4 pos_b;
    MichVec4 pos_c;
    MichVec4 pos_work;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 dist;
    f32 thresh;
    f32 ang;
    f32 push;

    (void)val_a;
    Actor_GetOrSetField_031(rai_unpack_ptr(val_b), &pos_b);
    Actor_GetOrSetField_031(rai_unpack_ptr(val_c), &pos_c);
    Actor_GetOrSetField_022(&pos_work, &pos_b);

    dx = pos_b.x - pos_c.x;
    dy = pos_b.y - pos_c.y;
    dz = pos_b.z - pos_c.z;
    dist = sqrtf((dy * dy) + (dx * dx) + (dz * dz));

    aux_b = rai_unpack_ptr(Actor_GetOrSetField_024(rai_unpack_ptr(val_b)));
    aux_c = rai_unpack_ptr(Actor_GetOrSetField_024(rai_unpack_ptr(val_c)));
    thresh = 0.5f * (s_rai_radii_table[aux_b->size_kind_0c] + s_rai_radii_table[aux_c->size_kind_0c]);
    if (dist < thresh) {
        ang = atan2f(dx, dz);
        push = 0.5f * (thresh - dist);
        pos_work.x += push * sinf(ang);
        pos_work.z += push * cosf(ang);
        Actor_ProcessStep_038(val_b, pos_work.x, pos_work.y, pos_work.z);
    }
    return 0;
}

void Actor_ProcessStep_030(void *obj_a, s32 val_b, s32 val_c, s32 val_d) {
    MichReporterManager *self = obj_a;
    MichReporterSceneSpawnList *spawn = rai_unpack_ptr((s32)self->spawn_list_ptr);
    s32 i;

    self->param_7a74 = val_b;
    self->param_7a78 = val_c;
    self->param_7a7c = val_d;

    for (i = 0; i < spawn->count; i++) {
        if (self->slot_active[i] == 1) {
            Actor_UpdateHelper_020(rai_pack_ptr(self->slots[i].body), val_b, val_c);
        }
    }
}

void Actor_ProcessStep_031(void *obj_a, s32 val_b) {
    MichReporterManager *self = obj_a;
    MichReporterSceneSpawnList *spawn;
    MichReporterSpawnEntry *entries;
    s32 i;

    rai_init_spawn_tables();
    spawn = &s_spawn_table[g_ActorBuffer_002][g_ActorBuffer_003];
    self->spawn_list_ptr = (u32)rai_pack_ptr(spawn);
    entries = rai_unpack_ptr((s32)spawn->entries_ptr);
    self->active_flag_7a80 = 0;

    for (i = 0; i < spawn->count; i++) {
        Actor_ProcessStep_037(self->slots[i].body, val_b, rai_pack_ptr(&entries[i]));
        self->slot_active[i] = 1;
    }
}

void Actor_ProcessStep_032(void *obj_a) {
    MichReporterManager *self = obj_a;
    MichReporterSceneSpawnList *spawn = rai_unpack_ptr((s32)self->spawn_list_ptr);
    s32 i;

    self->active_flag_7a80 = 0;
    for (i = 0; i < spawn->count; i++) {
        Actor_UpdateHelper_016(rai_pack_ptr(self->slots[i].body));
        self->slot_active[i] = 0;
    }
}
