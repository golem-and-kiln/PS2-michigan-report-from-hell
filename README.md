<div align="center">
  <h1>Michigan: Report from Hell (PS2)</h1>
  <h3>Kiln Decomp &amp; Golem PC Port</h3>
  <p>
    <img src=".github/badges/badge-decomp.svg" alt="Decomp Status" />
    <img src=".github/badges/badge-pc-port.svg" alt="PC Port Status" />
    <br />
    <img src=".github/badges/badge-playable.svg" alt="Playable" />
    <img src=".github/badges/badge-finished.svg" alt="Finished" />
  </p>
  <p>Vibe coded by <a href="https://github.com/sheeshfr"><b>SheeshFr</b></a></p>
  <p><a href="https://github.com/Golem-and-Kiln/golem"><img src="https://raw.githubusercontent.com/Golem-and-Kiln/golem/main/src/Assets/golem-logo.png" alt="Golem Logo" width="80" /></a></p>
  <p><a href="https://github.com/Golem-and-Kiln/golem"><b>Play it via Golem NOW!</b></a></p>
</div>

> [!IMPORTANT]
> **Not a Vanilla Recomp:** This is a **heavily modded PC port** built to the personal standards of [SheeshFr](https://github.com/sheeshfr), the author of all these projects. **Do not come looking for a vanilla experience.** If this game doesn't have a vanilla recomp yet and you want one, I am not going to make a vanilla PC port for you — use **[Kiln](https://github.com/Golem-and-Kiln/kiln)** to make it yourself.

---

> **Start Here:** New to the decompilation? Read the **[Explorer's Guide (`kiln_decomp/docs/GUIDE.md`)](kiln_decomp/docs/GUIDE.md)** to jump straight to gameplay, combat, menu, audio, or save code.

## Kiln Decomp Progress

- 118 files totaling 71,469 lines of code
- 2,709 functions with 3,531 symbols named
- 873 structs, 6,882 fields, 659 globals

| Folder | Files | Purpose |
|---|---:|---|
| [`kiln_decomp/src/game/actor/`](kiln_decomp/src/game/actor/) | 17 | Actor allocation, movement weights, hit effects, and entity spawning |
| [`kiln_decomp/src/game/anim/`](kiln_decomp/src/game/anim/) | 5 | Animation command streams, HUD/text layout tasks, and timing |
| [`kiln_decomp/src/game/audio/`](kiln_decomp/src/game/audio/) | 12 | Sound banks, audio mixer channels, voice streams, and music playback |
| [`kiln_decomp/src/game/boot/`](kiln_decomp/src/game/boot/) | 3 | Main loop, display setup, DMA, and scene submission |
| [`kiln_decomp/src/game/camera/`](kiln_decomp/src/game/camera/) | 3 | Camera projection, target tracking, and viewport math |
| [`kiln_decomp/src/game/core/`](kiln_decomp/src/game/core/) | 12 | Core engine tasks, draw slots, overlays, and mesh submission |
| [`kiln_decomp/src/game/event/`](kiln_decomp/src/game/event/) | 2 | Event subsystem routines and state |
| [`kiln_decomp/src/game/field/`](kiln_decomp/src/game/field/) | 9 | Field exploration, player movement, and area interactions |
| [`kiln_decomp/src/game/input/`](kiln_decomp/src/game/input/) | 1 | Controller polling, pad remapping, and input state |
| [`kiln_decomp/src/game/math/`](kiln_decomp/src/game/math/) | 4 | Vector, matrix, interpolation, and math helpers |
| [`kiln_decomp/src/game/menu/`](kiln_decomp/src/game/menu/) | 11 | Pause menus, inventory UI, status screens, and dialog panels |
| [`kiln_decomp/src/game/movie/`](kiln_decomp/src/game/movie/) | 3 | FMV / video playback and frame packet streaming |
| [`kiln_decomp/src/game/render/`](kiln_decomp/src/game/render/) | 23 | Scene rendering, particle emitters, lighting, and draw queues |
| [`kiln_decomp/src/game/save/`](kiln_decomp/src/game/save/) | 3 | Save state serialization and memory card integration |
| [`kiln_decomp/src/game/vtable/`](kiln_decomp/src/game/vtable/) | 10 | Vtable subsystem routines and state |

## Legal & Clean-Room Notice

This repository contains **no copyrighted game assets, retail ROMs/ISOs, retail binaries, raw disassembly, static recompilation output, or console SDK files**. Supply your own lawfully dumped copy locally to build or play.
