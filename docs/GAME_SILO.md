# PS2 Project — Michigan - Report from Hell (`SLES-53073`)

- **Engine:** Custom PS2 R5900 Engine
- **Developer / Publisher:** Unknown / Unknown (Unknown)
- **Regional Build:** `Michigan - Report from Hell` (`PAL`, Version `1.02`)
- **Primary ELF:** [`../../recomp/disc/SLES_530.73`](../../recomp/disc/SLES_530.73) (`1,405,104` bytes | SHA-256: `d2018b931d0542c50ed1c1b2773460b0620dedebe938be649cf5d4d190ba1cad`)
- **MIPS R5900 Entry / `$gp`:** Entry `0x00100008` | `$gp = 0x0025eb70` *(via .reginfo (ri_gp_value))*
- **Estimated Function Count:** `~1,811` MIPS functions (`326` pre-seeded SDK/symtab symbols)
- **Vanilla Static Recomp (`recomp/src/`):** `2,768` generated C++/H files via `PS2Recomp` (`analyzer=OK`, `recomp=OK`)

---

## Folder Contract (`Vanilla` vs `Modded`)

| Folder | Role | Contents |
| :--- | :--- | :--- |
| **[`../../recomp/`](../../recomp/)** | **Vanilla Baseline** *(Do Not Hand-Edit `src/`)* | `disc/` (Boot ELF, `SYSTEM.CNF`, `.IRX` modules), `config.toml`, and untouched `ps2_recomp` C++ output in `src/` |
| **[`../`](../)** (`decomp/`) | **Modded / Semantic C99** *(Active Workspace)* | `baserom/`, `config/`, `include/common.h`, `src/game/`, `bridge/`, `tools/decomp_tools.py`, and `docs/` (`ELF_ANATOMY_REPORT.md`, `BOOTSTRAP_REPORT.md`, `progress/summary.json`) |
