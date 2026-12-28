from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

ROOT=Path(__file__).resolve().parents[1]
COPY=ROOT/"scripts"/"copy-emerald.py"

class CopyEmeraldTests(unittest.TestCase):
    def init_repo(self,path):
        path.mkdir()
        subprocess.run(["git","init","-q",str(path)],check=True)
        (path/"Makefile").write_text("upstream rules\n")
        subprocess.run(["git","-C",str(path),"add","Makefile"],check=True)
        subprocess.run(["git","-C",str(path),"-c","user.name=Test","-c","user.email=test@example.invalid","commit","-qm","baseline"],check=True)

    def test_copy_isolated_and_baseline_unchanged(self):
        with tempfile.TemporaryDirectory() as td:
            src=Path(td)/"baseline"
            dst=Path(td)/"work"/"modified"
            self.init_repo(src)
            subprocess.run([sys.executable,str(COPY),str(src),str(dst)],check=True)
            self.assertTrue((dst/"Makefile").is_file())
            self.assertFalse((dst/".git").exists())
            (dst/"Makefile").write_text("modified rules\n")
            self.assertEqual((src/"Makefile").read_text(),"upstream rules\n")
            status=subprocess.run(["git","-C",str(src),"status","--porcelain"],check=True,capture_output=True,text=True).stdout
            self.assertEqual(status,"")

    def test_refuses_dirty_baseline(self):
        with tempfile.TemporaryDirectory() as td:
            src=Path(td)/"baseline"
            self.init_repo(src)
            (src/"Makefile").write_text("locally changed\n")
            dst=Path(td)/"work"
            result=subprocess.run([sys.executable,str(COPY),str(src),str(dst)],capture_output=True,text=True)
            self.assertNotEqual(result.returncode,0)
            self.assertIn("tracked modifications",result.stderr)
            self.assertFalse(dst.exists())

if __name__=="__main__": unittest.main()
