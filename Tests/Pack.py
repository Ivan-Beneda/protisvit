"""Assemble, audit and round-trip a fresh Windows archive."""
from pathlib import Path
import argparse
import hashlib
import runpy
import shutil
import zipfile

SOURCE=Path(__file__).resolve().parents[1]
AUDIT=runpy.run_path(str(SOURCE / "Tests/Audit.py"))["audit"]
BINARY="Protisvit-Win64-Shipping.exe"
NAME="Protisvit-1.0.0-Windows-x64.zip"


def sha(file):
    with file.open("rb") as stream:
        return hashlib.file_digest(stream,"sha256").hexdigest()


def write(path,content):
    text=content.encode("utf-8")
    with path.open("xb") as file:
        file.write(text)
    if path.read_bytes()!=text:
        raise IOError(path)


def index(root):
    return {f.relative_to(root).as_posix():sha(f) for f in sorted(root.rglob("*")) if f.is_file()}


def build(args):
    assembly=args.work/"Distribution"
    check=args.work/"Extracted"
    target=args.release/NAME
    checksum=args.release/(NAME+".sha256")
    for item in (assembly,check,target,checksum):
        if item.exists():
            raise FileExistsError(item)
    args.release.mkdir(parents=True,exist_ok=True)
    assembly.mkdir(parents=True,exist_ok=False)

    def transfer(source,relative):
        if not source.is_file() or source.is_symlink() or ".." in relative.parts or relative.is_absolute():
            raise ValueError(relative)
        dst=assembly/relative
        if dst.exists():
            raise FileExistsError(dst)
        dst.parent.mkdir(parents=True,exist_ok=True)
        shutil.copyfile(source,dst)
        if sha(source)!=sha(dst):
            raise IOError(relative)

    expected={".exe",".dll",".utoc",".ucas",".pak",".ini",".bin",".cur",".bmp",".txt"}
    for src in sorted(args.windows.rglob("*")):
        if not src.is_file():
            continue
        rel=src.relative_to(args.windows)
        if src.name.startswith("Manifest_") and len(rel.parts)==1:
            continue
        if src.suffix.lower() not in expected:
            raise ValueError(f"Unreviewed file {rel}")
        if rel.parts[0] not in ("Engine","Protisvit","Protisvit.exe","NOTICES.txt"):
            raise ValueError(f"Unreviewed root {rel}")
        if src.name==BINARY:
            src=args.portable/BINARY
        transfer(src,rel)
    for folder,prefix in ((SOURCE/"Notices","Notices"),(args.runtime,"Notices/Runtime")):
        for src in sorted(folder.iterdir()):
            if src.is_file() and src.suffix.lower() in (".txt",".license",".csv"):
                transfer(src,Path(prefix)/src.name)
    transfer(SOURCE/"Docs/Play.txt",Path("PLAY.txt"))
    required=["Protisvit.exe","Protisvit/Binaries/Win64/"+BINARY,
              "Protisvit/Content/Splash/Splash.bmp","Engine/Config/StagedBuild_Protisvit.ini",
              "Protisvit/Content/Paks/Protisvit-Windows.ucas","Protisvit/Content/Paks/Protisvit-Windows.pak",
              "Notices/Runtime/Sources.txt","Notices/Players.txt","Notices/Typefaces.csv","Notices/Materials.csv"]
    if any(not (assembly/path).is_file() for path in required):
        raise ValueError("Incomplete distribution")
    if len(list((assembly/"Notices").glob("OFL-*.txt")))!=3:
        raise ValueError("Missing typeface notices")
    report=index(assembly)
    write(assembly/"Files.sha256","".join(f"{h}  {r}\n" for r,h in report.items()))
    if not AUDIT(assembly):
        raise ValueError("Check distribution contents")
    report["Files.sha256"]=sha(assembly/"Files.sha256")
    with zipfile.ZipFile(target,"x",compression=zipfile.ZIP_DEFLATED,compresslevel=7) as package:
        for path in sorted(report):
            package.write(assembly/path,path)
    check.mkdir(exist_ok=False)
    with zipfile.ZipFile(target,"r") as package:
        if sorted(package.namelist())!=sorted(report):
            raise ValueError("Unexpected ZIP paths")
        if package.testzip() is not None:
            raise ValueError("CRC error")
        package.extractall(check)
    if index(check)!=report:
        raise ValueError("SHA-256 mismatch after extraction")
    digest=sha(target)
    write(checksum,f"{digest}  {NAME}\n")
    print(f"Verified {len(report)} files, {target.stat().st_size} bytes, SHA-256 {digest}")


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    for key in ("windows","portable","runtime","work","release"):
        parser.add_argument(key,type=Path)
    build(parser.parse_args())
