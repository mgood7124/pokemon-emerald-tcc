from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
PREPARER = ROOT / "scripts" / "prepare-pokeemerald.py"

UPSTREAM_BLOCK = """  MODERNCC := $(PREFIX)gcc
  PATH_MODERNCC := PATH="$(PATH)" $(MODERNCC)
  CC1 := $(shell $(PATH_MODERNCC) --print-prog-name=cc1) -quiet
"""

class PreparePokeemeraldTests(unittest.TestCase):
    def test_rewrites_modern_cc1_block_and_is_idempotent(self):
        with tempfile.TemporaryDirectory() as tmp:
            makefile = Path(tmp) / "Makefile"
            makefile.write_text("before\n" + UPSTREAM_BLOCK + "after\n")
            first = subprocess.run(
                [sys.executable, str(PREPARER), str(makefile)],
                check=True, capture_output=True, text=True,
            )
            result = makefile.read_text()
            self.assertIn("CC1 := sh $(TCC_GBA_CC1)", result)
            self.assertIn("MODERNCC := $(PREFIX)gcc", result)
            self.assertNotIn("$(shell $(PATH_MODERNCC) --print-prog-name=cc1)", result)
            second = subprocess.run(
                [sys.executable, str(PREPARER), str(makefile)],
                check=True, capture_output=True, text=True,
            )
            self.assertIn("already prepared", second.stdout)
            self.assertEqual(result, makefile.read_text())

    def test_refuses_unrecognized_upstream_layout(self):
        with tempfile.TemporaryDirectory() as tmp:
            makefile = Path(tmp) / "Makefile"
            makefile.write_text("CC1 := something else\n")
            result = subprocess.run(
                [sys.executable, str(PREPARER), str(makefile)],
                capture_output=True, text=True,
            )
            self.assertNotEqual(result.returncode, 0)
            self.assertIn("refusing an unsafe edit", result.stderr)

if __name__ == "__main__":
    unittest.main()
