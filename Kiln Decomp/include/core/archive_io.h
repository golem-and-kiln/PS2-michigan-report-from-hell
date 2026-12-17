#ifndef CORE_ARCHIVE_IO_H
#define CORE_ARCHIVE_IO_H

#include "common.h"

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#include "sdk/ee_sdk.h"
#pragma clang diagnostic pop

typedef void (*CoreArchiveDmaCallback)(s32 arg, s32 zero_val);

typedef struct CoreArchiveDecompReq {
    u32 src_addr_00;
    s32 dst_addr_04;
    s32 priority_08;
    s16 flags_0C;
    s16 status_0E;
    u32 work_buf_addr_10;
} CoreArchiveDecompReq;

typedef struct CoreArchiveDecompTask {
    u32 reserved_00;
    u32 req_addr_04;
} CoreArchiveDecompTask;

typedef struct CoreArchiveDmaHwChan {
    u32 chcr_00;
    u32 pad_04[3];
    u32 madr_10;
    u32 pad_14[3];
    u32 qwc_20;
    u32 pad_24[3];
    u32 tadr_30;
    u32 pad_34[3];
    u32 asr0_40;
    u32 pad_44[3];
    u32 asr1_50;
    u32 pad_54[11];
    u32 sadr_80;
} CoreArchiveDmaHwChan;

typedef struct CoreArchiveDmaReq {
    s16 chan_idx_00;
    s16 entry_idx_02;
    u16 flags_04;
    s16 priority_06;
    s32 req_sema_08;
    u32 next_0C;
    u32 chcr_or_cb_10;
    u32 madr_or_arg_14;
    u32 qwc_18;
    u32 tadr_1C;
    u32 asr0_20;
    u32 asr1_24;
    u32 sadr_28;
    u32 pad_2C;
} CoreArchiveDmaReq;

typedef struct CoreArchiveDmaParamBlock {
    u32 chcr_00;
    u32 pad_04[3];
    u32 madr_10;
    u32 pad_14[3];
    u32 qwc_20;
    u32 pad_24[3];
    u32 tadr_30;
    u32 pad_34[3];
    u32 asr0_40;
    u32 pad_44[3];
    u32 asr1_50;
    u32 pad_54[11];
    u32 sadr_80;
} CoreArchiveDmaParamBlock;

typedef struct CoreArchiveDmaChanState {
    s32 pending_00;
    s32 chan_sema_04;
    u32 dma_chan_08;
    s32 handler_id_0C;
    u32 head_10;
    u32 reserved_14;
    s32 queue_cap_18;
    u32 queue_base_1C;
    u16 idle_time_20;
    u16 last_time_22;
    u16 total_time_24;
    u16 prev_idle_26;
    u16 prev_last_28;
    u16 prev_total_2A;
    u16 timer_base_2C;
    u16 pad_2E;
} CoreArchiveDmaChanState;

typedef struct CoreArchiveDirEntry {
    u32 lba_offset_00;
    u32 byte_size_04;
} CoreArchiveDirEntry;

typedef struct CoreArchiveDirHeader {
    u16 magic_00;
    u16 file_count_02;
    CoreArchiveDirEntry entries[1];
} CoreArchiveDirHeader;

typedef struct CoreArchiveHandle {
    s32 start_lba_00;
    u32 dir_buf_addr_04;
    s32 ready_08;
    u32 reserved_0C;
    s8 name_path_10[0x100];
} CoreArchiveHandle;

typedef struct CoreArchiveAsyncReadCtx {
    s32 state_00;
    s32 status_04;
    s32 cur_sector_08;
    s32 cur_count_0C;
    u32 entry_addr_10;
    s32 buf_addr_14;
    s32 base_sector_18;
    s32 base_count_1C;
    s32 base_buf_20;
    u32 archive_addr_24;
} CoreArchiveAsyncReadCtx;

typedef struct CoreArchiveCdFileInfo {
    u32 lsn;
    u32 size;
    s8 name[16];
    u8 date[8];
} CoreArchiveCdFileInfo;

typedef struct CoreArchiveSemaParam {
    s32 current_count;
    s32 max_count;
    s32 init_count;
    s32 wait_threads;
    u32 attr;
    u32 option;
} CoreArchiveSemaParam;

STATIC_ASSERT(sizeof(CoreArchiveDmaReq) == 0x30, "CoreArchiveDmaReq size mismatch");
STATIC_ASSERT(sizeof(CoreArchiveDmaChanState) == 0x30, "CoreArchiveDmaChanState size mismatch");
STATIC_ASSERT(sizeof(CoreArchiveDirEntry) == 0x08, "CoreArchiveDirEntry size mismatch");

#endif /* CORE_ARCHIVE_IO_H */
