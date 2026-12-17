#!/usr/bin/env python3
"""Minimal stdlib-only Win32 PE32 reader (sections + import address table)."""
from __future__ import annotations

import struct
from dataclasses import dataclass
from pathlib import Path


@dataclass
class PESection:
    name: str
    vsize: int
    vaddr: int
    raw_size: int
    raw_ptr: int
    characteristics: int


@dataclass
class ImportDLL:
    name: str
    functions: list[tuple[str, int, int]]  # (func_name, hint, iat_va)


class PEImage:
    def __init__(self, path: str | Path) -> None:
        self.path = Path(path)
        self.data = self.path.read_bytes()
        if len(self.data) < 0x40 or self.data[:2] != b"MZ":
            raise ValueError(f"{self.path} is not a DOS MZ / PE file")

        pe_off = struct.unpack_from("<I", self.data, 0x3C)[0]
        if self.data[pe_off : pe_off + 4] != b"PE\x00\x00":
            raise ValueError(f"{self.path} missing PE signature")

        coff_off = pe_off + 4
        _machine, num_sec, _ts, _sym_ptr, _num_sym, opt_sz, _chars = struct.unpack_from(
            "<HHIIIHH", self.data, coff_off
        )
        opt_off = coff_off + 20
        magic = struct.unpack_from("<H", self.data, opt_off)[0]
        if magic != 0x10B:
            raise ValueError(f"{self.path} is not PE32 (magic=0x{magic:x})")

        self.image_base = struct.unpack_from("<I", self.data, opt_off + 28)[0]
        num_rva = struct.unpack_from("<I", self.data, opt_off + 92)[0]
        dd_off = opt_off + 96
        imp_rva = imp_sz = 0
        if num_rva > 1:
            imp_rva, imp_sz = struct.unpack_from("<II", self.data, dd_off + 8)

        sec_off = opt_off + opt_sz
        self.sections: list[PESection] = []
        for i in range(num_sec):
            o = sec_off + i * 40
            raw_name = self.data[o : o + 8].rstrip(b"\x00").decode("ascii", "replace")
            vsize, vaddr, raw_sz, raw_ptr = struct.unpack_from("<IIII", self.data, o + 8)
            chars = struct.unpack_from("<I", self.data, o + 36)[0]
            self.sections.append(PESection(raw_name, vsize, vaddr, raw_sz, raw_ptr, chars))

        self.imports: list[ImportDLL] = []
        if imp_rva and imp_sz:
            self._parse_imports(imp_rva)

    def rva_to_off(self, rva: int) -> int:
        for s in self.sections:
            span = max(s.vsize, s.raw_size)
            if s.vaddr <= rva < s.vaddr + span:
                off = s.raw_ptr + (rva - s.vaddr)
                if 0 <= off < len(self.data):
                    return off
        raise KeyError(f"RVA 0x{rva:x} not mapped in any section")

    def read_cstr(self, off: int) -> str:
        end = self.data.index(b"\x00", off)
        return self.data[off:end].decode("ascii", "replace")

    def section_by_name(self, name: str) -> PESection:
        for s in self.sections:
            if s.name == name:
                return s
        raise KeyError(f"section {name!r} not found")

    def section_bytes(self, sec: PESection) -> bytes:
        return self.data[sec.raw_ptr : sec.raw_ptr + sec.raw_size]

    def _parse_imports(self, imp_rva: int) -> None:
        desc_off = self.rva_to_off(imp_rva)
        while True:
            orig_ft, _ts, _fwd, name_rva, first_ft = struct.unpack_from("<5I", self.data, desc_off)
            if orig_ft == 0 and name_rva == 0 and first_ft == 0:
                break
            dll_name = self.read_cstr(self.rva_to_off(name_rva))
            thunk_rva = orig_ft if orig_ft else first_ft
            thunk_off = self.rva_to_off(thunk_rva)
            funcs: list[tuple[str, int, int]] = []
            idx = 0
            while True:
                val = struct.unpack_from("<I", self.data, thunk_off + idx * 4)[0]
                if val == 0:
                    break
                iat_va = self.image_base + first_ft + idx * 4
                if val & 0x80000000:
                    ordinal = val & 0xFFFF
                    funcs.append((f"ord_{ordinal}", ordinal, iat_va))
                else:
                    ibn_off = self.rva_to_off(val)
                    hint = struct.unpack_from("<H", self.data, ibn_off)[0]
                    fn = self.read_cstr(ibn_off + 2)
                    funcs.append((fn, hint, iat_va))
                idx += 1
            self.imports.append(ImportDLL(dll_name, funcs))
            desc_off += 20
