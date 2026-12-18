# Michigan - Report from Hell — RDRAM Memory-Location Passthrough Atlas

- **Boot ELF:** `SLES_530.73` | **`$gp` Base:** `0x0025EB70`
- **Indexed `$gp` Scalar Globals:** `239` | **Indexed RDRAM Singletons:** `362` | **Curated Semantic Locations:** `35`
- **C++20 Passthrough Header:** [`../include/kf4/kf4_rdram_passthrough.h`](../include/kf4/kf4_rdram_passthrough.h)
- **Machine-Readable Index:** [`RDRAM_PASSTHROUGH_ATLAS.json`](RDRAM_PASSTHROUGH_ATLAS.json)

## 1. Curated & High-Traffic RDRAM Singletons (`0x00240000 .. 0x01FFFFFF`)

| Guest Address | Name | Inferred / Verified Type | Subsystem | R / W / Addr | Top Readers / Writers | Semantic Purpose |
| :---: | :--- | :---: | :---: | :---: | :--- | :--- |
| `0x00348ED0` | `g_WorldEventFlagsBuffer` | `uint8_t[8192]` | `World_State_Flags` | `0/0/0` | `` | 8 KB bitfield/byte array storing world switches, doors, chests & boss flags |
| `0x00369970` | `g_SaveDataStagingBuffer` | `uint8_t[0x15400]` | `Save_MemoryCard` | `0/0/0` | `` | 87,040-byte checksummed /BESLES-50920 savegame staging buffer |
| `0x00389970` | `g_BgmStreamController` | `KF4BgmController` | `Audio_SPU2_IOP` | `0/0/0` | `` | 0x28-byte FSIOPSND.IRX BGM sequence transition controller (+0x10 active, +0x14 queued) |
| `0x00389A58` | `g_ActiveMapZoneResource` | `uint32_t` | `World_Disc_Streaming` | `0/0/0` | `` | Active map zone resource pointer & automap state |
| `0x0038C490` | `g_GameSessionController` | `KF4SessionController` | `Core_Engine_Loop` | `0/0/0` | `` | Master game session & modal state controller (+0x24 modal/menu/warp state) |
| `0x0038C560` | `g_ActiveMapSlotTable` | `KF4MapSlot[2]` | `World_Disc_Streaming` | `0/0/0` | `` | Dual-slot active .map streaming table |
| `0x0038C568` | `g_ActiveMapHeaderPtr` | `uint32_t` | `World_Disc_Streaming` | `0/0/0` | `` | Active .map header pointer (+0x60..+0x6C initial spawn XYZ + yaw) |
| `0x003E6600` | `g_EnemyAiBehaviorTable` | `uint32_t[]` | `Combat_Entities_AI` | `0/0/0` | `` | Monster/NPC .chr AI behavior vtable/class table |
| `0x003EEDD0` | `g_PositionalSfxEmitterPool` | `KF4SfxEmitter[128]` | `Audio_SPU2_IOP` | `0/0/0` | `` | 128 positional 3D sound effect emitters |
| `0x003FE5D0` | `g_Vu1CompositeViewProjMatrix` | `float[4][4]` | `GS_VU1_Renderer` | `0/0/0` | `` | Composite 4x4 View*Proj matrix built via sceVu0MulMatrix and uploaded to VU1 VF01..VF04 |
| `0x00413740` | `g_PlayerCharData` | `KF4PlayerCharData` | `Player_Camera_Input` | `0/0/0` | `` | Global player character state (pos XYZ, rot yaw/pitch, HP/MP, stamina, 10 equips, gold, exp, level) |
| `0x00413FB8` | `g_PlayerInventorySlots` | `uint16_t[]` | `UI_Menu_Inventory_HUD` | `0/0/0` | `` | Player inventory item slot array (sorted/filtered against g_ItemEquipParamSheet) |
| `0x00420890` | `g_ItemEquipParamSheet` | `uint32_t` | `Data_Params_Reflection` | `0/0/0` | `` | Loaded param/item_*.prm equipment parameter sheet |
| `0x00425C30` | `g_MenuPanelNodeRing` | `KF4MenuPanelNode[5]` | `UI_Menu_Inventory_HUD` | `0/0/0` | `` | Five 0x50-byte doubly-linked menu panel nodes (0x00425C30..0x00425D70) |
| `0x00431920` | `g_IniReflectionTable` | `KF4IniReflectionEntry[29]` | `Data_Params_Reflection` | `0/0/0` | `` | 29-entry Shift-JIS .ini key-to-setter reflection table |
| `0x004325D0` | `g_BootMenuGsDBuffDc` | `sceGsDBuffDc` | `GS_VU1_Renderer` | `0/0/0` | `` | Boot/Title/Language 640x256 double-buffer descriptor |
| `0x00438330` | `g_MapSlotBufferAllocTable` | `uint32_t[]` | `World_Disc_Streaming` | `0/0/0` | `` | RDRAM arena allocation table for dual .map streaming slots |
| `0x004383E0` | `g_ViewScreenMatrix` | `float[4][4]` | `Player_Camera_Input` | `0/0/0` | `` | Camera view-to-screen projection matrix (Mat4x4f) |
| `0x00438520` | `g_WorldToScreenMatrix` | `float[4][4]` | `Player_Camera_Input` | `0/0/0` | `` | Combined world-to-screen matrix (Mat4x4f) |
| `0x004386E0` | `g_CameraState` | `KF4CameraState` | `Player_Camera_Input` | `0/0/0` | `` | Active first-person camera pose, position, yaw/pitch, walk bob & FOV state |
| `0x00438E60` | `g_DungeonGsDBuffDc` | `sceGsDBuffDc` | `GS_VU1_Renderer` | `0/0/0` | `` | Active 3D dungeon gameplay sceGsDBuffDc double-buffer descriptor |
| `0x00441CB0` | `g_ResidentVU1ShaderA_Map` | `uint128_t[]` | `GS_VU1_Renderer` | `0/0/0` | `` | Resident VU1 microprogram Slot 0 (VMA 0x0000, 292 insns): Static .map & .omd world shader |
| `0x00442600` | `g_ResidentVU1ShaderB_Kick` | `uint128_t[]` | `GS_VU1_Renderer` | `0/0/0` | `` | Resident VU1 microprogram Slot 1 (VMA 0x13B0, 8 insns): Minimal state kick stub |
| `0x00442670` | `g_ResidentVU1ShaderC_Skin` | `uint128_t[]` | `GS_VU1_Renderer` | `0/0/0` | `` | Resident VU1 microprogram Slot 2 (VMA 0x1400, 560 insns): Skinned .chr & .arm shader |
| `0x00443820` | `g_ResidentVU1ShaderD_Fx` | `uint128_t[]` | `GS_VU1_Renderer` | `0/0/0` | `` | Resident VU1 microprogram Slot 3 (VMA 0x2D00, 164 insns): Magic projectile & translucent FX shader |
| `0x00443D70` | `g_ResidentVU1ShaderE_Phong` | `uint128_t[]` | `GS_VU1_Renderer` | `0/0/0` | `` | Resident VU1 microprogram Slot 4 (VMA 0x3800, 206 insns): Specular / environment-mapped shader |
| `0x0044D4C8` | `g_gpVif1ActiveBufferIdx` | `uint32_t` | `GS_VU1_Renderer` | `0/0/0` | `` | Double-buffered VIF1 DMA command ring index (0 or 1), $gp - 0x63A8 |
| `0x0044DD98` | `g_gpVif1ChainHeadPtrs` | `uint32_t[2]` | `GS_VU1_Renderer` | `0/0/0` | `` | Per-buffer VIF1 DMA source-chain head pointers, $gp - 0x5AD8 |
| `0x0044DDA0` | `g_gpVif1ChainTailPtrs` | `uint32_t[2]` | `GS_VU1_Renderer` | `0/0/0` | `` | Per-buffer VIF1 DMA source-chain tail write cursors, $gp - 0x5AD0 |
| `0x0044DDAC` | `g_gpVif1DmaBusyFlag` | `uint32_t` | `GS_VU1_Renderer` | `0/0/0` | `` | Non-zero while VIF1 -> VU1 -> GS FINISH chain is in flight, $gp - 0x5AC4 |
| `0x0044DDBC` | `g_gpVif1SubmissionDisabled` | `uint32_t` | `GS_VU1_Renderer` | `0/0/0` | `` | Non-zero suppresses VIF1 DMA chain submission in 0x00108698, $gp - 0x5AB4 |
| `0x0044E300` | `g_CdArchiveStreamHandles` | `KF4CdStreamHandle[2]` | `World_Disc_Streaming` | `0/0/0` | `` | Two 0x2C-byte DVD LSN stream handles for DATA/KF4_*.DAT (sceCdSeek/sceCdRead) |
| `0x004556B0` | `g_DialogSubtitleController` | `KF4DialogController` | `UI_Menu_Inventory_HUD` | `0/0/0` | `` | Subtitle & NPC dialog box state controller |
| `0x00471AD0` | `g_DynamicHeapArenaAllocator` | `KF4HeapArena` | `Memory_Heap_Allocator` | `0/0/0` | `` | Master dynamic RDRAM heap arena descriptor (~26.6 MB pool) |
| `0x005C64A0` | `g_FsiopsndCommandRingBuffer` | `uint32_t[]` | `Audio_SPU2_IOP` | `0/0/0` | `` | EE -> IOP SIF DMA command staging buffer for FSIOPSND.IRX sound driver |
| `0x00390EC0` | `g_Combat_00390EC0` | `float` | `Combat_Entities_AI` | `13/10/171` | `sub_001E4440, sub_001E3620, sub_001E3CE0` | Auto-recovered static singleton |
| `0x0036EE80` | `g_Math_0036EE80` | `uint32_t` | `Math_Vector_MMI` | `46/38/107` | `sub_001335D0, sub_001E6FC0, sub_001E5DD0` | Auto-recovered static singleton |
| `0x0032E390` | `g_GS_0032E390` | `uint32_t` | `GS_VU1_Renderer` | `0/0/163` | `sub_001D3700, sub_001E8610` | Auto-recovered static singleton |
| `0x0029CA10` | `g_GS_0029CA10` | `uint32_t` | `GS_VU1_Renderer` | `0/0/136` | `sub_001D0400, sub_001D8370` | Auto-recovered static singleton |
| `0x00259F00` | `g_Sony_00259F00` | `uint32_t` | `Sony_SCE_SDK` | `4/99/32` | `SCE::_sceCallCode, SCE::_sceFs_Rcv_Intr, SCE::_sceCallCode` | Auto-recovered static singleton |
| `0x00262E10` | `g_Math_00262E10` | `float` | `Math_Vector_MMI` | `29/15/80` | `sub_0015D750, sub_0016B590, sub_0015D750` | Auto-recovered static singleton |
| `0x003217B0` | `g_Combat_003217B0` | `float` | `Combat_Entities_AI` | `7/1/109` | `sub_001AC0E0, sub_001BEAA0, sub_001BF580` | Auto-recovered static singleton |
| `0x00262B70` | `g_Combat_00262B70` | `uint32_t` | `Combat_Entities_AI` | `18/15/68` | `sub_001368D0, sub_0017F0A0, sub_001368D0` | Auto-recovered static singleton |
| `0x00266A80` | `g_Math_00266A80` | `uint16_t` | `Math_Vector_MMI` | `37/54/10` | `sub_0019B080, sub_0019AD70, sub_0019B080` | Auto-recovered static singleton |
| `0x0032C0F0` | `g_Combat_0032C0F0` | `uint32_t` | `Combat_Entities_AI` | `10/3/86` | `sub_0014EA70, sub_00148800, sub_0014D0D0` | Auto-recovered static singleton |
| `0x002A0B30` | `g_GS_002A0B30` | `uint16_t` | `GS_VU1_Renderer` | `31/49/6` | `sub_001A4870, sub_001A5410, sub_001A4870` | Auto-recovered static singleton |
| `0x00298220` | `g_Combat_00298220` | `uint32_t` | `Combat_Entities_AI` | `84/0/1` | `sub_00134A20, sub_00175410` | Auto-recovered static singleton |
| `0x0025CB80` | `g_Sony_0025CB80` | `uint128_t` | `Sony_SCE_SDK` | `19/58/7` | `SCE::sceSifUnloadModule, SCE::_sceSifLoadModule, SCE::sceSifSearchModuleByAddress` | Auto-recovered static singleton |
| `0x00390708` | `g_GS_00390708` | `uint32_t` | `GS_VU1_Renderer` | `62/16/0` | `sub_001D7C70, sub_001D75F0, sub_001D3700` | Auto-recovered static singleton |
| `0x00390FA0` | `g_Combat_00390FA0` | `uint16_t` | `Combat_Entities_AI` | `2/45/28` | `sub_001E5520, sub_001C6A50, sub_001791D0` | Auto-recovered static singleton |
| `0x00297900` | `g_RPG_00297900` | `uint32_t` | `RPG_Params_Menus` | `22/49/1` | `sub_001A0350, sub_001A1020, sub_001A0350` | Auto-recovered static singleton |
| `0x00260A80` | `g_Sony_00260A80` | `uint32_t` | `Sony_SCE_SDK` | `13/34/14` | `SCE::scePadPortOpen, SCE::sceCdStream, SCE::scePadPortOpen` | Auto-recovered static singleton |
| `0x00390710` | `g_GS_00390710` | `uint32_t` | `GS_VU1_Renderer` | `0/0/48` | `sub_001CF4D0, sub_001D0400` | Auto-recovered static singleton |
| `0x002977EC` | `g_RPG_002977EC` | `uint32_t` | `RPG_Params_Menus` | `23/24/0` | `sub_0019F870, sub_0019FB50, sub_0019F870` | Auto-recovered static singleton |
| `0x00258458` | `g_Sony_00258458` | `uint32_t` | `Sony_SCE_SDK` | `15/19/8` | `SCE::_sceSnprintf, SCE::_sceSnprintf` | Auto-recovered static singleton |
| `0x0025B8C0` | `g_Sony_0025B8C0` | `uint32_t` | `Sony_SCE_SDK` | `8/19/14` | `SCE::_sceCallCode, SCE::sceSifLoadIopHeap, SCE::_sceCallCode` | Auto-recovered static singleton |
| `0x0029CA00` | `g_GS_0029CA00` | `int16_t` | `GS_VU1_Renderer` | `34/5/0` | `sub_001D0400, sub_001A2B60, sub_001814E0` | Auto-recovered static singleton |
| `0x00391140` | `g_Combat_00391140` | `uint32_t` | `Combat_Entities_AI` | `3/1/34` | `sub_001E4440, sub_001E4440, sub_001AB1F0` | Auto-recovered static singleton |
| `0x00297380` | `g_RPG_00297380` | `uint8_t` | `RPG_Params_Menus` | `0/29/7` | `sub_0019EEC0, sub_0019EFB0, sub_0019ED80` | Auto-recovered static singleton |
| `0x00253E38` | `g_Combat_00253E38` | `uint16_t` | `Combat_Entities_AI` | `34/0/0` | `sub_001BF580, sub_00134A20` | Auto-recovered static singleton |
| `0x003906C0` | `g_Math_003906C0` | `uint8_t` | `Math_Vector_MMI` | `8/19/7` | `sub_001CDDD0, sub_001CDFB0, sub_001D3700` | Auto-recovered static singleton |
| `0x002653EC` | `g_Math_002653EC` | `uint32_t` | `Math_Vector_MMI` | `17/15/0` | `sub_00198E10, sub_00199E00, sub_00198E10` | Auto-recovered static singleton |
| `0x003906C9` | `g_GS_003906C9` | `uint8_t` | `GS_VU1_Renderer` | `4/27/0` | `sub_001D3700, sub_001D0400, sub_001D3700` | Auto-recovered static singleton |
| `0x00260B40` | `g_Sony_00260B40` | `uint32_t` | `Sony_SCE_SDK` | `13/0/16` | `SCE::sceMcInit, SCE::scePadSetReqState` | Auto-recovered static singleton |
| `0x00264570` | `g_Math_00264570` | `uint32_t` | `Math_Vector_MMI` | `4/20/5` | `sub_00194DD0, sub_00195D20, sub_00195D20` | Auto-recovered static singleton |

## 2. High-Traffic `$gp`-Relative Globals (`.sdata` / `.sbss`)

| Guest Address | `$gp` Offset | Name | Type | Subsystem | R / W | Init Value | Top Functions |
| :---: | :---: | :--- | :---: | :---: | :---: | :---: | :--- |
| `0x00257028` | `-0x7B48` | `g_gp_gs_00257028` | `uint32_t` | `GS_VU1_Renderer` | `917/2` | `0x00000000` | `sub_001A2B60, sub_001A4000, sub_0018F3A0` |
| `0x00257334` | `-0x783C` | `g_gp_memory_00257334` | `uint32_t` | `Memory_Save_MC` | `2/122` | `0x00000000` | `sub_001DFC90, sub_001DF090, sub_001DF090` |
| `0x00257338` | `-0x7838` | `g_gp_memory_00257338` | `uint8_t` | `Memory_Save_MC` | `32/76` | `0x00000000` | `sub_001DFC90, sub_001DF090, sub_001DFC90` |
| `0x00257264` | `-0x790C` | `g_gp_rpg_00257264` | `uint16_t` | `RPG_Params_Menus` | `37/66` | `0x00000000` | `sub_001B6B80, sub_001B5C10, sub_001B6B80` |
| `0x0025722C` | `-0x7944` | `g_gp_gs_0025722C` | `uint8_t` | `GS_VU1_Renderer` | `91/8` | `0x00000000` | `sub_001CF4D0, sub_001D0400, sub_001D3700` |
| `0x00257324` | `-0x784C` | `g_gp_memory_00257324` | `uint32_t` | `Memory_Save_MC` | `4/62` | `0x00000000` | `sub_001DFC90, sub_001DF090, sub_001DEB80` |
| `0x0025725C` | `-0x7914` | `g_gp_math_0025725C` | `uint32_t` | `Math_Vector_MMI` | `62/2` | `0x00000000` | `sub_001B4FD0, sub_001B75C0, sub_001B6640` |
| `0x00257330` | `-0x7840` | `g_gp_memory_00257330` | `uint32_t` | `Memory_Save_MC` | `3/59` | `0x00000000` | `sub_001DFC90, sub_001E14E0, sub_001DFC90` |
| `0x00257234` | `-0x793C` | `g_gp_combat_00257234` | `uint32_t` | `Combat_Entities_AI` | `53/4` | `0x00000000` | `sub_001B1200, sub_001B0690, sub_0014E1D0` |
| `0x002572B0` | `-0x78C0` | `g_gp_gs_002572B0` | `uint32_t` | `GS_VU1_Renderer` | `53/4` | `0x00000000` | `sub_001CEE00, sub_001CF4D0, sub_001D0400` |
| `0x0025701C` | `-0x7B54` | `g_gp_math_0025701C` | `uint32_t` | `Math_Vector_MMI` | `38/1` | `0x00000000` | `sub_0019F390, sub_0019F0A0, sub_0019ED80` |
| `0x00257310` | `-0x7860` | `g_gp_gs_00257310` | `uint32_t` | `GS_VU1_Renderer` | `36/1` | `0x00000000` | `sub_001DBC50, sub_001DCAF0, sub_001DEB80` |
| `0x00256F68` | `-0x7C08` | `g_gp_gs_00256F68` | `uint32_t` | `GS_VU1_Renderer` | `33/2` | `0x00000000` | `sub_00185100, sub_00186060, sub_00186280` |
| `0x002572FC` | `-0x7874` | `g_gp_player_002572FC` | `uint32_t` | `Player_Camera_Input` | `33/1` | `0x00000000` | `sub_001DBC50, sub_001DBC50, sub_001DB6A0` |
| `0x00257040` | `-0x7B30` | `g_gp_combat_00257040` | `uint32_t` | `Combat_Entities_AI` | `32/1` | `0x00000000` | `sub_001A5FB0, sub_001A63A0, sub_00167BF0` |
| `0x0025732C` | `-0x7844` | `g_gp_combat_0025732C` | `uint32_t` | `Combat_Entities_AI` | `1/30` | `0x00000000` | `sub_001DEB80, sub_001DFC90, sub_001DEB80` |
| `0x00257328` | `-0x7848` | `g_gp_memory_00257328` | `uint32_t` | `Memory_Save_MC` | `4/19` | `0x00000000` | `sub_001DFC90, sub_001DF090, sub_001DFC90` |
| `0x00257280` | `-0x78F0` | `g_gp_combat_00257280` | `uint32_t` | `Combat_Entities_AI` | `16/5` | `0x00000000` | `sub_001BBFA0, sub_00174EA0, sub_001BBB40` |
| `0x00256DA4` | `-0x7DCC` | `g_gp_rpg_00256DA4` | `uint32_t` | `RPG_Params_Menus` | `11/7` | `0x00000056` | `sub_001A8D70, sub_001A8110, sub_001A8D70` |
| `0x00257260` | `-0x7910` | `g_gp_math_00257260` | `uint32_t` | `Math_Vector_MMI` | `14/4` | `0x00000000` | `sub_001B4BE0, sub_001B4F90, sub_001B4FD0` |
| `0x00257300` | `-0x7870` | `g_gp_gs_00257300` | `uint32_t` | `GS_VU1_Renderer` | `17/1` | `0x00000000` | `sub_001DBC50, sub_001DCAF0, sub_001DB070` |
| `0x002571EC` | `-0x7984` | `g_gp_math_002571EC` | `float` | `Math_Vector_MMI` | `14/3` | `0.0f` | `sub_0015EA10, sub_001A6CD0, sub_00160D00` |
| `0x00257230` | `-0x7940` | `g_gp_combat_00257230` | `uint8_t` | `Combat_Entities_AI` | `15/2` | `0x00000000` | `sub_001D0400, sub_0017A2B0, sub_001AD820` |
| `0x00256FA8` | `-0x7BC8` | `g_gp_combat_00256FA8` | `float` | `Combat_Entities_AI` | `14/2` | `0.0f` | `sub_00185100, sub_0018A220, sub_00187A40` |
| `0x00256FAC` | `-0x7BC4` | `g_gp_combat_00256FAC` | `float` | `Combat_Entities_AI` | `14/2` | `0.0f` | `sub_00185100, sub_0018A220, sub_00187A40` |
| `0x002572CC` | `-0x78A4` | `g_gp_gs_002572CC` | `uint32_t` | `GS_VU1_Renderer` | `15/1` | `0x00000000` | `sub_001D0400, sub_001D3700, sub_001D0400` |
| `0x00257308` | `-0x7868` | `g_gp_gs_00257308` | `uint32_t` | `GS_VU1_Renderer` | `15/1` | `0x00000000` | `sub_001DBC50, sub_001DCAF0, sub_001DBC50` |
| `0x00256F84` | `-0x7BEC` | `g_gp_combat_00256F84` | `uint32_t` | `Combat_Entities_AI` | `13/2` | `0x00000000` | `sub_00185100, sub_0018A220, sub_0018A220` |
| `0x00257090` | `-0x7AE0` | `g_gp_math_00257090` | `uint32_t` | `Math_Vector_MMI` | `14/1` | `0x00000000` | `sub_001A5FB0, sub_001A6F30, sub_0015EA10` |
| `0x00257278` | `-0x78F8` | `g_gp_combat_00257278` | `uint32_t` | `Combat_Entities_AI` | `9/6` | `0x00000000` | `sub_001BDFF0, sub_001BAE40, sub_001BBFA0` |
| `0x0025730C` | `-0x7864` | `g_gp_gs_0025730C` | `uint32_t` | `GS_VU1_Renderer` | `14/1` | `0x00000000` | `sub_001DBC50, sub_001DCAF0, sub_001DC760` |
| `0x00257320` | `-0x7850` | `g_gp_memory_00257320` | `uint32_t` | `Memory_Save_MC` | `2/13` | `0x00000000` | `sub_001DF090, sub_001DFC90, sub_001DEB80` |
| `0x00256FEC` | `-0x7B84` | `g_gp_math_00256FEC` | `uint32_t` | `Math_Vector_MMI` | `11/3` | `0x00000000` | `sub_0019CE60, sub_0019D3E0, sub_0019D3E0` |
| `0x00257050` | `-0x7B20` | `g_gp_math_00257050` | `uint32_t` | `Math_Vector_MMI` | `13/1` | `0x00000000` | `sub_001A5FB0, sub_001A63A0, sub_001A6E30` |
| `0x002571E0` | `-0x7990` | `g_gp_math_002571E0` | `float` | `Math_Vector_MMI` | `12/2` | `0.0f` | `sub_0015EA10, sub_001A6CD0, sub_001B3220` |
| `0x002571E8` | `-0x7988` | `g_gp_math_002571E8` | `float` | `Math_Vector_MMI` | `12/2` | `0.0f` | `sub_0015EA10, sub_001A6DE0, sub_001B3220` |
| `0x00257240` | `-0x7930` | `g_gp_rpg_00257240` | `uint32_t` | `RPG_Params_Menus` | `9/5` | `0x00000000` | `sub_001A8C50, sub_001A8D70, sub_001A8D70` |
| `0x0025727C` | `-0x78F4` | `g_gp_combat_0025727C` | `uint8_t` | `Combat_Entities_AI` | `1/13` | `0x00000000` | `sub_001BDFF0, sub_001BAE40, sub_001BBFA0` |
| `0x00256F88` | `-0x7BE8` | `g_gp_combat_00256F88` | `uint32_t` | `Combat_Entities_AI` | `12/1` | `0x00000000` | `sub_0018A220, sub_0018A220` |
| `0x00256FA4` | `-0x7BCC` | `g_gp_gs_00256FA4` | `uint32_t` | `GS_VU1_Renderer` | `7/6` | `0x00000000` | `sub_00185100, sub_00186280, sub_00186280` |
| `0x00257060` | `-0x7B10` | `g_gp_math_00257060` | `uint32_t` | `Math_Vector_MMI` | `12/1` | `0x00000000` | `sub_001A5FB0, sub_001A60D0, sub_001A63A0` |
| `0x002570C0` | `-0x7AB0` | `g_gp_math_002570C0` | `uint32_t` | `Math_Vector_MMI` | `12/1` | `0x00000000` | `sub_001A5FB0, sub_0015EA10, sub_001A6E30` |
| `0x002571E4` | `-0x798C` | `g_gp_math_002571E4` | `float` | `Math_Vector_MMI` | `11/2` | `0.0f` | `sub_0015EA10, sub_001A6DE0, sub_001B3220` |
| `0x00257304` | `-0x786C` | `g_gp_gs_00257304` | `uint32_t` | `GS_VU1_Renderer` | `12/1` | `0x00000000` | `sub_001DBC50, sub_001DCAF0` |
| `0x00256EB0` | `-0x7CC0` | `g_gp_combat_00256EB0` | `uint32_t` | `Combat_Entities_AI` | `10/2` | `0x00000000` | `sub_0013B1E0, sub_0013BCD0, sub_0013B820` |
| `0x00257070` | `-0x7B00` | `g_gp_math_00257070` | `uint32_t` | `Math_Vector_MMI` | `11/1` | `0x00000000` | `sub_001A5FB0, sub_001A6A70, sub_001A60D0` |
| `0x0025729C` | `-0x78D4` | `g_gp_math_0025729C` | `uint32_t` | `Math_Vector_MMI` | `11/1` | `0x00000000` | `sub_001CBFA0, sub_001CD390, sub_001CD710` |
| `0x00256D98` | `-0x7DD8` | `g_gp_math_00256D98` | `float` | `Math_Vector_MMI` | `9/2` | `-0.3925f` | `sub_0015EA10, sub_001A6CD0, sub_00167BF0` |
| `0x00256DA8` | `-0x7DC8` | `g_gp_rpg_00256DA8` | `uint32_t` | `RPG_Params_Menus` | `5/6` | `0x00000019` | `sub_001A8D70, sub_001A8D70, sub_001A8110` |
| `0x00256E80` | `-0x7CF0` | `g_gp_combat_00256E80` | `float` | `Combat_Entities_AI` | `9/2` | `0.0f` | `sub_00132F90, sub_00132F90` |
| `0x00256F8C` | `-0x7BE4` | `g_gp_combat_00256F8C` | `uint32_t` | `Combat_Entities_AI` | `7/4` | `0x00000000` | `sub_00186280, sub_001891B0, sub_00186280` |
| `0x00256F90` | `-0x7BE0` | `g_gp_gs_00256F90` | `uint32_t` | `GS_VU1_Renderer` | `5/6` | `0x00000000` | `sub_00185100, sub_00186280, sub_00186280` |
| `0x002570D0` | `-0x7AA0` | `g_gp_math_002570D0` | `uint32_t` | `Math_Vector_MMI` | `10/1` | `0x00000000` | `sub_001A5FB0, sub_001A6B90, sub_001A60D0` |
| `0x002572E4` | `-0x788C` | `g_gp_gs_002572E4` | `uint32_t` | `GS_VU1_Renderer` | `6/5` | `0x00000000` | `sub_001D8370, sub_001D8370` |
| `0x00256D60` | `-0x7E10` | `g_gp_math_00256D60` | `uint32_t` | `Math_Vector_MMI` | `6/4` | `0x00000003` | `sub_0013D0F0, sub_0013D1E0, sub_0013D1E0` |
| `0x00256F78` | `-0x7BF8` | `g_gp_gs_00256F78` | `uint32_t` | `GS_VU1_Renderer` | `5/5` | `0x00000000` | `sub_00186280, sub_00185100, sub_00186280` |
| `0x002571F0` | `-0x7980` | `g_gp_math_002571F0` | `float` | `Math_Vector_MMI` | `6/4` | `0.0f` | `sub_0015EA10, sub_0015EFC0, sub_001B3220` |
| `0x00257254` | `-0x791C` | `g_gp_combat_00257254` | `uint32_t` | `Combat_Entities_AI` | `9/1` | `0x00000000` | `sub_001B0690, sub_001BBFA0, sub_00143930` |
| `0x00257258` | `-0x7918` | `g_gp_combat_00257258` | `uint32_t` | `Combat_Entities_AI` | `9/1` | `0x00000000` | `sub_001B0690, sub_001BBFA0, sub_00143930` |
| `0x00257274` | `-0x78FC` | `g_gp_combat_00257274` | `uint32_t` | `Combat_Entities_AI` | `6/4` | `0x00000000` | `sub_001BAE40, sub_001BAEE0, sub_001BBFA0` |
| `0x00256D80` | `-0x7DF0` | `g_gp_combat_00256D80` | `float` | `Combat_Entities_AI` | `5/4` | `128.0f` | `sub_0018F3A0, sub_0018F3A0` |
| `0x00256F6C` | `-0x7C04` | `g_gp_gs_00256F6C` | `uint32_t` | `GS_VU1_Renderer` | `4/5` | `0x00000000` | `sub_00186280, sub_00185100, sub_00186280` |
| `0x00256FB0` | `-0x7BC0` | `g_gp_gs_00256FB0` | `uint32_t` | `GS_VU1_Renderer` | `8/1` | `0x00000000` | `sub_00185100, sub_00186280, sub_00185100` |
| `0x00257080` | `-0x7AF0` | `g_gp_math_00257080` | `uint32_t` | `Math_Vector_MMI` | `8/1` | `0x00000000` | `sub_001A5FB0, sub_001A6B90, sub_001A60D0` |
| `0x002571A0` | `-0x79D0` | `g_gp_math_002571A0` | `float` | `Math_Vector_MMI` | `8/1` | `0.0f` | `sub_001A67D0, sub_001A6B90, sub_001A6A10` |
