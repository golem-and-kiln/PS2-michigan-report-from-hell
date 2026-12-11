#ifndef HW_EE_REGS_H
#define HW_EE_REGS_H

#include "common.h"

/* PS2 Emotion Engine (EE) Timer Registers */
#define EE_T0_COUNT   (*(volatile u32 *)0x10000000U)
#define EE_T0_MODE    (*(volatile u32 *)0x10000010U)
#define EE_T1_COUNT   (*(volatile u32 *)0x10000800U)
#define EE_T1_MODE    (*(volatile u32 *)0x10000810U)

/* PS2 Image Processing Unit (IPU) Registers */
#define EE_IPU_CMD    (*(volatile u64 *)0x10002000U)
#define EE_IPU_CTRL   (*(volatile u32 *)0x10002010U)
#define EE_IPU_BP     (*(volatile u32 *)0x10002020U)

/* PS2 VIF1 Status Register */
#define EE_VIF1_STAT  (*(volatile u32 *)0x10003C10U)

/* PS2 DMAC Channel 3 (fromIPU) & Channel 4 (toIPU) Registers */
#define EE_D3_CHCR    (*(volatile u32 *)0x1000B000U)
#define EE_D3_MADR    (*(volatile u32 *)0x1000B010U)
#define EE_D3_QWC     (*(volatile u32 *)0x1000B020U)
#define EE_D4_CHCR    (*(volatile u32 *)0x1000B400U)
#define EE_D4_MADR    (*(volatile u32 *)0x1000B410U)
#define EE_D4_QWC     (*(volatile u32 *)0x1000B420U)
#define EE_D4_TADR    (*(volatile u32 *)0x1000B430U)

/* PS2 DMAC Control & Status Registers */
#define EE_D_CTRL     (*(volatile u32 *)0x1000E000U)
#define EE_D_STAT     (*(volatile u32 *)0x1000E010U)
#define EE_D_ENABLEW  (*(volatile u32 *)0x1000F590U)
#define EE_D_ENABLER  (*(volatile u32 *)0x1000F520U)

/* PS2 GS Privileged Registers */
#define GS_PRIV_BGCOLOR (*(volatile u64 *)0x120000E0U)
#define GS_PRIV_CSR     (*(volatile u64 *)0x12001000U)

#endif /* HW_EE_REGS_H */
