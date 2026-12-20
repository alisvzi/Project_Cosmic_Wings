"""Generates assets/models/demo_ship.gltf — an original low-poly showcase ship.

The mesh is embedded as a base64 data URI so the glTF is a single portable
file. Run from the repository root:

    python tools/make_demo_asset.py
"""

from __future__ import annotations

import base64
import json
import math
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUTPUT = ROOT / "assets" / "models" / "demo_ship.gltf"

# Key points of the ship (x right, y up, z towards the viewer).
N = (0.00, 1.25, 0.05)
R1 = (0.00, 0.45, 0.38)
R2 = (0.00, -0.55, 0.34)
LM = (-0.38, -0.10, 0.16)
RM = (0.38, -0.10, 0.16)
LT = (-1.15, -0.55, 0.02)
RT = (1.15, -0.55, 0.02)
LB = (-0.45, -0.80, 0.04)
RB = (0.45, -0.80, 0.04)
TB = (0.00, -0.90, 0.22)

# Counter-clockwise triangles seen from +Z, with a per-face tint.
FACES = [
    ((N, LM, R1), (0.92, 0.98, 1.00)),
    ((N, R1, RM), (0.92, 0.98, 1.00)),
    ((LM, R2, R1), (0.78, 0.88, 1.00)),
    ((R1, R2, RM), (0.78, 0.88, 1.00)),
    ((LM, LT, LB), (0.55, 0.68, 0.95)),
    ((LM, LB, R2), (0.62, 0.75, 0.98)),
    ((RM, RB, RT), (0.55, 0.68, 0.95)),
    ((R2, RB, RM), (0.62, 0.75, 0.98)),
    ((LB, TB, RB), (0.70, 0.80, 1.00)),
    ((R2, LB, TB), (0.70, 0.80, 1.00)),
    ((R2, TB, RB), (0.70, 0.80, 1.00)),
    ((LB, RB, TB), (0.30, 0.36, 0.52)),
]


def sub(a, b):
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def normalize(v):
    length = math.sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2])
    if length <= 1e-8:
        return (0.0, 0.0, 1.0)
    return (v[0] / length, v[1] / length, v[2] / length)


def build():
    positions = []
    normals = []
    colors = []
    indices = []

    for corners, tint in FACES:
        normal = normalize(cross(sub(corners[1], corners[0]), sub(corners[2], corners[0])))
        base = len(positions) // 3  # vertex index (positions stores 3 floats per vertex)
        for corner in corners:
            positions.extend(corner)
            normals.extend(normal)
            colors.extend((tint[0], tint[1], tint[2], 1.0))
        indices.extend((base, base + 1, base + 2))

    # Hover animation: gentle vertical bob, looped.
    times = [0.0, 0.5, 1.0]
    translations = [0.0, 0.0, 0.0, 0.0, 0.16, 0.0, 0.0, 0.0, 0.0]

    chunks = []

    def add_chunk(fmt, values):
        data = struct.pack("<" + fmt * len(values), *values)
        while len(data) % 4 != 0:
            data += b"\x00"
        offset = sum(len(c) for c in chunks)
        chunks.append(data)
        return offset, len(data)

    pos_offset, pos_len = add_chunk("f", positions)
    nrm_offset, nrm_len = add_chunk("f", normals)
    col_offset, col_len = add_chunk("f", colors)
    idx_offset, idx_len = add_chunk("H", indices)
    time_offset, time_len = add_chunk("f", times)
    tr_offset, tr_len = add_chunk("f", translations)

    blob = b"".join(chunks)
    encoded = base64.b64encode(blob).decode("ascii")

    xs = positions[0::3]
    ys = positions[1::3]
    zs = positions[2::3]

    gltf = {
        "asset": {"version": "2.0", "generator": "Cosmic Wings tools/make_demo_asset.py"},
        "scene": 0,
        "scenes": [{"name": "DemoScene", "nodes": [0]}],
        "nodes": [{"name": "demo_ship", "mesh": 0}],
        "meshes": [
            {
                "name": "demo_ship",
                "primitives": [
                    {
                        "attributes": {
                            "POSITION": 0,
                            "NORMAL": 1,
                            "COLOR_0": 2,
                        },
                        "indices": 3,
                        "material": 0,
                    }
                ],
            }
        ],
        "materials": [
            {
                "name": "hull",
                "pbrMetallicRoughness": {
                    "baseColorFactor": [0.95, 0.97, 1.0, 1.0],
                    "metallicFactor": 0.6,
                    "roughnessFactor": 0.45,
                },
            }
        ],
        "animations": [
            {
                "name": "hover",
                "channels": [
                    {"sampler": 0, "target": {"node": 0, "path": "translation"}}
                ],
                "samplers": [{"input": 4, "output": 5, "interpolation": "LINEAR"}],
            }
        ],
        "accessors": [
            {
                "bufferView": 0,
                "componentType": 5126,
                "count": len(xs),
                "type": "VEC3",
                "min": [min(xs), min(ys), min(zs)],
                "max": [max(xs), max(ys), max(zs)],
            },
            {"bufferView": 1, "componentType": 5126, "count": len(xs), "type": "VEC3"},
            {"bufferView": 2, "componentType": 5126, "count": len(xs), "type": "VEC4"},
            {"bufferView": 3, "componentType": 5123, "count": len(indices), "type": "SCALAR"},
            {
                "bufferView": 4,
                "componentType": 5126,
                "count": len(times),
                "type": "SCALAR",
                "min": [min(times)],
                "max": [max(times)],
            },
            {"bufferView": 5, "componentType": 5126, "count": len(times), "type": "VEC3"},
        ],
        "bufferViews": [
            {"buffer": 0, "byteOffset": pos_offset, "byteLength": pos_len, "target": 34962},
            {"buffer": 0, "byteOffset": nrm_offset, "byteLength": nrm_len, "target": 34962},
            {"buffer": 0, "byteOffset": col_offset, "byteLength": col_len, "target": 34962},
            {"buffer": 0, "byteOffset": idx_offset, "byteLength": idx_len, "target": 34963},
            {"buffer": 0, "byteOffset": time_offset, "byteLength": time_len},
            {"buffer": 0, "byteOffset": tr_offset, "byteLength": tr_len},
        ],
        "buffers": [
            {
                "byteLength": len(blob),
                "uri": "data:application/octet-stream;base64," + encoded,
            }
        ],
    }

    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    OUTPUT.write_text(json.dumps(gltf, indent=2), encoding="utf-8")
    print(f"wrote {OUTPUT} ({len(xs)} vertices, {len(indices) // 3} triangles)")


if __name__ == "__main__":
    build()
