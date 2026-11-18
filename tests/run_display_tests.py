"""Host protocol tests for the actual driver and user-owned TouchGFX adapter.

Mocks cannot validate Cortex-M scheduling, electrical timing or the physical panel.
"""
from pathlib import Path
import argparse
import shutil
import subprocess

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser()
parser.add_argument("--compiler-bin", default="C:/mingw64/bin")
args = parser.parse_args()
compiler_bin = Path(args.compiler_bin)
gcc = str(compiler_bin / "gcc.exe") if compiler_bin.exists() else shutil.which("gcc")
gxx = str(compiler_bin / "g++.exe") if compiler_bin.exists() else shutil.which("g++")
if not gcc or not gxx:
    raise SystemExit("Provide --compiler-bin pointing to a host GCC toolchain.")
out = root / "build" / "tests" / "display"
out.mkdir(parents=True, exist_ok=True)
includes = ["-I" + str(root / name) for name in
            ("tests/display/fakes", "Core/Inc", "TouchGFX/target",
             "Middlewares/ST/touchgfx/framework/include")]
sources = ["Core/Src/bsp_gc9a01.c", "TouchGFX/target/TouchGFXHAL.cpp",
           "TouchGFX/target/AppDisplay.cpp", "tests/display/test_display.cpp"]
objects = []
for index, source in enumerate(sources):
    obj = out / (str(index) + ".o")
    is_c = source.endswith(".c")
    subprocess.run([gcc if is_c else gxx, "-std=c11" if is_c else "-std=c++11",
                    "-Wall", "-Wextra", "-Werror", *includes,
                    "-c", str(root / source), "-o", str(obj)], check=True)
    objects.append(str(obj))
binary = out / "test_display.exe"
subprocess.run([gxx, *objects, "-o", str(binary)], check=True)
subprocess.run([str(binary)], check=True)
