"""Rotate the Blender-exported Raptor GLB from glTF Y-up into the engine's
mesh space (nose +Y, up +Z, right +X) and write the runtime asset.

Blender exports glTF with +Y up and the ship's nose along -Z. Project Cosmic
Wings' mesh pipeline (see docs/ASSET_PIPELINE.md) authors models with the
nose along +Y and the hull top along +Z, so this tool rewrites every POSITION
and NORMAL accessor in place with the rotation

    (x, y, z)  ->  (x, -z, y)

which is a +90 degree turn around X (proper rotation, winding preserved).
Everything else (materials, node names, UVs) is copied byte-for-byte.

Usage:
    python tools/prep_raptor_glb.py [source.glb] [dest.glb]
"""

from __future__ import annotations

import json
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_SRC = ROOT / "build-mingw" / "blender" / "out" / "player_raptor.glb"
DEFAULT_DST = ROOT / "assets" / "models" / "player_raptor.glb"

GLB_MAGIC = 0x46546C67
CHUNK_JSON = 0x4E4F534A
CHUNK_BIN = 0x004E4942

COMPONENT_FLOAT = 5126


def rotate_vec3(data: bytearray, base: int) -> None:
    x, y, z = struct.unpack_from("<fff", data, base)
    struct.pack_into("<fff", data, base, x, -z, y)


def convert(src: Path, dst: Path) -> tuple[int, int]:
    raw = src.read_bytes()
    magic, version, _total = struct.unpack_from("<III", raw, 0)
    if magic != GLB_MAGIC or version != 2:
        raise SystemExit(f"{src} is not a glTF 2.0 binary (.glb)")

    json_len, json_type = struct.unpack_from("<II", raw, 12)
    if json_type != CHUNK_JSON:
        raise SystemExit("first GLB chunk is not JSON")
    doc = json.loads(raw[20 : 20 + json_len].decode("utf-8"))

    bin_start = 20 + json_len
    bin_len, bin_type = struct.unpack_from("<II", raw, bin_start)
    if bin_type != CHUNK_BIN:
        raise SystemExit("second GLB chunk is not BIN")
    bin_offset = bin_start + 8
    blob = bytearray(raw[bin_offset : bin_offset + bin_len])

    accessors = doc.get("accessors", [])
    views = doc.get("bufferViews", [])
    rotated = 0
    for mesh in doc.get("meshes", []):
        for prim in mesh.get("primitives", []):
            attrs = prim.get("attributes", {})
            for key in ("POSITION", "NORMAL"):
                if key not in attrs:
                    continue
                acc = accessors[attrs[key]]
                if acc.get("componentType") != COMPONENT_FLOAT or acc.get("type") != "VEC3":
                    raise SystemExit(f"unexpected {key} accessor layout")
                view = views[acc["bufferView"]]
                stride = view.get("byteStride") or 12
                base = view.get("byteOffset", 0) + acc.get("byteOffset", 0)
                count = acc["count"]
                for i in range(count):
                    rotate_vec3(blob, base + i * stride)
                rotated += count

    # Reassemble the GLB with the original JSON chunk untouched.
    out = bytearray()
    out += struct.pack("<III", GLB_MAGIC, 2, 0)  # total length patched below
    json_bytes = raw[20 : 20 + json_len]
    out += struct.pack("<II", json_len, CHUNK_JSON) + json_bytes
    out += struct.pack("<II", len(blob), CHUNK_BIN) + bytes(blob)
    struct.pack_into("<I", out, 8, len(out))
    dst.parent.mkdir(parents=True, exist_ok=True)
    dst.write_bytes(out)
    return rotated, len(doc.get("meshes", []))


def main() -> None:
    src = Path(sys.argv[1]) if len(sys.argv) > 1 else DEFAULT_SRC
    dst = Path(sys.argv[2]) if len(sys.argv) > 2 else DEFAULT_DST
    rotated, meshes = convert(src, dst)
    print(f"wrote {dst} ({dst.stat().st_size} bytes, {meshes} meshes, {rotated} vectors rotated)")


if __name__ == "__main__":
    main()
