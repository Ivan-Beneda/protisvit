"""Validate original workshop inputs against the recorded release provenance."""
from pathlib import Path
from struct import Struct
import argparse
import csv
import hashlib
import math
import re

SOURCE=Path(__file__).resolve().parents[1]
HEADER,POS,TRI=Struct("<4s4I"),Struct("<3f"),Struct("<4I15f")


def inspect(path):
    raw=path.read_bytes()
    magic,vertices,triangles,slots,flags=HEADER.unpack_from(raw)
    if magic!=b"PBG1" or not 1<=slots<=48 or not vertices or not triangles or flags>3:
        raise ValueError(f"{path.name} header")
    start=HEADER.size+slots*32
    faces=start+vertices*POS.size
    if len(raw)!=faces+triangles*TRI.size:
        raise ValueError(f"{path.name} length")
    for offset in range(HEADER.size,start,32):
        key=raw[offset:offset+32].rstrip(b"\0")
        if not re.fullmatch(rb"[A-Za-z][A-Za-z0-9_]{0,30}",key):
            raise ValueError(f"{path.name} material slot")
    for point in POS.iter_unpack(memoryview(raw)[start:faces]):
        if not all(math.isfinite(x) and abs(x)<200000 for x in point):
            raise ValueError(f"{path.name} position")
    for face in TRI.iter_unpack(memoryview(raw)[faces:]):
        if face[0]>=slots or max(face[1:4])>=vertices or len(set(face[1:4]))!=3:
            raise ValueError(f"{path.name} topology")
        if not all(map(math.isfinite,face[4:])):
            raise ValueError(f"{path.name} non-finite corner attribute")
        for i in (4,7,10):
            if math.hypot(*face[i:i+3])<.0001:
                raise ValueError(f"{path.name} invalid normal")
    return vertices,triangles,bool(flags&1)


def verify(work):
    count=0
    for table,directory,column in (("Materials.csv","Textures","Source"),("Typefaces.csv","Fonts","File")):
        path=SOURCE/"Notices"/table
        with path.open(encoding="utf-8",newline="") as stream:
            for row in csv.DictReader(stream):
                name=row[column]
                if Path(name).name!=name:
                    raise ValueError("Invalid source name")
                with (work/directory/name).open("rb") as file:
                    digest=hashlib.file_digest(file,"sha256").hexdigest()
                if digest!=row["SHA256"]:
                    raise ValueError(f"Source changed. Review {name} before using it.")
                count+=1
    print(f"Verified {count} map, font and license digests")
    if count!=44:
        raise ValueError("Source count changed")
    if (work/"Glyphs.h").read_bytes()!=(SOURCE/"Source/Protisvit/Glyphs.h").read_bytes():
        raise ValueError("Review typography metrics")
    meshes=sorted((work/"Meshes").glob("*.pbg"))
    totals=[0,0,0]
    for path in meshes:
        values=inspect(path)
        totals=[a+b for a,b in zip(totals,values)]
    art=[p for p in (work/"Textures").iterdir() if p.suffix.lower() in (".png",".jpg",".hdr")]
    print(f"{len(art)} textures, {len(meshes)} meshes, {totals[0]} input vertices, "
          f"{totals[1]} source triangles, {totals[2]} models requesting Nanite")
    if len(meshes)!=52 or len(art)!=85:
        raise ValueError("Unexpected number of inputs")


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("work",type=Path)
    verify(parser.parse_args().work)
