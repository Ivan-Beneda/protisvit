"""Build the portable gameplay test suite in a new directory."""
from pathlib import Path
import argparse
import shutil
import subprocess

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("out", type=Path)
args = parser.parse_args()
out = args.out.resolve()
tests = Path(__file__).resolve().parent
logic = tests.parent / "Source/Protisvit/Glasshouse"
compiler = shutil.which("cl.exe")
if not compiler:
    raise EnvironmentError("Use an MSVC x64 developer prompt")
out.mkdir(parents=True, exist_ok=False)
flags = [compiler, "/nologo", "/std:c++20", "/utf-8", "/EHsc", "/permissive-",
         "/W4", "/WX", "/O2", "/I"+str(logic)]
sources = sorted(logic.glob("*.cpp"))
objects = [out / (s.stem + ".obj") for s in sources]
subprocess.run(flags + ["/c", *sources], cwd=out, check=True)
for case in ("OpticTests", "InteractionTests", "MediaTests", "Visitor"):
    exe = out / (case + ".exe")
    subprocess.run(flags + [tests / (case + ".cpp"), *objects, "/Fe:" + str(exe)], cwd=out, check=True)
    if case != "Visitor":
        subprocess.run([exe], cwd=out, check=True)

campaigns = 0
for rate in (30, 45, 60, 90, 120):
    for mode in range(3):
        for collection in range(2):
            args = [out / "Visitor.exe", "0", "5", str(rate), str(mode), str(collection)]
            trial = subprocess.run(args, cwd=out, capture_output=True, text=True)
            if trial.returncode:
                raise RuntimeError(f"{args}\n{trial.stdout}\n{trial.stderr}")
            campaigns += 1
print(f"Completed {campaigns} campaigns and {campaigns*6} room traversals")
subprocess.run([out/"Visitor.exe","0","5","30","1","1","0","1"], cwd=out, check=True)
