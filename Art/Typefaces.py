"""Fetch only the static open-licensed faces used by the lettering workshop."""
from pathlib import Path
from urllib.request import Request, urlopen
import argparse
import hashlib

BASE = "https://raw.githubusercontent.com/google/fonts/main/ofl/"
FACES = {
    "atkinsonhyperlegible": "AtkinsonHyperlegible-Regular.ttf",
    "ibmplexmono": "IBMPlexMono-Medium.ttf",
    "barlowcondensed": "BarlowCondensed-SemiBold.ttf",
}


def write_checked(path, content):
    if not path.exists():
        with path.open("xb") as file:
            file.write(content)
    if path.read_bytes() != content:
        raise IOError("Review source changes in " + path.name)


def load(path, source):
    if path.exists():
        data = path.read_bytes()
    else:
        request = Request(source, headers={"User-Agent": "Protisvit-Museum/1.0"})
        with urlopen(request, timeout=30) as reply:
            data = reply.read(950001)
    if len(data) > 950000:
        raise ValueError("Unexpected response size")
    if path.suffix == ".ttf":
        if len(data) < 28000 or data[:4] != bytes([0,1,0,0]):
            raise ValueError("Unexpected font format " + path.name)
    elif b"SIL OPEN FONT LICENSE Version 1.1" not in data:
        raise ValueError("Unexpected license " + path.name)
    write_checked(path, data)
    return hashlib.sha256(data).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    folder = parser.parse_args().folder
    folder.mkdir(parents=True, exist_ok=True)
    records = ["File,Source,SHA256"]
    for name, font in FACES.items():
        for remote, local in [("OFL.txt", "OFL-"+name+".txt"), (font, font)]:
            link = BASE + name + "/" + remote
            records.append(local + "," + link + "," + load(folder / local, link))
            print("Verified", local)
    write_checked(folder / "Typefaces.csv", ("\n".join(records) + "\n").encode("utf-8"))


if __name__ == "__main__":
    main()
