"""Sanitize one editor trace. Only numeric frame samples and route markers leave the profile."""
from __future__ import annotations

import argparse
import csv
from decimal import Decimal
import hashlib
from pathlib import Path
import re
from statistics import median


TIMINGS = ("FrameTime", "GPUTime", "GameThreadTime", "RenderThreadTime")
MARKS = ("V6Step", "V6Room", "V6Live", "V6Marker", "V6Pictures")
NAMES = TIMINGS + MARKS


def require(ok, message):
    if not ok:
        raise ValueError(message)


def extract(profile: Path):
    # The Quick route includes the same six halls for both editor modes.
    with (profile / "Saved" / "Proof" / "Quick.csv").open("r", encoding="utf-8-sig") as proof:
        route = list(csv.DictReader(proof))
    end = route[-1]
    require(end["event"] == "PASS" and int(end["kills"]) == 37 and int(end["salon"]) == 6,
            "The route did not finish in hall six.")
    files = list(profile.rglob("Profile*.csv"))
    require(len(files) == 1, "Use a separate profile with exactly one CSV profile.")
    lines = files[0].read_text(encoding="utf-8-sig").splitlines()
    # Do not parse the metadata values or emit events, which may contain local paths.
    require(lines[-1].startswith("[HasHeaderRowAtEnd],1,"), "The CSV needs a closing header.")
    first, last = lines[0].split(","), lines[-2].split(",")
    require(last[:len(first)] == first, "Changed counter order.")
    require(all(last.count(field) == 1 for field in NAMES), "Missing or ambiguous timing column.")
    where = [last.index(field) for field in NAMES]
    result = []
    for line in lines[1:-2]:
        row = line.split(",")
        require(len(first) <= len(row) <= len(last) and len(row) > max(where), "Unexpected row width.")
        sample = tuple(row[i] for i in where)
        require(all(re.fullmatch(r"[0-9]{1,6}(?:\.[0-9]{1,8})?", val) for val in sample),
                "Only finite unsigned decimal fields are allowed.")
        if sample[4] == "0" and not result:
            continue
        require(int(sample[4]) == len(result) + 1 and 1 <= int(sample[5]) <= 6,
                "Nonconsecutive steps or missing hall.")
        require(set(sample[6:]) <= {"0", "1"} and 0 < float(sample[0]) <= 60_000,
                "Bad route marker or timing value.")
        result.append(sample)
    require(result and {row[5] for row in result} == set("123456"), "Missing a room.")
    require(len({row[8] for row in result}) == 1, "Mixed image settings.")
    pictures = result[0][8] == "1"
    images = list((profile / "Saved" / "Proof").glob("Quick*.png"))
    require(bool(images) == pictures and any(r[7] == "1" for r in result), "No matching image evidence.")
    return result


def collect(profile: Path, dest: Path):
    rows = extract(profile)
    checked = [Decimal(r[0]) for r in rows]
    marked = [Decimal(r[0]) for r in rows if r[7] == "1"]
    data = ("\n".join([",".join(NAMES)] + [",".join(row) for row in rows]) + "\n").encode("ascii")
    require(dest.suffix.lower() == ".csv" and not dest.is_relative_to(profile),
            "Use an unused CSV file outside the editor profile.")
    with dest.open("xb") as file:
        file.write(data)
    require(dest.read_bytes() == data, "Read-back failed.")
    print("frames", len(rows), "screenshots", rows[0][8], "markers", len(marked),
          "median_ms", median(checked), "p99_ms", sorted(checked)[(len(checked)*99+99)//100-1],
          "marked_median_ms", median(marked), "total_ms", sum(checked))
    print("sha256", hashlib.sha256(data).hexdigest())


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("profile", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    collect(args.profile.resolve(strict=True), args.output.resolve())
