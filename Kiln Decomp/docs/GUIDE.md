# Michigan - Report from Hell (Europe) (En,Fr,Es,It) â€” Explorer's Guide

A plain-English map of the **Michigan - Report from Hell (Europe) (En,Fr,Es,It)** semantic C99 codebase for researchers, modders, and contributors.

## Quick Stats

- **Source Units:** `118` C99 files (`71,469` lines, `0` readability lint findings)
- **Functions & Symbols:** `2,709` lifted functions / `3,531` named symbols
- **Recovered Types:** `873` structs, `6,931` named fields, `659` named globals

## Where to Find Things (`src/game/`)

| Subsystem | Files | What It Controls | Example Entry Points |
|---|---:|---|---|
| [`actor/`](../src/game/actor/) | 17 | Actor allocation, movement weights, hit effects, and entity spawning | `Actor_UpdateHelper_001`, `Actor_UpdateHelper_002`, `Actor_UpdateHelper_003` |
| [`anim/`](../src/game/anim/) | 5 | Animation command streams, HUD/text layout tasks, and timing | `Anim_UpdateStateMachine_001`, `Anim_Vu0Transform_003`, `Anim_UpdateHelper_016` |
| [`audio/`](../src/game/audio/) | 12 | Sound banks, SPU2 channels, voice streams, and music playback | `Audio_UpdateStateMachine_001`, `Audio_ProcessStep_026`, `Audio_UpdateHelper_020` |
| [`boot/`](../src/game/boot/) | 3 | Main loop, GS/VIF1 DMA setup, display buffers, and scene submission | `Boot_UpdateHelper_001`, `Boot_UpdateHelper_002`, `Boot_UpdateHelper_003` |
| [`camera/`](../src/game/camera/) | 3 | Camera projection, target tracking, and viewport math | `Camera_ProcessStep_001`, `Camera_ProcessStep_002`, `Camera_ProcessStep_003` |
| [`core/`](../src/game/core/) | 12 | Core engine tasks, draw slots, overlays, and mesh submission | `Core_ProcessStep_051`, `Core_GetOrSetField_014`, `Core_GetOrSetField_015` |
| [`event/`](../src/game/event/) | 2 | Event subsystem routines and state | `Event_ProcessStep_016`, `Event_ProcessStep_017`, `Event_ProcessStep_018` |
| [`field/`](../src/game/field/) | 9 | Field exploration, player movement, and area interactions | `Field_ProcessStep_029`, `Field_RunnerState14`, `Field_RunnerState19` |
| [`input/`](../src/game/input/) | 1 | Controller polling, pad remapping, and input state | `Input_ProcessStep_001`, `Input_UpdateHelper_001`, `Input_ProcessStep_002` |
| [`math/`](../src/game/math/) | 4 | Vector, matrix, interpolation, and VU0 math helpers | `Math_ProcessStep_014`, `Math_ProcessStep_015`, `Math_ProcessStep_016` |
| [`menu/`](../src/game/menu/) | 11 | Pause menus, inventory UI, status screens, and dialog panels | `Menu_VideoModeBootScreen_001`, `Menu_UpdateStateMachine_001`, `Menu_UpdateHelper_009` |
| [`movie/`](../src/game/movie/) | 3 | FMV / video playback and frame packet streaming | `Movie_ProcessStep_001`, `Movie_ProcessStep_002`, `Movie_GetOrSetField_001` |
| [`render/`](../src/game/render/) | 23 | Scene rendering, particle emitters, lighting, and draw queues | `Render_ProcessStep_050`, `Render_ProcessStep_051`, `Render_ProcessStep_052` |
| [`save/`](../src/game/save/) | 3 | Save state serialization and memory card integration | `Save_ProcessStep_001`, `Save_SaveDataFlow_001`, `Save_SaveDataFlow_002` |
| [`vtable/`](../src/game/vtable/) | 10 | Vtable subsystem routines and state | `Vtable_ReturnSelf_001`, `Vtable_ReturnZeroOrVoid_001`, `Vtable_ReturnZeroOrVoid_002` |

## Repository Layout Explained

- **`src/game/`** â€” The readable C99 game code, organized by subsystem folder. Every file is standard C99 with named functions, structs, and fields.
- **`include/`** â€” Header files (`*.h`) defining recovered game structs, constants, and function prototypes, mirroring `src/game/`.
- **`config/symbol_addrs.txt`** â€” Master address-to-name map (`Symbol = 0xADDR;`) for every function and global variable. Ideal for importing into Ghidra or Binary Ninja.
- **`bridge/`** â€” Auto-generated ABI glue (`semantic_bridge.c` / `.h`) that connects these C99 functions to a local static recompiler. You do **not** need to read or edit these files to understand the game.
- **`docs/`** â€” Progress telemetry (`progress/`), hardware/memory documentation, and this guide.

## Browsing & Local Syntax Check

- **Search a function or global address:** look up any name in `config/symbol_addrs.txt` (or `config/functions_catalog.json`).
- **Compile-check any C file locally** (requires Clang):

```sh
clang -std=gnu99 -fsyntax-only -Wall -Wextra -Werror -Iinclude -Isrc/game src/game/<subsystem>/<file>.c
```

