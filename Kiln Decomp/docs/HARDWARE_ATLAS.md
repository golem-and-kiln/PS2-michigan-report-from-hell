# Michigan - Report from Hell — Upfront PS2 Hardware & Call-Graph Atlas (`HARDWARE_ATLAS.md`)

- **Boot ELF:** `SLES_530.73` (Entry `0x00100008`, `$gp = 0x0025eb70`)
- **Functions Indexed:** `2,853` (analyzed in `0.245s`)
- **Data Function-Pointer Tables Indexed:** `27`
- **Static Hardware/DMA Hazards Flagged:** `0`

## 1. Flagged Static Hardware / DMA Hazards

_No static DMA/MMIO hazards flagged._

## 2. Direct Hardware & MMIO Touchpoints

| Hardware Group | Functions Touching MMIO |
| :--- | :--- |
| `DMAC_CTRL` (`13`) | `0x00103db0` (sceDmaReset), `0x00103e90` (sceDmaPutEnv), `0x00104068` (sceDmaGetEnv), `0x001043c8` (sceDmaPause), `0x0010c118` (_doCSC2), `0x0010c2d8` (_sceMpegCscStoreRefImage), `0x0010c7b0` (_ch3dmaCSC), `0x0010c8f8` (_ch4dma) _(+5 more)_ |
| `DMA_FROMIPU` (`16`) | `0x00106648` (_sceMpegPictureData0), `0x00106888` (_slice0), `0x00108e68` (receiveDataFromIPU), `0x0010a690` (_clearEach), `0x0010af00` (sceMpegInit), `0x0010c118` (_doCSC2), `0x0010c2d8` (_sceMpegCscStoreRefImage), `0x0010c7b0` (_ch3dmaCSC) _(+8 more)_ |
| `DMA_FROMSPR` (`1`) | `0x0010b658` (_cpr8) |
| `DMA_GIF` (`2`) | `0x00102da8` (sceGsPutDrawEnv), `0x00103220` (sceGsSyncPath) |
| `DMA_SIF0` (`1`) | `0x001132c0` (sceSifInitCmd) |
| `DMA_TOIPU` (`22`) | `0x00106648` (_sceMpegPictureData0), `0x00106888` (_slice0), `0x00107850` (_sceMpegWaitIpuIdle), `0x001079b8` (_sceMpegWaitIpuIdle64), `0x001093c0` (_sequenceHeader), `0x0010a590` (_sendDataToIPU), `0x0010a690` (_clearEach), `0x0010af00` (sceMpegInit) _(+14 more)_ |
| `DMA_TOSPR` (`5`) | `0x00105d50` (_motionComp0), `0x00106648` (_sceMpegPictureData0), `0x00107ff8` (dmaRefImage), `0x0010a690` (_clearEach), `0x0010b658` (_cpr8) |
| `DMA_VIF1` (`1`) | `0x00103220` (sceGsSyncPath) |
| `GIF_CTRL` (`2`) | `0x001024a0` (sceGsResetPath), `0x00103220` (sceGsSyncPath) |
| `GS_PRIV` (`7`) | `0x00102300` (sceGsResetGraph), `0x00102930` (sceGsPutDispEnv), `0x00103188` (sceGsSyncV), `0x0013dd00` (sub_0013DD00), `0x001a3e20` (sub_001A3E20), `0x001a4870` (sub_001A4870), `0x001d0400` (sub_001D0400) |
| `INTC` (`4`) | `0x001108f0` (VSync), `0x00110980` (VSync2), `0x002312f8` (sub_002312F8), `0x00231ac0` (sub_00231AC0) |
| `IPU` (`32`) | `0x00106648` (_sceMpegPictureData0), `0x00106888` (_slice0), `0x00106bb8` (_motionVector), `0x00107180` (_decMB0), `0x001076d8` (_sceMpegMbAddressIncrement), `0x00107850` (_sceMpegWaitIpuIdle), `0x001079b8` (_sceMpegWaitIpuIdle64), `0x00107b38` (_sceMpegNextBit) _(+24 more)_ |
| `MMIO_OTHER` (`16`) | `0x001024a0` (sceGsResetPath), `0x001043c8` (sceDmaPause), `0x00105460` (sceVpu0Reset), `0x0010a690` (_clearEach), `0x0010af00` (sceMpegInit), `0x0010f7d8` (_sceMpegStopIpuDma), `0x0010f878` (_sceMpegErrorBdec), `0x0010f9d8` (setD3_CHCR) _(+8 more)_ |
| `TIMER` (`18`) | `0x0011acb8` (InitAlarm), `0x0011ae30` (InitTimer), `0x0011b040` (GetTimerPreScaleFactor), `0x0011b070` (StartTimerSystemTime), `0x0011b100` (StopTimerSystemTime), `0x0011b180` (SetNextComp), `0x0011b3d0` (cbTimerHandler), `0x0011b678` (iGetTimerSystemTime) _(+10 more)_ |
| `VIF_REGS` (`4`) | `0x001024a0` (sceGsResetPath), `0x00103220` (sceGsSyncPath), `0x00105460` (sceVpu0Reset), `0x0019bce0` (sub_0019BCE0) |

## 3. Indirect `JALR` Dispatch Tables Resolved

| Caller | Name | Table Address | Targets |
| :--- | :--- | :--- | :--- |
| `0x00109ca8` | `_extensionAndUserData` | `0x0024f8e4` | `0x00109858` (_sequenceExtension), `0x0010a068` (_sequenceDisplayExtension), `0x00109998` (_quantMatrixExtension), `0x0010a0f8` (_copyrightExtension) |
