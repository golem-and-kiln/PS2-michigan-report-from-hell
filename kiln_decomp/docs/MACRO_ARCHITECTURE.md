# Michigan - Report from Hell — PS2 Macro Architecture Atlas

- **Total Recompiled Functions:** `2,765`
- **FromSoftware / Studio Engine Functions:** `2,096` (`1181.8 KB` MIPS code)
- **Quarantined Sony SCE SDK + CRT:** `669` (`546` SCE SDK + `123` CRT)
- **`$gp` Global Variables Indexed:** `359` (base `0x0025eb70`)
- **Guest-RAM `$a0` Struct Fields Reconstructed:** `161`

## Subsystem Breakdown

| Subsystem | Functions | Verified / Promoted | MIPS Code Size |
| :--- | ---: | ---: | ---: |
| `RPG_Params_Menus` | `565` | `0` | `77.7 KB` |
| `Math_Vector_MMI` | `521` | `1` | `187.5 KB` |
| `Combat_Entities_AI` | `442` | `0` | `373.3 KB` |
| `GS_VU1_Renderer` | `383` | `0` | `192.6 KB` |
| `Player_Camera_Input` | `153` | `0` | `308.1 KB` |
| `World_Disc_Streaming` | `26` | `0` | `36.0 KB` |
| `Core_Engine_Loop` | `4` | `0` | `0.1 KB` |
| `Memory_Save_MC` | `2` | `0` | `6.5 KB` |
