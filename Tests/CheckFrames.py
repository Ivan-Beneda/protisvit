"""Verify the six measured exports and compare the same 41 marked simulation steps."""
from csv import DictReader
from decimal import Decimal
from pathlib import Path
from statistics import median

from ReviewFrames import NAMES, require


def report():
    baseline = None
    samples = []
    folder = Path(__file__).resolve().parents[1] / "Docs" / "Timings"
    for letter in "abc":
        for tag in ("image", "clean"):
            name = f"{tag}-{letter}.csv"
            with (folder / name).open(encoding="ascii", newline="") as file:
                reader = DictReader(file)
                require(tuple(reader.fieldnames) == NAMES, "Unexpected columns.")
                rows = list(reader)
            require(len(rows) == 3178, name)
            steps = []
            clocks = []
            marked = []
            for n, row in enumerate(rows, 1):
                require(len(row) == len(NAMES), "Extra fields.")
                for field in NAMES[:4]:
                    value = Decimal(row[field])
                    require(value.is_finite() and 0 <= value <= 60000, "Invalid sample.")
                require(row["V6Step"] == str(n), "Step gap.")
                require(row["V6Pictures"] == str(int(tag == "image")), "Unexpected setting.")
                require(1 <= int(row["V6Room"]) <= 6, "Unexpected hall.")
                require(row["V6Marker"] in ("0", "1") and row["V6Live"] in ("0", "1"),
                        "Unknown state.")
                steps.append(tuple(row[key] for key in NAMES[4:8]))
                frame = Decimal(row["FrameTime"])
                require(frame > 0, "Empty frame.")
                clocks.append(frame)
                if row["V6Marker"] == "1":
                    marked.append(frame)
            require(len(marked) == 41, "Changed route.")
            if baseline is None:
                baseline = steps
            require(steps == baseline, "Misaligned samples.")
            p99 = sorted(clocks)[(99 * len(clocks) + 99) // 100 - 1]
            over = sum(60 * t > 1000 for t in marked)
            samples.append((tag, over))
            print(name, "median", median(clocks), "P99", p99, "marked median", median(marked),
                  "marked over budget", over, "elapsed ms", sum(clocks))
    for mode in ("image", "clean"):
        over = sum(count for tag, count in samples if tag == mode)
        print(mode, over, "of 123 marked samples over 1000/60 ms")
        require(over == (123 if mode == "image" else 1), "Reference changed.")


if __name__ == "__main__":
    report()
