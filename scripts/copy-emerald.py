#!/usr/bin/env python3
"""Create an isolated modifiable Emerald tree from the pristine baseline."""
from pathlib import Path
import shutil
import subprocess
import sys

source = Path(sys.argv[1] if len(sys.argv) > 1 else "vendor/pokeemerald").resolve()
dest = Path(sys.argv[2] if len(sys.argv) > 2 else "work/pokeemerald-tcc").resolve()
if not (source / ".git").is_dir():
    raise SystemExit(f"baseline checkout missing git metadata: {source}")
status = subprocess.run(
    ["git", "-C", str(source), "status", "--porcelain", "--untracked-files=no"],
    check=True, capture_output=True, text=True,
).stdout
if status.strip():
    raise SystemExit("baseline source has tracked modifications; refusing to copy")
if dest.exists():
    if (dest / ".git").exists():
        raise SystemExit(f"destination is a git checkout; refusing to overwrite: {dest}")
    shutil.rmtree(dest)
dest.parent.mkdir(parents=True, exist_ok=True)
shutil.copytree(source, dest, ignore=shutil.ignore_patterns(".git", ".cache"))
print(f"copied pristine baseline {source} -> {dest}")
