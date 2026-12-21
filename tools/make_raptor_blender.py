"""Raptor starfighter: procedural model for Blender 4.x -> player_raptor.glb

Run:  blender -b -P build_raptor.py          (or open in the Text Editor and Run Script)
Axes in Blender: nose +Y, up +Z, right +X. No external assets.
Fantasy FX are separate FX_* objects with a 2 s looping animation; add bloom in the game engine.
"""
import math
import os
import sys

import bpy    # must precede bmesh when run via the pip 'bpy' module
import bmesh
from mathutils import Matrix, Vector

EXPORT_YUP = False      # True = standard glTF (Y-up). False = keep raw Z-up coordinates in the file.
FANTASY_FX = True   # engine plumes, energy rings, runes, crystals (FX_* objects)
BAKE_AO = True         # bake a separate occlusion map into the shared UV atlas
AO_SIZE = 1024
AO_SAMPLES = 24


def out_dir():
    if bpy.data.filepath:
        return os.path.dirname(bpy.data.filepath)
    f = globals().get("__file__", "")
    return os.path.dirname(os.path.abspath(f)) if f and os.path.exists(f) else os.getcwd()


OUT = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "assets", "models", "player_raptor.glb")

# ------------------------------------------------------------------ materials
def lin(hexcode):
    def c(v):
        v /= 255.0
        return v / 12.92 if v <= 0.04045 else ((v + 0.055) / 1.055) ** 2.4
    h = hexcode.lstrip("#")
    return tuple(c(int(h[i:i + 2], 16)) for i in (0, 2, 4)) + (1.0,)


# name: (colour, metallic, roughness, emission strength)
MATS = {
    "Armor_Light": ("#91A9C0", 0.80, 0.34, 0),
    "Armor_Mid":   ("#566B82", 0.82, 0.36, 0),
    "Armor_Shade": ("#39495D", 0.82, 0.38, 0),
    "Armor_Deep":  ("#202936", 0.85, 0.40, 0),
    "Metal_Dark":  ("#101722", 0.90, 0.30, 0),
    "Recess":      ("#080E18", 0.75, 0.45, 0),
    "Bevel_Hi":    ("#D1E1F0", 0.90, 0.26, 0),
    "Glass":       ("#1979B5", 0.00, 0.05, 0),
    "Glow_Cyan":   ("#42BBEE", 0.00, 0.40, 2.5),
    "Glow_Core":   ("#96E1FF", 0.00, 0.40, 6.0),
}


def make_material(name):
    col, metal, rough, emit = MATS[name]
    m = bpy.data.materials.get("Raptor_" + name) or bpy.data.materials.new("Raptor_" + name)
    m.use_nodes = True
    nt = m.node_tree
    nt.nodes.clear()
    out = nt.nodes.new("ShaderNodeOutputMaterial")
    b = nt.nodes.new("ShaderNodeBsdfPrincipled")
    nt.links.new(b.outputs["BSDF"], out.inputs["Surface"])
    b.inputs["Base Color"].default_value = lin(col)
    b.inputs["Metallic"].default_value = metal
    b.inputs["Roughness"].default_value = rough
    if emit:
        b.inputs["Base Color"].default_value = lin("#103B60")
        b.inputs["Emission Color"].default_value = lin(col)
        b.inputs["Emission Strength"].default_value = emit
    if name == "Glass":
        vc = nt.nodes.new("ShaderNodeVertexColor")   # exports as COLOR_0
        vc.layer_name = "Col"
        nt.links.new(vc.outputs["Color"], b.inputs["Base Color"])
        b.inputs["Alpha"].default_value = 0.85
        m.surface_render_method = "BLENDED"
    m.use_backface_culling = True
    return m


# ------------------------------------------------------------------ mesh accumulation
OBJECTS = ["Hull", "Canopy_Glass", "Canopy_Frame", "Wing_L", "Wing_R", "Pod_L", "Pod_R",
           "Nozzle_L", "Nozzle_R", "Fin_L", "Fin_R", "Lamps", "Greebles"]
DATA = {n: {"v": [], "f": [], "m": [], "flat": []} for n in OBJECTS}
MATLIST = list(MATS)


def emit(obj, verts, faces, mats, flat=False):
    d = DATA[obj]
    off = len(d["v"])
    d["v"].extend(verts)
    for f, m in zip(faces, mats):
        d["f"].append([i + off for i in f])
        d["m"].append(MATLIST.index(m))
        d["flat"].append(flat)


def part(obj, verts, faces, mats, bevel=0.0, mirror=None, flat=False):
    """Make one closed shell, fix normals, chamfer hard edges, store it.
    mirror: None = single part, str = object that receives the X-mirrored copy."""
    if isinstance(mats, str):
        mats = [mats] * len(faces)
    bm = bmesh.new()
    bv = [bm.verts.new(v) for v in verts]
    for f, m in zip(faces, mats):
        face = bm.faces.new([bv[i] for i in f])
        face.material_index = MATLIST.index(m)
    bm.normal_update()
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    if bevel:
        hard = [e for e in bm.edges if len(e.link_faces) == 2
                and e.calc_face_angle(0) > math.radians(38)]
        bmesh.ops.bevel(bm, geom=hard, offset=bevel, segments=1, profile=0.5,
                        affect="EDGES", clamp_overlap=True)
    bm.verts.index_update()
    vs = [v.co.copy() for v in bm.verts]
    fs = [[v.index for v in f.verts] for f in bm.faces]
    ms = [MATLIST[f.material_index] for f in bm.faces]
    bm.free()
    emit(obj, vs, fs, ms, flat)
    if mirror:
        emit(mirror, [Vector((-v.x, v.y, v.z)) for v in vs], [f[::-1] for f in fs], ms, flat)


# ------------------------------------------------------------------ primitives
def loft(rings, cap0=True, cap1=True):
    n = len(rings[0])
    verts = [Vector(p) for r in rings for p in r]
    faces = []
    for i in range(len(rings) - 1):
        for j in range(n):
            a, b = i * n + j, i * n + (j + 1) % n
            faces.append([a, b, b + n, a + n])
    if cap0:
        faces.append(list(range(n))[::-1])
    if cap1:
        faces.append([(len(rings) - 1) * n + j for j in range(n)])
    return verts, faces


def prism(outline, zfn, lift, thick):
    """Extrude an (x, y) outline that follows a height function."""
    top = [(x, y, zfn(x, y) + lift) for x, y in outline]
    bot = [(x, y, zfn(x, y) + lift - thick) for x, y in outline]
    return loft([bot, top])


def plate(obj, rows, zfn, lift, thick, mat, cols=3, bevel=0.004, mirror=None):
    """Armour plate as a quad grid that conforms to a surface. rows = [(y, x_inner, x_outer)]."""
    nr, nc = len(rows), cols + 1
    verts = []
    for dz in (lift, lift - thick):
        for y, x0, x1 in rows:
            for c in range(nc):
                x = x0 + (x1 - x0) * c / cols
                verts.append(Vector((x, y, zfn(x, y) + dz)))
    B = nr * nc
    faces = []
    for r in range(nr - 1):
        for c in range(cols):
            a = r * nc + c
            faces.append([a, a + 1, a + nc + 1, a + nc])
            faces.append([B + a, B + a + nc, B + a + nc + 1, B + a + 1])
    rim = ([c for c in range(nc)] + [r * nc + cols for r in range(1, nr)]
           + [(nr - 1) * nc + c for c in range(cols - 1, -1, -1)]
           + [r * nc for r in range(nr - 2, 0, -1)])
    for i, a in enumerate(rim):
        b = rim[(i + 1) % len(rim)]
        faces.append([a, b, B + b, B + a])
    part(obj, verts, faces, mat, bevel=bevel, mirror=mirror)


def box(obj, c, size, mat, rot=None, bevel=0.003, mirror=None):
    hx, hy, hz = (s / 2 for s in size)
    R = rot or Matrix.Identity(3)
    c = Vector(c)
    rings = [[c + R @ Vector((x, y, z)) for x, y in ((-hx, -hy), (hx, -hy), (hx, hy), (-hx, hy))]
             for z in (-hz, hz)]
    v, f = loft(rings)
    part(obj, v, f, mat, bevel=min(bevel, min(size) * 0.25), mirror=mirror)


def rod(obj, pts, r, mat, sides=6, mirror=None, taper=1.0):
    pts = [Vector(p) for p in pts]
    rings = []
    for i, p in enumerate(pts):
        t = (pts[min(i + 1, len(pts) - 1)] - pts[max(i - 1, 0)]).normalized()
        u = t.orthogonal().normalized() if not rings else (u - t * u.dot(t)).normalized()
        w = t.cross(u)
        rr = r * (1 + (taper - 1) * i / (len(pts) - 1))
        rings.append([p + (u * math.cos(a) + w * math.sin(a)) * rr
                      for a in (2 * math.pi * k / sides for k in range(sides))])
    v, f = loft(rings)
    part(obj, v, f, mat, mirror=mirror)


def rivet(obj, x, y, z, r=0.0065, mirror=None, mat="Bevel_Hi"):
    rings = [[(x + rr * math.cos(k * math.pi / 3), y + rr * math.sin(k * math.pi / 3), z + dz)
              for k in range(6)] for rr, dz in ((r, -0.003), (r, 0.002), (r * 0.6, 0.0045))]
    v, f = loft(rings)
    part(obj, v, f, mat, mirror=mirror)


def interp(table, t):
    if t <= table[0][0]:
        return table[0][1]
    for (a, va), (b, vb) in zip(table, table[1:]):
        if t <= b:
            return va + (vb - va) * (t - a) / (b - a)
    return table[-1][1]


# ------------------------------------------------------------------ HULL
HW = [(-0.80, 0.205), (-0.62, 0.245), (-0.32, 0.240), (0.00, 0.185), (0.30, 0.125),
      (0.55, 0.080), (0.78, 0.045), (1.05, 0.003)]          # half width along y
HH = [(-0.80, 0.070), (-0.60, 0.092), (-0.20, 0.098), (0.10, 0.090), (0.35, 0.072),
      (0.60, 0.050), (0.80, 0.033), (1.05, 0.003)]          # top height along y
TOP = [(0.0, 1.00), (0.35, 0.88), (0.75, 0.55), (1.0, 0.10)]


def hull_z(x, y):
    w = interp(HW, y)
    return interp(HH, y) * interp(TOP, min(abs(x) / w, 1.0))


def build_hull():
    stations = [-0.80, -0.74, -0.62, -0.47, -0.32, -0.16, 0.0, 0.10, 0.20, 0.30, 0.42,
                0.55, 0.66, 0.78, 0.90, 0.98, 1.05]
    rings = []
    for y in stations:
        w, h = interp(HW, y), interp(HH, y)
        half = [(w * u, h * k) for u, k in TOP] + [(w * 0.93, -h * 0.22), (w * 0.55, -h * 0.68)]
        ring = [(x, y, z) for x, z in half] + [(0, y, -h * 0.75)]
        ring += [(-x, y, z) for x, z in reversed(half[1:])]
        rings.append(ring)
    v, f = loft(rings)
    n = len(rings[0])
    seg = ["Armor_Mid", "Armor_Mid", "Armor_Shade", "Bevel_Hi", "Armor_Deep", "Armor_Deep"]
    seg += seg[::-1]
    mats = [seg[j] for _ in range(len(rings) - 1) for j in range(n)] + ["Metal_Dark"] * 2
    part("Hull", v, f, mats, bevel=0.003)

    # nose: central ridge and layered armour steps
    for y0, y1 in ((0.50, 0.70), (0.71, 0.88), (0.89, 1.00)):
        rod("Hull", [(0, y0, hull_z(0, y0) - 0.001), (0, y1, hull_z(0, y1) - 0.001)],
            0.0065, "Bevel_Hi", sides=4)
    for ya, yb, lift, mat in ((0.50, 0.64, 0.010, "Armor_Light"), (0.62, 0.76, 0.007, "Armor_Mid"),
                              (0.78, 0.90, 0.006, "Armor_Light")):
        rows = [(y, 0.010, interp(HW, y) * 0.74) for y in (ya, (ya + yb) / 2, yb)]
        rows[0] = (ya + 0.025, 0.010, rows[0][2])
        for s in (1,):
            plate("Hull", rows, hull_z, lift, 0.013, mat, cols=2, mirror="Hull")

    # intake slots: raised lip, dark floor and two inner vanes
    xi, y0, y1 = 0.038, 0.425, 0.495
    plate("Hull", [(y0, xi - 0.012, xi + 0.012), (y1, xi - 0.008, xi + 0.008)],
          hull_z, 0.003, 0.012, "Recess", cols=1, bevel=0.001, mirror="Hull")
    for dx in (-0.0155, 0.0155):
        plate("Hull", [(y0 - 0.006, xi + dx - 0.004, xi + dx + 0.004),
                       (y1 + 0.006, xi + dx * 0.75 - 0.004, xi + dx * 0.75 + 0.004)],
              hull_z, 0.016, 0.02, "Bevel_Hi", cols=1, bevel=0.002, mirror="Hull")
    for y in (0.445, 0.470):
        box("Hull", (xi, y, hull_z(xi, y) + 0.006), (0.022, 0.005, 0.005), "Metal_Dark",
            mirror="Hull")

    # side armour: two overlapping stepped plates, bolts
    def edge(y, k):
        return interp(HW, y) * k
    for ys, lift, mat in (((0.14, 0.00, -0.17), 0.010, "Armor_Light"),
                          ((-0.14, -0.30, -0.46), 0.015, "Armor_Mid")):
        rows = [(y, edge(y, 0.66), edge(y, 0.95)) for y in ys]
        plate("Hull", rows, hull_z, lift, 0.018, mat, cols=2, mirror="Hull")
        for y in (ys[0] - 0.025, ys[1], ys[2] + 0.025):
            x = edge(y, 0.87)
            rivet("Hull", x, y, hull_z(x, y) + lift, mirror="Hull")
    # forward cheek plates beside the canopy
    rows = [(y, edge(y, 0.72), edge(y, 0.96)) for y in (0.44, 0.30, 0.16)]
    plate("Hull", rows, hull_z, 0.008, 0.015, "Armor_Shade", cols=1, mirror="Hull")

    # raised spine with chevrons
    plate("Hull", [(y, -0.040, 0.040) for y in (0.085, -0.10, -0.30, -0.50, -0.66)],
          lambda x, y: hull_z(0, y), 0.016, 0.03, "Armor_Deep", cols=1, bevel=0.007)
    for i, y in enumerate((0.04, -0.12, -0.28)):
        z = hull_z(0, y) + 0.016
        out = [(0, y + 0.045), (0.058, y - 0.025), (0.058, y - 0.085), (0, y - 0.020),
               (-0.058, y - 0.085), (-0.058, y - 0.025)]
        v, f = prism(out, lambda x, y_: z + 0.002 * i, 0.012, 0.022)
        part("Hull", v, f, "Armor_Light" if i != 1 else "Armor_Mid", bevel=0.004)
        for sx in (-0.046, 0.046):
            rivet("Hull", sx, y - 0.048, z + 0.002 * i + 0.012, r=0.0055)

    # spine slit (rails + recessed lamp)
    z = hull_z(0, -0.50) + 0.016
    box("Lamps", (0, -0.50, z + 0.001), (0.011, 0.17, 0.006), "Glow_Cyan", bevel=0.002)
    for sx in (-0.014, 0.014):
        box("Hull", (sx, -0.50, z + 0.005), (0.013, 0.19, 0.016), "Metal_Dark")
    for y in (-0.405, -0.595):
        box("Hull", (0, y, z + 0.005), (0.041, 0.014, 0.016), "Metal_Dark")

    # vent blocks: walls around a dark floor, four slats each side
    xa, xb, ya, yb = 0.056, 0.128, -0.245, -0.085
    xm, ym = (xa + xb) / 2, (ya + yb) / 2
    z = max(hull_z(xa, ym), hull_z(xb, ym)) + 0.004
    for s in (1, -1):
        box("Hull", (s * xm, ym, z - 0.006), (xb - xa, yb - ya, 0.012), "Recess", bevel=0.001)
        for x in (xa, xb):
            box("Hull", (s * x, ym, z + 0.001), (0.011, yb - ya + 0.011, 0.040), "Armor_Mid")
        for y in (ya, yb):
            box("Hull", (s * xm, y, z + 0.001), (xb - xa - 0.011, 0.011, 0.040), "Armor_Mid")
        for k in range(4):
            y = ya + 0.026 + k * 0.036
            tilt = Matrix.Rotation(math.radians(28), 3, "X")
            box("Lamps", (s * xm, y, z + 0.006), (xb - xa - 0.018, 0.014, 0.005),
                "Glow_Cyan", rot=tilt, bevel=0.0012)
            box("Hull", (s * xm, y + 0.010, z + 0.011), (xb - xa - 0.012, 0.014, 0.005),
                "Metal_Dark", rot=tilt, bevel=0.0012)

    # round-cornered rear hatches
    def rounded_rows(ya, yb, xa, xb, r):
        rows = []
        for y, inset in ((yb, r), (yb - r * 0.3, r * 0.3), (yb - r, 0), (ya + r, 0),
                         (ya + r * 0.3, r * 0.3), (ya, r)):
            rows.append((y, xa + inset, xb - inset))
        return rows
    plate("Hull", rounded_rows(-0.70, -0.49, 0.050, 0.180, 0.035), hull_z, 0.008, 0.02,
          "Metal_Dark", cols=3, bevel=0.002, mirror="Hull")
    plate("Hull", rounded_rows(-0.688, -0.502, 0.061, 0.169, 0.028), hull_z, 0.015, 0.012,
          "Armor_Light", cols=3, mirror="Hull")
    for x, y in ((0.075, -0.52), (0.155, -0.52), (0.075, -0.67), (0.155, -0.67)):
        rivet("Hull", x, y, hull_z(x, y) + 0.015, mirror="Hull")
    box("Hull", (0.115, -0.595, hull_z(0.115, -0.595) + 0.018), (0.035, 0.012, 0.008),
        "Metal_Dark", mirror="Hull")


# ------------------------------------------------------------------ CANOPY
def build_canopy():
    outline = [(0, 0.485), (0.060, 0.345), (0.052, 0.200), (0, 0.118), (-0.052, 0.200),
               (-0.060, 0.345)]
    cy = 0.30
    zc = lambda y: hull_z(0, y) + 0.018

    def scaled(k):
        return [(x * k, cy + (y - cy) * k) for x, y in outline]

    # raised bolted frame: closed annular ring
    rings = []
    for k, dz in ((1.40, -0.040), (1.36, -0.004), (1.22, 0.014), (1.04, 0.014), (0.97, -0.002),
                  (0.97, -0.040)):
        rings.append([(x, y, zc(y) + dz) for x, y in scaled(k)])
    rings.append(rings[0])
    v, f = loft(rings, cap0=False, cap1=False)
    bm = bmesh.new()
    bv = [bm.verts.new(p) for p in v]
    for face in f:
        bm.faces.new([bv[i] for i in face])
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-6)
    bm.verts.index_update()
    v = [p.co.copy() for p in bm.verts]
    f = [[p.index for p in q.verts] for q in bm.faces]
    bm.free()
    part("Canopy_Frame", v, f, "Metal_Dark", bevel=0.0025)
    for x, y in scaled(1.14):
        rivet("Canopy_Frame", x, y, zc(y) + 0.015, r=0.0055)
    for i in range(6):
        (x0, y0), (x1, y1) = scaled(1.14)[i], scaled(1.14)[(i + 1) % 6]
        rivet("Canopy_Frame", (x0 + x1) / 2, (y0 + y1) / 2, zc((y0 + y1) / 2) + 0.015, r=0.004)

    # cut-gem glass: six flat facets
    base = [Vector((x, y, zc(y) + 0.008)) for x, y in outline]
    a = Vector((0, 0.345, zc(0.345) + 0.062))
    b = Vector((0, 0.215, zc(0.215) + 0.052))
    v = base + [a, b]
    faces = [[0, 1, 6], [1, 2, 7, 6], [2, 3, 7], [3, 4, 7], [4, 5, 6, 7], [5, 0, 6],
             [5, 4, 3, 2, 1, 0]]
    part("Canopy_Glass", v, faces, "Glass", flat=True)
    # thin glazing bars on the facet ridges
    for i, j in ((0, 6), (6, 7), (7, 3), (1, 6), (5, 6), (2, 7), (4, 7)):
        rod("Canopy_Frame", [v[i], v[j]], 0.0028, "Metal_Dark", sides=4)


# ------------------------------------------------------------------ WINGS
def le(x):      # F-22 style: ~42 deg sweep, then a clipped tip
    return 0.300 - (x - 0.14) * 0.90 if x <= 0.93 else interp([(0.93, -0.411), (0.995, -0.500)], x)


def te(x):
    return -0.790 + (x - 0.14) * 0.275      # trailing edge sweeps forward toward the tip


def wing_top(x, y=0):
    return interp([(0.14, 0.040), (0.45, 0.026), (1.0, 0.012)], abs(x))


def build_wing():
    R, L = "Wing_R", "Wing_L"
    rings = []
    for x in (0.11, 0.24, 0.36, 0.48, 0.60, 0.72, 0.84, 0.93, 0.995):
        t, a, b = wing_top(x), le(x), te(x)
        bw = min(0.070, (a - b) * 0.35)
        rings.append([(x, a, -0.008), (x, a - bw, t), (x, b + 0.03, t * 0.75), (x, b, 0.0),
                      (x, b + 0.03, -t * 0.8), (x, a - bw * 0.6, -t * 0.95)])
    v, f = loft(rings)
    seg = ["Bevel_Hi", "Armor_Mid", "Armor_Shade", "Armor_Deep", "Armor_Deep", "Metal_Dark"]
    mats = [seg[j] for _ in range(len(rings) - 1) for j in range(6)] + ["Armor_Shade"] * 2
    part(R, v, f, mats, bevel=0.0035, mirror=L)

    # recessed leading-edge light strip on the shoulder
    def band(obj, mir, off0, off1, lift, thick, mat, x0=0.235, x1=0.93, bevel=0.0015):
        verts = []
        xs = [x0, 0.36, 0.45, 0.60, 0.76, x1]
        for x in xs:
            for off, dz in ((off0, lift), (off1, lift), (off1, lift - thick), (off0, lift - thick)):
                verts.append((x, le(x) - off, wing_top(x) + dz))
        vv, ff = loft([verts[i * 4:i * 4 + 4] for i in range(len(xs))])
        part(obj, vv, ff, mat, bevel=bevel, mirror=mir)
    band(R, L, 0.068, 0.084, 0.012, 0.016, "Armor_Light")
    band(R, L, 0.084, 0.102, 0.001, 0.010, "Recess", bevel=0)
    band("Lamps", "Lamps", 0.088, 0.098, 0.005, 0.006, "Glow_Cyan", x0=0.25, x1=0.915)
    band(R, L, 0.102, 0.116, 0.012, 0.016, "Armor_Mid")

    # dark inset panels (gaps between them read as recessed panel lines)
    def panel(xs, front, back, mat, lift=0.007):
        rows_x = []
        verts = []
        for x in xs:
            rows_x.append([(x, front(x), wing_top(x) + lift), (x, back(x), wing_top(x) * 0.8 + lift),
                           (x, back(x), wing_top(x) * 0.8 - 0.012), (x, front(x), wing_top(x) - 0.012)])
        verts, faces = loft(rows_x)
        part(R, verts, faces, mat, bevel=0.0035, mirror=L)

    mid = lambda x: (le(x) - 0.135 + te(x) + 0.125) / 2
    front = lambda x: le(x) - 0.135
    back = lambda x: te(x) + 0.125
    for x0, x1 in ((0.262, 0.385), (0.394, 0.520)):
        panel((x0, x1), front, lambda x: mid(x) + 0.005, "Metal_Dark")
        panel((x0, x1), lambda x: mid(x) - 0.005, back, "Armor_Deep")
    panel((0.530, 0.600, 0.665), front, back, "Metal_Dark")
    panel((0.675, 0.775), front, lambda x: max(back(x), front(x) - 0.14), "Armor_Deep")
    # root armour, stepped above the dark panels
    panel((0.205, 0.253), lambda x: le(x) - 0.13, lambda x: te(x) + 0.14, "Armor_Light", 0.016)
    panel((0.785, 0.860), lambda x: le(x) - 0.13, lambda x: te(x) + 0.075, "Armor_Mid", 0.010)

    # trailing-edge flaps with hinges
    for x0, x1 in ((0.235, 0.375), (0.575, 0.715), (0.725, 0.860)):
        panel((x0, (x0 + x1) / 2, x1), lambda x: te(x) + 0.090, lambda x: te(x) - 0.006,
              "Armor_Light", 0.008)
        for x in (x0 + 0.025, x1 - 0.025):
            rod(R, [(x - 0.016, te(x) + 0.103, wing_top(x) * 0.85 + 0.006),
                    (x + 0.016, te(x + 0.032) + 0.103, wing_top(x) * 0.85 + 0.006)],
                0.008, "Metal_Dark", mirror=L)
    # fasteners
    for x in (0.285, 0.36, 0.415, 0.50, 0.55, 0.645, 0.695, 0.755):
        for y in (front(x) - 0.020, back(x) + 0.020 if x < 0.66 else front(x) - 0.115):
            rivet(R, x, y, wing_top(x) * 0.95 + 0.007, r=0.0058, mirror=L)
    for x in (0.30, 0.42, 0.54, 0.66, 0.78, 0.87):
        rivet(R, x, le(x) - 0.125, wing_top(x) + 0.001, r=0.0048, mirror=L)

    # wingtip rail and navigation lamp
    box(R, (0.985, -0.522, 0.002), (0.028, 0.085, 0.034), "Armor_Light", bevel=0.008, mirror=L)
    box(R, (0.985, -0.572, 0.002), (0.018, 0.022, 0.022), "Metal_Dark", mirror=L)
    box("Lamps", (0.985, -0.500, 0.022), (0.018, 0.040, 0.012), "Glow_Core", bevel=0.004,
        mirror="Lamps")


# ------------------------------------------------------------------ OUTRIGGER PODS
def build_pods():
    R, L = "Pod_R", "Pod_L"
    A, B = Vector((0.415, -0.385, -0.050)), Vector((0.515, -0.985, -0.045))
    d = (B - A).normalized()
    side = d.cross(Vector((0, 0, 1))).normalized()
    if side.x < 0:
        side.negate()
    up = side.cross(d).normalized()
    if up.z < 0:
        up.negate()
    length = (B - A).length

    def P(t, s=0.0, u=0.0):
        return A + d * (t * length) + side * s + up * u

    def ring(t, r):
        return [P(t, r * math.cos(a), r * 0.92 * math.sin(a))
                for a in (math.pi / 8 + k * math.pi / 4 for k in range(8))]

    prof = [(0.00, 0.006), (0.14, 0.038), (0.30, 0.054), (0.56, 0.054), (0.58, 0.047),
            (0.62, 0.047), (0.64, 0.058), (0.95, 0.052), (1.00, 0.043), (1.00, 0.030),
            (0.90, 0.026), (0.89, 0.012)]
    v, f = loft([ring(t, r) for t, r in prof])
    mats = []
    for i in range(len(prof) - 1):
        for j in range(8):
            if i >= 8:
                mats.append("Recess" if i > 8 else "Bevel_Hi")
            elif i in (3, 4, 5):
                mats.append("Metal_Dark")
            else:
                mats.append("Armor_Mid" if j in (0, 1, 2) else "Armor_Shade")
    mats += ["Armor_Deep", "Recess"]
    part(R, v, f, mats, bevel=0.0025, mirror=L)

    rot = d.to_track_quat("Y", "Z").to_matrix()
    for s in (-0.025, 0.025):   # armour ridges flanking the strip
        box(R, P(0.795, s, 0.050), (0.014, length * 0.28, 0.014), "Armor_Light", rot=rot, mirror=L)
    box("Lamps", P(0.795, 0, 0.051), (0.011, length * 0.27, 0.007), "Glow_Cyan", rot=rot,
        mirror="Lamps")
    for k in range(4):          # small dark vents on the outer flank
        box(R, P(0.34 + k * 0.05, 0.050, 0.010), (0.014, 0.016, 0.040), "Recess", rot=rot,
            mirror=L)
        box(R, P(0.365 + k * 0.05, 0.053, 0.010), (0.012, 0.007, 0.048), "Armor_Light", rot=rot,
            mirror=L)
    for t in (0.68, 0.91):
        for s in (-0.040, 0.040):
            p = P(t, s, 0.038)
            rivet(R, p.x, p.y, p.z, r=0.0055, mirror=L)
    # pylon to the wing
    box(R, P(0.36, -0.015, 0.030), (0.030, 0.16, 0.040), "Armor_Deep", rot=rot, mirror=L)


# ------------------------------------------------------------------ NOZZLES
def build_nozzles():
    R, L = "Nozzle_R", "Nozzle_L"
    cx, cz = 0.108, -0.002
    hexa = [(1, 0), (0.64, 1), (-0.64, 1), (-1, 0), (-0.64, -1), (0.64, -1)]

    def ring(y, w, h):
        return [(cx + x * w, y, cz + z * h) for x, z in hexa]

    prof = [(-0.670, 0.070, 0.050, "Armor_Shade"), (-0.720, 0.098, 0.083, "Armor_Mid"),
            (-0.850, 0.102, 0.086, "Metal_Dark"), (-0.862, 0.090, 0.075, "Metal_Dark"),
            (-0.885, 0.090, 0.075, "Armor_Mid"), (-0.895, 0.104, 0.088, "Armor_Light"),
            (-1.035, 0.093, 0.076, "Bevel_Hi"), (-1.050, 0.082, 0.066, "Metal_Dark"),
            (-1.042, 0.069, 0.054, "Recess"), (-0.990, 0.066, 0.051, "Metal_Dark"),
            (-0.988, 0.056, 0.043, "Recess"), (-0.965, 0.053, 0.040, "Metal_Dark"),
            (-0.963, 0.047, 0.035, "Recess"), (-0.940, 0.041, 0.030, "Recess")]
    v, f = loft([ring(y, w, h) for y, w, h, _ in prof])
    mats = [prof[i][3] for i in range(len(prof) - 1) for _ in range(6)] + ["Armor_Deep", "Recess"]
    part(R, v, f, mats, bevel=0.0025, mirror=L)

    core = [ring(-0.943, 0.040, 0.029), ring(-0.955, 0.036, 0.026)]
    cv, cf = loft(core)
    part("Lamps", cv, cf, "Glow_Core", bevel=0.002, mirror="Lamps")

    # turbine vanes and hub
    for k in range(7):
        a = 2 * math.pi * k / 7
        rot = Matrix.Rotation(-a, 3, "Y") @ Matrix.Rotation(math.radians(30), 3, "X")
        box(R, (cx + 0.030 * math.cos(a), -0.962, cz + 0.023 * math.sin(a)),
            (0.022, 0.012, 0.0035), "Armor_Mid", rot=rot, bevel=0.001, mirror=L)
    rod(R, [(cx, -0.95, cz), (cx, -0.978, cz)], 0.009, "Metal_Dark", sides=8, mirror=L,
        taper=0.35)
    # top armour flap, side cooling fins, bolts
    box(R, (cx, -0.960, cz + 0.085), (0.080, 0.105, 0.012), "Armor_Mid",
        rot=Matrix.Rotation(math.radians(4), 3, "X"), mirror=L)
    for k in range(5):
        box(R, (cx + 0.098, -0.915 - k * 0.022, cz), (0.014, 0.009, 0.056), "Metal_Dark", mirror=L)
    for dx in (-0.030, 0.030):
        for y in (-0.925, -0.995):
            rivet(R, cx + dx, y, cz + 0.091 + (y + 0.96) * 0.07, r=0.0055, mirror=L)


# ------------------------------------------------------------------ TAIL FINS
def build_fins():
    R, L = "Fin_R", "Fin_L"
    cant = math.radians(28)
    base = Vector((0.250, 0, 0.040))

    def P(y, h, t):   # y along ship, h up the fin, t through thickness
        return base + Vector((h * math.sin(cant) + t * math.cos(cant), y,
                              h * math.cos(cant) - t * math.sin(cant)))

    def blade(outline, thick, mat):
        v, f = loft([[P(y, h, -thick / 2) for y, h in outline],
                     [P(y, h, thick / 2) for y, h in outline]])
        part(R, v, f, mat, bevel=0.004, mirror=L)

    blade([(-0.44, -0.015), (-0.73, 0.275), (-0.875, 0.275), (-0.82, -0.015)], 0.016, "Armor_Mid")
    blade([(-0.57, 0.030), (-0.745, 0.215), (-0.815, 0.215), (-0.785, 0.030)], 0.026, "Metal_Dark")
    blade([(-0.715, 0.262), (-0.735, 0.288), (-0.885, 0.288), (-0.872, 0.262)], 0.022, "Armor_Light")
    blade([(-0.46, -0.030), (-0.50, 0.018), (-0.83, 0.018), (-0.85, -0.030)], 0.040, "Armor_Deep")
    for y in (-0.60, -0.70, -0.79):
        p = P(y, 0.003, 0.021)
        rivet(R, p.x, p.y, p.z, r=0.0055, mirror=L)
    rod("Greebles", [P(-0.865, 0.284, 0), P(-0.975, 0.296, 0)], 0.0042, "Metal_Dark",
        mirror="Greebles", taper=0.4)


    # horizontal tailplanes: clipped diamonds mounted on the outrigger pods
    z = -0.040
    flat = lambda x, y: z
    v, f = prism([(0.490, -0.685), (0.860, -0.955), (0.860, -1.025), (0.700, -1.100),
                  (0.520, -0.975)], flat, 0.008, 0.016)
    part(R, v, f, "Armor_Mid", bevel=0.005, mirror=L)
    v, f = prism([(0.580, -0.830), (0.775, -0.970), (0.775, -1.005), (0.690, -1.048),
                  (0.580, -0.975)], flat, 0.012, 0.008)
    part(R, v, f, "Metal_Dark", bevel=0.0025, mirror=L)
    d = Vector((0.370, -0.270, 0))                       # light strip along the leading edge
    rot = d.to_track_quat("Y", "Z").to_matrix()
    mid = Vector((0.490, -0.685, z)) + d * 0.56 + Vector((-0.017, -0.020, 0))
    box("Lamps", mid + Vector((0, 0, 0.0095)), (0.009, d.length * 0.66, 0.006), "Glow_Cyan",
        rot=rot, bevel=0.0015, mirror="Lamps")
    for x, y in ((0.610, -0.805), (0.815, -0.978), (0.695, -1.072), (0.555, -0.975)):
        rivet(R, x, y, z + 0.008, r=0.0055, mirror=L)


# ------------------------------------------------------------------ GREEBLES
def build_greebles():
    G = "Greebles"
    for k, (off, r) in enumerate(((0.0, 0.0085), (0.019, 0.0058))):   # wing-root conduits
        pts = []
        for y in (0.09, -0.02, -0.16, -0.30, -0.44, -0.56, -0.66):
            x = interp(HW, y) + 0.004 + off
            pts.append((x, y, wing_top(x) + 0.008))
        rod(G, pts, r, "Metal_Dark" if k == 0 else "Armor_Light", mirror=G)
    for y in (-0.02, -0.30, -0.56):
        x = interp(HW, y) + 0.013
        box(G, (x, y, wing_top(x) + 0.008), (0.042, 0.022, 0.020), "Armor_Shade", mirror=G)

    for y0, y1 in ((-0.66, -0.80), (-0.735, -0.84)):   # hydraulic struts to the nozzles
        a, b = Vector((0.205, y0, 0.052)), Vector((0.185, y1, 0.060))
        m = a.lerp(b, 0.55)
        rod(G, [a, m], 0.0095, "Armor_Deep", mirror=G)
        rod(G, [m, b], 0.0055, "Bevel_Hi", mirror=G)
        for p in (a, b):
            rod(G, [p + Vector((-0.013, 0, 0)), p + Vector((0.013, 0, 0))], 0.009,
                "Metal_Dark", mirror=G)
        box(G, b + Vector((-0.010, 0, -0.018)), (0.018, 0.022, 0.034), "Armor_Shade", mirror=G)

    for k in range(6):                                  # cooling fins between nozzles
        y = -0.725 - k * 0.022
        box(G, (0, y, 0.060), (0.052, 0.008, 0.038), "Armor_Light" if k % 2 else "Metal_Dark")
    box(G, (0, -0.78, 0.030), (0.040, 0.18, 0.050), "Armor_Deep")

    # pitot probes, sensor bumps, spine mast
    rod(G, [(0.020, 0.865, 0.008), (0.040, 0.925, 0.004)], 0.0052, "Armor_Shade", mirror=G)
    rod(G, [(0.040, 0.920, 0.004), (0.040, 1.025, 0.004)], 0.0033, "Metal_Dark", mirror=G,
        taper=0.4)
    for x, y, r in ((0.030, 0.700, 0.012), (0.022, 0.805, 0.008)):
        rivet(G, x, y, hull_z(x, y) + 0.008, r=r, mirror=G, mat="Metal_Dark")
    z = hull_z(0, -0.63) + 0.016
    box(G, (0, -0.625, z + 0.006), (0.030, 0.045, 0.016), "Metal_Dark")
    rod(G, [(0, -0.625, z), (0, -0.70, z + 0.095)], 0.0045, "Armor_Light", taper=0.5)
    rivet(G, 0, -0.70, z + 0.095, r=0.007)


# ------------------------------------------------------------------ FANTASY / LIGHT FX
# Separate FX_* objects, so the game can toggle, recolour or replace them.
FX_MATS = {  # name: (colour, emission strength, alpha)
    "FX_Flame_Core":  ("#E2FAFF", 7.0, 0.85),
    "FX_Flame_Outer": ("#6A5CFF", 4.0, 0.40),
    "FX_Energy":      ("#B46BFF", 5.0, 1.00),
    "FX_Rune":        ("#42E8FF", 4.0, 1.00),
    "FX_Halo":        ("#42BBEE", 3.0, 0.22),
}


def fx_material(name):
    col, strength, alpha = FX_MATS[name]
    m = bpy.data.materials.get("Raptor_" + name) or bpy.data.materials.new("Raptor_" + name)
    m.use_nodes = True
    nt = m.node_tree
    nt.nodes.clear()
    out = nt.nodes.new("ShaderNodeOutputMaterial")
    b = nt.nodes.new("ShaderNodeBsdfPrincipled")
    nt.links.new(b.outputs["BSDF"], out.inputs["Surface"])
    b.inputs["Base Color"].default_value = (0, 0, 0, 1)
    b.inputs["Roughness"].default_value = 1.0
    b.inputs["Specular IOR Level"].default_value = 0.0
    b.inputs["Emission Color"].default_value = lin(col)
    b.inputs["Emission Strength"].default_value = strength
    if alpha < 1:
        vc = nt.nodes.new("ShaderNodeVertexColor")   # alpha fade, exported in COLOR_0
        vc.layer_name = "Col"
        mix = nt.nodes.new("ShaderNodeMix")          # colour x black: exporter needs both outputs
        mix.data_type, mix.blend_type = "RGBA", "MULTIPLY"
        mix.inputs[0].default_value = 1.0
        nt.links.new(vc.outputs["Color"], mix.inputs[6])
        mix.inputs[7].default_value = (0, 0, 0, 1)
        nt.links.new(mix.outputs[2], b.inputs["Base Color"])
        mul = nt.nodes.new("ShaderNodeMath")
        mul.operation = "MULTIPLY"
        mul.inputs[1].default_value = alpha
        nt.links.new(vc.outputs["Alpha"], mul.inputs[0])
        nt.links.new(mul.outputs[0], b.inputs["Alpha"])
        m.surface_render_method = "BLENDED"
    m.use_backface_culling = False
    return m


def fx_object(scene, name, shells, pivot, com):
    """shells = [(verts, faces, material, per-vertex alpha or None)] in ship coordinates."""
    verts, faces, mats, alphas = [], [], [], []
    for v, f, mat, a in shells:
        off = len(verts)
        verts += [Vector(p) - pivot for p in v]
        faces += [[i + off for i in face] for face in f]
        mats += [mat] * len(f)
        alphas += a or [1.0] * len(v)
    me = bpy.data.meshes.new(name)
    me.from_pydata(verts, [], faces)
    used = list(dict.fromkeys(mats))
    for u in used:
        me.materials.append(fx_material(u))
    for poly, m in zip(me.polygons, mats):
        poly.material_index = used.index(m)
    if any(FX_MATS[u][2] < 1 for u in used):
        col = me.color_attributes.new("Col", "FLOAT_COLOR", "CORNER")
        for loop in me.loops:
            col.data[loop.index].color = (1, 1, 1, alphas[loop.vertex_index])
    ob = bpy.data.objects.new(name, me)
    ob.location = pivot - com
    scene.collection.objects.link(ob)
    return ob


def flame(x, y, z, rx, rz, length, mat, sides=12):
    steps = [(0.00, 0.85, 1.0), (0.12, 1.00, 0.85), (0.30, 0.82, 0.60), (0.55, 0.55, 0.35),
             (0.80, 0.28, 0.14), (1.00, 0.02, 0.0)]
    rings = [[(x + rx * k * math.cos(a), y - length * t, z + rz * k * math.sin(a))
              for a in (2 * math.pi * i / sides for i in range(sides))] for t, k, _ in steps]
    v, f = loft(rings, cap0=False, cap1=False)
    return v, f, mat, [al for _, _, al in steps for _ in range(sides)]


def key(ob, path, frames_values):
    for frame, value in frames_values:
        setattr(ob, path, value)
        ob.keyframe_insert(path, frame=frame)


def add_fx(scene, com):
    for o in list(bpy.data.objects):
        if o.name.startswith("FX_"):
            bpy.data.objects.remove(o, do_unlink=True)
    scene.frame_start, scene.frame_end, scene.render.fps = 1, 49, 24
    objs = []

    for side, sx in (("R", 1), ("L", -1)):
        # main thruster plume: white-hot core inside a violet-blue sheath, flickering
        x, y, z = sx * 0.108, -1.035, -0.002
        ob = fx_object(scene, "FX_Thruster_" + side, [
            flame(x, y, z, 0.034, 0.026, 0.26, "FX_Flame_Core"),
            flame(x, y, z, 0.060, 0.048, 0.46, "FX_Flame_Outer")], Vector((x, y, z)), com)
        key(ob, "scale", [(1 + 6 * i, (1, k, 1)) for i, k in
                          enumerate((1.0, 1.14, 0.93, 1.08, 0.90, 1.16, 0.96, 1.07, 1.0))])
        objs.append(ob)
        # small jets on the outrigger pods
        x, y, z = sx * 0.515, -0.985, -0.045
        ob = fx_object(scene, "FX_PodJet_" + side, [
            flame(x, y, z, 0.017, 0.017, 0.13, "FX_Flame_Core"),
            flame(x, y, z, 0.031, 0.031, 0.24, "FX_Flame_Outer")], Vector((x, y, z)), com)
        key(ob, "scale", [(1 + 6 * i, (1, k, 1)) for i, k in
                          enumerate((1.0, 0.88, 1.15, 0.95, 1.12, 0.90, 1.08, 0.94, 1.0))])
        objs.append(ob)
        # floating energy ring behind each nozzle: three arcs, loops every 120 degrees
        c = Vector((sx * 0.108, -1.085, -0.002))
        shells = []
        for k in range(3):
            pts = [c + Vector((math.cos(a) * 0.098, 0, math.sin(a) * 0.098))
                   for a in (2 * math.pi * k / 3 + i * 0.22 for i in range(8))]
            rings = []
            for p in pts:
                r = (p - c).normalized() * 0.0055
                up = Vector((0, 0.0055, 0))
                rings.append([p + r, p + up, p - r, p - up])
            v, f = loft(rings)
            shells.append((v, f, "FX_Energy", None))
        ob = fx_object(scene, "FX_Ring_" + side, shells, c, com)
        key(ob, "rotation_euler", [(f, (0, sx * math.radians(120) * (f - 1) / 48, 0))
                                   for f in range(1, 50, 6)])
        objs.append(ob)

    # glowing rune circuits on the dark wing panels, both sides
    paths = [[(0.285, -0.12), (0.325, -0.19), (0.325, -0.30), (0.365, -0.36)],
             [(0.415, -0.24), (0.470, -0.31), (0.440, -0.37), (0.490, -0.45)],
             [(0.555, -0.29), (0.600, -0.34), (0.600, -0.42), (0.645, -0.48)],
             [(0.285, -0.45), (0.345, -0.53), (0.285, -0.57)]]
    shells = []
    for sx in (1, -1):
        for path in paths:
            for (x0, y0), (x1, y1) in zip(path, path[1:]):
                d = Vector((x1 - x0, y1 - y0, 0)).normalized()
                n = Vector((-d.y, d.x, 0)) * 0.0038
                p = Vector((sx * x0, y0, wing_top(x0) + 0.0085))
                q = Vector((sx * x1, y1, wing_top(x1) + 0.0085))
                n.x *= sx
                v = [p + n, q + n, q - n, p - n]
                shells.append((v, [[0, 1, 2, 3]], "FX_Rune", None))
            x, y = path[-1]
            v = [(sx * x + dx, y + dy, wing_top(x) + 0.0095)
                 for dx, dy in ((0.011, 0), (0, 0.011), (-0.011, 0), (0, -0.011))]
            shells.append((v, [[0, 1, 2, 3]], "FX_Rune", None))
    objs.append(fx_object(scene, "FX_Runes", shells, Vector(), com))

    # violet energy crystals on the wing roots and wingtip light halos
    def gem(c, rx, ry, rz, mat, alpha=None, sides=6):
        c = Vector(c)
        v = [c + Vector((0, ry, 0)), c + Vector((0, -ry, 0))]
        v += [c + Vector((rx * math.cos(a), 0, rz * math.sin(a)))
              for a in (2 * math.pi * i / sides for i in range(sides))]
        f = []
        for i in range(sides):
            a, b = 2 + i, 2 + (i + 1) % sides
            f += [[0, a, b], [1, b, a]]
        return v, f, mat, [alpha] * len(v) if alpha is not None else None

    shells, halos = [], []
    for sx in (1, -1):
        shells.append(gem((sx * 0.228, -0.335, 0.068), 0.020, 0.075, 0.024, "FX_Energy"))
        shells.append(gem((sx * 0.228, -0.450, 0.062), 0.013, 0.040, 0.016, "FX_Energy"))
        for k, a in ((1.0, 0.9), (1.8, 0.4)):
            halos.append(gem((sx * 0.985, -0.500, 0.024), 0.020 * k, 0.036 * k, 0.020 * k,
                             "FX_Halo", alpha=a, sides=10))
    objs.append(fx_object(scene, "FX_Crystals", shells, Vector(), com))
    objs.append(fx_object(scene, "FX_Halos", halos, Vector(), com))
    scene.frame_set(1)
    return objs


# ------------------------------------------------------------------ assembly
def centre_of_mass():
    vol, acc = 0.0, Vector()
    for name in ("Hull", "Wing_L", "Wing_R", "Pod_L", "Pod_R", "Nozzle_L", "Nozzle_R"):
        d = DATA[name]
        for f in d["f"]:
            p = [d["v"][i] for i in f]
            for i in range(1, len(p) - 1):
                v = p[0].dot(p[i].cross(p[i + 1])) / 6.0
                vol += v
                acc += (p[0] + p[i] + p[i + 1]) * (v / 4.0)
    c = acc / vol
    c.x = 0.0
    return c


def create_objects():
    scene = bpy.data.scenes.get("Raptor") or bpy.data.scenes.new("Raptor")
    for name in OBJECTS:                      # only removes objects from a previous run
        old = bpy.data.objects.get(name)
        if old:
            bpy.data.objects.remove(old, do_unlink=True)
    if bpy.context.window:
        bpy.context.window.scene = scene
    mats = [make_material(n) for n in MATLIST]
    com = centre_of_mass()
    objs = []
    for name in OBJECTS:
        d = DATA[name]
        me = bpy.data.meshes.new(name)
        me.from_pydata([v - com for v in d["v"]], [], d["f"])
        used = sorted(set(d["m"]))
        for i in used:
            me.materials.append(mats[i])
        for poly, m, flat in zip(me.polygons, d["m"], d["flat"]):
            poly.material_index = used.index(m)
            poly.use_smooth = not flat
        me.update()
        ob = bpy.data.objects.new(name, me)
        scene.collection.objects.link(ob)
        objs.append(ob)
        if name != "Canopy_Glass":
            mod = ob.modifiers.new("WN", "WEIGHTED_NORMAL")
            mod.weight = 80
            mod.keep_sharp = True
    return scene, objs


def paint_glass(ob):
    stops = [(0.0, "#103B60"), (0.3, "#1979B5"), (0.55, "#42BBEE"), (0.82, "#96E1FF"),
             (1.0, "#E2FAFF")]
    me = ob.data
    col = me.color_attributes.new("Col", "FLOAT_COLOR", "CORNER")
    ys = [v.co.y for v in me.vertices]
    for loop in me.loops:
        t = (me.vertices[loop.vertex_index].co.y - min(ys)) / (max(ys) - min(ys))
        for (a, ca), (b, cb) in zip(stops, stops[1:]):
            if a <= t <= b + 1e-6:
                k = (t - a) / (b - a)
                col.data[loop.index].color = [p + (q - p) * k for p, q in zip(lin(ca), lin(cb))]
                break


def unwrap(objs):
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.smart_project(angle_limit=math.radians(66), island_margin=0.002)
    bpy.ops.object.mode_set(mode="OBJECT")


def bake_ao(scene, objs):
    img = bpy.data.images.new("Raptor_AO", AO_SIZE, AO_SIZE, alpha=False)
    img.colorspace_settings.name = "Non-Color"
    nodes = []
    for m in {s.material for o in objs for s in o.material_slots}:
        t = m.node_tree.nodes.new("ShaderNodeTexImage")
        t.image = img
        m.node_tree.nodes.active = t
        nodes.append((m, t))
    scene.render.engine = "CYCLES"
    scene.cycles.samples = AO_SAMPLES
    scene.cycles.device = "CPU"
    scene.world = scene.world or bpy.data.worlds.new("RaptorWorld")
    scene.world.light_settings.distance = 0.15
    scene.render.bake.margin = 4
    bpy.ops.object.bake(type="AO", use_clear=True)
    img.pack()
    # hook up as glTF occlusion only (not multiplied into base colour)
    grp = bpy.data.node_groups.get("glTF Material Output")
    if not grp:
        grp = bpy.data.node_groups.new("glTF Material Output", "ShaderNodeTree")
        grp.interface.new_socket("Occlusion", in_out="INPUT", socket_type="NodeSocketFloat")
    for m, t in nodes:
        n = m.node_tree.nodes.new("ShaderNodeGroup")
        n.node_tree = grp
        sep = m.node_tree.nodes.new("ShaderNodeSeparateColor")
        m.node_tree.links.new(t.outputs["Color"], sep.inputs["Color"])
        m.node_tree.links.new(sep.outputs["Red"], n.inputs["Occlusion"])


def main():
    for d in DATA.values():
        for k in d.values():
            k.clear()
    for build in (build_hull, build_canopy, build_wing, build_pods, build_nozzles, build_fins,
                  build_greebles):
        build()
    scene, objs = create_objects()
    window_scene = bpy.context.window.scene if bpy.context.window else None
    with bpy.context.temp_override(scene=scene, view_layer=scene.view_layers[0]):
        paint_glass(scene.collection.objects["Canopy_Glass"])
        unwrap(objs)
        if BAKE_AO:
            bake_ao(scene, objs)
        if FANTASY_FX:                        # added after the bake so they cast no AO
            add_fx(scene, centre_of_mass())
        bpy.ops.export_scene.gltf(filepath=OUT, export_format="GLB", use_active_scene=True,
                                  export_apply=True, export_yup=EXPORT_YUP,
                                  export_animations=True, export_animation_mode="SCENE")
    dg = scene.view_layers[0].depsgraph
    dg.update()
    tris = sum(len(p.vertices) - 2 for o in objs for p in o.data.polygons)
    print(f"Raptor: {len(objs)} objects, {tris} triangles -> {OUT}")
    return scene, objs


if __name__ == "__main__":
    main()
