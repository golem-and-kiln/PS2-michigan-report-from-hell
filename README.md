<div align="center">
  <h1>Michigan: Report from Hell (SLES-53073) — Golem Project</h1>
  <p>
    <img src="docs/progress/badge-progress.svg" alt="Progress Status" />
    <img src="docs/progress/badge-named.svg" alt="Named Symbols" />
    <img src="docs/progress/badge-structs.svg" alt="Structs" />
  </p>
  <p>Vibe coded by <a href="https://github.com/sheeshfr"><b>SheeshFr</b></a></p>
</div>

---

**`mrfhps2-golem`** is the Golem repository for **Michigan - Report from Hell** — Clean-room semantic C99 decompilation, recovered type definitions, symbol maps, and PS2 hardware docs for **Michigan: Report from Hell** (PAL, `SLES_530.73`).

> **Start Here:** New to this codebase? Read the plain-English **[Explorer's Guide (`docs/GUIDE.md`)](docs/GUIDE.md)** to jump straight to gameplay, combat, menu, audio, or save code.

## Current Progress

- **C99 Source Units:** `118` clean files (`71,469` lines, `0` lint findings)
- **Functions & Symbols:** `2,709` semantic C99 functions / `3,531` named symbols
- **Recovered Types:** `873` structs / `6,931` named fields / `659` named globals

## Subsystem Map (`src/game/`)

| Folder | Files | Purpose |
|---|---:|---|
| [`src/game/actor/`](src/game/actor/) | 17 | Actor allocation, movement weights, hit effects, and entity spawning |
| [`src/game/anim/`](src/game/anim/) | 5 | Animation command streams, HUD/text layout tasks, and timing |
| [`src/game/audio/`](src/game/audio/) | 12 | Sound banks, SPU2 channels, voice streams, and music playback |
| [`src/game/boot/`](src/game/boot/) | 3 | Main loop, GS/VIF1 DMA setup, display buffers, and scene submission |
| [`src/game/camera/`](src/game/camera/) | 3 | Camera projection, target tracking, and viewport math |
| [`src/game/core/`](src/game/core/) | 12 | Core engine tasks, draw slots, overlays, and mesh submission |
| [`src/game/event/`](src/game/event/) | 2 | Event subsystem routines and state |
| [`src/game/field/`](src/game/field/) | 9 | Field exploration, player movement, and area interactions |
| [`src/game/input/`](src/game/input/) | 1 | Controller polling, pad remapping, and input state |
| [`src/game/math/`](src/game/math/) | 4 | Vector, matrix, interpolation, and VU0 math helpers |
| [`src/game/menu/`](src/game/menu/) | 11 | Pause menus, inventory UI, status screens, and dialog panels |
| [`src/game/movie/`](src/game/movie/) | 3 | FMV / video playback and frame packet streaming |
| [`src/game/render/`](src/game/render/) | 23 | Scene rendering, particle emitters, lighting, and draw queues |
| [`src/game/save/`](src/game/save/) | 3 | Save state serialization and memory card integration |
| [`src/game/vtable/`](src/game/vtable/) | 10 | Vtable subsystem routines and state |

## Repository Structure

- `src/game/` — Clean-room semantic C99 source units organized by subsystem
- `include/` — Game, engine, and subsystem header files
- `config/` — Symbol tables (`symbol_addrs.txt`), function catalogs, and override manifests
- `docs/` — Explorer's Guide (`GUIDE.md`), architecture notes, hardware atlases, and progress badges
- `bridge/` — Auto-generated ABI glue connecting C99 units to a local recompiler (no manual editing needed)
- `pc-port/` — Native Windows C/C++ PC port source (`PS2Recomp` bridge, `parallel-gs` Vulkan/SDL2 renderer, `libchdr` `.chd` streaming, Golem F1 Overlay, and Universal Menu Mouse UX & Intro Skips)

## PC Port & Golem Play

Native Windows x64 PC port in [`pc-port/`](pc-port/) (`michigan.exe` unified executable) supporting direct retail `.chd`/`.iso` disc streaming via `libchdr`, the Obsidian Golem F1 Overlay (`F1` settings, `F5`/`F9` quicksave/load, controls/rumble), Universal Menu Mouse UX & Intro Skips, and `mods/` support — paired with your own legally dumped PAL (`SLES_530.73`) disc image.

## Legal & Clean-Room Notice

This is an unofficial clean-room project and is not affiliated with or endorsed by the original publisher or rights holders.

This repository contains **no copyrighted game assets, retail binaries, raw disassembly, static recompilation output, or Sony SDK files**.

To verify or build locally, supply your own legally dumped copy of **Michigan - Report from Hell (Europe) (En,Fr,Es,It)** (`SLES_530.73`):

- **Size:** `1,405,104` bytes
- **SHA-1:** `764963000b6983f65454799fc508684cd860fd6e`
- **SHA-256:** `d2018b931d0542c50ed1c1b2773460b0620dedebe938be649cf5d4d190ba1cad`
