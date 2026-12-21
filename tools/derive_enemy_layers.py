#!/usr/bin/env python3
"""Derive animated layer SVGs (wing / head / body splits) from the enemy sprites.

Usage:
    python tools/derive_enemy_layers.py            # write assets/art/svg/layers/*.svg
    python tools/derive_enemy_layers.py --check    # verify the split is complete
    python tools/derive_enemy_layers.py --out-dir build-mingw/layers

The runtime animates enemy wings and heads as rigid, hinged layers instead of
deforming the whole sprite (which reads as jelly). To make that possible each
enemy SVG is split into full-canvas 512x512 layers that keep the original
paint order:

    enemy_drone   base -> wing -> over -> head
    enemy_weaver  base -> wing -> over -> head
    enemy_lancer  base -> head

- base  : tail fan, backpack and body foundation (everything painted first)
- wing  : the port wing group (`#wing` / `#sweptWing`) plus the rim accents
          that ride on its silhouette; the runtime draws it twice, mirrored
          for the starboard wing, and rotates each copy around the wing-root
          pivot listed in PIVOTS. Body-side rim accents stay in `over`.
- over  : harness, breastplate, launcher, shoulders and the contact shade
          that sits under the head; painted above the wings.
- head  : head, helmet, visor, comb, beak and cheeks as one rigid piece that
          hinges at the neck pivot listed in PIVOTS.

Every layer repeats the source `<defs>` verbatim (gradients, `#wing`, `#bolt`,
...) so each derived SVG renders standalone with rsvg-convert. Node indices
refer to the top-level drawable children of the source SVG (comments and
`<defs>` excluded). Re-running the script is idempotent; the source SVGs are
never modified.

Pivots are in the 512x512 authored canvas (y down) and are consumed by
src/app/GameScene.cpp (kEnemyPivot... constants) - keep both in sync.
"""

from __future__ import annotations

import argparse
import copy
import re
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parent.parent
SVG_NS = "http://www.w3.org/2000/svg"
XLINK_NS = "http://www.w3.org/1999/xlink"

# Top-level drawable node indices per layer (inclusive ranges, source order).
# `drop` lists nodes that are deliberately omitted because the runtime derives
# them by mirroring the port-side layer across the canvas centre line.
LAYERS: dict[str, dict[str, list[tuple[int, int]]]] = {
    "enemy_drone": {
        "base": [(0, 14)],
        "wing": [(15, 15), (151, 151)],
        # 150 is the detached highlight arc above the wing root; it stays with
        # the body so it does not swing away when the wing hinges.
        "over": [(17, 62), (150, 150), (153, 153)],
        "head": [(63, 149)],
    },
    "enemy_weaver": {
        "base": [(0, 8)],
        "wing": [(9, 9), (178, 178), (180, 180)],
        "over": [(11, 70)],
        "head": [(71, 177)],
    },
    "enemy_lancer": {
        "base": [(0, 50), (135, 137)],
        "head": [(51, 134)],
    },
}

# Nodes intentionally not copied into any layer (mirrored counterparts that the
# runtime draws by flipping the port wing / its accents).
DROPPED: dict[str, list[int]] = {
    "enemy_drone": [16, 152],
    "enemy_weaver": [10, 179],
    "enemy_lancer": [],
}

# Nodes whose `d` holds several sub-paths for both body sides in one element:
# {source: {node_index: subpath_index_to_keep}}. The weaver's trailing rim
# accent (node 180) draws the port and starboard strokes in one path; the wing
# layer keeps only the port stroke because the runtime mirrors it for the
# starboard wing (keeping both would drag a stray stroke across the sprite).
SPLIT_SUBPATHS: dict[str, dict[int, int]] = {
    "enemy_weaver": {180: 0},
}

# Hinge pivots in authored canvas pixels (512x512, y down). These are the
# attachment points read off the wing-root / neck geometry of each SVG; the
# runtime rotates layers around them, so moving a pivot only changes motion,
# never the layer art.
PIVOTS = {
    # Wing root: inner wing edge between (181,221) and (192,290).
    "enemy_drone_wing": (186, 255),
    # Wing root: inner sweptWing edge between (216,257) and (205,292).
    "enemy_weaver_wing": (209, 260),
    # Neck base under the jaw / wattles, below the visor centre.
    "enemy_drone_head": (256, 340),
    "enemy_weaver_head": (256, 335),
    "enemy_lancer_head": (256, 330),
}


def register_namespaces() -> None:
    ET.register_namespace("", SVG_NS)
    ET.register_namespace("xlink", XLINK_NS)


def load_children(svg_path: Path) -> tuple[ET.Element, ET.Element, list[ET.Element]]:
    """Returns (root, defs, top-level drawable elements) preserving order."""
    parser = ET.XMLParser(target=ET.TreeBuilder(insert_comments=True))
    root = ET.parse(svg_path, parser=parser).getroot()
    defs = None
    drawables: list[ET.Element] = []
    for child in root:
        if child.tag is ET.Comment:
            continue
        tag = child.tag.rsplit("}", 1)[-1]
        if tag == "defs":
            defs = child
        else:
            drawables.append(child)
    if defs is None:
        raise ValueError(f"{svg_path.name}: no <defs> block")
    return root, defs, drawables


def selected_indices(ranges: list[tuple[int, int]]) -> list[int]:
    out: list[int] = []
    for lo, hi in ranges:
        out.extend(range(lo, hi + 1))
    return out


def validate(name: str, count: int) -> list[str]:
    errors: list[str] = []
    seen: dict[int, str] = {}
    for layer, ranges in LAYERS[name].items():
        for idx in selected_indices(ranges):
            if idx < 0 or idx >= count:
                errors.append(f"{name}: layer '{layer}' index {idx} out of range (0..{count - 1})")
            elif idx in seen:
                errors.append(f"{name}: index {idx} assigned to both '{seen[idx]}' and '{layer}'")
            else:
                seen[idx] = layer
    for idx in DROPPED.get(name, []):
        if idx in seen:
            errors.append(f"{name}: dropped index {idx} is also in layer '{seen[idx]}'")
    missing = [idx for idx in range(count) if idx not in seen and idx not in DROPPED.get(name, [])]
    if missing:
        errors.append(f"{name}: unassigned top-level nodes {missing}")
    return errors


def keep_subpath(node: ET.Element, index: int) -> ET.Element:
    """Returns a copy of a path element containing only sub-path `index`."""
    parts = [part.strip() for part in re.split(r"(?=M)", node.get("d", "")) if part.strip()]
    if index < 0 or index >= len(parts):
        raise ValueError(f"sub-path {index} out of range (element has {len(parts)})")
    clone = copy.deepcopy(node)
    clone.set("d", parts[index])
    return clone


def build_layer_svg(root: ET.Element, defs: ET.Element, nodes: list[ET.Element],
                    source_name: str, layer: str) -> ET.ElementTree:
    new_root = ET.Element(f"{{{SVG_NS}}}svg", dict(root.attrib))
    new_root.append(ET.Comment(
        f" Derived layer '{layer}' of {source_name} - generated by "
        f"tools/derive_enemy_layers.py; edit the source sprite instead. "))
    # Copy <defs> verbatim (gradients, wing groups, bolts) so the layer renders
    # standalone and references such as xlink:href="#wing" keep resolving.
    new_root.append(copy.deepcopy(defs))
    for node in nodes:
        new_root.append(copy.deepcopy(node))
    tree = ET.ElementTree(new_root)
    ET.indent(tree, space="  ")
    return tree


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--src-dir", type=Path, default=REPO_ROOT / "assets/art/svg")
    parser.add_argument("--out-dir", type=Path, default=REPO_ROOT / "assets/art/svg/layers")
    parser.add_argument("--check", action="store_true",
                        help="validate the layer maps and print the plan without writing")
    args = parser.parse_args()

    register_namespaces()
    failed = False
    for name in LAYERS:
        svg_path = args.src_dir / f"{name}.svg"
        if not svg_path.exists():
            print(f"error: missing source SVG {svg_path}")
            return 1
        root, defs, drawables = load_children(svg_path)
        errors = validate(name, len(drawables))
        if errors:
            for error in errors:
                print("error: " + error)
            failed = True
            continue
        for layer, ranges in LAYERS[name].items():
            nodes = []
            for idx in selected_indices(ranges):
                subpath = SPLIT_SUBPATHS.get(name, {}).get(idx)
                nodes.append(keep_subpath(drawables[idx], subpath) if subpath is not None
                             else drawables[idx])
            stem = f"{name}_{layer}"
            pivot = PIVOTS.get(stem)
            if args.check:
                pivot_text = f" pivot={pivot}" if pivot else ""
                print(f"{stem}.svg: {len(nodes)} node(s), indices {ranges}{pivot_text}")
                continue
            tree = build_layer_svg(root, defs, nodes, svg_path.name, layer)
            args.out_dir.mkdir(parents=True, exist_ok=True)
            out_path = args.out_dir / f"{stem}.svg"
            tree.write(out_path, encoding="UTF-8", xml_declaration=True)
            print(f"wrote {out_path.relative_to(REPO_ROOT)}")
    if failed:
        return 1
    if args.check:
        print("layer split is complete")
    return 0


if __name__ == "__main__":
    sys.exit(main())
