#!/usr/bin/env python3
"""Validate the outer ELF structure of a plain Sony PSP ELF or PRX.

This is an independent verifier, not an ELF/PRX linker or converter. It does
not validate instruction semantics, NIDs, module ABI details, or encryption.
"""
import argparse
import struct
import sys
from pathlib import Path

ELF_HEADER = struct.Struct("<16sHHIIIIIHHHHHH")
PROGRAM_HEADER = struct.Struct("<IIIIIIII")
EM_MIPS = 8
ET_EXEC = 2
ET_SCE_PRX = 0xFFA0
PT_LOAD = 1


class FormatError(ValueError):
    pass


def verify(path: Path, kind: str) -> dict:
    data = path.read_bytes()
    if len(data) < ELF_HEADER.size:
        raise FormatError("file is shorter than an ELF32 header")
    (ident, e_type, machine, version, entry, phoff, shoff, flags,
     ehsize, phentsize, phnum, shentsize, shnum, shstrndx) = ELF_HEADER.unpack_from(data)

    if ident[:4] != b"\x7fELF":
        raise FormatError("missing ELF magic (this verifier expects plain ELF, not a ~PSP wrapper)")
    if ident[4] != 1:
        raise FormatError("expected ELFCLASS32")
    if ident[5] != 1:
        raise FormatError("expected little-endian ELF")
    if ident[6] != 1 or version != 1:
        raise FormatError("unsupported ELF version")
    if ehsize != ELF_HEADER.size:
        raise FormatError("expected a standard ELF32 header size")
    if shnum:
        if shentsize < 40:
            raise FormatError("section-header entry is too small")
        if shoff > len(data) or shnum > (len(data) - shoff) // shentsize:
            raise FormatError("section-header table extends beyond file")
        if shstrndx != 0 and shstrndx >= shnum:
            raise FormatError("section-name string-table index is out of range")
    elif shoff or shstrndx:
        raise FormatError("section-header offsets/index are set but section count is zero")
    if machine != EM_MIPS:
        raise FormatError(f"expected EM_MIPS (8), got e_machine={machine}")

    expected_type = ET_EXEC if kind == "elf" else ET_SCE_PRX
    if e_type != expected_type:
        raise FormatError(f"expected ELF e_type=0x{expected_type:04x} for {kind}, got 0x{e_type:04x}")

    if phnum:
        if phentsize < PROGRAM_HEADER.size:
            raise FormatError("program-header entry is too small")
        if phoff > len(data) or phnum > (len(data) - phoff) // phentsize:
            raise FormatError("program-header table extends beyond file")
    elif kind == "prx":
        raise FormatError("PRX must contain at least one program header")

    loads = []
    for i in range(phnum):
        off = phoff + i * phentsize
        p_type, p_offset, p_vaddr, p_paddr, p_filesz, p_memsz, p_flags, p_align = PROGRAM_HEADER.unpack_from(data, off)
        if p_offset > len(data) or p_filesz > len(data) - p_offset:
            raise FormatError(f"program header {i} segment extends beyond file")
        if p_memsz < p_filesz:
            raise FormatError(f"program header {i} memory size is smaller than file size")
        if p_align not in (0, 1):
            if p_align & (p_align - 1):
                raise FormatError(f"program header {i} alignment is not a power of two")
            if (p_vaddr - p_offset) % p_align:
                raise FormatError(f"program header {i} address and file offset are incongruent")
        if p_type == PT_LOAD:
            loads.append((p_offset, p_filesz, p_align))
            if kind == "prx" and p_offset % 16:
                raise FormatError(f"PRX PT_LOAD segment {i} file offset is not 16-byte aligned")

    if kind == "prx" and not loads:
        raise FormatError("PRX must contain at least one PT_LOAD segment")

    return {
        "kind": kind,
        "size": len(data),
        "entry": entry,
        "program_headers": phnum,
        "load_segments": len(loads),
        "elf_type": f"0x{e_type:04x}",
        "machine": "EM_MIPS",
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("artifact", type=Path)
    parser.add_argument("--kind", choices=("elf", "prx"), required=True)
    args = parser.parse_args()
    try:
        result = verify(args.artifact, args.kind)
    except (OSError, FormatError) as exc:
        print(f"PSP artifact verification failed: {exc}", file=sys.stderr)
        return 1
    for key, value in result.items():
        print(f"{key}: {value}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
