#ifndef RENDER_EFFECTS_DRAW_H
#define RENDER_EFFECTS_DRAW_H

#include "common.h"
#include "types/all_types.h"

#define ED_NODE_FLAG_ACTIVE         0x00000001U
#define ED_NODE_FLAG_VISITED        0x00000002U
#define ED_NODE_FLAG_BIT03          0x00000008U
#define ED_NODE_FLAG_BIT04          0x00000010U
#define ED_NODE_FLAG_BIT05          0x00000020U
#define ED_NODE_FLAG_BIT08          0x00000100U
#define ED_NODE_FLAG_BIT10          0x00000400U
#define ED_NODE_FLAG_BIT12          0x00001000U
#define ED_NODE_FLAG_BIT13          0x00002000U
#define ED_NODE_FLAG_BIT14          0x00004000U
#define ED_NODE_FLAG_BIT15          0x00008000U
#define ED_NODE_FLAG_BIT17          0x00020000U
#define ED_NODE_FLAG_BIT18          0x00040000U
#define ED_NODE_FLAG_BIT22          0x00400000U
#define ED_NODE_FLAG_BIT23          0x00800000U
#define ED_NODE_FLAG_BIT26          0x04000000U
#define ED_NODE_FLAG_BIT29          0x20000000U
#define ED_NODE_FLAG_CHAIN_SHIFT    22
#define ED_NODE_FLAG_CHAIN_MASK     0xFE3FFFFFU
#define ED_NODE_FLAG_CHAIN_CASE1    0x00400000U
#define ED_NODE_FLAG_CHAIN_CASE2    0x00800000U
#define ED_NODE_FLAG_CHAIN_CASE3    0x00C00000U
#define ED_NODE_FLAG_CHAIN_CASE4    0x01000000U

#define ED_SLOT_FLAG_ENABLED        0x00000001U
#define ED_SLOT_FLAG_BIT02          0x00000004U
#define ED_SLOT_FLAG_BIT03          0x00000008U

#define ED_VIF_NOP_CALL             0x11000000U
#define ED_DMA_TAG_ID_MASK          0x70U
#define ED_DMA_TAG_ID_CALL          0x20U
#define ED_ALT_ENTRY_STRIDE         0xF0
#define ED_VIEW_CTX_BUF_STRIDE      0x1000
#define ED_VIEW_CTX_FALLBACK_OFF    0x810
#define ED_SLOT_SUB_STRIDE          0x20
#define ED_SLOT_SUB_OFF             0x10

/* Byte offsets from g_RenderTable_001 to microcode descriptor tables */
#define ED_UCODE_OFF_00 (-0x31060)
#define ED_UCODE_OFF_01 (-0x2F5F0)
#define ED_UCODE_OFF_02 (-0x2DAF0)
#define ED_UCODE_OFF_03 (-0x2C060)
#define ED_UCODE_OFF_04 (-0x2A530)
#define ED_UCODE_OFF_05 (-0x29880)
#define ED_UCODE_OFF_06 (-0x28C20)
#define ED_UCODE_OFF_07 (-0x27EE0)
#define ED_UCODE_OFF_08 (-0x27120)
#define ED_UCODE_OFF_09 (-0x26470)
#define ED_UCODE_OFF_10 (-0x25880)
#define ED_UCODE_OFF_11 (-0x24BB0)
#define ED_UCODE_OFF_12 (-0x23E50)
#define ED_UCODE_OFF_13 (-0x231F0)
#define ED_UCODE_OFF_14 (-0x22460)
#define ED_UCODE_OFF_15 (-0x21650)
#define ED_UCODE_OFF_16 (-0x20950)
#define ED_UCODE_OFF_17 (-0x1FD10)
#define ED_UCODE_OFF_18 (-0x1EFF0)
#define ED_UCODE_OFF_19 (-0x1E240)
#define ED_UCODE_OFF_20 (-0x1D590)
#define ED_UCODE_OFF_21 (-0x1C8E0)
#define ED_UCODE_OFF_22 (-0x1BB50)
#define ED_UCODE_OFF_23 (-0x1AD10)
#define ED_UCODE_OFF_24 (-0x19FE0)
#define ED_UCODE_OFF_25 (-0x19280)
#define ED_UCODE_OFF_26 (-0x18540)
#define ED_UCODE_OFF_27 (-0x17730)
#define ED_UCODE_OFF_28 (-0x168B0)
#define ED_UCODE_OFF_29 (-0x15B30)
#define ED_UCODE_OFF_30 (-0x14E90)
#define ED_UCODE_OFF_31 (-0x140F0)
#define ED_UCODE_OFF_32 (-0x132C0)
#define ED_UCODE_OFF_33 (-0x12570)
#define ED_UCODE_OFF_34 (-0x11740)
#define ED_UCODE_OFF_35 (-0x108A0)
#define ED_UCODE_OFF_36 (-0xFB10)
#define ED_UCODE_OFF_37 (-0xEE60)
#define ED_UCODE_OFF_38 (-0xE0B0)
#define ED_UCODE_OFF_39 (-0xD260)
#define ED_UCODE_OFF_40 (-0xC500)
#define ED_UCODE_OFF_41 (-0xB840)
#define ED_UCODE_OFF_42 (-0xAA80)
#define ED_UCODE_OFF_43 (-0x9C30)
#define ED_UCODE_OFF_44 (-0x8EC0)
#define ED_UCODE_OFF_45 (-0x80A0)
#define ED_UCODE_OFF_46 (-0x71A0)
#define ED_UCODE_OFF_47 (-0x6230)
#define ED_UCODE_OFF_48 (-0x53D0)
#define ED_UCODE_OFF_49 (-0x4660)
#define ED_UCODE_OFF_50 (-0x3830)
#define ED_UCODE_OFF_51 (-0x2960)
#define ED_UCODE_OFF_52 0x7D40
#define ED_UCODE_OFF_53 0x8AE0
#define ED_UCODE_OFF_54 0x98A0
#define ED_UCODE_OFF_55 0xB3E0
#define ED_UCODE_OFF_56 0xC150
#define ED_UCODE_OFF_57 0xCFA0
#define ED_UCODE_OFF_58 0xDE20
#define ED_UCODE_OFF_59 0xEBD0
#define ED_UCODE_OFF_60 0xF9F0
#define ED_UCODE_OFF_61 0x107A0

typedef struct EdFlagBlock {
    u32 flags_00;
} EdFlagBlock;

typedef struct EdAltTable {
    void *ctx_buf[3];
    s16 count_0c;
    s16 pad_0e;
} EdAltTable;

typedef struct EdSlotTable {
    u8 reserved_00[0x08];
    u16 type_08;
    u16 count_0a;
    s16 idx_0c;
    s16 pad_0e;
    u32 flags_10;
    u32 pad_14;
    void *sub_buf_18;
    u8 reserved_1c[0x24];
    void *entries_40[1];
} EdSlotTable;

typedef struct EdNode {
    s32 type_00;
    s32 pad_04;
    s32 node_param_08;
    u32 flags_0c;
    u8 reserved_10[0x10];
    EdSlotTable *slot_table;
    u8 reserved_24[0x0C];
    u8 mat_buf[0x40];
    s32 active_70;
    s16 mode_74;
    s16 short_76;
    u8 reserved_78[0x54];
    struct EdNode *parent_cc;
    u8 reserved_d0[0x310];
    EdAltTable *alt_table_3e0;
    u8 reserved_3e4[0x10];
    s16 short_3f4;
    s16 short_3f6;
    u8 reserved_3f8[0x10];
    EdFlagBlock *flag_block_408;
    u8 reserved_40c[0x24];
    void (*callback_430)(void *node, void *pkt);
    u8 reserved_434[0x1C];
    void *child_nodes[1];
} EdNode;

typedef struct EdDrawCtx {
    u8 reserved_00[0x04];
    u32 pkt_addr;
    u8 reserved_08[0x6C];
    s16 mode_74;
    s16 idx_76;
} EdDrawCtx;

typedef struct EdDmaTag {
    u16 qwc_00;
    u16 pad_02;
    u32 addr_04;
    u32 vif0_08;
    u32 extra_0c;
} EdDmaTag;

typedef struct EdUcodeDesc {
    u16 qwc_00;
    u16 pad_02;
    u8 reserved_04[0x08];
    u32 extra_0c;
    u8 data_10[1];
} EdUcodeDesc;

#endif /* RENDER_EFFECTS_DRAW_H */
