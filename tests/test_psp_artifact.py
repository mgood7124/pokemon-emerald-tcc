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


if __name__ == "__main__":
    unittest.main()
