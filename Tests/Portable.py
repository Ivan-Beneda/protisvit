"""Make a Shipping binary independent of the build host without editing the installation.

Run after UAT in an x64 MSVC developer environment with the same compiler.
The output directory must be new. Only the EXE belongs in the distributable.
"""
from pathlib import Path
import argparse
import hashlib
import re
import shutil
import subprocess


def fresh(file: Path, text: str):
    data = text.encode("utf-8")
    with file.open("xb") as stream:
        stream.write(data)
    if file.read_bytes() != data:
        raise IOError(file)
    return file


def substitute(text, before, after):
    if str(before) not in text:
        raise ValueError(f"Unexpected UBT argument for {before}")
    return text.replace(str(before), str(after))


def run(engine: Path, out: Path):
    project = Path(__file__).resolve().parents[1]
    build = project / "Intermediate/Build/Win64/x64"
    target = build / "Protisvit/Shipping"
    source = engine / "Source"
    name = "Protisvit-Win64-Shipping"
    linker = shutil.which("link.exe")
    compiler = shutil.which("cl.exe")
    if not linker or not compiler or not source.is_dir():
        raise EnvironmentError("Use a Visual Studio x64 developer prompt and pass the Engine directory")
    response = (target / (name + ".exe.rsp")).read_text(encoding="utf-8-sig")
    if "/PDBALTPATH:%_PDB%" not in response:
        raise ValueError("Check symbol references before shipping")
    out.mkdir(parents=True, exist_ok=False)

    def invoke(tool, args, product):
        path = fresh(out / (product + ".rsp"), args)
        subprocess.run([tool, "@" + str(path)], cwd=source, check=True)
        if not (out / product).is_file():
            raise IOError(product)

    for module in ("BuildSettings", "Projects", "Protisvit"):
        unit = f"Module.{module}.cpp"
        directory = target / module
        if module == "Protisvit":
            unit = "Protisvit.cpp"
            directory = build / "UnrealGame/Shipping/Protisvit"
        shared = directory / (module + ".Shared.rsp")
        flags = shared.read_text(encoding="utf-8-sig")
        no_paths = "\n".join(line for line in flags.splitlines() if line.strip() != "/FC") + "\n"
        fresh(out / shared.name, no_paths)
        options = (directory / (unit + ".obj.rsp")).read_text(encoding="utf-8-sig")
        options = substitute(options, shared.as_posix(), (out/shared.name).as_posix())
        for extension in (".obj", ".dep.json", ".sarif"):
            product = unit + extension
            options = substitute(options, (directory/product).as_posix(), (out/product).as_posix())

        # Omit the build machine's debug source mappings. Resolve the engine
        # shipped alongside the game, regardless of the user's chosen folder.
        if module in ("BuildSettings", "Protisvit"):
            macro, value = ("UE_VFS_PATHS", "") if module == "BuildSettings" else (
                "UE_ENGINE_DIRECTORY", "../../../Engine/")
            override = fresh(out / f"Relative{module}.h",
                             f'#undef {macro}\n#define {macro} "{value}"\n')
            options += f'\n/FI"{override.as_posix()}"\n'

        original = (directory / (unit + ".obj")).as_posix()
        replacements = [f'"{(out/(unit+".obj")).as_posix()}"']
        if module == "Projects":
            # Make __FILE__ for PluginManager relative. Use UBT's original
            # include order for the other translation units in the module.
            plugin = "Runtime/Projects/Private/PluginManager.cpp"
            generated = (directory/unit).read_text(encoding="utf-8-sig")
            units = re.findall(r'(?m)^#include "([^"]+)"', generated)
            if units.count(plugin) != 1 or len(units) < 2:
                raise ValueError("Check Projects unity layout for this engine version")
            fresh(out / unit, "".join(f'#include "{f}"\n' for f in units if f != plugin))
            separate = substitute(options, (directory/unit).as_posix(), plugin)
            separate = substitute(separate, (out/unit).as_posix(), (out/"PluginManager.cpp").as_posix())
            invoke(compiler, separate, "PluginManager.cpp.obj")
            options = substitute(options, (directory/unit).as_posix(), (out/unit).as_posix())
            replacements.append(f'"{(out/"PluginManager.cpp.obj").as_posix()}"')
        invoke(compiler, options, unit + ".obj")
        response = substitute(response, f'"{original}"', "\n".join(replacements))
    for extension in (".exe", ".pdb"):
        product = name + extension
        response = substitute(response, (project/"Binaries/Win64"/product).as_posix(),
                              (out/product).as_posix())
    exe = name + ".exe"
    invoke(linker, response, exe)
    with (out / exe).open("rb") as file:
        print(hashlib.file_digest(file, "sha256").hexdigest(), exe)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("engine", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    run(args.engine.resolve(strict=True), args.output.resolve())
