#!/usr/bin/env python3
"""Compile representative C and verify that TCC emitted real ARM-state ELF code."""
import os
import struct
import subprocess
import sys
import tempfile

TCC = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else "build/tcc-arm/bin/tcc")
SOURCE = r"""
volatile unsigned arm_global;
unsigned arm_add(unsigned a, unsigned b) { return a + b; }
unsigned arm_branch(unsigned x) {
    if (x > 7) return arm_global + x;
    return x - 1;
}
unsigned arm_call(unsigned x) { return arm_add(x, arm_global); }
unsigned arm_store(unsigned x) { arm_global = x; return arm_global; }
unsigned arm_multiply(unsigned a, unsigned b) { return a * b; }
unsigned arm_five_args(unsigned a, unsigned b, unsigned c, unsigned d, unsigned e) {
    return a + b + c + d + e;
}
unsigned arm_shift(unsigned x, unsigned n) { return (x << n) | (x >> (32 - n)); }
"""

def fail(message):
    raise SystemExit("ARM code-generation regression: " + message)

def parse_elf(path):
    data = open(path, "rb").read()
    if len(data) < 52 or data[:4] != b"\x7fELF":
        fail("output is not ELF")
    if data[4] != 1 or data[5] != 1:
        fail("expected ELF32 little-endian output")
    fields = struct.unpack_from("<HHIIIIIHHHHHH", data, 16)
    machine, shoff, shentsize, shnum, shstrndx = fields[1], fields[5], fields[10], fields[11], fields[12]
    if machine != 40:
        fail("ELF e_machine is %d, expected EM_ARM (40)" % machine)
    if shentsize < 40 or shoff + shentsize * shnum > len(data):
        fail("invalid ELF section table")
    sections = [struct.unpack_from("<IIIIIIIIII", data, shoff + i * shentsize) for i in range(shnum)]
    names_section = sections[shstrndx]
    names = data[names_section[4]:names_section[4] + names_section[5]]
    def section_name(offset):
        end = names.find(b"\0", offset)
        return names[offset:end].decode("ascii", "replace")
    by_name = {section_name(s[0]): s for s in sections}
    if ".text" not in by_name:
        fail("object has no .text section")
    text = by_name[".text"]
    code = data[text[4]:text[4] + text[5]]
    if not code or len(code) % 4:
        fail(".text is empty or not ARM-word aligned")
    words = list(struct.unpack("<%dI" % (len(code) // 4), code))
    # ARMv4/ARMv5 data-processing ADD, single data-transfer, and B/BL classes.
    has_add = any((w & 0x0C000000) == 0 and ((w >> 21) & 15) == 4 and (w >> 28) != 15 for w in words)
    has_load_store = any((w & 0x0C000000) == 0x04000000 for w in words)
    has_branch = any((w & 0x0E000000) == 0x0A000000 for w in words)
    if not has_add:
        fail("no ARM data-processing ADD instruction found in .text")
    if not has_load_store:
        fail("no ARM load/store instruction found in .text")
    if not has_branch:
        fail("no ARM branch/call instruction found in .text")
    if not any((w & 0x0FC000F0) == 0x00000090 for w in words):
        fail("no ARM multiply instruction found for integer multiplication")
    if not any(w == 0xE1A0C00D for w in words):
        fail("expected ARM backend function-entry instruction MOV ip, sp not found")
    # Global references and inter-function calls should leave relocations in
    # the relocatable object, proving the linker-facing ARM path was exercised.
    rel_sections = [s for name, s in by_name.items() if name.startswith(".rel") and s[5] >= 8]
    if not rel_sections:
        fail("no ELF relocation section emitted for code/data references")
    return len(code), len(words), len(rel_sections)

with tempfile.TemporaryDirectory(prefix="tcc-arm-codegen-") as tmp:
    src = os.path.join(tmp, "probe.c")
    obj = os.path.join(tmp, "probe.o")
    with open(src, "w", encoding="utf-8") as f:
        f.write(SOURCE)
    subprocess.run([TCC, "-nostdinc", "-marm", "-c", src, "-o", obj], check=True)
    size, count, reloc_count = parse_elf(obj)
    print("TCC ARMv4 C backend emitted %d bytes (%d ARM instructions, %d relocation sections; arithmetic, multiply, shifts, calls and five-argument ABI probe)." %
          (size, count, reloc_count))
