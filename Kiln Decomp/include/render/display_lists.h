#ifndef RENDER_DISPLAY_LISTS_H
#define RENDER_DISPLAY_LISTS_H

#include "common.h"
#include "types/all_types.h"

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

#define DL_VIF_CMD_BASE          0x11000000U
#define DL_U32_SIGN_BIT          0x80000000U
#define DL_FLAG_BIT13_MASK       0x00002000U
#define DL_FLAG_BIT14_MASK       0x00004000U
#define DL_PKT_BIT20_MASK        0x00100000U
#define DL_PKT_BITS34_MASK       0x00000018U
#define DL_PKT_BIT20_KEEP_MASK   0xFC007FFFU
#define DL_DMA_TAG_ID_MASK       0x00000070U
#define DL_DMA_TAG_ID_CNT        0x00000020U
#define DL_RGBA_BYTE0_MASK       0xFFFFFF00U
#define DL_RGBA_BYTE1_MASK       0xFFFF00FFU
#define DL_RGBA_BYTE2_MASK       0xFF00FFFFU

/* Byte offsets from g_RenderTable_001 (0x0021DF60) to VU1 microcode descriptor tables */
#define DL_MICRO_OFF_1C3D0       (-0x1B90)
#define DL_MICRO_OFF_1D180       (-0x0DE0)
#define DL_MICRO_OFF_1DF60       0
#define DL_MICRO_OFF_1FA30       0x1AD0
#define DL_MICRO_OFF_207C0       0x2860
#define DL_MICRO_OFF_21610       0x36B0
#define DL_MICRO_OFF_22480       0x4520
#define DL_MICRO_OFF_23240       0x52E0
#define DL_MICRO_OFF_24090       0x6130
#define DL_MICRO_OFF_24E50       0x6EF0

typedef struct MichDlDmaDesc {
    u16 qwc;
    u16 pad_02;
    u32 addr;
    u32 vif_cmd;
    u32 extra;
} MichDlDmaDesc;

typedef struct MichDlMeshGroup {
    s32 hdr_addr;
    s32 alt_hdr_addr;
    s32 pkt_addr;
    s16 mesh_count;
    u16 pad_0e;
    u8 reserved_10[0x20];
} MichDlMeshGroup;

typedef struct MichDlSlotTable {
    u8 reserved_00[0x08];
    u16 type_08;
    u16 count_0a;
    u16 reserved_0c;
    u16 idx_0e;
    u32 flags_10;
    u32 reserved_14;
    s32 group_18_addr;
    s32 chain_1c_addr;
    u8 reserved_20[0x06];
    u16 count_26;
    s32 ptr_28_addr;
    u8 reserved_2c[0x14];
    s32 children_40[1];
} MichDlSlotTable;

typedef struct MichDlFogParams {
    f32 fog_scale;
    f32 fog_bias;
} MichDlFogParams;

typedef struct MichDlModelNode {
    u32 type_00;
    u32 reserved_04;
    u32 node_param_08;
    u32 flags_0c;
    u8 reserved_10[0x10];
    s32 slot_table_addr;
    u8 reserved_24[0x4C];
    u32 active_70;
    u8 reserved_74[0x14];
    MichDlFogParams fog_params;
    u8 reserved_90[0x350];
    s32 primary_group_addr;
    u8 reserved_3e4[0x12];
    s16 extra_count;
    u8 reserved_3f8[0x10];
    s32 extra_groups_addr;
    u8 reserved_40C[0x44];
    s32 child_nodes[1];
} MichDlModelNode;

typedef struct MichDlFlagState {
    u8 reserved_00[0x1F4];
    u8 active_1f4;
} MichDlFlagState;

STATIC_ASSERT(sizeof(MichDlDmaDesc) == 0x10, "MichDlDmaDesc size mismatch");
STATIC_ASSERT(sizeof(MichDlMeshGroup) == 0x30, "MichDlMeshGroup size mismatch");
STATIC_ASSERT(offsetof(MichDlSlotTable, flags_10) == 0x10, "MichDlSlotTable flags_10 mismatch");
STATIC_ASSERT(offsetof(MichDlSlotTable, ptr_28_addr) == 0x28, "MichDlSlotTable ptr_28_addr mismatch");
STATIC_ASSERT(offsetof(MichDlSlotTable, children_40) == 0x40, "MichDlSlotTable children_40 mismatch");
STATIC_ASSERT(offsetof(MichDlModelNode, active_70) == 0x70, "MichDlModelNode active_70 mismatch");
STATIC_ASSERT(offsetof(MichDlModelNode, fog_params) == 0x88, "MichDlModelNode fog_params mismatch");
STATIC_ASSERT(offsetof(MichDlModelNode, primary_group_addr) == 0x3E0, "MichDlModelNode primary_group_addr mismatch");
STATIC_ASSERT(offsetof(MichDlModelNode, extra_count) == 0x3F6, "MichDlModelNode extra_count mismatch");
STATIC_ASSERT(offsetof(MichDlModelNode, extra_groups_addr) == 0x408, "MichDlModelNode extra_groups_addr mismatch");
STATIC_ASSERT(offsetof(MichDlModelNode, child_nodes) == 0x450, "MichDlModelNode child_nodes mismatch");

#endif /* RENDER_DISPLAY_LISTS_H */
