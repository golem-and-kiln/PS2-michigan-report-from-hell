#ifndef BOOT_THREAD_SCHED_H
#define BOOT_THREAD_SCHED_H

#include "common.h"

#ifdef __clang__
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif

/* DMAC Channel 2 (GIF) control register; not yet defined in hw/ee_regs.h */
#define BOOT_EE_D2_CHCR (*(volatile u32 *)0x1000A000U)
#define BOOT_D2_CHCR_STR_BIT   0x00000100U
#define BOOT_D2_CHCR_CLEAR_BIT 0x00000040U

#define BOOT_EE_T0_MODE_INIT   0x00000083U
#define BOOT_EE_T1_MODE_INIT   0x00000082U
#define BOOT_INTC_VBLANK_START 2
#define BOOT_DMA_CHAN_GIF      2

#define BOOT_VRAM_CLEAR_BLOCKS 0x4000
#define BOOT_GIF_CLEAR_QWORDS  0x16
#define BOOT_PACKET_RING_SIZE  0x1000U
#define BOOT_PACKET_TAIL_OFF   0x0FF0U
#define BOOT_VIF_FLUSH_COUNT   2

#define BOOT_GS_PRMODE_MASK    0x0000000000003FFFULL
#define BOOT_GS_PRMODE_INIT    0x000000000000000DULL
#define BOOT_GS_RGBAQ_DEFAULT  0x3F80000080000000ULL
#define BOOT_GS_GIFTAG_AD8_EOP 0x1000000000008008ULL
#define BOOT_GS_GIFTAG_AD4_EOP 0x1000000000008004ULL
#define BOOT_GS_GIFTAG_AD4     0x1000000000000004ULL
#define BOOT_GS_GIFTAG_IMG16   0x0800000000008010ULL
#define BOOT_GS_REGS_AD_ONLY   0xFFFFFFFFFFFFFFFEULL
#define BOOT_GS_ALPHA_INIT_CLR 0x000000FF000080FFULL
#define BOOT_GS_ALPHA_INIT_SET 0x0000008000008080ULL

typedef struct BootSchedSemaParam {
    s32 count;
    s32 max_count;
    s32 init_count;
    s32 wait_threads;
    u32 attr;
    u32 option;
} BootSchedSemaParam;

typedef struct BootVifFlushPacket {
    u16 qwc;
    u16 tag_flags;
    u32 addr;
    u32 vif_words[10];
} BootVifFlushPacket;

typedef struct BootPacketRing {
    u8 frames[2][BOOT_PACKET_RING_SIZE];
} BootPacketRing;

typedef struct BootVramClearPacket {
    u64 gif_setup_lo;
    u64 gif_setup_hi;
    u64 bitbltbuf_val;
    u64 bitbltbuf_reg;
    u64 trxpos_val;
    u64 trxpos_reg;
    u64 trxreg_val;
    u64 trxreg_reg;
    u64 trxdir_val;
    u64 trxdir_reg;
    u64 gif_image_lo;
    u64 gif_image_hi;
    u32 tile_pixels[64];
} BootVramClearPacket;

typedef struct BootVblankTableEntry {
    u32 fn;
    u32 cb_param_a;
    u32 cb_param_b;
    u32 reserved;
} BootVblankTableEntry;

STATIC_ASSERT(sizeof(BootSchedSemaParam) == 0x18, "BootSchedSemaParam size mismatch");
STATIC_ASSERT(sizeof(BootVifFlushPacket) == 0x30, "BootVifFlushPacket size mismatch");
STATIC_ASSERT(sizeof(BootPacketRing) == 0x2000, "BootPacketRing size mismatch");
STATIC_ASSERT(sizeof(BootVramClearPacket) == (BOOT_GIF_CLEAR_QWORDS * 16), "BootVramClearPacket size mismatch");
STATIC_ASSERT(sizeof(BootVblankTableEntry) == 0x10, "BootVblankTableEntry size mismatch");

#endif /* BOOT_THREAD_SCHED_H */
