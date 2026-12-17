#!/usr/bin/env python3
"""extract_data.py -- Generate m32/build/gen/* section blobs & metadata from read-only PC.EXE.

Never modifies or executes PC.EXE. Outputs live solely under gitignored m32/build/gen/
so no game bytes are ever committed.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import re
import struct
from pathlib import Path

from peimg_lite import PEImage

ROOT = Path(__file__).resolve().parents[2]
IMAGE_BASE = 0x00400000


def fmt_c_bytes(data: bytes, per_line: int = 16) -> str:
    lines = []
    for i in range(0, len(data), per_line):
        chunk = data[i : i + per_line]
        lines.append("    " + ",".join(f"0x{b:02x}" for b in chunk) + ",")
    return "\n".join(lines)


def scan_ptr_candidates(name: str, base_va: int, data: bytes, ranges: list[tuple[str, int, int]]) -> dict[str, int]:
    counts = {rn: 0 for rn, _, _ in ranges}
    for off in range(0, len(data) - 3, 4):
        v = struct.unpack_from("<I", data, off)[0]
        for rn, lo, hi in ranges:
            if lo <= v < hi:
                counts[rn] += 1
                break
    return counts


def load_recovered_units(upstream: Path) -> tuple[list[str], list[str]]:
    tsv = upstream / "build" / "units.tsv"
    all_rels: list[str] = []
    cpp_rels: list[str] = []
    if tsv.is_file():
        for line in tsv.read_text().splitlines():
            line = line.strip()
            if not line or line.startswith("#"):
                continue
            parts = line.split("\t")
            rel_full, fl = parts[2], parts[3]
            assert rel_full.startswith("src/"), rel_full
            rel = rel_full[4:]
            all_rels.append(rel)
            if "/TP" in fl:
                cpp_rels.append(rel)
        return all_rels, cpp_rels

    br = upstream / "tools" / "tfe" / "build_rebuild.py"
    if br.is_file():
        br_txt = br.read_text()
        body = br_txt.split("RECOVERED_TUS = [", 1)[1].split("]\n", 1)[0]
        rows = re.findall(r'\(0x([0-9A-Fa-f]+),\s*0x([0-9A-Fa-f]+),\s*"([^"]+)",\s*"([^"]+)"\)', body)
        for _a, _b, rel_full, fl in rows:
            assert rel_full.startswith("src/"), rel_full
            rel = rel_full[4:]
            all_rels.append(rel)
            if "/TP" in fl:
                cpp_rels.append(rel)
        return all_rels, cpp_rels

    raise FileNotFoundError(f"Could not find build/units.tsv in {upstream}")


def find_pc_exe(game_dir: Path) -> Path:
    for cand in ("PC.EXE", "pc.exe"):
        p = game_dir / cand
        if p.is_file():
            return p
    raise FileNotFoundError(f"PC.EXE not found in {game_dir}")


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--upstream", default=str(ROOT.parent / "tfe-decomp-public"))
    ap.add_argument("--game-dir", default="")
    ap.add_argument("--out-dir", default=str(ROOT / "m32" / "build" / "gen"))
    args = ap.parse_args()

    upstream = Path(args.upstream).resolve()
    game_dir = Path(args.game_dir).resolve() if args.game_dir else (upstream / "game")
    out_dir = Path(args.out_dir).resolve()
    out_dir.mkdir(parents=True, exist_ok=True)

    pc_path = find_pc_exe(game_dir)
    pc_bytes = pc_path.read_bytes()
    pc_sha = hashlib.sha256(pc_bytes).hexdigest()
    pe = PEImage(pc_path)

    all_rels, cpp_rels = load_recovered_units(upstream)
    (out_dir / "tfe_manifest.mk").write_text(
        "# Auto-generated from upstream units manifest (do not edit)\n"
        f"UP_ALL_RELS := {' '.join(sorted(all_rels))}\n"
        f"UP_CPP_RELS := {' '.join(sorted(cpp_rels))}\n"
    )

    sec_meta = []
    sec_by_idx = list(enumerate(pe.sections))
    ranges = []
    sym_map = {
        ".rdata": "tfe_rdata_seg",
        ".data": "tfe_data_seg",
        ".rsrc": "tfe_rsrc_seg",
    }
    raw_blobs: dict[str, bytes] = {}
    for idx, s in sec_by_idx:
        sname = s.name.strip("\x00")
        va = IMAGE_BASE + s.vaddr
        alloc_sz = max(s.vsize, s.raw_size)
        alloc_sz = (alloc_sz + 15) & ~15
        if sname in (".text", ".rdata", ".data", ".rsrc"):
            rname = sname
        else:
            rname = f"sec{idx}"
        ranges.append((rname, va, va + alloc_sz))
        if sname == ".text":
            sec_meta.append({"name": rname, "va": va, "vsize": s.vsize, "raw_size": s.raw_size, "alloc_size": alloc_sz, "sym": None})
            continue
        sym = sym_map.get(sname, f"tfe_sec{idx}_seg")
        raw = pe.section_bytes(s)
        raw_blobs[rname] = raw
        sec_meta.append({"name": rname, "va": va, "vsize": s.vsize, "raw_size": len(raw), "alloc_size": alloc_sz, "sym": sym})

    ptr_report = {}
    for m in sec_meta:
        rname = m["name"]
        sym = m["sym"]
        if sym is None:
            continue
        raw = raw_blobs[rname]
        if rname in (".rdata", ".data", "sec3"):
            ptr_report[rname] = scan_ptr_candidates(rname, m["va"], raw, ranges)
        if rname == ".data":
            (out_dir / "tfe_data_bss_seg.c").write_text(
                f"/* Auto-generated from PC.EXE ({pc_sha[:16]}..) .data (VA 0x{m['va']:08x}) */\n"
                "#include <stdint.h>\n"
                "#include <string.h>\n\n"
                f"uint8_t {sym}[{m['alloc_size']}] __attribute__((aligned(16)));\n\n"
                f"static const uint8_t {sym}_init[{len(raw)}] = {{\n"
                f"{fmt_c_bytes(raw)}\n"
                "};\n\n"
                "void tfe_data_init_all(void)\n"
                "{\n"
                f"    memcpy({sym}, {sym}_init, sizeof({sym}_init));\n"
                "}\n"
            )
        else:
            padded = raw + b"\x00" * (m["alloc_size"] - len(raw))
            (out_dir / f"{sym}.c").write_text(
                f"/* Auto-generated from PC.EXE ({pc_sha[:16]}..) {rname} (VA 0x{m['va']:08x}) */\n"
                "#include <stdint.h>\n\n"
                f"uint8_t {sym}[{len(padded)}] __attribute__((aligned(16))) = {{\n"
                f"{fmt_c_bytes(padded)}\n"
                "};\n"
            )

    (out_dir / "tfe_sections.json").write_text(json.dumps({
        "pc_sha256": pc_sha,
        "pc_size": len(pc_bytes),
        "image_base": IMAGE_BASE,
        "sections": sec_meta,
        "heuristic_embedded_ptr_dwords": ptr_report,
    }, indent=2) + "\n")

    iat_rows = []
    for dll in pe.imports:
        for fn, hint, iva in dll.functions:
            iat_rows.append({"dll": dll.name, "func": fn, "hint": hint, "iat_va": iva})
    (out_dir / "tfe_iat.json").write_text(json.dumps(iat_rows, indent=2) + "\n")

    print(f"EXTRACT_DATA OK: sha={pc_sha[:16]}.. tus={len(all_rels)} cpp={len(cpp_rels)} iat={len(iat_rows)} ptr_dwords={ptr_report}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
