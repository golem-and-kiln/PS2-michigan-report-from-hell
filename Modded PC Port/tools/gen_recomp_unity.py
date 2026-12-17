#!/usr/bin/env python3
"""Generate deterministic C++ unity translation units for out-of-tree PS2Recomp sources."""

import argparse
import re
from pathlib import Path

_COMMENT_RE = re.compile(r"//\s*0x[0-9a-fA-F]+:\s*0x([0-9a-fA-F]+)")
_WORD_RE = re.compile(r"\.word\s+0x00([12][0-9a-fA-F]{5})\b")
_TOP_INSN_RE = re.compile(r"^    // 0x([0-9a-fA-F]+): 0x[0-9a-fA-F]+\s+(.*)$")
_SWITCH_HEAD_RE = re.compile(r"^(\s*switch\s*\(\s*ctx->pc\s*\)\s*\{\s*\r?\n)", re.MULTILINE)
_FN_DEF_RE = re.compile(r"^void\s+([A-Za-z0-9_]+)\s*\(\s*uint8_t\*\s*rdram\s*,\s*R5900Context\*\s*ctx\s*,\s*PS2Runtime\s*\*runtime\s*\)\s*\{", re.MULTILINE)
_SQRT_RE = re.compile(r"^(\s*)ctx->f\[(\d+)\]\s*=\s*FPU_SQRT_S\(ctx->f\[0\]\);(\s*)$")
_VDIV_Q_STR = "ctx->vu0_q = (ft != 0.0f) ? (fs / ft) : 0.0f;"
_VSQRT_Q_STR = "ctx->vu0_q = sqrtf(std::max(0.0f, ft));"
_VMAX_STR = "{ __m128 res = _mm_max_ps("
_VMIN_STR = "{ __m128 res = _mm_min_ps("


def patch_r5900_sqrt(text: str) -> tuple[str, int]:
    """Fix PS2Recomp R5900 COP1 SQRT.S operand decoding (uses ft, not fs)."""
    if "FPU_SQRT_S" not in text:
        return text, 0

    lines = text.splitlines(keepends=True)
    patched = 0
    for idx, line in enumerate(lines):
        m = _SQRT_RE.match(line.rstrip("\r\n"))
        if not m:
            continue
        indent, fd_str, trailing = m.group(1), m.group(2), m.group(3)
        fd = int(fd_str)
        word = None
        for back in range(idx - 1, max(-1, idx - 5), -1):
            cm = _COMMENT_RE.search(lines[back])
            if cm:
                word = int(cm.group(1), 16)
                break
        if word is None:
            continue
        if ((word >> 21) & 0x7FF) != 0x230 or (word & 0x3F) != 0x04:
            continue
        ft = (word >> 16) & 0x1F
        dec_fd = (word >> 6) & 0x1F
        if dec_fd != fd:
            continue
        eol = "\r\n" if line.endswith("\r\n") else ("\n" if line.endswith("\n") else "")
        lines[idx] = f"{indent}ctx->f[{fd}] = FPU_SQRT_S(ctx->f[{ft}]);{trailing}{eol}"
        patched += 1

    return "".join(lines), patched


def patch_vu0_q_ops(text: str) -> tuple[str, int, int]:
    """Fix PS2Recomp VU0 VDIV/VSQRT divide-by-zero and negative-sqrt semantics."""
    vdiv_count = text.count(_VDIV_Q_STR)
    vsqrt_count = text.count(_VSQRT_Q_STR)
    if vdiv_count > 0:
        text = text.replace(_VDIV_Q_STR, "ctx->vu0_q = ps2_fdiv(fs, ft);")
    if vsqrt_count > 0:
        text = text.replace(_VSQRT_Q_STR, "ctx->vu0_q = ps2_fsqrt(ft);")
    return text, vdiv_count, vsqrt_count


def patch_vu0_minmax(text: str) -> tuple[str, int, int]:
    """Fix PS2Recomp VU0 VMAX/VMINI so PS2 finite-max (0x7FFFFFFF) does not behave as x86 NaN."""
    vmax_count = text.count(_VMAX_STR)
    vmin_count = text.count(_VMIN_STR)
    if vmax_count > 0:
        text = text.replace(_VMAX_STR, "{ __m128 res = ps2_vmax(")
    if vmin_count > 0:
        text = text.replace(_VMIN_STR, "{ __m128 res = ps2_vmin(")
    return text, vmax_count, vmin_count


def patch_extra_subentries(
    text: str, words: set[int], registered: set[int], table_base: int, slot_count: int
) -> tuple[str, list[tuple[int, str]]]:
    """Expose unregistered mid-file function/vtable entry points for indirect dispatch."""
    fn_match = _FN_DEF_RE.search(text)
    sw_match = _SWITCH_HEAD_RE.search(text)
    if not fn_match or not sw_match:
        return text, []

    fn_name = fn_match.group(1)
    lines = text.splitlines(keepends=True)
    # Locate switch bounds so we know which cases already exist.
    existing_cases = {
        int(m.group(1), 16)
        for m in re.finditer(r"case\s+0x([0-9a-fA-F]+)u\s*:", text)
    }
    existing_labels = {
        m.group(1).lower()
        for m in re.finditer(r"^\s*(label_[0-9a-fA-F]+)\s*:", text, re.MULTILINE)
    }

    inserts: list[tuple[int, int, bool]] = []  # (line_idx, addr, need_label)
    prev_jr = 0
    for idx, line in enumerate(lines):
        m = _TOP_INSN_RE.match(line.rstrip("\r\n"))
        if not m:
            continue
        addr = int(m.group(1), 16)
        dis = m.group(2).strip()
        is_cand = (
            "(Delay Slot)" not in dis
            and (dis.startswith("addiu       $sp, $sp, -") or addr in words or prev_jr == 2)
        )
        if dis.startswith("jr          $ra"):
            prev_jr = 1
        elif prev_jr == 1:
            prev_jr = 2
        else:
            prev_jr = 0

        if not is_cand:
            continue
        if addr < table_base or (addr & 3) != 0:
            continue
        slot = (addr - table_base) >> 2
        if slot >= slot_count:
            continue
        if slot in registered and addr in existing_cases:
            continue

        # Never inject a label inside an inner brace block; check preceding line has 4-space stmt.
        if addr not in existing_cases:
            lbl = f"label_{addr:x}"
            need_label = lbl not in existing_labels
            inserts.append((idx, addr, need_label))
        elif slot not in registered:
            inserts.append((idx, addr, False))

    if not inserts:
        return text, []

    added_entries: list[tuple[int, str]] = []
    case_lines: list[str] = []
    eol = "\r\n" if "\r\n" in text else "\n"
    offset = 0
    for idx, addr, need_label in inserts:
        slot = (addr - table_base) >> 2
        lbl = f"label_{addr:x}"
        if addr not in existing_cases:
            case_lines.append(f"        case 0x{addr:x}u: goto {lbl};{eol}")
            existing_cases.add(addr)
        if need_label and lbl not in existing_labels:
            lines.insert(idx + offset, f"{lbl}:{eol}")
            existing_labels.add(lbl)
            offset += 1
        if slot not in registered:
            added_entries.append((slot, fn_name))
            registered.add(slot)

    new_text = "".join(lines)
    if case_lines:
        new_text = _SWITCH_HEAD_RE.sub(
            lambda m: m.group(1) + "".join(case_lines),
            new_text,
            count=1,
        )
    return new_text, added_entries


def write_if_changed(path: Path, text: str) -> None:
    if path.exists():
        try:
            if path.read_text(encoding="utf-8") == text:
                return
        except OSError:
            pass
    path.write_text(text, encoding="utf-8")


def main() -> int:
    parser = argparse.ArgumentParser(description="Generate unity C++ shards from recompiled PS2 sources.")
    parser.add_argument("--src", required=True, help="Directory containing recompiled .cpp files")
    parser.add_argument("--out", required=True, help="Output directory for generated unity shards")
    parser.add_argument("--shards", type=int, default=32, help="Number of unity shards to generate")
    args = parser.parse_args()

    src_dir = Path(args.src).resolve()
    out_dir = Path(args.out).resolve()
    out_dir.mkdir(parents=True, exist_ok=True)

    if not src_dir.is_dir():
        raise SystemExit(f"Recomp source directory not found: {src_dir}")

    cpp_files = sorted(
        p for p in src_dir.glob("*.cpp")
        if p.name.lower() != "register_functions.cpp"
    )
    if not cpp_files:
        raise SystemExit(f"No recompiled .cpp files found in: {src_dir}")

    reg_cpp = src_dir / "register_functions.cpp"
    words: set[int] = set()
    registered: set[int] = set()
    table_base = 0x100000
    slot_count = 351136
    if reg_cpp.exists():
        reg_text = reg_cpp.read_text(encoding="utf-8", errors="ignore")
        mb = re.search(r"g_ps2RecompiledFunctionTableBase\s*=\s*0x([0-9a-fA-F]+)u", reg_text)
        ms = re.search(r"g_ps2RecompiledFunctionTableSlotCount\s*=\s*(\d+)u", reg_text)
        if mb:
            table_base = int(mb.group(1), 16)
        if ms:
            slot_count = int(ms.group(1), 10)
        registered = {int(m.group(1), 10) for m in re.finditer(r"g_ps2RecompiledFunctionTable\[(\d+)\]", reg_text)}
        for cpp in cpp_files:
            t = cpp.read_text(encoding="utf-8", errors="ignore")
            for m in _WORD_RE.finditer(t):
                words.add(int("00" + m.group(1), 16))

    patched_dir = out_dir / "patched"
    patched_dir.mkdir(parents=True, exist_ok=True)
    total_patches = 0
    total_vdiv = 0
    total_vsqrt = 0
    total_vmax = 0
    total_vmin = 0
    extra_entries: list[tuple[int, str]] = []
    patched_files = 0
    include_paths: dict[Path, Path] = {}
    for cpp in cpp_files:
        raw_text = cpp.read_text(encoding="utf-8")
        new_text, count = patch_r5900_sqrt(raw_text)
        new_text, vdiv_cnt, vsqrt_cnt = patch_vu0_q_ops(new_text)
        new_text, vmax_cnt, vmin_cnt = patch_vu0_minmax(new_text)
        new_text, added = patch_extra_subentries(new_text, words, registered, table_base, slot_count)
        if count > 0 or vdiv_cnt > 0 or vsqrt_cnt > 0 or vmax_cnt > 0 or vmin_cnt > 0 or added:
            out_cpp = patched_dir / cpp.name
            write_if_changed(out_cpp, new_text)
            include_paths[cpp] = out_cpp
            total_patches += count
            total_vdiv += vdiv_cnt
            total_vsqrt += vsqrt_cnt
            total_vmax += vmax_cnt
            total_vmin += vmin_cnt
            extra_entries.extend(added)
            patched_files += 1
        else:
            include_paths[cpp] = cpp

    shard_count = max(1, min(args.shards, len(cpp_files)))
    buckets: list[list[Path]] = [[] for _ in range(shard_count)]
    for idx, path in enumerate(cpp_files):
        buckets[idx % shard_count].append(path)

    for shard_idx in range(args.shards):
        shard_path = out_dir / f"recomp_unity_{shard_idx:02d}.cpp"
        lines = [
            f"// Auto-generated unity shard {shard_idx:02d}/{args.shards:02d}\n",
            "#include <algorithm>\n",
        ]
        if shard_idx < shard_count:
            for cpp in buckets[shard_idx]:
                lines.append(f'#include "{include_paths[cpp].as_posix()}"\n')
        if shard_idx == 0:
            lines.append("\n#include <ps2_recompiled_functions.h>\n")
            lines.append("extern PS2Runtime::RecompiledFunction g_ps2RecompiledFunctionTable[];\n")
            lines.append('extern "C" void mich_register_extra_recomp_entries(void) {\n')
            for slot, fn_name in extra_entries:
                lines.append(f"    g_ps2RecompiledFunctionTable[{slot}] = {fn_name};\n")
            lines.append("}\n")
        write_if_changed(shard_path, "".join(lines))

    print(
        f"gen_recomp_unity: patched {total_patches} R5900 SQRT.S, {total_vdiv} VU0 VDIV, "
        f"{total_vsqrt} VU0 VSQRT, {total_vmax} VU0 VMAX, {total_vmin} VU0 VMINI, "
        f"{len(extra_entries)} extra subentries across {patched_files} files"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
