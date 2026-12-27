import importlib.util
import struct
import tempfile
import unittest
from pathlib import Path

SCRIPT = Path(__file__).resolve().parents[1] / "scripts" / "verify-psp-artifact.py"
SPEC = importlib.util.spec_from_file_location("verify_psp_artifact", SCRIPT)
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)


def make_elf(kind="elf", machine=8, endian=1, load_offset=0x100):
    e_type = MODULE.ET_EXEC if kind == "elf" else MODULE.ET_SCE_PRX
    ident = b"\x7fELF" + bytes([1, endian, 1, 0, 0]) + bytes(7)
    ehdr = MODULE.ELF_HEADER.pack(
        ident, e_type, machine, 1, 0x08800000, 52, 0, 0,
        52, 32, 1, 0, 0, 0
    )
    phdr = MODULE.PROGRAM_HEADER.pack(
        MODULE.PT_LOAD, load_offset, 0x08800000, 0,
        4, 4, 5, 16
    )
    return ehdr + phdr + bytes(max(0, load_offset - 84)) + b"CODE"


class PspArtifactTests(unittest.TestCase):
    def test_accepts_mips_executable_elf(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "app.elf"
            path.write_bytes(make_elf())
            self.assertEqual(MODULE.verify(path, "elf")["machine"], "EM_MIPS")

    def test_accepts_plain_prx_elf(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "module.prx"
            path.write_bytes(make_elf("prx"))
            self.assertEqual(MODULE.verify(path, "prx")["elf_type"], "0xffa0")

    def test_rejects_wrong_machine(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "wrong.elf"
            path.write_bytes(make_elf(machine=40))
            with self.assertRaises(MODULE.FormatError):
                MODULE.verify(path, "elf")

    def test_rejects_misaligned_prx_load_segment(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "bad.prx"
            path.write_bytes(make_elf("prx", load_offset=0x104))
            with self.assertRaises(MODULE.FormatError):
                MODULE.verify(path, "prx")

    def test_rejects_section_table_outside_file(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "bad-sections.elf"
            data = bytearray(make_elf())
            fields = list(MODULE.ELF_HEADER.unpack_from(data))
            fields[6] = len(data) - 4
            fields[11] = 40
            fields[12] = 1
            data[:MODULE.ELF_HEADER.size] = MODULE.ELF_HEADER.pack(*fields)
            path.write_bytes(data)
            with self.assertRaises(MODULE.FormatError):
                MODULE.verify(path, "elf")

    def test_rejects_load_segment_memory_smaller_than_file(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "bad-segment.elf"
            data = bytearray(make_elf())
            fields = list(MODULE.PROGRAM_HEADER.unpack_from(data, 52))
            fields[5] = fields[4] - 1
            data[52:84] = MODULE.PROGRAM_HEADER.pack(*fields)
            path.write_bytes(data)
            with self.assertRaises(MODULE.FormatError):
                MODULE.verify(path, "elf")

    def test_rejects_non_power_of_two_segment_alignment(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "bad-alignment.elf"
            data = bytearray(make_elf())
            fields = list(MODULE.PROGRAM_HEADER.unpack_from(data, 52))
            fields[7] = 24
            data[52:84] = MODULE.PROGRAM_HEADER.pack(*fields)
            path.write_bytes(data)
            with self.assertRaises(MODULE.FormatError):
                MODULE.verify(path, "elf")


if __name__ == "__main__":
    unittest.main()
