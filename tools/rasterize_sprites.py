#!/usr/bin/env python3
"""Rasterize the vector sprite set into high-resolution RGBA PNGs.

Usage:
    python tools/rasterize_sprites.py                 # all SVGs at 2x canvas
    python tools/rasterize_sprites.py --scale 2 --only player_raptor,boss_final
    python tools/rasterize_sprites.py --force         # re-render everything
    python tools/rasterize_sprites.py --list          # show outputs only

Every SVG in assets/art/svg (and the derived animated-layer SVGs in
assets/art/svg/layers, see tools/derive_enemy_layers.py) is rendered with
rsvg-convert at `--scale` x its authored canvas (default 2x: 512 -> 1024 px,
256 -> 512 px, 128 -> 256 px, 64 -> 128 px; 1024x576 -> 2048x1152). The vector
source stays the single source of truth, so sprites stay crisp at Full HD, 2K
and 4K.

Outputs go to assets/art/png/ (override with --out-dir):
    <stem>_<size>.png          square canvases, e.g. player_raptor_1024.png
    <stem>_<w>x<h>.png         non-square canvases, e.g. bg_space_far_2048x1152.png

Existing outputs newer than their SVG are skipped unless --force is given.
The engine builds a full mip chain for every uploaded texture
(src/renderer/MipChain.cpp), so the 2x rasters also minify cleanly.

Requires rsvg-convert (MSYS2: mingw-w64-ucrt-x86_64-librsvg).
"""

from __future__ import annotations

import argparse
import re
import shutil
import subprocess
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

MSYS2_RSVG = Path(r"C:\msys64\ucrt64\bin\rsvg-convert.exe")
REPO_ROOT = Path(__file__).resolve().parent.parent


def find_rsvg() -> str | None:
    found = shutil.which("rsvg-convert")
    if found:
        return found
    if MSYS2_RSVG.exists():
        return str(MSYS2_RSVG)
    return None


def svg_canvas(svg: Path) -> tuple[int, int]:
    """Returns the authored canvas size from width/height (or viewBox)."""
    root = ET.parse(svg).getroot()

    def parse_length(value: str | None) -> int | None:
        if not value:
            return None
        match = re.match(r"\s*([0-9]+(?:\.[0-9]+)?)", value)
        return int(round(float(match.group(1)))) if match else None

    width = parse_length(root.get("width"))
    height = parse_length(root.get("height"))
    if width and height:
        return width, height
    view_box = (root.get("viewBox") or "").replace(",", " ").split()
    if len(view_box) == 4:
        return int(round(float(view_box[2]))), int(round(float(view_box[3])))
    raise ValueError("cannot determine canvas size")


def output_name(stem: str, width: int, height: int) -> str:
    return f"{stem}_{width}.png" if width == height else f"{stem}_{width}x{height}.png"


def main() -> int:
    parser = argparse.ArgumentParser(description="Rasterize Cosmic Wings SVGs to high-resolution PNGs.")
    parser.add_argument("--scale", type=float, default=2.0, help="raster scale relative to the SVG canvas (default 2.0)")
    parser.add_argument("--only", action="append", default=[], help="comma-separated sprite stems to process (repeatable)")
    parser.add_argument("--force", action="store_true", help="re-render even when the PNG is newer than the SVG")
    parser.add_argument("--list", action="store_true", help="print the planned outputs without rendering")
    parser.add_argument("--src-dir", type=Path, default=REPO_ROOT / "assets/art/svg")
    parser.add_argument("--out-dir", type=Path, default=REPO_ROOT / "assets/art/png")
    args = parser.parse_args()

    if args.scale <= 0:
        print("error: --scale must be positive")
        return 2

    selected: set[str] = set()
    for chunk in args.only:
        selected.update(part.strip() for part in chunk.split(",") if part.strip())

    svgs = sorted(args.src_dir.glob("*.svg"))
    layers_dir = args.src_dir / "layers"
    if layers_dir.is_dir():
        svgs += sorted(layers_dir.glob("*.svg"))
    if selected:
        svgs = [svg for svg in svgs if svg.stem in selected]
        missing = selected - {svg.stem for svg in svgs}
        if missing:
            print("warning: unknown sprite stem(s): " + ", ".join(sorted(missing)))
    if not svgs:
        print("error: no SVG files found in " + str(args.src_dir))
        return 1

    rsvg = None if args.list else find_rsvg()
    if not args.list and rsvg is None:
        print("error: rsvg-convert not found (install MSYS2 mingw-w64-ucrt-x86_64-librsvg)")
        return 1

    args.out_dir.mkdir(parents=True, exist_ok=True)
    rendered = skipped = failed = 0
    total_bytes = 0
    for svg in svgs:
        try:
            canvas_w, canvas_h = svg_canvas(svg)
        except (ET.ParseError, ValueError) as exc:
            print(f"FAIL {svg.name}: {exc}")
            failed += 1
            continue
        width = max(1, int(round(canvas_w * args.scale)))
        height = max(1, int(round(canvas_h * args.scale)))
        out = args.out_dir / output_name(svg.stem, width, height)
        if args.list:
            print(f"{svg.name} -> {out.name} ({width}x{height})")
            continue
        if not args.force and out.exists() and out.stat().st_mtime >= svg.stat().st_mtime:
            skipped += 1
            total_bytes += out.stat().st_size
            continue
        result = subprocess.run(
            [rsvg, "-w", str(width), "-h", str(height), "-o", str(out), str(svg)],
            capture_output=True,
            text=True,
        )
        if result.returncode != 0 or not out.exists():
            print(f"FAIL {svg.name}: {result.stderr.strip()}")
            failed += 1
            continue
        rendered += 1
        total_bytes += out.stat().st_size

    if args.list:
        print(f"{len(svgs)} sprite(s) would be rasterized at scale {args.scale:g}")
        return 0
    print(
        f"rasterized {rendered}, up-to-date {skipped}, failed {failed} "
        f"({len(svgs)} SVGs, scale {args.scale:g}, total {total_bytes / (1024 * 1024):.1f} MiB in {args.out_dir})"
    )
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
