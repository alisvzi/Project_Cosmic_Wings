#!/usr/bin/env python3
"""Generates per-sprite lamp mask textures (assets/art/png/<stem>_lamps_512.png).

The sprite shader (fs_sprite.sc) used to blink / self-illuminate every bright,
saturated, non-red pixel, which also lit up the ship's cockpit glass, the
enemies' eyes, beaks and firing tubes. Instead each masked sprite now carries
an explicit lamp map: the painted light pixels (bright + saturated + non-red,
the same heuristic the shader used to apply) minus hand-picked exclusion boxes
for eyes, beaks, firing tubes and cockpit glass. The shader samples the mask
(s_texLamp) and restricts both the lamp blink and the emissive glow to it, so
lights only ever appear where the art actually paints indicator lamps.

Every derived enemy layer gets its own mask (the lamp pixels it contains), so
hinged wings / heads keep their lamps aligned with the layer they belong to.
Masks are 512x512 grayscale (R=G=B, opaque) and are sampled with the same UVs
as the sprite itself.

Requires ffmpeg on PATH for PNG decode/encode (no Python imaging libraries).
Run from the repository root:

    python tools/make_lamp_masks.py
"""

from __future__ import annotations

import math
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PNG_DIR = ROOT / "assets" / "art" / "png"
MASK_SIZE = 512

# Exclusion boxes in normalised canvas UV (x0, y0, x1, y1; y down from the top).
# These are the parts that must NOT light up or blink: eyes/visors, beaks and
# firing tubes (launcher bodies, muzzles and cannon mouths), plus the Raptor's
# cockpit glass. Every other painted light pixel stays a lamp.
EXCLUDE: dict[str, list[tuple[float, float, float, float]]] = {
    "enemy_drone": [
        (0.31, 0.42, 0.69, 0.53),  # visor eyes + centre bridge
        (0.40, 0.52, 0.60, 0.68),  # beak
        (0.40, 0.68, 0.60, 0.97),  # launcher tube + muzzle
    ],
    "enemy_weaver": [
        (0.33, 0.46, 0.49, 0.58),  # eye, port
        (0.50, 0.43, 0.69, 0.63),  # big lens eye, starboard
        (0.41, 0.54, 0.57, 0.68),  # beak
        (0.40, 0.66, 0.60, 0.97),  # launcher tube + muzzle
    ],
    "enemy_lancer": [
        (0.30, 0.33, 0.70, 0.47),  # visor / eyes
        (0.40, 0.45, 0.60, 0.63),  # beak
        (0.03, 0.62, 0.21, 0.80),  # port cannon muzzle
        (0.79, 0.62, 0.97, 0.80),  # starboard cannon muzzle
        (0.40, 0.63, 0.60, 0.97),  # centre launcher tube + muzzle
    ],
    "player_raptor": [
        (0.38, 0.16, 0.62, 0.47),  # cockpit glass gem
    ],
}

# Mask stem -> (source art stem whose pixels are classified, exclusion family).
MASK_STEMS: dict[str, tuple[str, str]] = {}
for _family in ("enemy_drone", "enemy_weaver", "enemy_lancer"):
    _layers = ["", "_base", "_wing", "_over", "_head"]
    if _family == "enemy_lancer":
        _layers = ["", "_base", "_head"]
    for _layer in _layers:
        MASK_STEMS[_family + _layer] = (_family + _layer, _family)
MASK_STEMS["player_raptor"] = ("player_raptor", "player_raptor")
MASK_STEMS["player_raptor_2"] = ("player_raptor_2", "player_raptor")


def smoothstep(edge0: float, edge1: float, x: float) -> float:
    t = max(0.0, min(1.0, (x - edge0) / (edge1 - edge0)))
    return t * t * (3.0 - 2.0 * t)


def decode_png(path: Path) -> tuple[int, int, bytes]:
    raw = subprocess.run(
        ["ffmpeg", "-v", "error", "-i", str(path), "-f", "rawvideo", "-pix_fmt", "rgba", "-"],
        check=True,
        capture_output=True,
    ).stdout
    pixels = len(raw) // 4
    side = int(math.isqrt(pixels))
    if side * side != pixels:
        raise RuntimeError(f"{path}: expected a square RGBA image, got {pixels} pixels")
    return side, side, raw


def encode_png(path: Path, width: int, height: int, rgba: bytes) -> None:
    subprocess.run(
        [
            "ffmpeg", "-v", "error", "-y",
            "-f", "rawvideo", "-pix_fmt", "rgba", "-s", f"{width}x{height}", "-i", "-",
            "-frames:v", "1", str(path),
        ],
        input=rgba,
        check=True,
    )


def build_mask(source_stem: str, family: str) -> tuple[int, int, bytes]:
    source = PNG_DIR / f"{source_stem}_1024.png"
    if not source.exists():
        raise FileNotFoundError(source)
    width, height, raw = decode_png(source)
    boxes = EXCLUDE[family]

    # 1) Lamp heuristic per pixel, minus the excluded regions.
    mask = [0.0] * (width * height)
    for y in range(height):
        v = (y + 0.5) / height
        row = y * width * 4
        out_row = y * width
        for x in range(width):
            i = row + x * 4
            a = raw[i + 3] / 255.0
            if a <= 0.02:
                continue
            r = raw[i] / 255.0
            g = raw[i + 1] / 255.0
            b = raw[i + 2] / 255.0
            mx = max(r, g, b)
            mn = min(r, g, b)
            chroma = (mx - mn) / mx if mx > 1.0e-4 else 0.0
            bright = smoothstep(0.55, 0.80, mx)
            chroma_mask = smoothstep(0.30, 0.55, chroma)
            if r > 1.9 * g and r > 1.9 * b:
                continue  # red-dominant paint (combs, red feathers) is never a lamp
            m = bright * chroma_mask * a
            if m <= 0.004:
                continue
            u = (x + 0.5) / width
            excluded = False
            for x0, y0, x1, y1 in boxes:
                if x0 <= u <= x1 and y0 <= v <= y1:
                    excluded = True
                    break
            if not excluded:
                mask[out_row + x] = m

    # 2) Feather with a 3x3 box blur so mask edges stay soft.
    blurred = [0.0] * (width * height)
    for y in range(height):
        for x in range(width):
            total = 0.0
            for dy in (-1, 0, 1):
                yy = min(max(y + dy, 0), height - 1)
                for dx in (-1, 0, 1):
                    xx = min(max(x + dx, 0), width - 1)
                    total += mask[yy * width + xx]
            blurred[y * width + x] = total / 9.0

    # 3) Box-downsample to MASK_SIZE x MASK_SIZE.
    step = width // MASK_SIZE
    if step < 1 or width % MASK_SIZE != 0:
        raise RuntimeError(f"{source}: size {width} is not a multiple of {MASK_SIZE}")
    out = bytearray(MASK_SIZE * MASK_SIZE * 4)
    area = float(step * step)
    for y in range(MASK_SIZE):
        for x in range(MASK_SIZE):
            total = 0.0
            for dy in range(step):
                base = (y * step + dy) * width + x * step
                for dx in range(step):
                    total += blurred[base + dx]
            value = int(max(0.0, min(1.0, total / area)) * 255.0 + 0.5)
            o = (y * MASK_SIZE + x) * 4
            out[o] = value
            out[o + 1] = value
            out[o + 2] = value
            out[o + 3] = 255
    return MASK_SIZE, MASK_SIZE, bytes(out)


def main() -> None:
    PNG_DIR.mkdir(parents=True, exist_ok=True)
    for mask_stem, (source_stem, family) in MASK_STEMS.items():
        width, height, rgba = build_mask(source_stem, family)
        out_path = PNG_DIR / f"{mask_stem}_lamps_512.png"
        encode_png(out_path, width, height, rgba)
        lit = sum(1 for i in range(0, len(rgba), 4) if rgba[i] > 32)
        print(f"wrote {out_path.relative_to(ROOT)} ({lit} lit texels)")


if __name__ == "__main__":
    main()
