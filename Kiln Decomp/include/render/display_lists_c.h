#ifndef RENDER_DISPLAY_LISTS_C_H
#define RENDER_DISPLAY_LISTS_C_H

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

#define DLC_LOAD_ERR_STR "GMF MODEL LOAD ERROR"

typedef struct MichDlcActiveNode {
    u32 reserved_00;
    s32 flag_ptr_04;
    u8 reserved_08[0x08];
    s32 slot_index_10;
    s32 archive_handle_14;
} MichDlcActiveNode;

typedef struct MichDlcArchiveHolder {
    s32 header_addr;
} MichDlcArchiveHolder;

typedef struct MichDlcModelSlot {
    u8 bytes[0xD0];
} MichDlcModelSlot;

typedef struct MichDlcCameraSlot {
    u8 bytes[0x24];
} MichDlcCameraSlot;

typedef struct MichDlcRigBundle {
    s32 arch_header_addr;
    s32 model_addr;
    s32 anim_addrs[5];
    s32 reserved_1c;
    s32 load_param_20;
} MichDlcRigBundle;

typedef struct MichDlcAltBundle {
    s32 arch_header_addr;
    s32 model_addr;
    s32 anim_addrs[3];
    s32 reserved_14;
    s32 load_param_18;
} MichDlcAltBundle;

typedef struct MichDlcSceneRigRef {
    u8 reserved_00[0x251C];
    s32 rig_mgr_addr;
} MichDlcSceneRigRef;

typedef struct MichDlcFieldState4F4 {
    u8 reserved_00[0x4F4];
    s32 state_4f4;
} MichDlcFieldState4F4;

typedef struct MichDlcFieldState5BC {
    u8 reserved_00[0x5BC];
    s32 state_5bc;
} MichDlcFieldState5BC;

typedef struct MichDlcFieldStateF84 {
    u8 reserved_00[0xF84];
    s32 state_f84;
} MichDlcFieldStateF84;

STATIC_ASSERT(sizeof(MichDlcModelSlot) == 0xD0, "MichDlcModelSlot size mismatch");
STATIC_ASSERT(sizeof(MichDlcCameraSlot) == 0x24, "MichDlcCameraSlot size mismatch");
STATIC_ASSERT(offsetof(MichDlcActiveNode, slot_index_10) == 0x10, "MichDlcActiveNode slot_index_10 mismatch");
STATIC_ASSERT(offsetof(MichDlcActiveNode, archive_handle_14) == 0x14, "MichDlcActiveNode archive_handle_14 mismatch");
STATIC_ASSERT(offsetof(MichDlcRigBundle, load_param_20) == 0x20, "MichDlcRigBundle load_param_20 mismatch");
STATIC_ASSERT(offsetof(MichDlcAltBundle, load_param_18) == 0x18, "MichDlcAltBundle load_param_18 mismatch");
STATIC_ASSERT(offsetof(MichDlcSceneRigRef, rig_mgr_addr) == 0x251C, "MichDlcSceneRigRef rig_mgr_addr mismatch");
STATIC_ASSERT(offsetof(MichDlcFieldState4F4, state_4f4) == 0x4F4, "MichDlcFieldState4F4 state_4f4 mismatch");
STATIC_ASSERT(offsetof(MichDlcFieldState5BC, state_5bc) == 0x5BC, "MichDlcFieldState5BC state_5bc mismatch");
STATIC_ASSERT(offsetof(MichDlcFieldStateF84, state_f84) == 0xF84, "MichDlcFieldStateF84 state_f84 mismatch");

#endif /* RENDER_DISPLAY_LISTS_C_H */
