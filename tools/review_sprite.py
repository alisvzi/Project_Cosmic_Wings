#!/usr/bin/env python3
"""Rasterize and review a Cosmic Wings SVG sprite against the art brief.

Usage:
    python tools/review_sprite.py assets/art/svg/player_raptor.svg
    python tools/review_sprite.py path/to/sprite.svg --out-dir build-mingw/artcheck

What it does:
  1. Parses the SVG and checks the technical rules from docs/ART_DIRECTION.md
     (canvas size, viewBox, forbidden elements, external references).
  2. Rasterizes it with rsvg-convert to the review sizes (512, 128, 64).
  3. Analyses the 512 px render: opaque coverage, bounding box, margins,
     clipping, mirror symmetry and signature-colour presence.
  4. Writes review previews on dark and bright backgrounds plus an 8x
     nearest-neighbour enlargement of the 64 px render.

Requires rsvg-convert (MSYS2: mingw-w64-ucrt-x86_64-librsvg) and ffmpeg.
Exit code 0 = pass (warnings allowed), 1 = at least one check failed.
"""

from __future__ import annotations

import argparse
import shutil
import subprocess
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

# Expected canvas size and signature colour per manifest entry.
MANIFEST = {
    "player_raptor.svg": (512, "#96E1FF"),
    "player_raptor_2.svg": (512, "#FFC882"),
    "enemy_drone.svg": (512, "#FF9A3C"),
    "enemy_weaver.svg": (512, "#7CF29A"),
    "enemy_lancer.svg": (512, "#B06CFF"),
    "projectile_egg_orange.svg": (128, "#FF9A3C"),
    "projectile_egg_green.svg": (128, "#7CF29A"),
    "projectile_egg_purple.svg": (128, "#B06CFF"),
    "player_bolt_cyan.svg": (64, "#96E1FF"),
    "player_bolt_amber.svg": (64, "#FFC882"),
    "pickup_star_core.svg": (128, "#96E1FF"),
    "pickup_beacon_pulse_repeater.svg": (128, "#96E1FF"),
    "pickup_beacon_nova_scatter.svg": (128, "#FFD24A"),
    "pickup_beacon_prism_lance.svg": (128, "#FF6BD6"),
    "pickup_beacon_cinder_mortar.svg": (128, "#FF6A4A"),
    "pickup_beacon_arc_coil.svg": (128, "#5CF2C8"),
    # Phase 6d-2 hazard art (Document #2 section 7)
    "enemy_asteroid_big.svg": (512, "#617690"),
    "enemy_asteroid_small.svg": (512, "#617690"),
    "enemy_asteroid_fragment.svg": (512, "#617690"),
    "fx_asteroid_heat_big.svg": (512, "#F36B2D"),
    "fx_asteroid_heat_small.svg": (512, "#F36B2D"),
    "fx_asteroid_heat_fragment.svg": (512, "#F36B2D"),
    "fx_asteroid_cracks_big.svg": (512, "#2A374F"),
    "enemy_courier.svg": (512, "#FF609D"),
    "enemy_sentinel.svg": (512, "#38D6E8"),
    "enemy_sentinel_armor.svg": (512, "#38D6E8"),
    "fx_sentinel_exposed.svg": (512, "#A4F5FA"),
    "fx_courier_hull_left.svg": (512, "#FF609D"),
    "fx_courier_hull_right.svg": (512, "#FF609D"),
    "fx_courier_cradle.svg": (512, "#5BE5F2"),
    "bolt_courier.svg": (64, "#FF7BAE"),
    "bolt_sentinel.svg": (64, "#42DBE6"),
    # Phase 6d-2 boss art (Document #3 sections 12.8, 13.10, 14.8) - all
    # registered on a shared 512x512 canvas, pivot 256,256.
    "boss_warden.svg": (512, "#E67532"),
    "boss_warden_armor_front.svg": (512, "#E67532"),
    "boss_warden_armor_siege.svg": (512, "#E67532"),
    "boss_warden_battery_left.svg": (512, "#E67532"),
    "boss_warden_battery_right.svg": (512, "#E67532"),
    "boss_warden_furnace.svg": (512, "#E67532"),
    "boss_warden_furnace_twin.svg": (512, "#E67532"),
    "boss_warden_thrusters.svg": (512, "#39A8DD"),
    "boss_warden_core.svg": (512, "#39A8DD"),
    "boss_warden_damage.svg": (512, "#382D32"),
    "boss_warden_core_shutter.svg": (512, "#E67532"),
    "boss_hive.svg": (512, "#51406C"),
    "boss_hive_shell_outer.svg": (512, "#B06CFF"),
    "boss_hive_shell_fortress.svg": (512, "#B06CFF"),
    "boss_hive_shell_sovereign.svg": (512, "#B06CFF"),
    "boss_hive_bay_left.svg": (512, "#B06CFF"),
    "boss_hive_bay_right.svg": (512, "#B06CFF"),
    "boss_hive_hatchery_ring.svg": (512, "#43B87E"),
    "boss_hive_incubator.svg": (512, "#43B87E"),
    "boss_hive_lattice.svg": (512, "#B06CFF"),
    "boss_hive_core.svg": (512, "#43B87E"),
    "boss_hive_damage.svg": (512, "#43B87E"),
    # Phase 6d-2 Stellar Heart art (Document #3 section 14.8): the 512x512
    # assembly layers share the pivot 256,256; the locks, telegraphs and
    # debris pieces are standalone 128x128 or 256x256 canvases.
    "boss_final.svg": (512, "#77749D"),
    "boss_final_inner_frame.svg": (512, "#77749D"),
    "boss_final_stellar_body.svg": (512, "#FFC443"),
    "boss_final_core.svg": (512, "#FFC443"),
    "boss_final_core_exposed.svg": (512, "#FF942B"),
    "boss_final_core_critical.svg": (512, "#FF942B"),
    "boss_final_shell_a.svg": (512, "#77749D"),
    "boss_final_shell_b.svg": (512, "#77749D"),
    "boss_final_shell_c.svg": (512, "#77749D"),
    "boss_final_anchor_a.svg": (512, "#77749D"),
    "boss_final_anchor_b.svg": (512, "#77749D"),
    "boss_final_anchor_c.svg": (512, "#77749D"),
    "boss_final_inner_lock.svg": (512, "#77749D"),
    "boss_final_lower_aperture.svg": (512, "#77749D"),
    "boss_final_lock_closed.svg": (128, "#77749D"),
    "boss_final_lock_open.svg": (128, "#FF942B"),
    "boss_final_lock_damaged.svg": (128, "#FF942B"),
    "boss_final_lock_broken.svg": (128, "#77749D"),
    "boss_final_socket_burned.svg": (128, "#B94B29"),
    "fx_final_shell_cracks_a.svg": (512, "#F9792D"),
    "fx_final_shell_cracks_b.svg": (512, "#F9792D"),
    "fx_final_shell_cracks_c.svg": (512, "#F9792D"),
    "fx_final_inner_frame_damage.svg": (512, "#F9792D"),
    "fx_final_conduit_failure.svg": (512, "#8065D9"),
    "fx_final_molten_edges.svg": (512, "#F9792D"),
    "fx_final_plasma_ribbon_a.svg": (512, "#FF942B"),
    "fx_final_plasma_ribbon_b.svg": (512, "#FF942B"),
    "fx_final_plasma_prominence_a.svg": (512, "#FFC443"),
    "fx_final_plasma_prominence_b.svg": (512, "#FFC443"),
    "fx_final_plasma_leak.svg": (256, "#FF942B"),
    "fx_final_energy_ring.svg": (512, "#FFC443"),
    "fx_final_emitter_charge.svg": (128, "#FF942B"),
    "fx_final_beam_aperture.svg": (256, "#77749D"),
    "fx_final_radial_charge.svg": (512, "#FF942B"),
    # Stellar Heart remaining pieces (P1 tail + P2) and the ten campaign map
    # destination nodes (Document #1 chapter nodes, 256x256 each).
    "fx_final_compression.svg": (512, "#FFC443"),
    "fx_final_anchor_charge.svg": (128, "#FF942B"),
    "fx_final_attack_origin.svg": (128, "#FF942B"),
    "fx_final_debris_large_a.svg": (256, "#77749D"),
    "fx_final_debris_large_b.svg": (256, "#77749D"),
    "fx_final_stellar_point.svg": (128, "#FFC443"),
    "fx_final_debris_small_a.svg": (128, "#77749D"),
    "fx_final_debris_small_b.svg": (128, "#77749D"),
    "fx_final_release_secondary.svg": (512, "#FFC443"),
    "fx_final_residual_energy.svg": (256, "#AB91FF"),
    "map_vesper_reach.svg": (256, "#284E7A"),
    "map_nymora.svg": (256, "#176256"),
    "map_kharos_drift.svg": (256, "#70402E"),
    "map_velith_crown.svg": (256, "#593B84"),
    "map_shatterveil.svg": (256, "#43566B"),
    "map_ossyra.svg": (256, "#285966"),
    "map_theryn_forge.svg": (256, "#773326"),
    "map_elaris_scar.svg": (256, "#702F71"),
    "map_caelith_gate.svg": (256, "#73502B"),
    "map_aurevex.svg": (256, "#A84D21"),
    # Presentation and UI art pack (parallax background layers and menu key
    # art on 1024x576 canvases; HUD / loadout icons on 128x128 canvases).
    "bg_space_far.svg": ((1024, 576), "#050816"),
    "bg_space_mid.svg": ((1024, 576), "#124A5A"),
    "bg_space_near.svg": ((1024, 576), "#B8D4FF"),
    "menu_keyart.svg": ((1024, 576), "#FF942B"),
    "ui_icon_pulse_repeater.svg": (128, "#42BBEE"),
    "ui_icon_nova_scatter.svg": (128, "#FFD24A"),
    "ui_icon_prism_lance.svg": (128, "#FF6BD6"),
    "ui_icon_cinder_mortar.svg": (128, "#FF6A4A"),
    "ui_icon_arc_coil.svg": (128, "#5CF2C8"),
    "ui_icon_star_core.svg": (128, "#96E1FF"),
    "ui_icon_life.svg": (128, "#96E1FF"),
    "ui_icon_heat.svg": (128, "#FF942B"),
    "ui_icon_boss.svg": (128, "#FFC443"),
    "ui_icon_supplies.svg": (128, "#FF609D"),
}

# Full-bleed canvases are full-screen artwork or parallax layers whose content
# is meant to reach (or run past) the canvas edge: the edge-margin and
# centre-offset checks do not apply to them.
FULL_BLEED = {
    "bg_space_far.svg",   # opaque gradient backdrop, covers every pixel
    "bg_space_near.svg",  # parallax overscan layer: glints and asteroids run off-canvas
    "menu_keyart.svg",    # opaque full-screen key illustration
}

# Assets that are deliberately asymmetric or are registered overlays: the
# near-100 % left/right alpha-symmetry expectation only applies to ships.
ASYMMETRIC = {
    "enemy_asteroid_big.svg",
    "enemy_asteroid_small.svg",
    "enemy_asteroid_fragment.svg",
    "fx_asteroid_heat_big.svg",
    "fx_asteroid_heat_small.svg",
    "fx_asteroid_heat_fragment.svg",
    "fx_asteroid_cracks_big.svg",
    "enemy_courier.svg",
    "fx_sentinel_exposed.svg",
    "fx_courier_hull_left.svg",
    "fx_courier_hull_right.svg",
    "fx_courier_cradle.svg",
    # Boss modular parts are registered layers on a shared canvas; only the
    # assembled composite has a meaningful outline.
    "boss_warden.svg",
    "boss_warden_armor_front.svg",
    "boss_warden_armor_siege.svg",
    "boss_warden_battery_left.svg",
    "boss_warden_battery_right.svg",
    "boss_warden_furnace.svg",
    "boss_warden_furnace_twin.svg",
    "boss_warden_thrusters.svg",
    "boss_warden_core.svg",
    "boss_warden_damage.svg",
    "boss_warden_core_shutter.svg",
    "boss_hive.svg",
    "boss_hive_shell_outer.svg",
    "boss_hive_shell_fortress.svg",
    "boss_hive_shell_sovereign.svg",
    "boss_hive_bay_left.svg",
    "boss_hive_bay_right.svg",
    "boss_hive_hatchery_ring.svg",
    "boss_hive_incubator.svg",
    "boss_hive_lattice.svg",
    "boss_hive_core.svg",
    "boss_hive_damage.svg",
    # Stellar Heart modular layers, overlays and standalone pieces.
    "boss_final.svg",
    "boss_final_inner_frame.svg",
    "boss_final_stellar_body.svg",
    "boss_final_core.svg",
    "boss_final_core_exposed.svg",
    "boss_final_core_critical.svg",
    "boss_final_shell_a.svg",
    "boss_final_shell_b.svg",
    "boss_final_shell_c.svg",
    "boss_final_anchor_a.svg",
    "boss_final_anchor_b.svg",
    "boss_final_anchor_c.svg",
    "boss_final_inner_lock.svg",
    "boss_final_lower_aperture.svg",
    "boss_final_lock_closed.svg",
    "boss_final_lock_open.svg",
    "boss_final_lock_damaged.svg",
    "boss_final_lock_broken.svg",
    "boss_final_socket_burned.svg",
    "fx_final_shell_cracks_a.svg",
    "fx_final_shell_cracks_b.svg",
    "fx_final_shell_cracks_c.svg",
    "fx_final_inner_frame_damage.svg",
    "fx_final_conduit_failure.svg",
    "fx_final_molten_edges.svg",
    "fx_final_plasma_ribbon_a.svg",
    "fx_final_plasma_ribbon_b.svg",
    "fx_final_plasma_prominence_a.svg",
    "fx_final_plasma_prominence_b.svg",
    "fx_final_plasma_leak.svg",
    "fx_final_energy_ring.svg",
    "fx_final_emitter_charge.svg",
    "fx_final_beam_aperture.svg",
    "fx_final_radial_charge.svg",
    # Stellar Heart remaining pieces and the campaign map nodes.
    "fx_final_compression.svg",
    "fx_final_anchor_charge.svg",
    "fx_final_attack_origin.svg",
    "fx_final_debris_large_a.svg",
    "fx_final_debris_large_b.svg",
    "fx_final_stellar_point.svg",
    "fx_final_debris_small_a.svg",
    "fx_final_debris_small_b.svg",
    "fx_final_release_secondary.svg",
    "fx_final_residual_energy.svg",
    "map_vesper_reach.svg",
    "map_nymora.svg",
    "map_kharos_drift.svg",
    "map_velith_crown.svg",
    "map_shatterveil.svg",
    "map_ossyra.svg",
    "map_theryn_forge.svg",
    "map_elaris_scar.svg",
    "map_caelith_gate.svg",
    "map_aurevex.svg",
    # Presentation / UI art pack.
    "bg_space_far.svg",
    "bg_space_mid.svg",
    "bg_space_near.svg",
    "menu_keyart.svg",
    "ui_icon_pulse_repeater.svg",
    "ui_icon_nova_scatter.svg",
    "ui_icon_prism_lance.svg",
    "ui_icon_cinder_mortar.svg",
    "ui_icon_arc_coil.svg",
    "ui_icon_star_core.svg",
    "ui_icon_life.svg",
    "ui_icon_heat.svg",
    "ui_icon_boss.svg",
    "ui_icon_supplies.svg",
}

FORBIDDEN_TAGS = {"text", "tspan", "image", "script", "foreignObject", "iframe"}
SHAPE_TAGS = {"path", "polygon", "polyline", "rect", "circle", "ellipse", "line"}
MSYS2_RSVG = Path(r"C:\msys64\ucrt64\bin\rsvg-convert.exe")


def find_tool(name: str) -> str | None:
    found = shutil.which(name)
    if found:
        return found
    if name == "rsvg-convert" and MSYS2_RSVG.exists():
        return str(MSYS2_RSVG)
    return None


def local_name(tag: str) -> str:
    return tag.rsplit("}", 1)[-1]


def parse_hex(color: str) -> tuple[int, int, int]:
    color = color.lstrip("#")
    return int(color[0:2], 16), int(color[2:4], 16), int(color[4:6], 16)


def manifest_dims(name: str) -> tuple[tuple[int, int] | None, str | None]:
    """Return ((width, height), signature) for a manifest entry."""
    entry = MANIFEST.get(name)
    if entry is None:
        return None, None
    canvas, signature = entry
    if isinstance(canvas, tuple):
        return canvas, signature
    return (canvas, canvas), signature


def check_svg(path: Path, errors: list[str], warnings: list[str]) -> dict:
    info: dict = {}
    try:
        tree = ET.parse(path)
    except ET.ParseError as exc:
        errors.append(f"XML parse error: {exc}")
        return info
    root = tree.getroot()
    if local_name(root.tag) != "svg":
        errors.append("root element is not <svg>")
        return info

    name = path.name
    expected_dims, _ = manifest_dims(name)
    view_box = root.get("viewBox", "")
    width = root.get("width", "")
    height = root.get("height", "")
    info["viewBox"] = view_box
    if expected_dims is not None:
        want_w, want_h = expected_dims
        want = f"0 0 {want_w} {want_h}"
        if view_box.strip() != want:
            errors.append(f"viewBox is '{view_box}', expected '{want}'")
        if width != str(want_w) or height != str(want_h):
            errors.append(f"width/height are {width}x{height}, expected {want_w}x{want_h}")
    else:
        warnings.append(f"{name} is not in the manifest; canvas checks skipped")

    counts: dict[str, int] = {}
    gradient_ids: set[str] = set()
    for element in root.iter():
        tag = local_name(element.tag)
        counts[tag] = counts.get(tag, 0) + 1
        if tag in FORBIDDEN_TAGS:
            errors.append(f"forbidden element <{tag}>")
        if tag in {"linearGradient", "radialGradient"} and element.get("id"):
            gradient_ids.add(element.get("id", ""))
        for attr in ("href", "{http://www.w3.org/1999/xlink}href"):
            value = element.get(attr)
            if value and not value.startswith("#"):
                errors.append(f"external reference in <{tag}> href='{value}'")
        if tag == "style":
            warnings.append("<style> block present; prefer inline attributes")
        if tag == "filter":
            warnings.append("<filter> present; keep filters minimal for rasterizers")

    unresolved = set()
    for element in root.iter():
        for attr in ("fill", "stroke"):
            value = element.get(attr, "")
            if value.startswith("url(#") and value.endswith(")"):
                ref = value[5:-1]
                if ref not in gradient_ids:
                    unresolved.add(ref)
    if unresolved:
        errors.append(f"unresolved paint references: {', '.join(sorted(unresolved))}")

    info["shapes"] = sum(counts.get(tag, 0) for tag in SHAPE_TAGS)
    info["gradients"] = len(gradient_ids)
    info["uses"] = counts.get("use", 0)
    info["bytes"] = path.stat().st_size
    return info


def run(cmd: list[str], **kwargs) -> subprocess.CompletedProcess:
    return subprocess.run(cmd, check=False, capture_output=True, **kwargs)


def rasterize(svg: Path, out_dir: Path, specs: list[tuple[int, int]], rsvg: str,
              errors: list[str]) -> dict[tuple[int, int], Path]:
    outputs: dict[tuple[int, int], Path] = {}
    stem = svg.stem
    for w, h in specs:
        suffix = f"{w}" if w == h else f"{w}x{h}"
        out = out_dir / f"{stem}_{suffix}.png"
        result = run([rsvg, "-w", str(w), "-h", str(h), "-o", str(out), str(svg)])
        if result.returncode != 0 or not out.exists():
            errors.append(f"rsvg-convert failed at {w}x{h}: {result.stderr.decode(errors='replace').strip()}")
            continue
        outputs[(w, h)] = out
    return outputs


def load_rgba(png: Path, ffmpeg: str, width: int, height: int) -> tuple[int, int, bytes] | None:
    probe = run([ffmpeg, "-v", "error", "-i", str(png), "-f", "rawvideo", "-pix_fmt", "rgba", "-"])
    if probe.returncode != 0:
        return None
    if len(probe.stdout) != width * height * 4:
        return None
    return width, height, probe.stdout


def analyse(png: Path, ffmpeg: str, signature: str | None, errors: list[str], warnings: list[str],
            expect_symmetry: bool = True, full_bleed: bool = False,
            width: int = 0, height: int = 0) -> dict:
    result: dict = {}
    if width <= 0 or height <= 0:
        warnings.append("pixel analysis skipped (render size not supplied)")
        return result
    loaded = load_rgba(png, ffmpeg, width, height)
    if loaded is None:
        warnings.append("pixel analysis skipped (ffmpeg unavailable or unexpected image size)")
        return result
    width, height, data = loaded
    alpha_threshold = 16
    min_x, min_y, max_x, max_y = width, height, -1, -1
    opaque = 0
    mirrored_agree = 0
    mirrored_total = 0
    signature_rgb = parse_hex(signature) if signature else None
    signature_hits = 0
    buckets: dict[tuple[int, int, int], int] = {}

    def pixel(x: int, y: int) -> tuple[int, int, int, int]:
        i = (y * width + x) * 4
        return data[i], data[i + 1], data[i + 2], data[i + 3]

    for y in range(height):
        for x in range(width):
            r, g, b, a = pixel(x, y)
            is_opaque = a > alpha_threshold
            if is_opaque:
                opaque += 1
                if x < min_x:
                    min_x = x
                if x > max_x:
                    max_x = x
                if y < min_y:
                    min_y = y
                if y > max_y:
                    max_y = y
                if a > 128:
                    key = (r // 24 * 24, g // 24 * 24, b // 24 * 24)
                    buckets[key] = buckets.get(key, 0) + 1
                    if signature_rgb is not None:
                        dr = r - signature_rgb[0]
                        dg = g - signature_rgb[1]
                        db = b - signature_rgb[2]
                        if dr * dr + dg * dg + db * db <= 60 * 60:
                            signature_hits += 1
            mirror_opaque = pixel(width - 1 - x, y)[3] > alpha_threshold
            mirrored_total += 1
            if is_opaque == mirror_opaque:
                mirrored_agree += 1

    if opaque == 0:
        errors.append("sprite is fully transparent")
        return result

    result["coverage"] = opaque / (width * height) * 100.0
    result["bbox"] = (min_x, min_y, max_x, max_y)
    result["margins"] = (min_x, min_y, width - 1 - max_x, height - 1 - max_y)
    result["symmetry"] = mirrored_agree / mirrored_total * 100.0
    if signature is not None:
        result["signature_share"] = signature_hits / opaque * 100.0
    result["top_colors"] = sorted(buckets.items(), key=lambda kv: kv[1], reverse=True)[:6]

    cx = (min_x + max_x) / 2.0
    cy = (min_y + max_y) / 2.0
    result["center_offset"] = (cx - (width - 1) / 2.0, cy - (height - 1) / 2.0)
    if not full_bleed:
        if min_x <= 1 or min_y <= 1 or max_x >= width - 2 or max_y >= height - 2:
            errors.append("sprite touches the canvas edge (clipped or no margin)")
        if abs(result["center_offset"][0]) > width * 0.05 or abs(result["center_offset"][1]) > height * 0.05:
            warnings.append(f"visual centre offset from canvas centre by ({result['center_offset'][0]:+.1f}, "
                            f"{result['center_offset'][1]:+.1f}) px")
    if expect_symmetry and result["symmetry"] < 97.0:
        warnings.append(f"left/right alpha symmetry is {result['symmetry']:.1f}% (expected near 100% for ships)")
    if signature is not None and result["signature_share"] < 2.0:
        warnings.append(f"signature colour {signature} covers only {result['signature_share']:.1f}% of opaque pixels")
    return result


def overlay_preview(render: Path, out: Path, bg: str, w: int, h: int, ffmpeg: str,
                    upscale: bool = False) -> None:
    filt = "[0][1]overlay=format=auto"
    if upscale:
        filt += f",scale={w * 8}:{h * 8}:flags=neighbor"
    run([ffmpeg, "-loglevel", "error", "-y", "-f", "lavfi", "-i", f"color=c={bg}:s={w}x{h}",
         "-i", str(render), "-filter_complex", filt, "-frames:v", "1", str(out)])


def make_previews(renders: dict[tuple[int, int], Path], out_dir: Path, stem: str, ffmpeg: str,
                  errors: list[str], canvas: tuple[int, int]) -> list[Path]:
    previews: list[Path] = []
    cw, ch = canvas
    square = cw == ch
    if square and cw == 512 and (512, 512) in renders:
        dark = out_dir / f"{stem}_preview_dark.png"
        overlay_preview(renders[(512, 512)], dark, "0x0b1020", 512, 512, ffmpeg)
        previews.append(dark)
    if not square and canvas in renders:
        # Non-square canvases (background layers, key art): show the full
        # canvas on the dark game background and at half size on bright.
        dark = out_dir / f"{stem}_preview_dark.png"
        overlay_preview(renders[canvas], dark, "0x0b1020", cw, ch, ffmpeg)
        previews.append(dark)
        half = (512, max(1, round(512 * ch / cw)))
        if half in renders:
            bright = out_dir / f"{stem}_preview_bright.png"
            overlay_preview(renders[half], bright, "0x6a4a8a", half[0], half[1], ffmpeg)
            previews.append(bright)
    if square and (256, 256) in renders:
        bright = out_dir / f"{stem}_preview_bright.png"
        overlay_preview(renders[(256, 256)], bright, "0x6a4a8a", 256, 256, ffmpeg)
        previews.append(bright)
    if square and (64, 64) in renders:
        small = out_dir / f"{stem}_preview_64_up.png"
        overlay_preview(renders[(64, 64)], small, "0x0b1020", 64, 64, ffmpeg, upscale=True)
        previews.append(small)
    if not previews:
        errors.append("could not create any preview image")
    return previews


def main() -> int:
    parser = argparse.ArgumentParser(description="Rasterize and review an SVG sprite.")
    parser.add_argument("svg", type=Path)
    parser.add_argument("--out-dir", type=Path, default=Path("build-mingw/artcheck"))
    args = parser.parse_args()

    svg: Path = args.svg
    if not svg.exists():
        print(f"error: {svg} not found")
        return 1
    out_dir: Path = args.out_dir
    out_dir.mkdir(parents=True, exist_ok=True)

    rsvg = find_tool("rsvg-convert")
    ffmpeg = find_tool("ffmpeg")
    errors: list[str] = []
    warnings: list[str] = []
    if rsvg is None:
        print("error: rsvg-convert not found (install MSYS2 mingw-w64-ucrt-x86_64-librsvg)")
        return 1
    if ffmpeg is None:
        warnings.append("ffmpeg not found; previews and pixel analysis skipped")

    dims, signature = manifest_dims(svg.name)
    canvas_w, canvas_h = dims or (512, 512)
    canvas_label = f"{canvas_w}x{canvas_h}" if canvas_w != canvas_h else f"{canvas_w}"
    print(f"Reviewing {svg}  (expected canvas {canvas_label}, signature {signature or 'n/a'})")

    info = check_svg(svg, errors, warnings)
    if info:
        print(f"  svg: viewBox='{info.get('viewBox')}', shapes={info.get('shapes')}, "
              f"gradients={info.get('gradients')}, uses={info.get('uses')}, {info.get('bytes')} bytes")

    if canvas_w != canvas_h:
        half_h = max(1, round(512 * canvas_h / canvas_w))
        specs = [(canvas_w, canvas_h), (512, half_h)]
    elif canvas_w == 512:
        specs = [(512, 512), (256, 256), (128, 128), (64, 64)]
    else:
        specs = sorted({(canvas_w, canvas_w), (64, 64)}, reverse=True)
    renders = rasterize(svg, out_dir, specs, rsvg, errors)
    if (canvas_w, canvas_h) in renders and ffmpeg is not None:
        stats = analyse(renders[(canvas_w, canvas_h)], ffmpeg, signature, errors, warnings,
                        expect_symmetry=svg.name not in ASYMMETRIC,
                        full_bleed=svg.name in FULL_BLEED, width=canvas_w, height=canvas_h)
        if stats:
            bx0, by0, bx1, by1 = stats["bbox"]
            print(f"  coverage: {stats['coverage']:.1f}% of canvas, bbox=({bx0},{by0})-({bx1},{by1}), "
                  f"margins L{stats['margins'][0]} T{stats['margins'][1]} R{stats['margins'][2]} B{stats['margins'][3]}")
            print(f"  symmetry: {stats['symmetry']:.1f}%, centre offset: "
                  f"({stats['center_offset'][0]:+.1f}, {stats['center_offset'][1]:+.1f}) px")
            if "signature_share" in stats:
                print(f"  signature colour share: {stats['signature_share']:.1f}% of opaque pixels")
            top = ", ".join(f"#{r:02X}{g:02X}{b:02X}" for (r, g, b), _ in stats["top_colors"])
            print(f"  dominant colours: {top}")
    if ffmpeg is not None:
        previews = make_previews(renders, out_dir, svg.stem, ffmpeg, errors, (canvas_w, canvas_h))
        for preview in previews:
            print(f"  preview: {preview}")

    for warning in warnings:
        print(f"  WARN: {warning}")
    for error in errors:
        print(f"  FAIL: {error}")
    print("Result:", "FAIL" if errors else ("PASS (with warnings)" if warnings else "PASS"))
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
