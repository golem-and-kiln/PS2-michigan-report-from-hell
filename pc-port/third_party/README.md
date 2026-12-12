# Third-Party Dependencies (`pc-port/third_party`)

Vendored in this directory:
- `cjson/` — Lightweight JSON parser for `settings.json` and `port_version.json`
- `ico-audio/` — ADPCM/SPU2 audio decoding helpers
- `imgui/` — Immediate-mode GUI library used by the Golem F1 Overlay

External dependencies required when building locally:
- `parallel-gs` — Clone [`https://github.com/Arntzen-Software/parallel-gs.git`](https://github.com/Arntzen-Software/parallel-gs.git) into `pc-port/third_party/parallel-gs/`
- `golem-overlay`, `libchdr`, and `SDL2` — Supplied via the Golem toolchain paths configured in `CMakeLists.txt`
