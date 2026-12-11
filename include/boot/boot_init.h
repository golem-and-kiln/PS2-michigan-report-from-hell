#ifndef BOOT_BOOT_INIT_H
#define BOOT_BOOT_INIT_H

#include "common.h"
#include "types/core.h"

#ifdef __clang__
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif

#define BOOT_HEAP_BASE_ADDR       0x00480000U
#define BOOT_HEAP_START_ADDR      0x00480040U
#define BOOT_HEAP_END_ADDR        0x01EFFFC0U
#define BOOT_HEAP_LIMIT_SIZE      0x01A80000U
#define BOOT_HEAP_USED_BIT        0x80000000U
#define BOOT_HEAP_ADDR_MASK       0x7FFFFFFFU
#define BOOT_HEAP_HDR_SIZE        0x40U
#define BOOT_HEAP_SPLIT_MIN_SIZE  0xC0U

#define BOOT_SPR_BASE_ADDR        (0x7000U << 16)
#define BOOT_SPR_TOTAL_SIZE       0x4000U
#define BOOT_POOL_NODE_COUNT      32
#define BOOT_POOL_ACTIVE_BIT      0x80000000U
#define BOOT_POOL_BUSY_BIT        0x40000000U
#define BOOT_POOL_FLAGS_MASK      0xC0000000U
#define BOOT_POOL_SIZE_MASK       0x3FFFFFFFU

#define BOOT_CHECKSUM_POLY        0x51515151ULL
#define BOOT_CHECKSUM_MSB         0x80000000ULL

#define BOOT_MC_STATUS_BUSY_BIT   0x01U
#define BOOT_MC_STATUS_LOCK_BIT   0x02U
#define BOOT_MC_STATUS_UNFMT_BIT  0x04U
#define BOOT_MC_STATUS_WARN_BIT   0x08U
#define BOOT_MC_READY_MAGIC       0x3C4

typedef enum BootMcSyncStatus {
    BOOT_MC_SYNC_IDLE = -1,
    BOOT_MC_SYNC_BUSY = 0,
    BOOT_MC_SYNC_DONE = 1
} BootMcSyncStatus;

typedef enum BootMcFuncId {
    BOOT_MC_FUNC_NONE = 0,
    BOOT_MC_FUNC_GET_INFO = 1,
    BOOT_MC_FUNC_OPEN = 2,
    BOOT_MC_FUNC_READ = 3,
    BOOT_MC_FUNC_WRITE = 4,
    BOOT_MC_FUNC_CLOSE = 5,
    BOOT_MC_FUNC_FORMAT = 6,
    BOOT_MC_FUNC_MKDIR = 10,
    BOOT_MC_FUNC_CHDIR = 11,
    BOOT_MC_FUNC_GET_DIR = 12,
    BOOT_MC_FUNC_DELETE = 13,
    BOOT_MC_FUNC_RENAME = 15,
    BOOT_MC_FUNC_CHK_FORMAT = 16
} BootMcFuncId;

typedef enum BootMcPendingCmd {
    BOOT_MC_CMD_NONE = 0,
    BOOT_MC_CMD_WAIT_A = 1,
    BOOT_MC_CMD_WAIT_B = 2,
    BOOT_MC_CMD_FORMAT = 3,
    BOOT_MC_CMD_DELETE = 4,
    BOOT_MC_CMD_MKDIR = 5,
    BOOT_MC_CMD_CHDIR = 6,
    BOOT_MC_CMD_OPEN = 7,
    BOOT_MC_CMD_CLOSE = 8,
    BOOT_MC_CMD_WRITE = 9,
    BOOT_MC_CMD_READ = 10,
    BOOT_MC_CMD_GET_DIR = 11,
    BOOT_MC_CMD_GET_INFO = 12
} BootMcPendingCmd;

typedef enum BootMcResultCode {
    BOOT_MC_RES_ERR_FORMAT_FAIL = -8,
    BOOT_MC_RES_ERR_NOT_FOUND = -7,
    BOOT_MC_RES_ERR_BAD_PARAM = -6,
    BOOT_MC_RES_ERR_DENIED = -5,
    BOOT_MC_RES_ERR_NO_CARD = -4,
    BOOT_MC_RES_ERR_FULL = -3,
    BOOT_MC_RES_ERR_UNFORMATTED = -2,
    BOOT_MC_RES_ERR_CHANGED = -1
} BootMcResultCode;

typedef enum BootMcIconSlot {
    BOOT_MC_ICON_VIEW = 'a',
    BOOT_MC_ICON_COPY = 'd',
    BOOT_MC_ICON_DEL = 'c',
    BOOT_MC_ICON_ALL = 'v'
} BootMcIconSlot;

typedef struct BootSemaParam {
    s32 current_count;
    s32 max_count;
    s32 init_count;
    s32 num_wait_threads;
    u32 attr;
    u32 option;
} BootSemaParam;

typedef struct BootMcDirEntry {
    u8 entry_bytes[0x40];
} BootMcDirEntry;

typedef struct BootMcIconFiles {
    char title_name[0x44];
    char fname_view[0x40];
    char fname_copy[0x40];
    char fname_del[0x27C];
    BootMcDirEntry dir_entries[1];
} BootMcIconFiles;

typedef struct BootHeapBlock {
    u32 prev_phys_and_used;
    u32 next_phys;
    u32 next_free;
    u32 prev_free;
} BootHeapBlock;

typedef struct BootPoolNode {
    u32 prev_phys;
    u32 next_phys;
    u32 next_free;
    u32 prev_free;
    u32 block_addr;
    u32 flags_and_size;
} BootPoolNode;

typedef union BootAddrConv {
    u32 as_u32;
    s32 as_s32;
    void *as_ptr;
    u8 *as_u8;
    char *as_cstr;
    const MichArchiveHeader *as_archive;
    BootHeapBlock *as_block;
    BootPoolNode *as_node;
} BootAddrConv;

STATIC_ASSERT(sizeof(BootSemaParam) == 0x18, "BootSemaParam size mismatch");
STATIC_ASSERT(offsetof(BootMcIconFiles, fname_view) == 0x044, "BootMcIconFiles fname_view mismatch");
STATIC_ASSERT(offsetof(BootMcIconFiles, fname_copy) == 0x084, "BootMcIconFiles fname_copy mismatch");
STATIC_ASSERT(offsetof(BootMcIconFiles, fname_del) == 0x0C4, "BootMcIconFiles fname_del mismatch");
STATIC_ASSERT(offsetof(BootMcIconFiles, dir_entries) == 0x340, "BootMcIconFiles dir_entries mismatch");
STATIC_ASSERT(sizeof(BootHeapBlock) == 0x10, "BootHeapBlock size mismatch");
STATIC_ASSERT(sizeof(BootPoolNode) == 0x18, "BootPoolNode size mismatch");

#endif /* BOOT_BOOT_INIT_H */
