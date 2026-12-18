# Michigan - Report from Hell — Translation-Unit Boundaries, Readability Scorecard & Retail Bug Atlas

- **Target Boot ELF:** `SLES_530.73` (`_gp = 0x0025eb70`)
- **Studio Functions Scanned:** `2393`
- **Recovered Translation-Unit Groups (`tu_scan`):** `2393` (`0` multi-function TUs covering `0` functions; largest TU `1` functions)
- **Duplicate-String Mandatory Cut Boundaries (`must_cut`):** `0`
- **Relocation-Masked Sony SDK Signatures Indexed (`lib_layout`):** `34` (`utilities/PS2_Macro/sce_sdk22_masked_signatures.json`)
- **Cross-TU ABI Prototype Mismatches (`port_abi_check`):** `0`
- **Original FromSoftware Retail Bugs Mapped to PAL (`SLES_509.20`):** `0`

## 1. Readability & Anti-Machine-Output Scorecard (`readability_scan`)

| Metric | Active `decomp/` Override Tree | Reference `kfiv-decomp` (`SLUS_203.18`) |
|---|---|---|
| Files Scanned | `6` | `-` |
| Structs Recovered (No `unkXX`) | `8 / 8 (100.00%)` | `-` |
| Struct Fields Named | `164 / 164 (100.00%)` | `-` |
| Unused Padding Fields (`padXX`) | `22` | `-` |
| Struct Field Accesses Named | `11 / 11 (100.00%)` | `-` |
| Bitmask Operations Named | `0 / 0 (100.00%)` | `-` |
| Raw Pointer Offset Casts Left | `0` | `-` |
| `goto` Statements Left | `0` | `-` |
| `// match:` Byte-Matching Notes | `0` | `-` |

## 1B. Readability Filter Rule Breakdown (`lint_readability` 15-Rule Gate)

| Rule ID | Target Pattern Rejected | Active `decomp/` Findings | Reference `kfiv-decomp` Findings |
|---|---|---:|---:|
| `m2c-name` | `arg0`, `temp_a0`, `var_v0`, `phi_s1`, `sp10`, `saved_reg_*` | `0` | `-` |
| `raw-type` | `unsigned`, `signed char`, `short`, `long` instead of `u8..u64`/`s8..s64` | `0` | `-` |
| `short-name` | 1–2 char locals/params (`s`, `v`, `p`) or generic (`tmp`, `val`, `ret`, `ptr`) | `0` | `-` |
| `hex-name` | Offset-style names (`f1B4`, `s44`, `p0C`) instead of `unkXX` | `0` | `-` |
| `match-artifact` | Permuter leftovers (`new_var*`, `dummy*`) | `0` | `-` |
| `local-struct` | `struct`/`typedef struct` defined inside `.c`/`.cpp` instead of `.h` | `0` | `-` |
| `generic-type` | Generic type names (`Obj`, `Ctl`, `Actor`, `Data`, `State`, `Work`) | `0` | `-` |
| `offset-cast` | Raw byte-offset casts (`*(T *)((char *)p + 0x10)`) | `0` | `-` |
| `hw-define` | Local `#define` for EE MMIO (`0x1xxxxxxx`) instead of shared header | `0` | `-` |
| `compound-assign` | Expanded `x = x + y;` instead of `x += y;` | `0` | `-` |
| `pasted-types` | Pasted `decomp.me` typedefs or `#define NULL`/`TRUE`/`FALSE` | `0` | `-` |
| `inline-address` | Hardcoded raw EE/SPR pointers (`0x7000xxxx`, `(T *)0x1xxxxxxx`) | `0` | `-` |
| `proto-conflict` | Cross-TU declaration vs. definition signature mismatches | `0` | `-` |
| `raw-case-label` | Raw numeric `case N:` labels instead of named enum constants | `0` | `-` |
| `unnamed-bitmask` | Raw hex bitmasks (`& 0x40000`) instead of `UPPER_CASE` flags | `0` | `-` |
| **Total (15 Rules)** | **6 / 6 clean files** | **`0`** | **`-`** |

## 2. Largest Recovered Original `.c` Translation Units (`tu_scan` Live-Range Solver)

| Start VA | End VA | Functions | First Function | Last Function | Primary Tying Evidence |
|---|---|---:|---|---|---|

## 3. Original FromSoftware Retail Bugs Mapped to PAL (`SLES_509.20` <-> `SLUS_203.18`)

| Bug Title (`RETAIL_BUGS.md`) | PAL VA (`SLES_509.20`) | US VA (`SLUS_203.18`) | Function / Source | Runtime Effect |
|---|---|---|---|---|
