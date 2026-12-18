#ifndef CORE_TASK_QUEUE_C_H
#define CORE_TASK_QUEUE_C_H

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#include "sdk/ee_sdk.h"
#pragma clang diagnostic pop

#include "game_protos.h"

#define TASKQC_SECTOR_SIZE           0x800U
#define TASKQC_SECTOR_SHIFT          11U
#define TASKQC_FONT_QUAD_POOL_COUNT  0x800
#define TASKQC_FONT_QUAD_LIMIT       0x400
#define TASKQC_FONT_QUAD_STRIDE      0x60U
#define TASKQC_FONT_DOUBLE_BUF_BYTES 0x18000U
#define TASKQC_FONT_TBP_DEFAULT      0x3480U
#define TASKQC_FONT_CBP_DEFAULT      0x329FU

#define TASKQC_DMA_ID_MASK           0x70U
#define TASKQC_DMA_ID_CNT            0x20U
#define TASKQC_DMA_ID_REF            0x30U
#define TASKQC_DMA_ID_END            0x70U

typedef struct TaskQueueCdEntry {
    u32 lba_offset;
    u32 byte_size;
} TaskQueueCdEntry;

typedef struct TaskQueueCdTableHeader {
    u16 reserved_00;
    u16 entry_count;
    TaskQueueCdEntry entries[1];
} TaskQueueCdTableHeader;

typedef struct TaskQueueCdArchive {
    u32 base_lba;
    u32 table_addr;
    u32 ready_flag;
} TaskQueueCdArchive;

typedef struct TaskQueueCdReadMode {
    u8 trycount;
    u8 spindlctrl;
    u8 datapattern;
    u8 pad_03;
} TaskQueueCdReadMode;

typedef struct TaskQueueSemaParam {
    s32 count;
    s32 max_count;
    s32 init_count;
    s32 wait_threads;
    u32 attr;
    u32 option;
} TaskQueueSemaParam;

typedef struct TaskQueueStreamControl {
    s32 state;
    u32 reserved_04;
    s32 arg_08;
    u8 reserved_0c[0x10];
    s32 arg_1c;
    s32 arg_20;
} TaskQueueStreamControl;

typedef struct TaskQueueStreamTask {
    s32 task_id;
    u8 reserved_04[0x28];
    s32 status_2c;
    s32 result_30;
    u32 cur_lba;
    u32 cur_sectors;
    u32 entry_addr;
    u32 cur_buf;
    u32 start_lba;
    u32 total_sectors;
    u32 base_buf;
    u32 archive_addr;
} TaskQueueStreamTask;

typedef struct TaskQueueDmaTag {
    u16 qwc;
    u8 mark_lo;
    u8 tag_flags;
    u32 next_addr;
    u32 data_08;
    u32 data_0c;
} TaskQueueDmaTag;

typedef struct TaskQueueFontQuad {
    TaskQueueDmaTag dma_tag;
    u64 gif_tag_lo;
    u64 gif_tag_hi;
    u64 prim_val;
    u64 tex0_val;
    f32 s0;
    f32 t0;
    u32 rgba;
    f32 q;
    u64 xyz0;
    f32 s1;
    f32 t1;
    u64 xyz1;
    u64 pad_58;
} TaskQueueFontQuad;

typedef struct TaskQueueTexAnimFrame {
    u16 duration;
    u16 tex_index;
} TaskQueueTexAnimFrame;

typedef struct TaskQueueTexAnimSlot {
    u16 base_tbp;
    u16 pad_02;
    u32 tex_addr;
    u32 reg_08;
    u32 reg_0c;
    u8 pad_10[0x10];
} TaskQueueTexAnimSlot;

typedef struct TaskQueueTexAnimObject {
    TaskQueueTexAnimSlot slots[2];
    u8 magic_30;
    u8 pad_41;
    u16 frame_count;
    u16 pad_44;
    u16 play_state;
    s16 cur_frame;
    s16 timer;
    u16 flags;
    s16 speed;
    u32 frames_addr;
    u32 tex_base_addr;
    u8 magic_20;
    u8 pad_59[3];
} TaskQueueTexAnimObject;

typedef struct TaskQueueTim2Image {
    u8 header_00[0x0C];
    u32 info_word;
    u64 cluts_or_gif_10;
    u64 cluts_or_gif_18;
    u64 bitblt_tex0;
} TaskQueueTim2Image;

typedef struct TaskQueueTim2ClutHeader {
    u8 header_00[0x10];
    u64 bitblt_clut;
} TaskQueueTim2ClutHeader;

typedef struct TaskQueueAlphaPacket {
    TaskQueueDmaTag dma_tag;
    u64 gif_tag_lo;
    u64 gif_tag_hi;
    u64 alpha_env_words[8];
} TaskQueueAlphaPacket;

typedef struct TaskQueueTestPacket {
    TaskQueueDmaTag dma_tag;
    u64 gif_tag_lo;
    u64 gif_tag_hi;
    u64 reg_val;
    u64 reg_addr;
} TaskQueueTestPacket;

typedef struct TaskQueueDispKickPacket {
    u32 flags_00;
    u32 reserved_04[3];
    u32 reserved_10[4];
    u32 reserved_20;
    u32 reserved_24[3];
    u32 dma_addr;
    u32 reserved_34[3];
} TaskQueueDispKickPacket;

STATIC_ASSERT(sizeof(TaskQueueCdEntry) == 0x08, "TaskQueueCdEntry size");
STATIC_ASSERT(sizeof(TaskQueueCdArchive) == 0x0C, "TaskQueueCdArchive size");
STATIC_ASSERT(sizeof(TaskQueueStreamTask) == 0x54, "TaskQueueStreamTask size");
STATIC_ASSERT(sizeof(TaskQueueDmaTag) == 0x10, "TaskQueueDmaTag size");
STATIC_ASSERT(sizeof(TaskQueueFontQuad) == 0x60, "TaskQueueFontQuad size");
STATIC_ASSERT(sizeof(TaskQueueTexAnimSlot) == 0x20, "TaskQueueTexAnimSlot size");
STATIC_ASSERT(sizeof(TaskQueueTexAnimObject) == 0x5C, "TaskQueueTexAnimObject size");
STATIC_ASSERT(sizeof(TaskQueueAlphaPacket) == 0x60, "TaskQueueAlphaPacket size");
STATIC_ASSERT(sizeof(TaskQueueTestPacket) == 0x30, "TaskQueueTestPacket size");

#endif /* CORE_TASK_QUEUE_C_H */
