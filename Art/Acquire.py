"""Fetch only the selected CC0 material maps, never executable content.

Run manually from a clean working copy to rebuild the surface library. The game
never contacts the network. The public Poly Haven API requires a unique client
identifier. Reference https://polyhaven.com/our-api and https://polyhaven.com/license.
"""
from pathlib import Path
from urllib.request import Request, urlopen
from urllib.parse import urlparse
import argparse
import csv
import hashlib
import io
import json
import time

CLIENT = "Protisvit-Museum/1.0 (optical action game material workshop)"
SURFACES = {
    "Vienna": "marble_01",
    "Stone": "precast_concrete_wall",
    "Casting": "concrete_wall_007",
    "Chips": "terrazzo_tiles",
    "Veneer": "oak_veneer_01",
    "Granite": "granite_tile_02",
    "Inlay": "herringbone_parquet",
    "Bark": "bark_platanus",
    "Plate": "metal_plate",
    "Asphalt": "asphalt_02",
    "Ground": "farm_soil",
    "Plaster": "painted_plaster_wall",
}
SKIES = {
    "Evening": "belfast_sunset_puresky",
    "Storm": "kloofendal_overcast_puresky",
}


def get(url, maximum=8_000_000):
    host = urlparse(url)
    if host.scheme != "https" or host.hostname not in ("api.polyhaven.com", "dl.polyhaven.org"):
        raise ValueError("Unexpected source domain")
    for attempt in range(3):
        try:
            request = Request(url, headers={"User-Agent": CLIENT})
            with urlopen(request, timeout=50) as result:
                data = result.read(maximum + 1)
            if len(data) > maximum:
                raise ValueError("Response exceeds the expected size")
            return data
        except OSError:
            if attempt == 2:
                raise
            time.sleep(2 * (attempt + 1))


def api(path):
    return json.loads(get("https://api.polyhaven.com/" + path))


def obtain(folder, filename, info):
    target = folder / filename
    length = int(info["size"])
    if length <= 0 or length > 16 * 1024**2:
        raise ValueError("Unexpected asset size")
    data = target.read_bytes() if target.exists() else get(info["url"], length)
    signature = b"#?" if filename.endswith(".hdr") else b"\xff\xd8\xff"
    if len(data) != length or not data.startswith(signature):
        raise ValueError("Unexpected image type " + filename)
    if hashlib.md5(data, usedforsecurity=False).hexdigest() != info["md5"]:
        raise ValueError("Source checksum differs for " + filename)
    if not target.exists():
        with target.open("xb") as file:
            file.write(data)
    if target.read_bytes() != data:
        raise ValueError("Incomplete write")
    return hashlib.sha256(data).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path, help="Local workshop input directory")
    args = parser.parse_args()
    args.folder.mkdir(parents=True, exist_ok=True)
    records = []
    for assets, kind in ((SURFACES, "textures"), (SKIES, "hdris")):
        catalog = api("assets?t=" + kind)
        for label, asset in assets.items():
            entry = catalog[asset]
            author = " & ".join(entry["authors"].keys())
            files = api("files/" + asset)
            wanted = ({"Color": "Diffuse", "Normal": "nor_dx", "Mask": "arm"}
                      if kind == "textures" else {"Sky": "hdri"})
            for purpose, channel in wanted.items():
                if channel not in files:
                    if channel == "nor_dx":
                        continue
                    if channel == "arm":
                        channel = "Rough"
                        purpose = "Rough"
                scale = "2k" if kind == "hdris" else "1k"
                extension = "hdr" if kind == "hdris" else "jpg"
                info = files[channel][scale][extension]
                filename = f"{label}_{purpose}.{extension}"
                digest = obtain(args.folder, filename, info)
                records.append([filename, "https://polyhaven.com/a/" + asset, author, "CC0",
                                channel, scale, digest])
                print(filename, info["size"], flush=True)
    result = io.StringIO(newline="")
    writer = csv.writer(result, lineterminator="\n")
    writer.writerow(["Source", "Reference", "Authors", "License", "Map", "Size", "SHA256"])
    writer.writerows(records)
    data = result.getvalue().encode("utf-8")
    index = args.folder / "Materials.csv"
    if not index.exists():
        with index.open("xb") as destination:
            destination.write(data)
    if index.read_bytes() != data:
        raise ValueError("Review updated source metadata")
    print("Verified", len(records), "maps")


if __name__ == "__main__":
    main()
