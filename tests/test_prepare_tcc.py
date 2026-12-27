from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
PREPARER = ROOT / "scripts" / "prepare-tcc.py"

class PrepareTinyCCTests(unittest.TestCase):
    def test_inserts_explicit_thumb_rejection_and_is_idempotent(self):
        source_text = """        case TCC_OPTION_m:
            if (set_flag(s, options_m, optarg) < 0) {
                goto unsupported_option;
            }
"""
        with tempfile.TemporaryDirectory() as tmp:
            source = Path(tmp) / "libtcc.c"
            source.write_text(source_text)
            first = subprocess.run(
                [sys.executable, str(PREPARER), str(source)],
                check=True, capture_output=True, text=True,
            )
            result = source.read_text()
            self.assertIn("TCC_TARGET_ARM", result)
            self.assertIn('!strcmp(optarg, "thumb")', result)
            self.assertIn("Thumb code generation is not implemented", result)
            subprocess.run(
                [sys.executable, str(PREPARER), str(source)],
                check=True, capture_output=True, text=True,
            )
            self.assertEqual(result, source.read_text())

    def test_refuses_unrecognized_tinycc_layout(self):
        with tempfile.TemporaryDirectory() as tmp:
            source = Path(tmp) / "libtcc.c"
            source.write_text("int main(void) { return 0; }\n")
            result = subprocess.run(
                [sys.executable, str(PREPARER), str(source)],
                capture_output=True, text=True,
            )
            self.assertNotEqual(result.returncode, 0)
            self.assertIn("refusing an unsafe source edit", result.stderr)

if __name__ == "__main__":
    unittest.main()
