"""Produce a small, dependency-free figure directly from the first matched run."""
import csv
from pathlib import Path

root = Path(__file__).resolve().parents[1] / "Docs" / "Timings"


def samples(stem):
    with (root / (stem + ".csv")).open(encoding="ascii") as f:
        return list(csv.DictReader(f))[211:286]


front, back = samples("image-a"), samples("clean-a")
out = ['''<svg xmlns="http://www.w3.org/2000/svg" width="1140" height="510" viewBox="0 0 1140 510" role="img" aria-labelledby="heading detail">
<title id="heading">Same atrium, different capture settings</title>
<desc id="detail">In pair A the three image requests at steps 248, 251 and 267 each took over 180 milliseconds. With images off these frames finished in less than ten milliseconds.</desc>
<rect width="1140" height="510" fill="#faf7ec"/>
<g fill="#152b2d" font-family="Arial,sans-serif">
<text x="44" y="46" font-size="16" letter-spacing="3" font-weight="bold">PROTISVIT   /   01   ATRIUM</text>
<text x="44" y="97" font-weight="bold" font-size="34">The cost of taking a screenshot</text>
<text x="44" y="132" font-size="18">Frame time in milliseconds  ·  Pair A  ·  Steps 212–286</text>
<path stroke="#b04022" stroke-width="5" d="M804 70h38"/>
<text x="854" y="76" font-size="18">Save PNGs</text>
<path stroke="#006a79" stroke-width="4" d="M804 107h38"/>
<text x="854" y="113" font-size="18">Skip PNGs</text>''']


def x(index):
    return 102 + index * 13.1


def y(time):
    return 422 - 1.18 * float(time)


for n in (0, 50, 100, 150, 200):
    offset = y(n)
    out.append(f'<path d="M94 {offset:.2f}H1080" stroke="#cbcfc4"/>')
    out.append(f'<text x="80" y="{offset+6:.2f}" text-anchor="end" font-size="16">{n}</text>')
for i in range(0, len(front), 10):
    out.append(f'<text x="{x(i):.2f}" y="451" font-size="16" text-anchor="middle">{i+212}</text>')
for series, color in [(front, "#b04022"), (back, "#006a79")]:
    points = " ".join(f'{x(i):.2f},{y(row["FrameTime"]):.2f}' for i, row in enumerate(series))
    out.append(f'<polyline points="{points}" stroke="{color}" stroke-width="2.6" fill="none" stroke-linejoin="round"/>')
    for i, row in enumerate(series):
        if row["V6Marker"] == "1":
            out.append(f'<circle cx="{x(i):.2f}" cy="{y(row["FrameTime"]):.2f}" r="5" fill="{color}"/>')
            if series is front:
                out.append(f'<text x="{x(i):.2f}" y="{y(row["FrameTime"])-14:.2f}" text-anchor="middle" fill="#8a2c15" font-size="16">{row["V6Step"]}</text>')
out.append('<text x="44" y="491" font-size="16">UE 5.9  ·  High  ·  1600 × 900  ·  Offscreen editor run  ·  28 December 2026</text>\n</g>\n</svg>\n')
figure = "\n".join(out).encode("utf-8")
path = root / "atrium.svg"
if path.exists():
    if path.read_bytes() != figure:
        raise ValueError("Current figure differs from the measurements.")
else:
    with path.open("xb") as file:
        file.write(figure)
if path.read_bytes() != figure:
    raise ValueError("Read-back failed.")
print("Atrium figure verified.")
