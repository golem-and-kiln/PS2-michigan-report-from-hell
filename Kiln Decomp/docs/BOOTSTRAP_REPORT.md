# Bootstrap Report — Michigan - Report from Hell (`SLES_530.73`)

- **Mode:** `semantic`
- **Boot ELF:** `baserom/SLES_530.73` (`0x00100008`, `_gp=0x0025EB70`)
- **ROM bytes (`PT_LOAD`):** `baserom/michigan_report_from_hell.rom` (`1,404,544` B, SHA-1 `7f3f8580baf9d7794611e86f41e4b615ffa995d1`)
- **IOPRP:** IOPRP300.IMG
- **Target Compiler:** MW MIPS C Compiler (2.4.1.01)
- **Pre-seeded symbols:** `326` (`symtab=0`, `klib=138`, `sdk22=170`, `sdk_ico=183`, `fromsoft=2`)
- **Middleware:** sony_sdk_28_30_anchors

## Next Steps
1. Split with `splat split config/michigan_report_from_hell.us.yaml` (when lifting ASM).
2. Run `python tools/decomp_tools.py namepack --top 25` to rank highest-signal unnamed functions.
3. Run `python tools/decomp_tools.py fields --all-globals --top 20` to inspect multi-field structs.
4. Run `python tools/decomp_tools.py fnpack <func> --with-m2c` to draft C99 in `src/game/`.
5. Run `python tools/decomp_tools.py verify --observer` to lint, Clang-check, and update Decomp Observer.
