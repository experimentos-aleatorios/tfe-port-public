#!/usr/bin/env python3
"""gen_syms.py -- Auto-generate m32 link bridge, relocation table & closure report for tfe-port.

Emits:
  1. m32/build/sym_aliases_m32.ld      -- GNU ld PROVIDE() aliases for functions & section globals.
  2. m32/build/libc_trampolines_m32.S  -- CRT/C++/IAT-thunk trampolines + thiscall<->Itanium adapters.
  3. m32/build/stubs_m32.S             -- diagnostic `noreturn` abort stubs for unimplemented symbols.
  4. m32/build/reloc_m32.c             -- startup relocations (.data/.rdata ptr tables, IAT, 3 vtables)
                                          and .CRT$XCU static C++ constructor runner.
  5. m32/build/CLOSURE_REPORT.md       -- machine-verified symbol closure census.
"""
from __future__ import annotations

import argparse
import ast
import json
import re
import struct
import subprocess
from collections import Counter, defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
CRT_START = 0x0049C8F0
CRT_END = 0x004A9F20

# Direct cdecl `jmp <target>` mapping for MSVC SP3 CRT_VA_TO_SYM names
CRT_SYM_TO_LINUX = {
    "_sprintf": "sprintf",
    "_exit": "exit",
    "_strncmp": "strncmp",
    "_strncpy": "strncpy",
    "_rand": "rand",
    "_atexit": "atexit",
    "_vsprintf": "vsprintf",
    "_strchr": "strchr",
    "??2@YAPAXI@Z": "malloc",
    "_malloc": "malloc",
    "_free": "free",
    "__msize": "tfe_crt_msize",
    "??3@YAXPAX@Z": "free",
    "??_L@YGXPAXIHP6EX0@Z1@Z": "tfe_crt_eh_vec_ctor",
    "_fclose": "fclose",
    "_fprintf": "fprintf",
    "_fseek": "fseek",
    "_fopen": "tfe_crt_fopen",
    "_atol": "atol",
    "_fflush": "fflush",
    "_atoi": "atoi",
    "_memmove": "memmove",
    "__isctype": "tfe_crt_isctype",
    "_fread": "fread",
    "_toupper": "toupper",
    "__strcmpi": "strcasecmp",
    "__sopen": "tfe_crt_sopen",
    "__close": "close",
    "__chdir": "tfe_crt_chdir",
    "_qsort": "qsort",
    "_fwrite": "fwrite",
    "_sscanf": "sscanf",
    "_getenv": "getenv",
    "_tmpfile": "tmpfile",
    "__lseek": "lseek",
    "__read": "read",
    "__write": "write",
    "__strdup": "strdup",
    "_strupr": "tfe_crt_strupr",
}

# Verified `ff 25 <iat>` IAT_JMP_THUNKs in PC.EXE
IAT_THUNKS = {
    0x00479C40: "DirectDrawCreate",
    0x00479C46: "DirectDrawEnumerateA",
    0x0047C010: "DirectSoundCreate",
    0x0047D038: "DirectInputCreateA",
}

CXX_ALLOC_MAP = {
    "_Znwj": "malloc",
    "_Znaj": "malloc",
    "_ZdlPv": "free",
    "_ZdaPv": "free",
    "_ZdlPvj": "free",
    "_ZdaPvj": "free",
}

# Explicit arg counts (excluding `this`) for MSVC __thiscall <-> Itanium C++ member adapters.
# All 9 cxx->c callees use MSVC `__fastcall(self, unused_edx, a0..a_{k-1})` (i.e. pure __thiscall).
CXX_TO_C_ARITY = {
    0x004624B0: 0,
    0x00477D70: 0,
    0x004578C0: 1,
    0x0045F540: 1,
    0x0045F610: 4,
    0x00462420: 1,
    0x00479280: 1,
    0x004546F0: 7,
}

# C __thiscall -> Itanium C++ member arity (excluding `this`), used for direct calls and the 3 vtables.
C_TO_CXX_ARITY = {
    0x004790E0: 2,
    0x00461080: 0,
    0x004607F0: 5,
    0x00461300: 0,
    0x00477660: 0,
    0x00476ED0: 5,
    0x00478A00: 0,
    0x004785C0: 5,
    0x00478CE0: 0,
}

# Verified 13 static C++ constructors in .CRT$XCU (0x004ad004..0x004ad034)
STATIC_CTORS = [
    0x00454640, 0x004546B0, 0x00458520, 0x00458540, 0x0045EF60,
    0x004601B0, 0x004645D0, 0x00468E30, 0x00469210, 0x00469240,
    0x00469630, 0x00476D80, 0x00477DE0,
]

# Verified 3 C++ vtables in .rdata (9 slots each)
VTABLE_RANGES = [
    (0x004AA310, 9),
    (0x004AA338, 9),
    (0x004AA360, 9),
]

# Verified .data/.rdata embedded pointer table ranges: (section, start_va, end_va_inclusive, stride)
# Only dwords whose original PC.EXE value lies in [0x004aa000, 0x00a8d000) are patched.
PTR_TABLES = [
    (".rdata", 0x004AAA30, 0x004AAC0C, 4),   # libjpeg std_message_table (120 ptrs)
    (".data",  0x004AD100, 0x004AD2B0, 0x48),# 7 global-table BSS pointers
    (".data",  0x004AE380, 0x004AE490, 16),  # 18 scene/cutscene strings
    (".data",  0x004AE4A0, 0x004AE540, 8),   # 21 movie names (INTRO1..TUTORIAL)
    (".data",  0x004AE648, 0x004AE6EC, 4),   # 42 character names (Korb..)
    (".data",  0x004AE6F0, 0x004AE770, 8),   # 17 level names (NUCLEOLAB..MENU)
    (".data",  0x004B33B4, 0x004B33B4, 4),   # ".\" path ptr
    (".data",  0x004B33D0, 0x004B33D0, 4),   # ".\" path ptr
    (".data",  0x004B33D8, 0x004B3544, 4),   # 23 FT_* glyph/key/input string ptrs (full table)
    (".data",  0x004B5708, 0x004B5708, 4),   # "ABCABC..." table ptr
    (".data",  0x004B5728, 0x004B5A00, 16),  # mode table g_004b5728[].ptr
    (".data",  0x004B5C58, 0x004B5C58, 4),   # GameState *g_004b5c58 -> 0xa2d4c0
    (".data",  0x004B624C, 0x004B63DC, 8),   # 51 engine error strings (incl. 0='User Error', 1='Can not attrib pal')
    (".data",  0x004B6AE0, 0x004B6AE0, 4),   # BSS ptr -> 0xa892d8
    (".data",  0x004B846C, 0x004B86B8, 8),   # 74 debug/key strings
    (".data",  0x004B86A8, 0x004B86B8, 8),   # 3 extra joystick axis/dir key strings
    (".data",  0x004B8D8C, 0x004B9054, 8),   # 90 DirectDraw error strings
    (".data",  0x004C01BC, 0x004C01BC, 4),   # BSS ptr -> 0x7bce58
    (".data",  0x004C1DB8, 0x004C1DF8, 4),   # 17 TexUS format string ptrs (incl. 'rgb332')
    (".data",  0x004C25FC, 0x004C25FC, 4),   # empty string ptr
    (".data",  0x004C31E0, 0x004C31E4, 4),   # __pctype -> 0x4c31ea
    (".data",  0x004C3410, 0x004C34D0, 4),   # CRT day/month string ptrs
    (".data",  0x004C38B0, 0x004C38B4, 4),   # "(null)" ptrs
    (".data",  0x004C39FC, 0x004C39FC, 4),   # CRT BSS ptr
    (".data",  0x004C3A64, 0x004C3AFC, 8),   # CRT runtime error msg ptrs
    (".data",  0x004C5B10, 0x004C5B10, 4),   # CRT ptr
    (".data",  0x004C5DC8, 0x004C5EC4, 4),   # CRT tz ptrs (incl. 'PST')
]

PLAIN_T_RX = re.compile(r"^t_0*([0-9a-fA-F]{6,8})$")
PLAIN_FN_RX = re.compile(r"^fn_0*([0-9a-fA-F]{6,8})$")
PLAIN_G_RX = re.compile(r"^g_([0-9a-fA-F]{6,8})$")


def itanium_idents(sym: str) -> list[str]:
    if not sym.startswith("_Z"):
        return []
    out = []
    i = 2
    if i < len(sym) and sym[i] == "N":
        i += 1
    while i < len(sym):
        if sym[i] in ("K", "V", "r"):
            i += 1
            continue
        if sym[i].isdigit():
            j = i
            while j < len(sym) and sym[j].isdigit():
                j += 1
            n = int(sym[i:j])
            if 0 < n <= len(sym) - j:
                out.append(sym[j : j + n])
                i = j + n
                continue
        break
    return out


def extract_defined_va(sym: str) -> tuple[int, int] | None:
    m = PLAIN_T_RX.match(sym)
    if m:
        return (int(m.group(1), 16), 0)
    m = PLAIN_FN_RX.match(sym)
    if m:
        return (int(m.group(1), 16), 1)
    if sym.startswith("_Z"):
        idents = itanium_idents(sym)
        if idents:
            mt = PLAIN_T_RX.match(idents[-1])
            if mt:
                prio = 2 if ("C2E" not in sym and "D2E" not in sym) else 3
                return (int(mt.group(1), 16), prio)
    return None


def extract_undef_fn_va(sym: str) -> tuple[int, bool] | None:
    m = PLAIN_FN_RX.match(sym)
    if m:
        return (int(m.group(1), 16), False)
    m = PLAIN_T_RX.match(sym)
    if m:
        return (int(m.group(1), 16), False)
    if sym.startswith("_Z"):
        idents = itanium_idents(sym)
        is_member = sym.startswith("_ZN")
        if idents:
            last = idents[-1]
            mf = PLAIN_FN_RX.match(last) or PLAIN_T_RX.match(last)
            if mf:
                return (int(mf.group(1), 16), is_member)
            mc = re.match(r"^C_([0-9a-fA-F]{6,8})(?:_([0-9a-fA-F]{6,8}))?$", last)
            if mc:
                if "C1E" in sym or "C2E" in sym:
                    return (int(mc.group(1), 16), True)
                if ("D1E" in sym or "D2E" in sym) and mc.group(2):
                    return (int(mc.group(2), 16), True)
    return None


def load_crt_map(upstream: Path) -> dict[int, str]:
    tsv = Path(__file__).resolve().parents[1] / "data" / "crt_symbols.tsv"
    if tsv.is_file():
        out: dict[int, str] = {}
        for line in tsv.read_text().splitlines():
            line = line.strip()
            if not line or line.startswith("#"):
                continue
            va_s, sym = line.split("\t", 1)
            out[int(va_s, 16)] = sym.strip()
        return out
    txt = (upstream / "tools" / "tfe" / "build_rebuild.py").read_text()
    m = re.search(r"CRT_VA_TO_SYM\s*=\s*(\{.*?\})", txt, re.S)
    if not m:
        raise RuntimeError("Could not find CRT_VA_TO_SYM")
    return ast.literal_eval(m.group(1))


def load_func_status(upstream: Path) -> dict[int, tuple[str, int, str, int]]:
    out: dict[int, tuple[str, int, str, int]] = {}
    man_p = upstream / "work" / "tu_scaffolds" / "manifest.json"
    if man_p.is_file():
        man = json.loads(man_p.read_text())
        for ch in man["chunks"]:
            for f in ch["funcs"]:
                out[int(f["va"])] = (f["status"], int(f["size"]), ch["region"], int(ch["idx"]))
    return out


def collect_nm(obj_files: list[Path]) -> tuple[set[str], set[str], dict[str, list[str]]]:
    defined: set[str] = set()
    undef: set[str] = set()
    strong_defs: dict[str, list[str]] = defaultdict(list)
    chunk = 250
    for i in range(0, len(obj_files), chunk):
        part = [str(p) for p in obj_files[i : i + chunk]]
        p_def = subprocess.run(["nm", "-g", "--defined-only", "-A", *part], capture_output=True, text=True, check=True)
        for line in p_def.stdout.splitlines():
            rest = line.split(":", 1)
            if len(rest) != 2:
                continue
            fn = rest[0]
            cols = rest[1].split()
            if len(cols) >= 3 and cols[1] in ("T", "D", "B", "R", "W", "V", "C", "S"):
                sym = cols[2]
                defined.add(sym)
                if cols[1] in ("T", "D", "B", "R"):
                    strong_defs[sym].append(fn)
        p_und = subprocess.run(["nm", "-u", *part], capture_output=True, text=True, check=True)
        for line in p_und.stdout.splitlines():
            cols = line.split()
            if len(cols) >= 2 and cols[0] in ("U", "w"):
                undef.add(cols[1])
    dups = {k: v for k, v in strong_defs.items() if len(v) > 1}
    return defined, undef, dups


def asm_escape(s: str) -> str:
    return s.replace("\\", "\\\\").replace('"', '\\"')


def looks_like_text(b: bytes) -> bool:
    if b[1] == 0 and b[3] == 0 and 0x20 <= b[0] <= 0x7E:
        return True
    if all((0x20 <= x <= 0x7E or x == 0) for x in b):
        return True
    return False


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--upstream", required=True)
    ap.add_argument("--game-dir", default="")
    ap.add_argument("--gen-dir", required=True)
    ap.add_argument("--out-ld", required=True)
    ap.add_argument("--out-tramp", required=True)
    ap.add_argument("--out-stubs", required=True)
    ap.add_argument("--out-reloc", required=True)
    ap.add_argument("--out-report", required=True)
    ap.add_argument("--objlist", required=True)
    args = ap.parse_args()

    upstream = Path(args.upstream).resolve()
    gen_dir = Path(args.gen_dir).resolve()
    obj_files = [Path(l.strip()) for l in Path(args.objlist).read_text().splitlines() if l.strip()]

    sec_info = json.loads((gen_dir / "tfe_sections.json").read_text())
    data_secs = [s for s in sec_info["sections"] if s["sym"] is not None]
    sec_by_name = {s["name"]: s for s in data_secs}
    iat_rows = json.loads((gen_dir / "tfe_iat.json").read_text())
    iat_by_name = {r["func"]: (r["dll"], r["iat_va"]) for r in iat_rows}
    crt_map = load_crt_map(upstream)
    func_status = load_func_status(upstream)

    defined, undef, dups = collect_nm(obj_files)

    def_by_va: dict[int, tuple[int, str]] = {}
    for sym in sorted(defined):
        dv = extract_defined_va(sym)
        if dv is None:
            continue
        va, prio = dv
        prev = def_by_va.get(va)
        if prev is None or prio < prev[0]:
            def_by_va[va] = (prio, sym)

    ld_lines = ["/* Auto-generated by m32/tools/gen_syms.py (do not edit) */"]
    tramp_lines = [
        "/* Auto-generated CRT, C++, IAT-thunk & thiscall<->Itanium trampolines (non-PIC ILP32) */",
        ".text",
    ]
    stub_lines = [
        "/* Auto-generated diagnostic abort stubs for unimplemented symbols */",
        ".section .rodata",
    ]
    stub_text = [".text"]

    counts = Counter()
    stubs_by_cat: dict[str, list[tuple[int, str, str]]] = defaultdict(list)
    unhandled: list[str] = []
    emitted_stubs: set[str] = set()
    emitted_tramps: set[str] = set()
    stub_idx = 0

    def add_stub(sym: str, va: int, cat: str, detail: str = "") -> None:
        nonlocal stub_idx
        if sym in emitted_stubs or sym in defined or sym in emitted_tramps:
            return
        emitted_stubs.add(sym)
        idx = stub_idx
        stub_idx += 1
        stub_lines.append(f'.Lsk_{idx}: .asciz "{asm_escape(cat)}"')
        stub_lines.append(f'.Lsn_{idx}: .asciz "{asm_escape(sym)}"')
        stub_text.extend([
            f".globl {sym}",
            f".type {sym}, @function",
            f"{sym}:",
            f"    pushl $.Lsn_{idx}",
            f"    pushl $.Lsk_{idx}",
            f"    pushl $0x{va:08x}",
            "    call tfe_stub_hit",
            "    ud2",
            f".size {sym}, . - {sym}",
        ])
        counts[f"stub:{cat}"] += 1
        stubs_by_cat[cat].append((va, sym, detail))

    def add_tramp(sym: str, target: str, cat: str) -> None:
        if sym in emitted_tramps or sym in defined:
            return
        emitted_tramps.add(sym)
        tramp_lines.extend([
            f".globl {sym}",
            f".type {sym}, @function",
            f"{sym}:",
            f"    jmp {target}",
            f".size {sym}, . - {sym}",
        ])
        counts[cat] += 1

    def add_itanium_to_thiscall(sym: str, target: str, k: int) -> None:
        """Itanium caller ([ret, this, a0..a_{k-1}], caller-clean) -> MSVC __thiscall (ecx=this, stack args, ret 4*k)."""
        if sym in emitted_tramps or sym in defined:
            return
        emitted_tramps.add(sym)
        tramp_lines.extend([f".globl {sym}", f".type {sym}, @function", f"{sym}:", "    movl 4(%esp), %ecx"])
        if k == 0:
            tramp_lines.append(f"    jmp {target}")
        else:
            for _ in range(k):
                tramp_lines.append(f"    pushl {4 + 4 * k}(%esp)")
            tramp_lines.append(f"    call {target}")
            tramp_lines.append("    ret")
        tramp_lines.append(f".size {sym}, . - {sym}")
        counts["tramp:itanium_to_thiscall"] += 1

    def add_thiscall_to_itanium(sym: str, target: str, k: int) -> None:
        """MSVC __thiscall caller (ecx=this, [ret, a0..a_{k-1}], expects ret 4*k) -> Itanium ([ret2, this, a0..a_{k-1}], ret 0)."""
        if sym in emitted_tramps or sym in defined:
            return
        emitted_tramps.add(sym)
        tramp_lines.extend([f".globl {sym}", f".type {sym}, @function", f"{sym}:"])
        for _ in range(k):
            tramp_lines.append(f"    pushl {4 * k}(%esp)")
        tramp_lines.append("    pushl %ecx")
        tramp_lines.append(f"    call {target}")
        tramp_lines.append(f"    addl ${4 * (k + 1)}, %esp")
        tramp_lines.append("    ret" if k == 0 else f"    ret ${4 * k}")
        tramp_lines.append(f".size {sym}, . - {sym}")
        counts["tramp:thiscall_to_itanium"] += 1

    def add_raw_asm(sym: str, body: list[str], cat: str) -> None:
        if sym in emitted_tramps or sym in defined:
            return
        emitted_tramps.add(sym)
        tramp_lines.extend([f".globl {sym}", f".type {sym}, @function", f"{sym}:", *body, f".size {sym}, . - {sym}"])
        counts[cat] += 1

    def add_x87_tramp(sym: str, kind: str) -> None:
        if kind == "pow":
            add_raw_asm(sym, ["    subl $16, %esp", "    fstpl 8(%esp)", "    fstpl 0(%esp)",
                              "    call tfe_crt_pow_d", "    addl $16, %esp", "    ret"], "tramp:crt_x87")
        elif kind == "acos":
            add_raw_asm(sym, ["    subl $8, %esp", "    fstpl 0(%esp)",
                              "    call tfe_crt_acos_d", "    addl $8, %esp", "    ret"], "tramp:crt_x87")
        elif kind == "ftol":
            add_raw_asm(sym, ["    subl $12, %esp", "    fnstcw 8(%esp)", "    movzwl 8(%esp), %eax",
                              "    orb $0x0c, %ah", "    movw %ax, 10(%esp)", "    fldcw 10(%esp)",
                              "    fistpll 0(%esp)", "    fldcw 8(%esp)", "    movl 0(%esp), %eax",
                              "    movl 4(%esp), %edx", "    addl $12, %esp", "    ret"], "tramp:crt_x87")

    # Also ensure the 4 DirectX IAT thunks and 3 vtable targets exist
    extra_undef: set[str] = set()
    for va in STATIC_CTORS:
        if va not in def_by_va:
            raise RuntimeError(f"Missing static ctor 0x{va:08x}")

    all_undef = set(undef - defined)
    for u in sorted(all_undef):
        if u in CXX_ALLOC_MAP:
            add_tramp(u, CXX_ALLOC_MAP[u], "tramp:cxx_alloc")
            continue

        mg = PLAIN_G_RX.match(u)
        if mg:
            va = int(mg.group(1), 16)
            placed = False
            for s in data_secs:
                if s["va"] <= va < s["va"] + s["alloc_size"]:
                    ld_lines.append(f"PROVIDE({u} = {s['sym']} + 0x{va - s['va']:x});")
                    counts[f"alias:data:{s['name']}"] += 1
                    placed = True
                    break
            if not placed:
                if va in def_by_va:
                    ld_lines.append(f"PROVIDE({u} = {def_by_va[va][1]});")
                    counts["alias:g_to_text"] += 1
                else:
                    add_stub(u, va, "G_OUT_OF_RANGE")
            continue

        fv_info = extract_undef_fn_va(u)
        if fv_info is not None:
            fva, is_cxx_member = fv_info
            # Trivial inline-asm / debug stub replacements
            if fva == 0x00471750:
                add_raw_asm(u, ["    ret"], "tramp:inline_asm_compat")
                continue
            if fva == 0x00471760:
                add_raw_asm(u, ["    movl %esp, %eax", "    addl $4, %eax", "    ret"], "tramp:inline_asm_compat")
                continue
            if fva in IAT_THUNKS:
                tgt = IAT_THUNKS[fva]
                add_tramp(u, tgt, "tramp:iat_thunk")
                extra_undef.add(tgt)
                continue
            if fva in def_by_va:
                target = def_by_va[fva][1]
                if is_cxx_member and not target.startswith("_ZN"):
                    k = CXX_TO_C_ARITY.get(fva)
                    if k is None:
                        raise RuntimeError(f"Missing CXX_TO_C_ARITY for 0x{fva:08x} ({u} -> {target})")
                    add_itanium_to_thiscall(u, target, k)
                elif (not is_cxx_member) and target.startswith("_ZN"):
                    k = C_TO_CXX_ARITY.get(fva)
                    if k is None:
                        raise RuntimeError(f"Missing C_TO_CXX_ARITY for 0x{fva:08x} ({u} -> {target})")
                    add_thiscall_to_itanium(u, target, k)
                else:
                    ld_lines.append(f"PROVIDE({u} = {target});")
                    counts["alias:game_fn"] += 1
                continue
            if fva in crt_map:
                csym = crt_map[fva]
                if csym == "__CIpow":
                    add_x87_tramp(u, "pow")
                elif csym == "__CIacos":
                    add_x87_tramp(u, "acos")
                elif csym == "__ftol":
                    add_x87_tramp(u, "ftol")
                elif csym in CRT_SYM_TO_LINUX:
                    add_tramp(u, CRT_SYM_TO_LINUX[csym], "tramp:crt")
                else:
                    add_stub(u, fva, "CRT_SPECIAL", csym)
                continue
            if CRT_START <= fva < CRT_END:
                add_stub(u, fva, "CRT_UNMAPPED")
                continue
            in_data = False
            for s in data_secs:
                if s["va"] <= fva < s["va"] + s["alloc_size"]:
                    ld_lines.append(f"PROVIDE({u} = {s['sym']} + 0x{fva - s['va']:x});")
                    counts[f"alias:fn_to_{s['name']}"] += 1
                    in_data = True
                    break
            if in_data:
                continue
            st = func_status.get(fva)
            if st is not None:
                status, sz, region, tu_idx = st
                add_stub(u, fva, f"{region}:{status}", f"TU{tu_idx:03d} {sz}B")
            else:
                add_stub(u, fva, "UNMAPPED_TEXT_VA")
            continue

        if u in iat_by_name:
            dll, iva = iat_by_name[u]
            add_stub(u, iva, f"WIN32_IAT:{dll}")
            continue

        if u in ("_strcmpi", "strcmpi", "_stricmp", "stricmp"):
            add_tramp(u, "strcasecmp", "tramp:crt")
            continue
        if u in ("_strupr", "strupr"):
            add_tramp(u, "tfe_crt_strupr", "tramp:crt")
            continue
        if u == "_strdup":
            add_tramp(u, "strdup", "tramp:crt")
            continue
        if u == "_sopen":
            add_tramp(u, "tfe_crt_sopen", "tramp:crt")
            continue
        if u == "_chdir":
            add_tramp(u, "tfe_crt_chdir", "tramp:crt")
            continue
        if u in ("_close", "_read", "_write", "_lseek"):
            add_tramp(u, u[1:], "tramp:crt")
            continue

        unhandled.append(u)

    # Stub any extra IAT thunk targets not implemented in hal/win32_shim yet
    for u in sorted(extra_undef - defined - emitted_tramps):
        if u in iat_by_name:
            dll, iva = iat_by_name[u]
            add_stub(u, iva, f"WIN32_IAT:{dll}")

    # Build reloc_m32.c using exact PC.EXE bytes (read-only)
    from peimg_lite import PEImage
    game_dir = Path(args.game_dir).resolve() if args.game_dir else (upstream / "game")
    pc_path = game_dir / "PC.EXE"
    if not pc_path.is_file():
        pc_path = game_dir / "pc.exe"
    pe = PEImage(pc_path)
    raw_sec = {
        ".rdata": pe.section_bytes(pe.section_by_name(".rdata")),
        ".data": pe.section_bytes(pe.section_by_name(".data")),
    }

    reloc_externs: set[str] = set()
    reloc_stmts: list[str] = []

    def va_to_c_expr(va: int) -> str | None:
        for s in data_secs:
            if s["va"] <= va < s["va"] + s["alloc_size"]:
                return f"(uint32_t)(uintptr_t)({s['sym']} + 0x{va - s['va']:x}u)"
        return None

    # (a) .data / .rdata verified pointer tables
    ptr_reloc_count = 0
    seen_slots: set[int] = set()
    for sname, lo, hi, stride in PTR_TABLES:
        s = sec_by_name[sname]
        blob = raw_sec[sname]
        for va in range(lo, hi + 1, stride):
            if va in seen_slots:
                continue
            off = va - s["va"]
            if off < 0 or off + 4 > len(blob):
                continue
            val = struct.unpack_from("<I", blob, off)[0]
            if not (0x004AA000 <= val < 0x00A8D000):
                continue
            expr = va_to_c_expr(val)
            if expr is not None:
                reloc_stmts.append(f"    *(uint32_t *)({s['sym']} + 0x{off:x}u) = {expr}; /* 0x{va:08x} -> 0x{val:08x} */")
                seen_slots.add(va)
                ptr_reloc_count += 1

    # (a2) MenuItem[i].str (+0x00 of 28-byte entries) referenced by MenuPages at
    # 0x4ae380..0x4ae490 (18 main menus) and 0x4b5728..0x4b59b8 (42 in-game/pause menus)
    data_blob = raw_sec[".data"]
    data_base = sec_by_name[".data"]["va"]
    for tbl_lo, tbl_hi in ((0x004AE380, 0x004AE490), (0x004B5728, 0x004B59B8)):
        for pg_va in range(tbl_lo, tbl_hi + 1, 16):
            pg_off = pg_va - data_base
            ent_va = struct.unpack_from("<I", data_blob, pg_off)[0]
            cnt = data_blob[pg_off + 4]
            if not (0x004AD000 <= ent_va < 0x004C6400):
                continue
            for idx in range(cnt):
                slot_va = ent_va + idx * 28
                if slot_va in seen_slots:
                    continue
                off = slot_va - data_base
                val = struct.unpack_from("<I", data_blob, off)[0]
                if 0x004AA000 <= val < 0x00A8D000:
                    expr = va_to_c_expr(val)
                    if expr is not None:
                        reloc_stmts.append(f"    *(uint32_t *)(tfe_data_seg + 0x{off:x}u) = {expr}; /* menu 0x{slot_va:08x} -> 0x{val:08x} */")
                        seen_slots.add(slot_va)
                        ptr_reloc_count += 1

    # (b) 3 C++ vtables in .rdata (27 slots total) — unified MSVC __thiscall entries
    vt_reloc_count = 0
    for vt_va, nslots in VTABLE_RANGES:
        blob = raw_sec[".rdata"]
        base = sec_by_name[".rdata"]["va"]
        for i in range(nslots):
            slot_va = vt_va + i * 4
            off = slot_va - base
            fn_va = struct.unpack_from("<I", blob, off)[0]
            if fn_va not in def_by_va:
                raise RuntimeError(f"Missing vtable target 0x{fn_va:08x} at 0x{slot_va:08x}")
            tgt = def_by_va[fn_va][1]
            if tgt.startswith("_ZN"):
                k = C_TO_CXX_ARITY[fn_va]
                wsym = f"tfe_vt_tc_{fn_va:06x}"
                add_thiscall_to_itanium(wsym, tgt, k)
                csym = wsym
            else:
                csym = tgt
            reloc_externs.add(f"extern void {csym}(void);")
            reloc_stmts.append(f"    *(uint32_t *)(tfe_rdata_seg + 0x{off:x}u) = (uint32_t)(uintptr_t)&{csym}; /* vtbl 0x{slot_va:08x} */")
            vt_reloc_count += 1

    # (c) 3 individual .data function pointers (0x4c319c, 0x4c31a0 -> t_458300; 0x4c06d8 -> fn_4840d0)
    for slot_va, fn_va in ((0x004C319C, 0x00458300), (0x004C31A0, 0x00458300), (0x004C06D8, 0x004840D0)):
        off = slot_va - sec_by_name[".data"]["va"]
        if fn_va in def_by_va:
            csym = def_by_va[fn_va][1]
        else:
            csym = f"tfe_fn_{fn_va:06x}"
            add_stub(csym, fn_va, "DATA_FNPTR_STUB")
        reloc_externs.add(f"extern void {csym}(void);")
        reloc_stmts.append(f"    *(uint32_t *)(tfe_data_seg + 0x{off:x}u) = (uint32_t)(uintptr_t)&{csym}; /* fnptr 0x{slot_va:08x} */")

    # (d) IAT slots in .rdata (0x004aa000..0x004aa274) for any implemented or stubbed Win32/DX import
    iat_reloc_count = 0
    available_imports = (defined | emitted_stubs | emitted_tramps)
    rd_base = sec_by_name[".rdata"]["va"]
    for r in iat_rows:
        fn = r["func"]
        iva = r["iat_va"]
        if fn in available_imports:
            reloc_externs.add(f"extern void {fn}(void);")
            reloc_stmts.append(f"    *(uint32_t *)(tfe_rdata_seg + 0x{iva - rd_base:x}u) = (uint32_t)(uintptr_t)&{fn}; /* IAT {r['dll']}!{fn} */")
            iat_reloc_count += 1
        elif f"g_{iva:08x}" in all_undef or f"g_{iva:06x}" in all_undef:
            # Referenced directly via g_004aaXXX function pointer even though not called by name!
            add_stub(fn, iva, f"WIN32_IAT:{r['dll']}")
            reloc_externs.add(f"extern void {fn}(void);")
            reloc_stmts.append(f"    *(uint32_t *)(tfe_rdata_seg + 0x{iva - rd_base:x}u) = (uint32_t)(uintptr_t)&{fn}; /* IAT {r['dll']}!{fn} */")
            iat_reloc_count += 1

    # (e) .CRT$XCU static C++ constructors
    ctor_externs = [f"extern void __attribute__((fastcall)) t_{va:06x}(void);" for va in STATIC_CTORS]
    ctor_calls = [f"    t_{va:06x}();" for va in STATIC_CTORS]

    reloc_c = [
        "/* Auto-generated by m32/tools/gen_syms.py (do not edit) */",
        "#include <stdint.h>",
        "",
        "extern uint8_t tfe_rdata_seg[];",
        "extern uint8_t tfe_data_seg[];",
        "extern uint8_t tfe_sec3_seg[];",
        "extern uint8_t tfe_rsrc_seg[];",
        "",
        *sorted(reloc_externs),
        *ctor_externs,
        "",
        "void tfe_reloc_init(void)",
        "{",
        *reloc_stmts,
        "}",
        "",
        "void tfe_run_static_ctors(void)",
        "{",
        *ctor_calls,
        "}",
        "",
    ]
    tramp_lines.append('.section .note.GNU-stack,"",@progbits')
    stub_text.append('.section .note.GNU-stack,"",@progbits')
    # Write out_ld first so secondary targets (out_tramp, out_stubs, out_reloc) are never older than out_ld.
    Path(args.out_ld).write_text("\n".join(ld_lines) + "\n")
    Path(args.out_tramp).write_text("\n".join(tramp_lines) + "\n")
    Path(args.out_stubs).write_text("\n".join(stub_lines + [""] + stub_text) + "\n")
    Path(args.out_reloc).write_text("\n".join(reloc_c))

    tot_stubs = sum(len(v) for v in stubs_by_cat.values())
    rlines = [
        "# `tfe-port` `m32-ilp32` Link Closure Report (generated)",
        "",
        f"- Object files scanned: **{len(obj_files)}**",
        f"- Defined global symbols: **{len(defined)}** (strong duplicates: **{len(dups)}**)",
        f"- Undefined symbols scanned: **{len(all_undef)}**",
        f"- Startup relocations: **{ptr_reloc_count}** data/rdata ptrs, **{vt_reloc_count}** vtable slots, **{iat_reloc_count}** IAT slots, **{len(STATIC_CTORS)}** `.CRT$XCU` ctors",
        f"- PC.EXE SHA-256: `{sec_info['pc_sha256']}`",
        "",
        "## Resolution Summary",
        "",
        "| Category | Count |",
        "|---|---:|",
    ]
    for k, v in sorted(counts.items()):
        rlines.append(f"| `{k}` | {v} |")
    rlines.append(f"| **Total diagnostic stubs** | **{tot_stubs}** |")
    rlines.append(f"| **Passed through to glibc/libm/libgcc/SDL2/pthread** | **{len(unhandled)}** |")

    if dups:
        rlines += ["", f"## Strong Duplicate Definitions ({len(dups)})", ""]
        for k, files in sorted(dups.items()):
            rlines.append(f"- `{k}`: {len(files)} defs ({', '.join(Path(f).name for f in files[:4])})")

    rlines += ["", "## Stubs by Category", ""]
    for cat in sorted(stubs_by_cat):
        items = sorted(stubs_by_cat[cat])
        rlines.append(f"### `{cat}` ({len(items)})")
        rlines.append("")
        for va, sym, det in items:
            suffix = f" ({det})" if det else ""
            rlines.append(f"- `0x{va:08x}` `{sym}`{suffix}")
        rlines.append("")

    rlines += ["## Passed-Through External Symbols", "", ", ".join(f"`{s}`" for s in sorted(unhandled))]
    Path(args.out_report).write_text("\n".join(rlines) + "\n")

    print(f"GEN_SYMS OK: objs={len(obj_files)} defs={len(defined)} dups={len(dups)} "
          f"game_aliases={counts['alias:game_fn']} abi_tramps={counts['tramp:itanium_to_thiscall']+counts['tramp:thiscall_to_itanium']} "
          f"crt_tramps={counts['tramp:crt']+counts['tramp:crt_x87']} relocs={ptr_reloc_count}+{vt_reloc_count}vt+{iat_reloc_count}iat "
          f"stubs={tot_stubs} passthrough={len(unhandled)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
