"""Compiles tests/touch.cpp to build/touch.exe."""
import os, subprocess, sys
from pathlib import Path

root = Path(__file__).resolve().parents[1]
sdk = root.parents[1]
sys.path.insert(0, str(sdk / "tools"))
from build import find_zig  # noqa: E402

out = root / "build" / ("touch.exe" if os.name == "nt" else "touch")
out.parent.mkdir(exist_ok=True)
sys.exit(subprocess.run(find_zig() + ["c++", "-std=c++17", "-O2", "-Wall", "-Wextra", "-I" + str(sdk / "framework"),
                                      "-I" + str(root / "src"), "-o", str(out), str(root / "tests/touch.cpp")] + sys.argv[1:]).returncode)
