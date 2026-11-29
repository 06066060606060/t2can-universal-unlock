"""Run production Restore echo and cached startup replay regression tests on a host, not firmware."""
from pathlib import Path
import os, subprocess, tempfile
root=Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory(prefix="t2can-restore-host-") as tmp:
    binary=Path(tmp)/"restore-test"
    subprocess.run([os.environ.get("CXX","g++"),"-std=c++17","-Wall","-Wextra","-Werror",
                    "-Wno-unused-function","-Wno-misleading-indentation","-fsanitize=address,undefined",
                    "-I",str(root),str(root/"tests/test_tlssc_restore.cpp"),"-o",str(binary)],check=True)
    subprocess.run([str(binary)],check=True)
print("PASS actual Restore echo and startup replay, both buses, six profiles, payload preservation, persistence and transport guards")
