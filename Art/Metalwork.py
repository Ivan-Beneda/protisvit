"""Small offline geometry workshop, run inside Blender 5.3 with factory settings.

All coordinates are centimetres. X goes forward, Y to the right, Z upwards.
PBG1 carries indexed positions and per-corner normals and UVs to the local
Unreal import commandlet. The exported game needs only the baked static meshes.
"""
from pathlib import Path
from math import cos, sin, tau, pi, radians
from struct import Struct
import sys
import re
import bmesh
from mathutils import Vector, Euler, Quaternion

O = (0, 0, 0)
X = (1, 0, 0)
Y = (0, 1, 0)
Z = (0, 0, 1)
HEADER, POINT, FACE = Struct("<4s4I"), Struct("<3f"), Struct("<4I15f")


def axes(v):
    return Vector(v).normalized().to_track_quat("Z", "Y")


def rot(value):
    if isinstance(value, Quaternion):
        return value
    return Euler(tuple(map(radians, value)), "XYZ").to_quaternion()


def add(a, b):
    return Vector(a) + Vector(b)


def uv_box(p, n):
    x, y, z = p * .01
    if abs(n.z) >= max(abs(n.x), abs(n.y)):
        return x, y if n.z > 0 else -y
    if abs(n.x) > abs(n.y):
        return y if n.x < 0 else -y, -z
    return x if n.y > 0 else -x, -z


def checked_write(path, data, update=False):
    if path.exists():
        if path.read_bytes() == data:
            return
        if not update:
            raise FileExistsError("Use a fresh destination " + str(path.name))
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("wb" if update else "xb") as file:
        file.write(data)
    if path.read_bytes() != data:
        raise IOError("Write mismatch " + str(path.name))


class Work:
    def __init__(self):
        args = sys.argv[sys.argv.index("--") + 1:]
        self.directory = Path(args[0]).resolve()
        self.replace = "--rebuild" in args
        self.names = set()
        self.triangles = 0

    def save(self, name, model, nanite=False, detail=False):
        assert re.fullmatch("[A-Za-z][A-Za-z0-9_]{0,48}", name) and name not in self.names
        data = model.encode(int(nanite) | int(detail) << 1)
        checked_write(self.directory / (name + ".pbg"), data, self.replace)
        self.names.add(name)
        self.triangles += len(model.faces)
        print("PBG", name, len(model.points), len(model.faces), len(model.slots), flush=True)


class Model:
    def __init__(self):
        self.points = []
        self.faces = []
        self.slots = {}
        self.origin = Vector(O)
        self.rotation = Quaternion()

    def place(self, location=O, rotation=O):
        self.origin = Vector(location)
        self.rotation = rot(rotation)
        return self

    def append(self, other, location=O, rotation=O):
        basis = self.rotation @ rot(rotation)
        center = self.origin + self.rotation @ Vector(location)
        start = len(self.points)
        self.points.extend(center + basis @ p for p in other.points)
        names = list(other.slots)
        for group, triangle, normals, coords in other.faces:
            key = names[group]
            slot = self.slots.setdefault(key, len(self.slots))
            self.faces.append((slot, tuple(p + start for p in triangle),
                               tuple(basis @ n for n in normals), coords))

    def encode(self, flags):
        assert self.points and self.faces and self.slots and len(self.slots) <= 48
        data = bytearray(HEADER.pack(b"PBG1", len(self.points), len(self.faces), len(self.slots), flags))
        for key in self.slots:
            assert re.fullmatch("[A-Za-z][A-Za-z0-9_]{0,30}", key), key
            data += key.encode("ascii").ljust(32, b"\x00")
        for p in self.points:
            data += POINT.pack(*p)
        for slot, ids, normals, uv in self.faces:
            # Front-facing Unreal static mesh triangles run clockwise.
            data += FACE.pack(slot, ids[0], ids[2], ids[1], *normals[0], *normals[2], *normals[1],
                              *uv[0], *uv[2], *uv[1])
        return data

    def bm(self, bm, material, center=O, rotation=O, bevel=0, segments=2, smooth=0):
        center, rotation = Vector(center), rot(rotation)
        if bevel:
            edges = [e for e in bm.edges if e.is_manifold and e.calc_face_angle(0) > .40]
            if edges:
                bmesh.ops.bevel(bm, geom=edges, offset=bevel, segments=segments,
                                affect='EDGES', clamp_overlap=True, profile=.5)
        bm.normal_update()
        bm.verts.index_update()
        start = len(self.points)
        normals = []
        for v in bm.verts:
            p = center + rotation @ v.co
            self.points.append(self.origin + self.rotation @ p)
            # Weighted incident areas retain the broad machined planes.
            if smooth == 2:
                normal = sum((face.normal * max(.0001, face.calc_area()) ** .68
                              for face in v.link_faces), Vector(O)).normalized()
            else:
                normal = v.normal.copy()
            normals.append(self.rotation @ (rotation @ normal))
        group = self.slots.setdefault(material, len(self.slots))
        # Loop triangles preserve the normal field across triangulation.
        for loops in bm.calc_loop_triangles():
            vertices = [loop.vert for loop in loops]
            a, b, c = [v.co for v in vertices]
            if (b-a).cross(c-a).length_squared < 1e-14:
                continue
            normal = self.rotation @ (rotation @ loops[0].face.normal)
            ids = tuple(start+v.index for v in vertices)
            per_corner = tuple(normals[v.index] if smooth and normals[v.index].length > .1
                               else normal for v in vertices)
            if min(n.length for n in per_corner) < .1:
                continue
            coords = tuple(uv_box(self.points[i], normal) for i in ids)
            self.faces.append((group, ids, per_corner, coords))
        bm.free()

    def box(self, center, size, material="Body", bevel=0, rotation=O, segments=2):
        mesh = bmesh.new()
        bmesh.ops.create_cube(mesh, size=1)
        bmesh.ops.scale(mesh, vec=size, verts=list(mesh.verts))
        self.bm(mesh, material, center, rotation, bevel, segments, 2 if bevel else 0)

    def drum(self, center, axis, radius, length, material="Steel", bevel=0, sides=32, taper=None):
        mesh = bmesh.new()
        bmesh.ops.create_cone(mesh, cap_ends=True, cap_tris=False, segments=sides,
                             radius1=radius, radius2=radius if taper is None else taper, depth=length)
        self.bm(mesh, material, center, axes(axis), bevel, 2, 2 if bevel else 0)

    def rod(self, a, b, radius, material="Steel", sides=12, bevel=0, taper=None):
        a, b = Vector(a), Vector(b)
        if (b-a).length < .0001:
            return
        self.drum((a+b)*.5, b-a, radius, (b-a).length, material, bevel, sides, taper)

    def bar(self, a, b, width, depth, material="Steel", bevel=0):
        a, b = Vector(a), Vector(b)
        self.box((a+b)*.5, (width, depth, (b-a).length), material, bevel, axes(b-a))

    def sphere(self, center, radius, material="Steel", rotation=O, sides=24, rings=12):
        size = (radius,) * 3 if isinstance(radius, (int, float)) else radius
        mesh = bmesh.new()
        bmesh.ops.create_uvsphere(mesh, u_segments=sides, v_segments=rings, radius=1)
        bmesh.ops.scale(mesh, vec=size, verts=list(mesh.verts))
        self.bm(mesh, material, center, rotation, smooth=1)

    def custom(self, points, faces, material, uv=None, normals=None, smooth=False):
        start = len(self.points)
        v = [self.origin + self.rotation @ Vector(p) for p in points]
        self.points.extend(v)
        raw = []
        for face in faces:
            for j in range(1, len(face)-1):
                ids = (face[0], face[j], face[j+1])
                a, b, c = (v[i] for i in ids)
                n = (b-a).cross(c-a)
                if n.length_squared > 1e-13:
                    raw.append((ids, n.normalized()))
        if smooth and not normals:
            avg = [Vector(O) for _ in v]
            for ids, n in raw:
                for i in ids:
                    avg[i] += n
            avg = [q.normalized() for q in avg]
        elif normals:
            avg = [(self.rotation @ Vector(q)).normalized() for q in normals]
        else:
            avg = []
        group = self.slots.setdefault(material, len(self.slots))
        for ids, n in raw:
            per_corner = tuple(avg[i] if avg and avg[i].length > .1 else n for i in ids)
            coords = tuple(uv[i] if uv else uv_box(v[i], n) for i in ids)
            self.faces.append((group, tuple(start+i for i in ids), per_corner, coords))

    def panel(self, center, width, height, material="Print", rotation=O):
        # The front of a panel faces -X. UV origin is at the upper left.
        q = rot(rotation)
        p = Vector(center)
        pts = [p + q @ Vector((0, h*width, v*height))
               for h, v in ((-.5, .5), (.5, .5), (.5, -.5), (-.5, -.5))]
        self.custom(pts, [(0,1,2,3)], material, [(0,0),(1,0),(1,1),(0,1)])

    def tube(self, path, radius, material="Steel", sides=10, closed=False):
        centers = [Vector(v) for v in path]
        count = len(centers)
        assert count >= 2
        verts, normals, uv, faces = [], [], [], []
        tangent = None
        distance = 0
        for i, v in enumerate(centers):
            if i:
                distance += (v - centers[i-1]).length
            a = centers[i-1] if i or closed else v
            b = centers[(i+1) % count] if i+1 < count or closed else v
            direction = (b-a).normalized()
            if tangent is None or abs(tangent.dot(direction)) > .999:
                tangent = direction.orthogonal().normalized()
            tangent = (tangent - direction * direction.dot(tangent)).normalized()
            side = direction.cross(tangent)
            width = radius[i] if isinstance(radius, (list, tuple)) else radius
            for j in range(sides):
                angle = tau*j/sides
                normal = tangent*cos(angle) + side*sin(angle)
                verts.append(v + normal*width)
                normals.append(normal)
                uv.append((distance*.01, j/sides))
                if i+1 < count or closed:
                    k = (i+1) % count
                    n = (j+1) % sides
                    faces.append((i*sides+j, i*sides+n, k*sides+n, k*sides+j))
        self.custom(verts, faces, material, uv, normals)

    def hoop(self, center, axis, radius, wire, material="Steel", rings=48, sides=8,
             start=0, sweep=tau):
        basis = axes(axis)
        p = Vector(center)
        closed = abs(sweep - tau) < 1e-6
        points = [p + basis @ Vector((cos(start+sweep*i/rings)*radius,
                                       sin(start+sweep*i/rings)*radius, 0))
                  for i in range(rings + int(not closed))]
        self.tube(points, wire, material, sides, closed)

    def shell(self, center, axis, profile, material="Steel", sides=48, closed=True, smooth=False):
        # A lathe about the provided axis. Profile points are (axial distance,
        # outer radius), listed from back to front and then along the inside.
        basis = axes(axis)
        origin = Vector(center)
        verts, coords, faces = [], [], []
        for i, (distance, radius) in enumerate(profile):
            for j in range(sides):
                angle = tau*j/sides
                verts.append(origin + basis @ Vector((cos(angle)*radius, sin(angle)*radius, distance)))
                coords.append((distance*.01, j/sides))
                if i+1 < len(profile) or closed:
                    k = (i+1) % len(profile)
                    n = (j+1) % sides
                    faces.append((i*sides+j, i*sides+n, k*sides+n, k*sides+j))
        self.custom(verts, faces, material, coords, smooth=smooth)

    def ring(self, center, axis, radius, wall, length, material="Steel", sides=48):
        h = length*.5
        self.shell(center, axis, [(-h,radius),(h,radius),(h,radius-wall),(-h,radius-wall)], material, sides)
