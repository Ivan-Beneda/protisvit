"""Shared inspection surfaces, section primitives and sky shell."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).parent))
from Metalwork import *

export = Work()


cube = Model()
cube.box(O, (100, 100, 100))
export.save("Block", cube)
rounded = Model()
rounded.box(O, (100, 100, 100), bevel=.65)
export.save("Stone", rounded)
small = Model()
small.box(O, (100, 100, 100), bevel=4.5, segments=3)
export.save("Case", small, detail=True)

panel = Model()
panel.panel(O, 100, 100)
export.save("Print", panel, detail=True)

post = Model()
post.drum(O, Z, 50, 100, bevel=.9, sides=32)
export.save("Post", post)

wire = Model()
wire.drum(O, Z, 50, 100, sides=10)
export.save("Wire", wire, detail=True)

sphere = Model()
sphere.sphere(O, 50, sides=32, rings=20)
export.save("Drop", sphere, detail=True)

disc = Model()
disc.drum(O, -Vector(X), 50, 100, bevel=.45, sides=32)
export.save("Disc", disc, detail=True)

# Interior face, longitudinal unwrap with duplicate meridian.
sky = Model()
p, uv, faces = [], [], []
m,n = 96,48
for j in range(n+1):
    phi = (j / n - .5) * (pi - .00005)
    for i in range(m+1):
        angle = tau*i/m
        p.append((100*cos(phi)*cos(angle), 100*cos(phi)*sin(angle), 100*sin(phi)))
        uv.append((i/m, 1-j/n))
        if i < m and j < n:
            k = j*(m+1)+i
            faces.append((k,k+m+1,k+m+2,k+1))
sky.custom(p, faces, "Sky", uv)
export.save("Horizon", sky, detail=True)

# Offset radial band with a thin strip of copper and a glowing inner filament.
for name, radius, width in [("FocalMark", 83, 2.4), ("Well", 220, 4)]:
    mark = Model()
    for i in range(4):
        t = i*pi/2
        mark.hoop((0,0,.24), Z, radius, width/3, "Brass", 28, 8, t+.12, pi/2-.24)
        mark.hoop((0,0,.32), Z, radius-3, width/4, "Pilot", 28, 8, t+.22, pi/2-.44)
        for j in range(7):
            a = t+(j-3)*.035
            length = 11 if j == 3 else 4 if j%2 else 2
            mark.box((cos(a)*(radius-length*.5), sin(a)*(radius-length*.5), .21),
                     (length, 1.5 if j == 3 else .65, .35), "Pilot", 0, (0,0,a*180/pi))
    export.save(name, mark, detail=True)
