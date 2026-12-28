"""Inspect a clean checkout, distribution or expanded Unreal containers.

Checks known build host identifiers, account paths and credential-shaped
sequences. Reports only filenames and categories. Review captures by eye.
Ordinary diagnostics, local saves, symbols and editor backups must stay out.
"""
from pathlib import Path
import argparse
import os
import re
import sys

BAD_DIR = {".vs",".vscode","intermediate","saved","deriveddatacache",
           "autosaves","__pycache__","crashes","crashreportclient","logs"}
BAD_EXT = {".obj",".bak",".pdb",".log",".dmp",".pem",".pfx",".lib",".exp",".rsp",
           ".key",".sqlite",".sqlite3",".db",".sav",".v6",".zip",".p12",".pyc"}
TEXT = {".md",".ini",".txt",".csv",".py",".ps1",".cpp",".h",".cs",".uproject",".cjs"}
SHAPES = re.compile(rb"(?:gh[pousr]_[a-z0-9]{34,}|github_pat_[a-z0-9_]{40,}|"
                    rb"-----begin (?:rsa |ec |openssh )?private key-----|"
                    rb"(?:akia|asia)[0-9a-z]{16}(?:[^a-z0-9]|$)|sk-[a-z0-9_-]{30,})")
CONTACT = re.compile(rb"[a-z0-9_.+-]+@(?:gmail\.com|outlook\.com|icloud\.com|[a-z0-9-]+\.sk)\b")
CHUNK = 4*1024*1024


def probes():
    markers=[]
    def add(kind,word):
        if not word:
            return
        for fmt in ("utf-8","utf-16le"):
            markers.append((kind,word.encode(fmt).lower()))
    for key in ("USERNAME","COMPUTERNAME"):
        term=os.environ.get(key,"")
        if len(term)>=5:
            add("current "+key.lower(),term)
    for folder in (Path.home(),Path(__file__).resolve().parents[1],Path.cwd().resolve()):
        if not folder.drive or folder==Path(folder.anchor):
            continue
        add("host folder",folder.as_posix())
        add("host folder",str(folder))
    for path in ("/Users/",r"\Users"+"\\","/Documents and Settings/",
                 "/EpicGames/UE_",r"\EpicGames\UE_",r"\UEVFS"+"\\"):
        add("local path",":"+path)
    return list(dict.fromkeys(markers))


def inspect(path,markers):
    found=set()
    if path.suffix.lower() in BAD_EXT or path.name.lower().startswith(".env"):
        found.add("excluded file")
    with path.open("rb") as stream:
        overlap=b""
        while data:=stream.read(CHUNK):
            buffer=overlap+data.lower()
            overlap=buffer[-1024:]
            for category,pattern in markers:
                if pattern in buffer:
                    found.add(category)
            if path.suffix.lower() in TEXT:
                if SHAPES.search(buffer):
                    found.add("credential-like text")
                if CONTACT.search(buffer):
                    found.add("personal contact")
            elif any(s in buffer for s in (b"ghp_",b"github_pat_",b"-----begin ")):
                if SHAPES.search(buffer):
                    found.add("credential-like binary sequence")
    return found


def audit(root):
    root=root.resolve(strict=True)
    markers=probes()
    files=total=failures=0
    for path in sorted(root.rglob("*")):
        relative=path.relative_to(root)
        if ".git" in relative.parts:
            continue
        if path.is_symlink() or getattr(path,"is_junction",lambda: False)():
            print(relative,"link excluded")
            failures+=1
            continue
        if path.is_dir():
            if path.name.lower() in BAD_DIR:
                print(relative,"excluded directory")
                failures+=1
            continue
        files+=1
        total+=path.stat().st_size
        problems=inspect(path,markers)
        if problems:
            print(relative,", ".join(sorted(problems)))
            failures+=1
    print(f"{root.name}: {files} files, {total} bytes, {failures} findings")
    return files>0 and not failures


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("paths",type=Path,nargs="+")
    ok=[audit(path) for path in parser.parse_args().paths]
    sys.exit(0 if all(ok) else 1)
