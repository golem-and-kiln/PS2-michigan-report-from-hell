# Michigan - Report from Hell — Cold-Boot Bring-Up & Modding Log (`BRINGUP_LOG.md`)

Chronological engineering ledger tracking static recompilation, SDK quarantine, cold-boot blockers, and gameplay upgrades.

---

### [2026-11-28 01:42] Milestone 1 — Vanilla `PS2Recomp` + `PS2_Macro` Baseline Complete
- **Boot ELF:** `SLES_530.73` (Entry `0x00100008`, `$gp = 0x0025eb70`)
- **Static Recomp (`recomp/src/`):** `2,765` function C++ files + `register_functions.cpp` emitted cleanly.
- **Macro Classification (`decomp/symbols.json`):**
  - Studio Engine Functions: **`2,096`** across `8` PS2 subsystems
  - Quarantined Sony SCE SDK: **`546`** (`sceGs*`, `sceSif*`, `sceCd*`, `sceMpeg*`, `sceSd*`)
  - Quarantined Compiler CRT: **`123`**
  - Reconstructed `$a0` Guest-RAM Struct Fields: **`161`** (`decomp/reconstructed_structs.h`)
  - Discovered `$gp` Small-Data Globals: **`359`**
- **Next Target:** Link `ps2EntryRunner` runtime against `recomp/src/` + `decomp/src/` overrides for Cold-Boot Attempt #1.

## 2026-11-28 15:31 UTC — math_and_data.c (`+12` functions)
- **Lifted (`src/game/math_and_data.c`):** `ResourceHandle_GetSlotValue`, `MichMat44_SetIdentity`, `FlagBitset_TestBit`, `AudioRouter_SetActiveChannel`, `ScenarioProgress_IsPhaseActive`, `TintChannel_SetRgb`, `CameraUnit_IsFlagBit3Set`, `EventTrack_SetTargetId`, `ViewportBuffer_GetPrimaryValue`, `FlagBitset_ClearBit`, `ViewportBuffer_GetSecondaryValue`, `EventTrack_SetEnabledFlag`
- **Notes:** Lifted all 12 Wave 1 math, bitset, and accessor functions for Michigan - Report from Hell (PS2). Note: MichResourceHandle contains a pointer (slot_table at 0x20), so it omits STATIC_ASSERT and uses verify_mode trace_only; all other 9 pointer-free fixed-width structs carry STATIC_ASSERT layout guards and use shadow_struct.

## 2026-11-28 15:31 UTC — engine_helpers.c (`+12` functions)
- **Lifted (`src/game/engine_helpers.c`):** `AmbientGlobals_SetRgb`, `GlobalBuffers_SwapActivePair`, `RegistrySlot_FindById`, `ModelHandle_SetActiveBit`, `DrawColorGlobals_SetRgba`, `DrawOriginGlobals_SetSubpixelPos`, `AnimationBank_GetRecordCount`, `ZoneGateList_IsGateLocked`, `NavGrid_GetCurrentAttribute`, `AnimationBank_GetRecord`, `FrameRange_InitDefault`, `EquipSlots_HasAnyAssigned`
- **Notes:** Lifted all 12 Wave 2 engine helper functions for Michigan - Report from Hell (PS2). Functions touching external globals or dereferencing embedded pointers use trace_only; pointer-free fixed-width struct functions (FrameRange_InitDefault, EquipSlots_HasAnyAssigned) use shadow_struct with STATIC_ASSERT layout guards.

## 2026-11-28 15:33 UTC — subsystems.c (`+10` functions)
- **Lifted (`src/game/subsystems.c`):** `PadInput_ReadMenuDirection`, `SceneGrid_SetChannelEnabled`, `TaskQueue_MarkCompletedLists`, `SubtitleGlobals_ResetState`, `TaskList_PushFront`, `RenderModeFlags_SetGroup`, `VoiceSlot_IsActive`, `QueueLink_PushBack`, `EffectList_PushFront`, `VoiceSlot_Activate`
- **Notes:** Lifted all 10 Wave 3 subsystem and gameplay logic functions for Michigan - Report from Hell (PS2), covering analog stick menu navigation, 2D scene grid flags, intrusive task/effect/queue linked lists, voice slot management, render mode bitmasks, and subtitle state resets. All 10 functions access global data symbols and use verify_mode trace_only.
