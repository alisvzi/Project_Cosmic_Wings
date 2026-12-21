"""Generates assets/models/player_raptor.gltf - the 3D player ship (Raptor).

The Raptor is modelled procedurally as a real 3D mesh in the same style as the
delivered `player_raptor` sprite art: a chined delta-wing fighter with a glass
bubble canopy, swept wings with lit leading-edge strips, twin rear engine pods
with glowing vents, canted twin tail fins with blinking tip lights and four
slotted hull vents on each flank. The mesh is authored directly in world units
(nose +Y, right +X, top +Z towards the camera) so GameScene can place it with
no scaling; banking / pitching / yawing rotates the actual hull.

Vertex channels (see assets::Vertex / fs_mesh.sc):
    COLOR_0 = paint rgb + gloss in alpha (0 matte .. 1 mirror)
    COLOR_1 = (accent tint weight, lamp blink weight, lamp blink phase 0..1,
               emissive pulse weight)
Materials: `hull`, `glass` (glossy canopy, never emissive) and `lamp`
(emissiveFactor 1,1,1 - tinted per player by the accent colour in fs_mesh).

The buffer is embedded as a base64 data URI so the glTF is one portable file.
Run from the repository root:

    python tools/make_raptor_mesh.py
"""

from __future__ import annotations

import base64
import json
import math
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUTPUT = ROOT / "assets" / "models" / "player_raptor.gltf"

# ---------------------------------------------------------------------------
# Vector helpers (plain tuples)
# ---------------------------------------------------------------------------


def add(a, b):
    return (a[0] + b[0], a[1] + b[1], a[2] + b[2])


def sub(a, b):
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def mul(a, s):
    return (a[0] * s, a[1] * s, a[2] * s)


def dot(a, b):
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def length(a):
    return math.sqrt(dot(a, a))


def normalize(a):
    l = length(a)
    if l <= 1.0e-9:
        return (0.0, 0.0, 1.0)
    return (a[0] / l, a[1] / l, a[2] / l)


def lerp2(a, b, t):
    return (a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t)


def mix_rgb(a, b, t):
    return (a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t)


def smoothstep(e0, e1, x):
    t = max(0.0, min(1.0, (x - e0) / (e1 - e0)))
    return t * t * (3.0 - 2.0 * t)


# ---------------------------------------------------------------------------
# Palette (paint rgb; gloss is per-vertex)
# ---------------------------------------------------------------------------

HULL_TOP = (0.68, 0.76, 0.88)
HULL_MID = (0.45, 0.53, 0.69)
HULL_CHINE = (0.32, 0.39, 0.53)
HULL_LOW = (0.17, 0.21, 0.31)
HULL_DARK = (0.10, 0.13, 0.19)
HULL_UNDER = (0.075, 0.095, 0.145)
PANEL_DARK = (0.20, 0.25, 0.36)
SPINE_DARK = (0.13, 0.17, 0.25)
TRIM_PALE = (0.80, 0.86, 0.95)  # accent-tinted panels (take the player colour)
# Canopy glass is authored neutral and tinted per player by the accent colour
# (cyan for P1, amber for P2 - matching the two Raptor sprite variants).
GLASS_EDGE = (0.10, 0.10, 0.13)
GLASS_MID = (0.34, 0.35, 0.42)
GLASS_TOP = (0.82, 0.84, 0.92)
LAMP_WARM = (0.86, 0.82, 0.72)  # engine core, multiplied by the accent colour
LAMP_SOFT = (0.60, 0.72, 0.86)  # steady wing / vent strips
LAMP_NAV = (1.00, 0.96, 0.90)   # blinking navigation lights

ACCENT_PAINT = (1.0, 0.0, 0.0, 0.0)
ACCENT_STRIP = (1.0, 0.0, 0.0, 0.5)
ACCENT_ENGINE = (1.0, 0.0, 0.0, 1.0)
ACCENT_VENT = (1.0, 0.0, 0.0, 0.6)


def accent_nav(phase):
    return (1.0, 1.0, phase, 0.0)


# ---------------------------------------------------------------------------
# Mesh builder: one Part per material, flat or smooth normals, outward hints
# ---------------------------------------------------------------------------


class Part:
    def __init__(self, material):
        self.material = material
        self.positions = []
        self.normals = []
        self.colors = []
        self.accents = []
        self.indices = []

    def add_vertex(self, p, n, color, gloss, accent):
        index = len(self.positions)
        self.positions.append(p)
        self.normals.append(n)
        self.colors.append((color[0], color[1], color[2], gloss))
        self.accents.append(accent)
        return index


class ShipBuilder:
    def __init__(self):
        self.parts = {name: Part(name) for name in ("hull", "glass", "lamp")}

    def add_poly(self, material, points, color, gloss, accent=(0.0, 0.0, 0.0, 0.0), hint=(0.0, 0.0, 1.0),
                 colors=None, accents=None):
        """Flat-shaded convex polygon; winding is fixed so the normal faces `hint`."""
        part = self.parts[material]
        pts = list(points)
        cols = list(colors) if colors is not None else [color] * len(pts)
        accs = list(accents) if accents is not None else [accent] * len(pts)
        if len(pts) < 3:
            return
        normal = normalize(cross(sub(pts[1], pts[0]), sub(pts[2], pts[0])))
        if dot(normal, hint) < 0.0:
            pts.reverse()
            cols.reverse()
            accs.reverse()
            normal = (-normal[0], -normal[1], -normal[2])
        base = len(part.positions)
        for p, c, a in zip(pts, cols, accs):
            part.add_vertex(p, normal, c, gloss, a)
        for i in range(1, len(pts) - 1):
            part.indices.extend((base, base + i, base + i + 1))

    def add_loft(self, material, rings, centres, color_at, gloss_at, accent_at, closed=True):
        """Smooth-shaded lofted surface through `rings` (lists of equal-length points)."""
        part = self.parts[material]
        m = len(rings)
        n = len(rings[0])
        accum = [[[0.0, 0.0, 0.0] for _ in range(n)] for _ in range(m)]
        tris = []
        for i in range(m - 1):
            for j in range(n if closed else n - 1):
                j2 = (j + 1) % n
                a, b, c, d = (i, j), (i, j2), (i + 1, j2), (i + 1, j)
                for tri in ((a, b, c), (a, c, d)):
                    p0, p1, p2 = rings[tri[0][0]][tri[0][1]], rings[tri[1][0]][tri[1][1]], rings[tri[2][0]][tri[2][1]]
                    normal = cross(sub(p1, p0), sub(p2, p0))
                    centroid = tuple((p0[k] + p1[k] + p2[k]) / 3.0 for k in range(3))
                    centre = tuple((centres[tri[0][0]][k] + centres[tri[1][0]][k] + centres[tri[2][0]][k]) / 3.0
                                   for k in range(3))
                    if dot(normal, sub(centroid, centre)) < 0.0:
                        tri = (tri[0], tri[2], tri[1])
                        normal = (-normal[0], -normal[1], -normal[2])
                    tris.append(tri)
                    for ri, rj in tri:
                        for k in range(3):
                            accum[ri][rj][k] += normal[k]
        vmap = {}
        for tri in tris:
            for ri, rj in tri:
                key = (ri, rj)
                if key in vmap:
                    continue
                p = rings[ri][rj]
                normal = normalize(tuple(accum[ri][rj]))
                vmap[key] = part.add_vertex(p, normal, color_at(ri, rj, p), gloss_at(ri, rj, p),
                                            accent_at(ri, rj, p))
        for tri in tris:
            part.indices.extend((vmap[tri[0]], vmap[tri[1]], vmap[tri[2]]))

    def add_fan(self, material, centre, ring, color, gloss, accent, hint):
        """Flat fan closing an open ring (cap) facing `hint`."""
        n = len(ring)
        for j in range(n):
            self.add_poly(material, [centre, ring[j], ring[(j + 1) % n]], color, gloss, accent, hint)


# ---------------------------------------------------------------------------
# Fuselage
# ---------------------------------------------------------------------------

# (y, half width, top z, bottom z)
FUSELAGE = [
    (1.06, 0.012, 0.030, 0.004),
    (0.99, 0.042, 0.070, -0.028),
    (0.86, 0.084, 0.108, -0.062),
    (0.66, 0.130, 0.146, -0.092),
    (0.42, 0.178, 0.172, -0.116),
    (0.14, 0.232, 0.194, -0.136),
    (-0.18, 0.268, 0.198, -0.150),
    (-0.50, 0.255, 0.170, -0.150),
    (-0.72, 0.215, 0.115, -0.140),
    (-0.90, 0.175, 0.070, -0.120),
    (-0.97, 0.140, 0.045, -0.095),
]


def fuselage_ring(y, w, zt, zb):
    zs = zb + 0.80 * (zt - zb)
    zc = zb + 0.42 * (zt - zb)
    zl = zb + 0.12 * (zt - zb)
    return [
        (0.0, y, zt),
        (0.56 * w, y, zs),
        (w, y, zc),
        (0.64 * w, y, zl),
        (0.0, y, zb),
        (-0.64 * w, y, zl),
        (-w, y, zc),
        (-0.56 * w, y, zs),
    ]


def fuselage_top_z(x, y):
    """Height of the fuselage top surface at (x, y) (clamped to the stations)."""
    ax = abs(x)
    if y >= FUSELAGE[0][0]:
        _, w, zt, zb = FUSELAGE[0]
        zs = zb + 0.80 * (zt - zb)
        zc = zb + 0.42 * (zt - zb)
    elif y <= FUSELAGE[-1][0]:
        _, w, zt, zb = FUSELAGE[-1]
        zs = zb + 0.80 * (zt - zb)
        zc = zb + 0.42 * (zt - zb)
    else:
        for i in range(len(FUSELAGE) - 1):
            y0, w0, zt0, zb0 = FUSELAGE[i]
            y1, w1, zt1, zb1 = FUSELAGE[i + 1]
            if y1 <= y <= y0:
                t = (y0 - y) / (y0 - y1)
                w = w0 + (w1 - w0) * t
                zt = zt0 + (zt1 - zt0) * t
                zb = zb0 + (zb1 - zb0) * t
                zs = zb + 0.80 * (zt - zb)
                zc = zb + 0.42 * (zt - zb)
                break
    if ax <= 0.56 * w:
        return zt + (zs - zt) * (ax / max(0.56 * w, 1.0e-6))
    if ax <= w:
        return zs + (zc - zs) * ((ax - 0.56 * w) / max(0.44 * w, 1.0e-6))
    return zc


RING_COLORS = [HULL_TOP, HULL_MID, HULL_CHINE, HULL_LOW, HULL_UNDER, HULL_LOW, HULL_CHINE, HULL_MID]
RING_GLOSS = [0.58, 0.52, 0.46, 0.30, 0.14, 0.30, 0.46, 0.52]


def build_fuselage(b):
    rings = []
    centres = []
    for y, w, zt, zb in FUSELAGE:
        rings.append(fuselage_ring(y, w, zt, zb))
        centres.append((0.0, y, (zt + zb) * 0.5))

    def color_at(i, j, p):
        base = RING_COLORS[j]
        # Nose tip and leading shoulders catch a pale highlight.
        nose = smoothstep(0.55, 1.0, p[1]) * 0.22
        return mix_rgb(base, HULL_TOP, nose) if j <= 2 or j >= 6 else base

    def gloss_at(i, j, p):
        return RING_GLOSS[j]

    def accent_at(i, j, p):
        return (0.0, 0.0, 0.0, 0.0)

    b.add_loft("hull", rings, centres, color_at, gloss_at, accent_at, closed=True)
    # Tail cap (only visible when pitching hard) and nose cap.
    b.add_fan("hull", centres[-1], rings[-1], HULL_UNDER, 0.12, (0.0, 0.0, 0.0, 0.0), (0.0, -1.0, 0.0))
    b.add_fan("hull", centres[0], rings[0], HULL_TOP, 0.4, (0.0, 0.0, 0.0, 0.0), (0.0, 1.0, 0.0))


# ---------------------------------------------------------------------------
# Cockpit canopy (glass, never emissive)
# ---------------------------------------------------------------------------

CANOPY = [
    # y, half width, height, base z
    (0.70, 0.014, 0.022, 0.152),
    (0.62, 0.058, 0.090, 0.146),
    (0.50, 0.096, 0.136, 0.140),
    (0.36, 0.110, 0.150, 0.136),
    (0.24, 0.092, 0.118, 0.140),
    (0.16, 0.052, 0.062, 0.150),
    (0.12, 0.012, 0.012, 0.156),
]


def build_canopy(b):
    arc = 9
    rings = []
    centres = []
    for y, w, h, base in CANOPY:
        ring = []
        for k in range(arc):
            ang = math.pi * k / (arc - 1)
            x = w * math.cos(ang)
            z = base + h * (max(0.0, math.sin(ang)) ** 0.85)
            ring.append((x, y, z))
        rings.append(ring)
        centres.append((0.0, y, base))

    def color_at(i, j, p):
        ang = math.pi * j / (arc - 1)
        s = math.sin(ang)
        if s < 0.55:
            return mix_rgb(GLASS_EDGE, GLASS_MID, smoothstep(0.0, 0.55, s))
        return mix_rgb(GLASS_MID, GLASS_TOP, smoothstep(0.55, 1.0, s))

    b.add_loft("glass", rings, centres, color_at, lambda i, j, p: 1.0,
               lambda i, j, p: ACCENT_PAINT, closed=False)


# ---------------------------------------------------------------------------
# Delta wings with lit leading edges and blinking tip lamps
# ---------------------------------------------------------------------------


def wing_top_z(x):
    return 0.050 - 0.048 * abs(x)


def wing_thickness(x):
    return 0.085 - 0.060 * abs(x)


def build_wing(b, side):
    s = side

    def top(x, y, lift=0.0):
        return (s * x, y, wing_top_z(s * x) + lift)

    def bot(x, y):
        return (s * x, y, wing_top_z(s * x) - wing_thickness(s * x))

    R0 = (0.165, 0.36)
    M0 = (0.52, 0.09)
    T0 = (0.985, -0.40)
    T1 = (0.950, -0.555)
    M1 = (0.50, -0.66)
    R1 = (0.25, -0.75)

    wing_centre = (s * 0.55, -0.2, -0.01)
    up = (0.0, 0.0, 1.0)
    down = (0.0, 0.0, -1.0)

    # Top skin: inner and outer panels get different tones.
    b.add_poly("hull", [top(*R0), top(*M0), top(*M1), top(*R1)], (0.47, 0.55, 0.71), 0.52, hint=up)
    b.add_poly("hull", [top(*M0), top(*T0), top(*T1), top(*M1)], (0.37, 0.44, 0.59), 0.46, hint=up)
    # Dark inset access panel on the inner wing with an accent-tinted marking.
    inset = [(0.255, 0.19), (0.465, 0.015), (0.450, -0.42), (0.315, -0.48)]
    b.add_poly("hull", [top(x, y, 0.003) for x, y in inset], (0.23, 0.28, 0.39), 0.42, hint=up)
    mark = [(0.315, 0.045), (0.415, 0.005), (0.415, -0.075), (0.315, -0.035)]
    b.add_poly("hull", [top(x, y, 0.006) for x, y in mark], TRIM_PALE, 0.55, accent=ACCENT_PAINT,
               hint=up)
    # Bottom skin.
    b.add_poly("hull", [bot(*R0), bot(*M0), bot(*M1), bot(*R1)], HULL_LOW, 0.22, hint=down)
    b.add_poly("hull", [bot(*M0), bot(*T0), bot(*T1), bot(*M1)], HULL_UNDER, 0.16, hint=down)

    # Edge faces.
    b.add_poly("hull", [top(*R0), top(*M0), bot(*M0), bot(*R0)], HULL_CHINE, 0.42, hint=(0, 0.6, 0.6))
    b.add_poly("hull", [top(*M0), top(*T0), bot(*T0), bot(*M0)], HULL_CHINE, 0.42, hint=(0, 0.6, 0.6))
    b.add_poly("hull", [top(*T1), top(*M1), bot(*M1), bot(*T1)], HULL_LOW, 0.28, hint=(0, -0.6, 0.6))
    b.add_poly("hull", [top(*M1), top(*R1), bot(*R1), bot(*M1)], HULL_LOW, 0.28, hint=(0, -0.6, 0.6))
    b.add_poly("hull", [top(*T0), top(*T1), bot(*T1), bot(*T0)], HULL_MID, 0.38, hint=(s, 0.0, 0.0))

    # Accent-tinted leading-edge bevel along the outer wing (takes player colour).
    inward = normalize((s * -0.050, 0.014, 0.0))

    def offset2(p, v, k):
        return (p[0] + v[0] * k, p[1] + v[1] * k)

    def lifted(p2, lift):
        return (s * p2[0], p2[1], wing_top_z(s * p2[0]) + lift)

    bevel_a = M0
    bevel_b = T0
    bevel_c = offset2(T0, inward, 0.060)
    bevel_d = offset2(M0, inward, 0.060)
    b.add_poly("hull",
               [lifted(bevel_a, 0.004), lifted(bevel_b, 0.004), lifted(bevel_c, 0.004), lifted(bevel_d, 0.004)],
               TRIM_PALE, 0.62, accent=ACCENT_PAINT, hint=up)

    # Lit strip inside the bevel (steady pulse, player accent colour).
    strip_a = offset2(lerp2(M0, T0, 0.10), inward, 0.024)
    strip_b = offset2(lerp2(M0, T0, 0.94), inward, 0.024)
    across = normalize((inward[0], inward[1], 0.0))
    width = 0.026
    sa0 = offset2(strip_a, (-across[0], -across[1]), width)
    sa1 = offset2(strip_a, (across[0], across[1]), width)
    sb0 = offset2(strip_b, (-across[0], -across[1]), width)
    sb1 = offset2(strip_b, (across[0], across[1]), width)
    b.add_poly("lamp",
               [lifted(sa0, 0.011), lifted(sa1, 0.011), lifted(sb1, 0.011), lifted(sb0, 0.011)],
               LAMP_SOFT, 0.0, accent=ACCENT_STRIP, hint=up)

    # Wingtip navigation lamp (blinks; left/right out of phase).
    nav_phase = 0.0 if s > 0 else 0.5
    nav = [(0.975, -0.415), (0.975, -0.500), (0.930, -0.500), (0.930, -0.415)]
    b.add_poly("lamp", [lifted(p, 0.010) for p in nav], LAMP_NAV, 0.0, accent=accent_nav(nav_phase), hint=up)


# ---------------------------------------------------------------------------
# Engine pods: octagonal nacelles with glowing top vents and nozzle discs
# ---------------------------------------------------------------------------

POD_CZ = -0.005
POD_STATIONS = [
    (-0.46, 0.078),
    (-0.62, 0.110),
    (-0.80, 0.118),
    (-0.93, 0.112),
    (-0.985, 0.096),
    (-1.005, 0.070),
    (-0.975, 0.050),
]


def build_pod(b, side):
    cx = side * 0.158
    rings = []
    centres = []
    for y, r in POD_STATIONS:
        ring = []
        for k in range(8):
            ang = 2.0 * math.pi * k / 8.0 + math.pi / 8.0
            ring.append((cx + r * math.cos(ang), y, POD_CZ + r * math.sin(ang)))
        rings.append(ring)
        centres.append((cx, y, POD_CZ))

    def color_at(i, j, p):
        up = smoothstep(-0.2, 0.7, math.sin(2.0 * math.pi * j / 8.0 + math.pi / 8.0))
        if i == len(POD_STATIONS) - 2 or i == len(POD_STATIONS) - 1:
            return HULL_DARK  # nozzle lip / inner wall
        return mix_rgb(HULL_CHINE, HULL_MID, up)

    def gloss_at(i, j, p):
        if i >= len(POD_STATIONS) - 2:
            return 0.35
        return 0.35 + 0.15 * smoothstep(-0.2, 0.7, math.sin(2.0 * math.pi * j / 8.0 + math.pi / 8.0))

    b.add_loft("hull", rings, centres, color_at, gloss_at, lambda i, j, p: (0.0, 0.0, 0.0, 0.0), closed=True)

    # Glowing nozzle disc recessed in the exhaust lip (visible when pitching).
    nozzle_centre = (cx, -0.985, POD_CZ)
    nozzle_ring = [(cx + 0.046 * math.cos(2.0 * math.pi * k / 8.0), -0.985,
                    POD_CZ + 0.046 * math.sin(2.0 * math.pi * k / 8.0)) for k in range(8)]
    b.add_fan("lamp", nozzle_centre, nozzle_ring, LAMP_WARM, 0.0, ACCENT_ENGINE, (0.0, -1.0, 0.0))

    # Dark housing frame + glowing vent panel on top of the pod.
    z_pod_top = POD_CZ + 0.118
    frame = [(cx - 0.070, -0.760, z_pod_top + 0.006), (cx + 0.070, -0.760, z_pod_top + 0.006),
             (cx + 0.070, -0.955, z_pod_top + 0.006), (cx - 0.070, -0.955, z_pod_top + 0.006)]
    b.add_poly("hull", frame, HULL_DARK, 0.35, hint=(0.0, 0.0, 1.0))
    vent = [(cx - 0.056, -0.776, z_pod_top + 0.010), (cx + 0.056, -0.776, z_pod_top + 0.010),
            (cx + 0.056, -0.940, z_pod_top + 0.010), (cx - 0.056, -0.940, z_pod_top + 0.010)]
    b.add_poly("lamp", vent, LAMP_WARM, 0.0, accent=ACCENT_ENGINE, hint=(0.0, 0.0, 1.0))


# ---------------------------------------------------------------------------
# Canted tail fins with blinking tip strips
# ---------------------------------------------------------------------------


def build_fin(b, side):
    s = side
    A = (s * 0.185, -0.40, 0.132)  # root front
    B = (s * 0.160, -0.84, 0.082)  # root rear
    C = (s * 0.345, -0.985, 0.395)  # tip rear
    D = (s * 0.340, -0.60, 0.445)  # tip front
    normal = normalize(cross(sub(D, A), sub(B, A)))
    if normal[0] * s < 0.0:
        normal = mul(normal, -1.0)
    half = 0.016
    outward = add(mul(normal, half), (0, 0, 0))
    inward = mul(normal, -half)
    face = [add(A, outward), add(D, outward), add(C, outward), add(B, outward)]
    back = [add(A, inward), add(B, inward), add(C, inward), add(D, inward)]
    b.add_poly("hull", face, (0.41, 0.49, 0.65), 0.58, hint=normal)
    b.add_poly("hull", back, (0.19, 0.23, 0.34), 0.30, hint=mul(normal, -1.0))
    centre = tuple((A[k] + B[k] + C[k] + D[k]) / 4.0 for k in range(3))
    edges = [(A, D), (D, C), (C, B), (B, A)]
    for p0, p1 in edges:
        mid = tuple((p0[k] + p1[k]) / 2.0 for k in range(3))
        hint = sub(mid, centre)
        b.add_poly("hull", [add(p0, outward), add(p1, outward), add(p1, inward), add(p0, inward)],
                   HULL_CHINE, 0.42, hint=hint)

    # Blinking lamp strip along the fin tip edge (outer face).
    strip_in = normalize(sub(A, D))
    d0 = add(D, mul(strip_in, 0.050))
    c0 = add(C, mul(strip_in, 0.050))
    lift = mul(normal, half + 0.005)
    phase = 0.25 if s > 0 else 0.75
    b.add_poly("lamp",
               [add(d0, lift), add(D, lift), add(C, lift), add(c0, lift)],
               LAMP_NAV, 0.0, accent=accent_nav(phase), hint=normal)


# ---------------------------------------------------------------------------
# Hull details: slotted vents, spine panel, nose barrel
# ---------------------------------------------------------------------------


def build_vents(b, side):
    s = side
    x0, x1 = 0.150, 0.228
    y_top, y_bot = 0.035, -0.275
    corners = [(s * x0, y_top), (s * x1, y_top), (s * x1, y_bot), (s * x0, y_bot)]
    b.add_poly("hull",
               [(x, y, fuselage_top_z(x, y) + 0.005) for x, y in corners],
               PANEL_DARK, 0.34, hint=(0.0, 0.0, 1.0))
    slit_x0, slit_x1 = 0.164, 0.214
    slit_len = 0.042
    for k in range(4):
        yc = 0.008 - k * 0.072
        z = fuselage_top_z(s * 0.5 * (slit_x0 + slit_x1), yc) + 0.011
        quad = [(s * slit_x0, yc + slit_len * 0.5, z), (s * slit_x1, yc + slit_len * 0.5, z),
                (s * slit_x1, yc - slit_len * 0.5, z), (s * slit_x0, yc - slit_len * 0.5, z)]
        b.add_poly("lamp", quad, LAMP_SOFT, 0.0, accent=ACCENT_VENT, hint=(0.0, 0.0, 1.0))


def build_spine(b):
    outline = [(0.050, 0.075), (0.060, -0.20), (0.044, -0.70), (-0.044, -0.70), (-0.060, -0.20),
               (-0.050, 0.075)]
    b.add_poly("hull",
               [(x, y, fuselage_top_z(x, y) + 0.008) for x, y in outline],
               SPINE_DARK, 0.46, hint=(0.0, 0.0, 1.0))
    # Two small accent chevrons on the spine behind the canopy.
    for k, y in enumerate((0.03, -0.06)):
        z = fuselage_top_z(0.0, y) + 0.011
        chev = [(-0.032, y + 0.012, z), (0.0, y - 0.010, z), (0.032, y + 0.012, z),
                (0.032, y + 0.002, z), (0.0, y - 0.020, z), (-0.032, y + 0.002, z)]
        b.add_poly("hull", chev, TRIM_PALE, 0.55, accent=ACCENT_PAINT, hint=(0.0, 0.0, 1.0))


def build_nose_barrel(b):
    stations = [(0.84, 0.024), (0.98, 0.020), (1.13, 0.016)]
    rings = []
    centres = []
    for y, r in stations:
        ring = []
        for k in range(6):
            ang = 2.0 * math.pi * k / 6.0
            ring.append((r * math.cos(ang), y, 0.022 + r * math.sin(ang)))
        rings.append(ring)
        centres.append((0.0, y, 0.022))
    b.add_loft("hull", rings, centres, lambda i, j, p: HULL_DARK,
               lambda i, j, p: 0.55, lambda i, j, p: (0.0, 0.0, 0.0, 0.0), closed=True)
    b.add_fan("hull", centres[-1], rings[-1], HULL_DARK, 0.4, (0.0, 0.0, 0.0, 0.0), (0.0, 1.0, 0.0))


# ---------------------------------------------------------------------------
# glTF export
# ---------------------------------------------------------------------------

MATERIALS = [
    {"name": "hull", "pbrMetallicRoughness": {"baseColorFactor": [1.0, 1.0, 1.0, 1.0],
                                              "metallicFactor": 0.55, "roughnessFactor": 0.38}},
    {"name": "glass", "pbrMetallicRoughness": {"baseColorFactor": [1.0, 1.0, 1.0, 1.0],
                                               "metallicFactor": 0.2, "roughnessFactor": 0.08}},
    {"name": "lamp", "pbrMetallicRoughness": {"baseColorFactor": [0.06, 0.07, 0.09, 1.0],
                                              "metallicFactor": 0.0, "roughnessFactor": 0.6},
     "emissiveFactor": [1.0, 1.0, 1.0]},
]


def build():
    builder = ShipBuilder()
    build_fuselage(builder)
    build_canopy(builder)
    build_spine(builder)
    build_nose_barrel(builder)
    for side in (1, -1):
        build_wing(builder, side)
        build_pod(builder, side)
        build_fin(builder, side)
        build_vents(builder, side)

    chunks = []

    def add_chunk(fmt, values):
        data = struct.pack("<" + fmt * len(values), *values)
        while len(data) % 4 != 0:
            data += b"\x00"
        offset = sum(len(c) for c in chunks)
        chunks.append(data)
        return offset, len(data)

    accessors = []
    buffer_views = []
    primitives = []
    total_triangles = 0
    total_vertices = 0
    for material_index, material in enumerate(MATERIALS):
        part = builder.parts[material["name"]]
        if not part.indices:
            continue
        flat_positions = [c for p in part.positions for c in p]
        flat_normals = [c for n in part.normals for c in n]
        flat_colors = [c for col in part.colors for c in col]
        flat_accents = [c for a in part.accents for c in a]

        pos_view = len(buffer_views)
        off, size = add_chunk("f", flat_positions)
        buffer_views.append({"buffer": 0, "byteOffset": off, "byteLength": size, "target": 34962})
        nrm_view = len(buffer_views)
        off, size = add_chunk("f", flat_normals)
        buffer_views.append({"buffer": 0, "byteOffset": off, "byteLength": size, "target": 34962})
        col_view = len(buffer_views)
        off, size = add_chunk("f", flat_colors)
        buffer_views.append({"buffer": 0, "byteOffset": off, "byteLength": size, "target": 34962})
        acc_view = len(buffer_views)
        off, size = add_chunk("f", flat_accents)
        buffer_views.append({"buffer": 0, "byteOffset": off, "byteLength": size, "target": 34962})
        idx_view = len(buffer_views)
        off, size = add_chunk("I", part.indices)
        buffer_views.append({"buffer": 0, "byteOffset": off, "byteLength": size, "target": 34963})

        vertex_count = len(part.positions)
        xs = flat_positions[0::3]
        ys = flat_positions[1::3]
        zs = flat_positions[2::3]
        acc_pos = len(accessors)
        accessors.append({"bufferView": pos_view, "componentType": 5126, "count": vertex_count,
                          "type": "VEC3", "min": [min(xs), min(ys), min(zs)],
                          "max": [max(xs), max(ys), max(zs)]})
        acc_nrm = len(accessors)
        accessors.append({"bufferView": nrm_view, "componentType": 5126, "count": vertex_count,
                          "type": "VEC3"})
        acc_col = len(accessors)
        accessors.append({"bufferView": col_view, "componentType": 5126, "count": vertex_count,
                          "type": "VEC4"})
        acc_acc = len(accessors)
        accessors.append({"bufferView": acc_view, "componentType": 5126, "count": vertex_count,
                          "type": "VEC4"})
        acc_idx = len(accessors)
        accessors.append({"bufferView": idx_view, "componentType": 5125,
                          "count": len(part.indices), "type": "SCALAR"})
        primitives.append({
            "attributes": {"POSITION": acc_pos, "NORMAL": acc_nrm, "COLOR_0": acc_col,
                           "COLOR_1": acc_acc},
            "indices": acc_idx,
            "material": material_index,
        })
        total_triangles += len(part.indices) // 3
        total_vertices += vertex_count

    blob = b"".join(chunks)
    encoded = base64.b64encode(blob).decode("ascii")
    gltf = {
        "asset": {"version": "2.0", "generator": "Cosmic Wings tools/make_raptor_mesh.py"},
        "scene": 0,
        "scenes": [{"name": "PlayerRaptor", "nodes": [0]}],
        "nodes": [{"name": "player_raptor", "mesh": 0}],
        "meshes": [{"name": "player_raptor", "primitives": primitives}],
        "materials": MATERIALS,
        "accessors": accessors,
        "bufferViews": buffer_views,
        "buffers": [{"byteLength": len(blob),
                     "uri": "data:application/octet-stream;base64," + encoded}],
    }
    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    OUTPUT.write_text(json.dumps(gltf, indent=2), encoding="utf-8")
    print(f"wrote {OUTPUT.relative_to(ROOT)} ({total_vertices} vertices, {total_triangles} triangles, "
          f"{len(primitives)} primitives, {len(blob)} buffer bytes)")


if __name__ == "__main__":
    build()
