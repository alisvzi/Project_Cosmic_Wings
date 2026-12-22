# Art Direction and Sprite Pipeline

This document is the single reference for producing, reviewing and integrating the
final ship, enemy and projectile sprites. Section 2 records the art brief that was
produced with an external design model, so the repository is self-contained and
every future asset can be checked against the same standard.

Current in-game sprites are still the procedural placeholders in
`src/app/ProceduralTextures.cpp`. Final art is authored as **SVG** (committed under
`assets/art/svg/`), rasterized to PNG and loaded through `renderer::Texture`, with
the procedural sprites kept as a fallback until every asset is replaced.

## 1. Pipeline overview

```
assets/art/svg/<name>.svg          source of truth (vector, committed)
        │  rsvg-convert (librsvg)
        ▼
assets/art/png/<name>_<size>.png   runtime raster (128 px ships/enemies, 64 px eggs)
        │  renderer::Texture::loadFromFile (bimg, RGBA8, straight alpha)
        ▼
GameScene                          sprites drawn through SpriteBatch; procedural fallback
```

- `rsvg-convert` comes from the MSYS2 package `mingw-w64-ucrt-x86_64-librsvg`
  (`pacman -S --needed mingw-w64-ucrt-x86_64-librsvg`). `ffmpeg` is used only for
  previews and pixel analysis.
- Review a new SVG with:

  ```bash
  export PATH="/c/msys64/ucrt64/bin:$PATH"
  python tools/review_sprite.py assets/art/svg/<name>.svg --out-dir build-mingw/artcheck
  ```

  The tool checks the technical rules below, rasterizes at 512/256/128/64 px,
  measures coverage, bounding box, margins, clipping, mirror symmetry, centre
  offset and signature-colour share, and writes dark/bright/64 px previews.

## 2. Art direction brief

**Project:** Project Cosmic Wings — premium stylized 2.5D arcade space shooter,
vertical top-down playfield. Player ships point **UP**, enemies and enemy eggs
point **DOWN**. All art must be original: no copying of existing games, brands or
real-world military insignia.

### Global style

| Property | Standard |
| --- | --- |
| Perspective | True orthographic top-down (camera 90° to playfield) |
| Lighting | Consistent upper-left key light, soft desaturated blue fill, thin cool rim light |
| Shading | Crisp stylized 3–5 value steps; satin metallic armor, matte sculpted feather groups |
| Emissives | Saturated edge, pale luminous centre |
| Background | Transparent (RGBA, straight alpha); no ground shadow, no text, no UI, no watermark |
| Silhouettes | Must remain distinguishable without colour: Drone **round**, Weaver **swept and narrow**, Lancer **broad and blocky** |
| Material mix | ~55% primary body/feathers, 25% secondary armor, 12% dark recesses, 8% signature emissive |
| Quality gate | Readable at 64×64 px (eggs at 16×16) on both dark space and bright nebula backgrounds |

### Faction colour hierarchy

| Unit | Signature colour | Identity |
| --- | --- | --- |
| Raptor (Player 1) | `#96E1FF` cyan | precision and technology |
| Raptor-2 (Player 2) | `#FFC882` amber | alternate player identity |
| Drone | `#FF9A3C` orange | standard threat |
| Weaver | `#7CF29A` green | agility and targeting |
| Lancer | `#B06CFF` purple | heavy firepower |

### Assets and palettes

| File | Canvas | Facing | Role / concept | Key colours |
| --- | --- | --- | --- | --- |
| `player_raptor.svg` | 512 | ↑ | F-22-inspired stealth space fighter: diamond delta wings, chined nose, twin canted fins, twin nozzles, faceted cyan canopy, glowing vents/engine interiors | hull `#202936` `#39495D` `#566B82` `#91A9C0`; emissive `#96E1FF` `#E2FAFF` |
| `player_raptor_2.svg` | 512 | ↑ | Identical geometry to Raptor with amber emissive family only | amber `#B85D28` `#FFC882` `#FFF2D8`; hull unchanged |
| `player_bolt_cyan.svg` | 64 | ↑ | Player 1 laser bolt: narrow elongated lance, pointed nose at the top, tapering fading tail at the bottom, white-hot axial core, cyan plasma sheath, contained additive halo (drawn additively, no dark contour) | core `#FFFFFF` `#E2FAFF`; plasma `#96E1FF`; edge `#42BBEE` `#1979B5` |
| `player_bolt_amber.svg` | 64 | ↑ | Player 2 laser bolt: identical geometry, amber family | core `#FFFFFF` `#FFF2D8`; plasma `#FFC882`; edge `#F0A24E` `#B85D28` |
| `enemy_drone.svg` | 512 | ↓ | Light trooper chicken: rounded body, short spread wings, three tail feathers, oversized head with comb/beak, dark visor with orange eyes, segmented graphite armor, two orange rank stripes, twin-thruster backpack, single centreline laser-egg launcher with orange muzzle (fires one egg straight down) | feathers `#F2F1E9` `#A9B8CA`; armor `#394658`; accent `#FF9A3C`; beak `#FFC14D`; comb `#E74743` |
| `enemy_weaver.svg` | 512 | ↓ | Recon sniper chicken: slim teardrop body, long swept V wings, layered flight feathers, streamlined helmet with oversized green targeting scope, light recon armor, narrow precision launcher with green focusing collar (fires one aimed egg) | feathers `#E8F0EC` `#96AFB2`; armor `#293E49` `#476069`; accent `#7CF29A`; scope `#D9FFE2` |
| `enemy_lancer.svg` | 512 | ↓ | Heavy shock trooper chicken: broad near-hexagonal body, oversized shoulders, thick armored wings, squared helmet with purple visor and armored beak, heavy breastplate, twin shoulder cannon pods (≈18° outward) + central belly launcher (fires a 3-egg spread) | feathers `#E7E2ED` `#A195B4`; armor `#302F47` `#514F70`; accent `#B06CFF`; core `#EDD9FF` |
| `projectile_egg_orange.svg` | 128 | ↓ | Drone laser egg: a glowing **chicken-egg** silhouette (upright ovoid — broad rounded bottom leading, narrower rounded top trailing, both ends round, **no point, no flame wake, no trail**), white-hot core, orange plasma shell, dark contour | glow `#FF6024`, shell `#FF9A3C`, plasma `#FFD693`, core `#FFF9E9` |
| `projectile_egg_green.svg` | 128 | ↓ | Weaver laser egg: same egg geometry, green family | glow `#28DB78`, shell `#7CF29A`, plasma `#BAFFCB`, core `#F1FFF5` |
| `projectile_egg_purple.svg` | 128 | ↓ | Lancer laser egg: same egg geometry, purple family | glow `#803AFF`, shell `#B06CFF`, plasma `#DAB4FF`, core `#FCF4FF` |
| `pickup_star_core.svg` | 128 | — | Star Core power-up: luminous white-cyan energy core — round pearl-white centre with a soft radial halo, enclosed by a thin faceted ring and **three small orbiting motes** (one gold, one cyan, one white) at 120° apart; no atom symbol, no text, no wings | core `#FFFFFF` `#E2FAFF`; halo/ring `#96E1FF`; motes gold `#FFD24A`, cyan `#96E1FF`, white `#FFFFFF` |
| `pickup_beacon_pulse_repeater.svg` | 128 | — | Weapon Beacon (Pulse Repeater): spinning supply pod — chamfered square crate seen top-down with a diagonal ribbon cross and a small bow/loop at the centre; thin emissive seam in the accent colour between body and ribbon; identical geometry across all five beacons, only colours change | box `#1C4A66`; ribbon `#D6F4FF`; accent `#96E1FF` |
| `pickup_beacon_nova_scatter.svg` | 128 | — | Weapon Beacon (Nova Scatter): same supply-pod geometry, warm amber palette | box `#6A4A12`; ribbon `#FFE9A8`; accent `#FFD24A` |
| `pickup_beacon_prism_lance.svg` | 128 | — | Weapon Beacon (Prism Lance): same supply-pod geometry, magenta palette | box `#5C1E4C`; ribbon `#FFB3EC`; accent `#FF6BD6` |
| `pickup_beacon_cinder_mortar.svg` | 128 | — | Weapon Beacon (Cinder Mortar): same supply-pod geometry, ember-orange palette | box `#5E1E14`; ribbon `#FFB39E`; accent `#FF6A4A` |
| `pickup_beacon_arc_coil.svg` | 128 | — | Weapon Beacon (Arc Coil): same supply-pod geometry, teal palette | box `#125248`; ribbon `#B8FFEE`; accent `#5CF2C8` |

Pickup notes (Phase 6a, `docs/WEAPONS_POWERUPS_DESIGN.md` §4): pickups are non-directional
top-down icons on a 128 × 128 canvas, transparent, centred, no text, same upper-left key light and
emissive language as the accepted sprites; both families must read at 32 px and must not be
confusable with the round enemy laser eggs or the thin player bolts. Beacons are rasterised to
64 px runtime PNGs and spin in `GameScene`; until the SVGs are delivered the scene draws procedural
stand-ins (glowing orb + orbiting motes for cores, tinted crate + ribbon for beacons).

Weapon readability rules: one obvious orange aperture on the Drone, a prominent
green optic on the Weaver, three bright purple muzzles on the Lancer. Enemy eggs
are sci-fi energy bolts — no realistic eggshell texture, cracks or spots.

Phase 6d-2 hazard art (Document #2 §7; SVGs in `assets/art/svg/`, manifest entries and
`ASYMMETRIC` exemption in `tools/review_sprite.py`):

| File | Canvas | Facing | Role / concept | Key colours |
| --- | --- | --- | --- | --- |
| `enemy_asteroid_big.svg` | 512 | — (rotation-neutral) | Large cold mineral mass: faceted asymmetric blue-grey rock, three major craters + minor ones, lit upper-left shelf, shadowed lower-right fracture face | `#202B40` `#2A374F` `#40516B` `#617690` `#8499AF` `#B9CCDB` |
| `enemy_asteroid_small.svg` | 512 | — (rotation-neutral) | Compact angular broken stone, one deep crater, stronger relative outline than the big rock | same cold-rock palette |
| `fx_asteroid_heat_big.svg` | 512 | — (overlay) | Ember fissure overlay registered to `enemy_asteroid_big.svg`: branching orange cracks inside the rock only | `#A83D24` `#F36B2D` `#FFB34E` `#FFE39A` |
| `fx_asteroid_heat_small.svg` | 512 | — (overlay) | Ember fissure overlay registered to `enemy_asteroid_small.svg`: one branching fissure | same fissure palette |
| `enemy_courier.svg` | 512 | ↓ | "Orivyn Relay" bonus courier: inverted-horseshoe cargo skiff, two curved cargo arms around a suspended cyan-white cargo module, rear bridge, vent slits, lower muzzle | `#371F43` `#49254F` `#8D3467` `#D94C87` `#FF609D` `#FFAFCA` `#7187A0` `#234B62` `#5BE5F2` `#C5F8FF` |
| `bolt_courier.svg` | 64 | ↓ | Courier shot: short tapered pink energy pellet (no cyan cargo colours) | `#B13F72` `#FF7BAE` `#FFE0EE` |
| `enemy_asteroid_fragment.svg` | 512 | — (rotation-neutral) | Angular broken rock fragment: wedge-like faceted chunk with two small craters, bright upper-left shelf, dark lower-right face; not a scaled copy of the big rock | same cold-rock palette |
| `fx_asteroid_heat_fragment.svg` | 512 | — (overlay) | Ember fissure overlay registered to `enemy_asteroid_fragment.svg`: one hot band along the upper-left fractured edge only | same fissure palette |
| `fx_asteroid_cracks_big.svg` | 512 | — (overlay) | Fracture-line overlay registered to `enemy_asteroid_big.svg`: dark branching cracks webbing the whole rock surface | `#181830` `#183048` `#2A374F` `#303048` |
| `enemy_sentinel.svg` | 512 | ↓ | Armoured hovering Sentinel: broad symmetric hull, two large cyan energy pods flanking a central glowing core, layered bevelled plates, vent ridge at the top and a chin block with three cyan lights at the bottom (front) | `#001830` `#183048` `#306078` `#607890` `#A8C0C0` `#1890A8` `#30C0D8` `#90F0F0` |
| `enemy_sentinel_armor.svg` | 512 | — (overlay) | Detachable armour plate registered to `enemy_sentinel.svg`: a 110° arc across the bottom (front) of the 512² canvas, three riveted segments with a bright cyan lower lip, pivot at 256,256 | same hull palette + `#30C0D8` `#90F0F0` |
| `bolt_sentinel.svg` | 64 | ↓ | Sentinel shot: short tapered cyan energy bolt with a faceted head and a long pointed tail | `#186078` `#30D8D8` `#48D8D8` `#C0F0F0` |
| `fx_sentinel_exposed.svg` | 512 | — (state overlay) | Exposed-vent state overlay registered to `enemy_sentinel.svg`: two dimmed teal plates over the side pods, central mechanical housing opened with three bright vertical inner vents (the weak point), small top shutter tab | `#176779` `#14283D` `#102C3B` `#29465D` `#42637A` `#678BA1` `#AAC7D2` `#38D6E8` `#A4F5FA` `#E6FCFF` |
| `fx_courier_hull_left.svg` | 512 | — (debris piece) | Left curved hull half of the courier for the destruction presentation: crescent arm + upper pod with jagged inner break edge, lit pink outer face | `#371F43` `#49254F` `#8D3467` `#D94C87` `#FF609D` `#FFAFCA` `#7187A0` |
| `fx_courier_hull_right.svg` | 512 | — (debris piece) | Right curved hull half: crescent arm + lower pod/nozzle with jagged inner break edge; complements the left piece (not an exact mirror — matches the courier's asymmetric pods) | same courier palette |
| `fx_courier_cradle.svg` | 512 | — (debris piece) | Released cargo cradle: grey-blue octagonal housing with side clamps and six spark slivers, glowing cyan hexagonal cargo core with white highlight | `#234B62` `#7187A0` `#5BE5F2` `#C5F8FF` |

Hazard-art notes: asteroids, overlays and the courier are intentionally asymmetric, so the
left/right alpha-symmetry expectation is skipped for them (`ASYMMETRIC` in the review tool);
`fx_asteroid_heat_*`, `fx_asteroid_cracks_big`, `fx_sentinel_exposed` and `enemy_sentinel_armor`
are registered overlays drawn on the same 512² canvas as their base sprite (composite check:
fissures/cracks stay inside the rock silhouette, coverage 5–12 %; the armour arc sits on the
sentinel's lower edge and its ends wrap just past the hull tips; the exposed-vent overlay lands
on the pods and the central core). Because overlays are off-centre by design
(`fx_asteroid_heat_fragment` on the upper-left edge, `enemy_sentinel_armor` on the bottom arc,
`fx_sentinel_exposed` in the upper-middle band) the review tool reports a centre-offset
**warning** for them — accepted by eye, not a failure. The courier separation pieces
(`fx_courier_hull_left/right`, `fx_courier_cradle`) are **standalone debris**, not overlays:
the two hull halves are registered on the courier canvas (they cover the courier's arms and pods
in the composite) and slide apart outward, the cradle is a small centred piece drawn between
them. Ember/solar temperature variants reuse the same geometry via palette substitution + these
overlays (Document #2 §7.4), so no separate heated rock silhouettes are drawn.

Phase 6d-2 boss art — Varkhul, the Iron Warden (Document #3 §12.8; SVGs in `assets/art/svg/`,
manifest entries and `ASYMMETRIC` exemption in `tools/review_sprite.py`). All files are 512²,
face DOWN and are registered layers on the same canvas (pivot 256,256):

| File | Facing | Role / concept | Key colours |
| --- | --- | --- | --- |
| `boss_warden.svg` | ↓ | Persistent chassis: two heavy hexagonal upper engine housings, central spine with vent grille, steel shoulder blocks with copper side accents, prow; no detachable armour, cannons, furnace, core or damage | `#171E2D` `#202B3B` `#2D3B50` `#465970` `#698098` `#A4B6C6` + copper accents `#AB4D27` `#E67532` `#FF9A3C` `#FFB866` |
| `boss_warden_armor_front.svg` | — (layer) | Initial central protection: copper prow shield with reinforced rim, raised centre ridge, narrow blue reactor seam (cyan slit) and a steel lower chevron; sits over the central front | `#171E2D` `#743422` `#AB4D27` `#E67532` `#FF9A3C` `#FFB866` `#FFDA9E` + reactor slit `#183A54` `#21648D` `#39A8DD` `#69DAFA` |
| `boss_warden_battery_left.svg` | — (layer) | Left cannon assembly at the lower-left lateral position: hexagonal joint housing with copper collar, twin vertical barrels with copper muzzle slits, clamp brackets | steel + copper palette |
| `boss_warden_battery_right.svg` | — (layer) | Right cannon assembly, same design language; shading stays upper-left (not a mirrored copy) | steel + copper palette |
| `boss_warden_furnace.svg` | — (layer) | Central circular-industrial furnace / artillery mount centred at 256,163 on the upper spine: dark aperture, segmented cooling ring, copper-hot inner ring, copper vent slot on top | steel + `#382D32` `#743422` `#AB4D27` `#E67532` `#FF9A3C` `#FFB866` |
| `boss_warden_furnace_twin.svg` | — (layer) | Revision 4 artillery extension: two smaller furnace housings flanking the main furnace (centres ≈165,169 and ≈347,169) in the same aperture / ring language | same furnace palette |
| `boss_warden_thrusters.svg` | — (layer) | Assault propulsion: two upper engine nodes (upper-left and upper-right) with three blue-white exhaust slits each, steel housing, copper side vents | steel + `#183A54` `#21648D` `#39A8DD` `#69DAFA` `#D7F8FF` |
| `boss_warden_core.svg` | — (layer) | Exposed reactor at 256,270: dark recessed cavity, broad illuminated blue ring, three interrupted steel clamps (top, lower-left, lower-right), bright central aperture, two asymmetric white-blue specular accents | `#183A54` `#21648D` `#39A8DD` `#69DAFA` `#D7F8FF` + steel |
| `boss_warden_damage.svg` | — (overlay) | Fracture and burnt-metal overlay: burnt dark angular patches and cracks on both engine housings, both shoulders and the prow, missing copper gaps, three short blue electrical arcs; no smoke | `#382D32` `#171E2D` `#202B3B` `#465970` `#698098` `#AB4D27` `#743422` `#FFB866` + arcs `#183A54` `#39A8DD` `#D7F8FF` `#69DAFA` |
| `boss_warden_core_shutter.svg` | — (layer) | **Extra asset** (not in §12.8): copper reactor shutter with a blue slit that sits over `boss_warden_core.svg` at 256,270 — closed / pre-exposure reactor state | steel + copper + `#183A54` `#39A8DD` `#69DAFA` |
| `boss_warden_armor_siege.svg` | — (layer) | Revision 4 heavy exterior: two mirrored heavy siege pauldrons over the outer shoulders — layered copper-orange armour slabs with steel brackets, vent blocks, bracing ribs, hex bolts and reinforced dark leading edges; sits over the shoulder plates and the battery joint housings (twin barrels stay visible below), nothing in the central spine / furnace / reactor / prow | copper `#743422` `#AB4D27` `#E67532` `#FF9A3C` `#FFB866` `#FFDA9E` + steel `#2D3B50` `#465970` `#698098` `#A4B6C6` `#171E2D` |

Boss-art notes: the assembled Warden is the stack
`boss_warden` → `boss_warden_armor_front` → `boss_warden_battery_left` + `boss_warden_battery_right`
→ `boss_warden_furnace` (+ `boss_warden_furnace_twin` for revision 4) → `boss_warden_thrusters`
→ `boss_warden_armor_siege` (revision 4) → `boss_warden_core` (or `boss_warden_core_shutter` over
it) → `boss_warden_damage`. Composite checks in `build-mingw/artcheck/`:
`combo_boss_warden_rev1.png` (chassis + front armour + batteries), `_rev3` (+ furnace), `_rev4`
(+ twin furnace + thrusters), `_rev4_siege` (+ siege pauldrons), `_rev4_siege_open` (front armour
removed, reactor + damage), `_core_open` (rev 3 core exposed + damage), `_core_shutter` (shutter
closed), `_damage`, plus the 64 px enlargements `_rev4_64_up`, `_rev4_siege_64_up` and
`_core_open_64_up`. Every part is a registered layer, so each triggers the centre-offset
**warning** (batteries ±145 px, furnace −93 px, thrusters −166 px, front armour +58 px) and all
Warden names are exempt from the symmetry check (`ASYMMETRIC`); the chassis, front armour, core,
shutter and siege pauldrons are symmetric and centred. Signature colours in the manifest: copper
`#E67532` (chassis, armour, batteries, furnaces, shutter, siege), reactor `#39A8DD` (thrusters,
core) and burnt metal `#382D32` (damage overlay).

Phase 6d-2 boss art — The Myrath Broodforge (Document #3 §13.10; SVGs in `assets/art/svg/`,
manifest entries and `ASYMMETRIC` exemption in `tools/review_sprite.py`). All files are 512²,
face DOWN and are registered layers on the same canvas (pivot 256,256):

| File | Facing | Role / concept | Key colours |
| --- | --- | --- | --- |
| `boss_hive.svg` | ↓ | Persistent carrier structure: broad crescent carrier with rear curved spine, two forward-descending outer arms, central recessed production chamber frame (dark circular well), lower mechanical support struts, hinge discs and light rim strokes; no shell plates, no bay shutters, no core energy, no damage | structural `#1B1931` `#271F42` `#382955` `#51406C` `#76618D` `#AB9BC2` |
| `boss_hive_shell_outer.svg` | — (layer) | Main violet armour (revision 1): three large exterior armour segments — crown plate across the rear spine and two outer arm shells; leaves the central chamber open | violet `#492958` `#643780` `#8850BC` `#B06CFF` `#CC99FF` `#E7CDFF` |
| `boss_hive_shell_fortress.svg` | — (layer) | Revision 3 reinforced armour: thicker overlapping shell plates, extended lateral arm plating, reinforced heavy launch cradles, support struts and hinge blocks around the production chamber | same violet palette + `#51406C` `#76618D` `#271F42` |
| `boss_hive_shell_sovereign.svg` | — (layer) | Revision 4 carrier mantle: second segmented armour mantle with two major reinforced hatchery assemblies (four green-lit pods), paired lattice emitter housings, increased rear spine mass, upper lateral stabiliser chambers | violet + structural + green pod lights `#153F42` `#246459` `#43B87E` `#7CF29A` |
| `boss_hive_bay_left.svg` | — (layer) | Left launch bay: segmented violet interlocking shutters around a recessed green chamber glow with inner production surface, clamp bolts, at the left launch bay region | violet shutters + green chamber `#153F42` `#246459` `#43B87E` `#7CF29A` `#B6FFD0` |
| `boss_hive_bay_right.svg` | — (layer) | Right launch bay, mirrored placement, same design language | same palette |
| `boss_hive_hatchery_ring.svg` | — (layer) | Rotating internal hatchery ring centred on the production chamber (256,253): steel ring with eight violet hatch plates, four green-lit rectangular apertures, corner hinges and bolts | `#76618D` `#51406C` `#382955` + violet plates + `#153F42` `#246459` `#43B87E` `#7CF29A` |
| `boss_hive_incubator.svg` | — (layer) | Mine-release mechanism in the lower central region (256,371): two visible mine-release sockets with violet shutters, green inner lights, dark central block | structural + violet + green inner light |
| `boss_hive_lattice.svg` | — (layer) | Energy beam machinery across the upper band: paired lateral lattice emitters (left/right) plus a central diagonal energy emitter with green channels inside violet/steel frames | `#B06CFF` `#8850BC` `#76618D` `#51406C` + `#153F42` `#43B87E` `#7CF29A` `#B6FFD0` |
| `boss_hive_core.svg` | — (layer) | Exposed manufacturing core centred on the chamber (256,251): rounded polygonal green energy enclosure (radial `#B6FFD0` → `#7CF29A` → `#43B87E` → `#246459`), four violet retaining brackets, dark central mechanical spindle, nested green channels, small clamps | green `#153F42` `#246459` `#43B87E` `#7CF29A` `#B6FFD0` `#E2FFEC` + violet brackets |
| `boss_hive_damage.svg` | — (overlay) | Damage overlay: angular edge fractures on the violet plates, green light escaping through damaged seams, dark inactive hatchery spots on the ring apertures, burnt edges; no smoke | `#1B1931` `#271F42` `#382955` `#51406C` `#76618D` + green `#153F42` `#43B87E` `#7CF29A` |

Broodforge-art notes: the assembled stack is `boss_hive` → `boss_hive_shell_outer` →
`boss_hive_shell_fortress` → `boss_hive_shell_sovereign` → `boss_hive_bay_left` +
`boss_hive_bay_right` → `boss_hive_hatchery_ring` → `boss_hive_incubator` → `boss_hive_lattice`
→ `boss_hive_core` → `boss_hive_damage`. Shell layers cover the arms and crown only — the
central production chamber stays open even with all shells intact, as the brief asked; the
hatchery ring, incubator, lattice and core sit inside that opening (shown in the "open"
composite with the shells hidden). Composite checks in `build-mingw/artcheck/`:
`combo_boss_hive_rev1.png` (chassis + outer shell + bays), `_rev3` (+ fortress shell), `_rev4`
(+ sovereign mantle + lattice), `_open` (shells removed: ring + incubator + lattice + core),
`_damage`, `_full` (all eleven layers in order) and the 64 px enlargements `_rev4_64_up` and
`_open_64_up`. Registered-layer centre-offset warnings are expected for the shells, bays,
incubator and lattice (chassis, ring, core and damage are centred). Signature colours in the
manifest: structural violet `#51406C` (chassis), shell violet `#B06CFF` (shells, bays, lattice)
and manufacturing green `#43B87E` (hatchery ring, incubator, core, damage arcs).

Phase 6d-2 boss art — The Stellar Heart, Aurevex (Document #3 §14.8; SVGs in `assets/art/svg/`,
manifest entries and `ASYMMETRIC` exemption in `tools/review_sprite.py`). The 512² assembly
layers are registered on the same canvas (pivot 256,256); the locks and the emitter charge are
standalone 128² canvases, `fx_final_beam_aperture` and `fx_final_plasma_leak` are standalone 256²
canvases:

| File | Canvas | Role / concept | Key colours |
| --- | --- | --- | --- |
| `boss_final.svg` | 512 ↓ | Primary structural chassis and intact reference composition: layered alloy containment ring with 7 purple-lit clamps, 6 rotated anchor assemblies (`<g id="anchorA/B/C">` ×2 each), gold stellar heart (`star`) with inner `heart` core, three crescent shells, lower directed aperture and two rear plasma prominences (upper-left, lower-right) | alloy `#211E3D` `#48436D` `#77749D` `#AAA9CC`, conduit `#8065D9` `#D5C5FF`, gold `#FFC443` `#FF942B` `#FFE171` `#FFF8D7` `#8B341E` |
| `boss_final_inner_frame.svg` | 512 (layer) | Inner containment structure: ring of eight chamfered clamps with purple energy slots on a dark segmented band (bbox 114,113–394,393), built from `<g id="clamp">` + 7 `<use>` | `#17152B` `#211E3D` `#48436D` `#5D587F` `#77749D` `#AAA9CC` + `#8065D9` |
| `boss_final_stellar_body.svg` | 512 (layer) | Main stellar plasma mass: round convective disc (bbox 150,149–364,361) with swirling bright upper-left arc, deep-orange lower-right band and dark limb | `#FFE171` `#FFC443` `#FF942B` `#E96B25` `#B84920` `#8B341E` |
| `boss_final_core.svg` | 512 (layer) | Contained central energy cavity: dark iron ring, radial `heart` glow from white to `#D96028`, white-hot centre highlight (bbox 199,198–312,310) | `#FFFDF2` `#FFF1A1` `#FFC443` `#D96028` `#8B341E` |
| `boss_final_core_exposed.svg` | 512 (layer) | Fully exposed vulnerable core: larger white-hot radial `plasma` burst with rotating petals, broken dark iron petals opening outward and `rim` gradient (bbox 190,194–319,315) | `#FFFDF2` `#FFF8CF` `#FFE98C` `#FFB73E` `#D96028` `#241C31` |
| `boss_final_core_critical.svg` | 512 (layer) | Critically unstable core: spiky star-shaped white core (`critical`, `pulse`) with radiating orange cracks and dark iron fragments (`iron`) (bbox 191,191–320,320) | `#FFFBE5` `#FFDA59` `#F9792D` `#B94B29` `#77749D` |
| `boss_final_shell_a.svg` | 512 (layer) | First major containment crescent — the upper arc: layered alloy band from 9 o'clock over the top to 3 o'clock with purple conduit channel, panel seams and bolted plates (bbox 85,68–411,205) | `#17152B` `#211E3D` `#48436D` `#77749D` `#AAA9CC` + `#8065D9` |
| `boss_final_shell_b.svg` | 512 (layer) | Second containment crescent — lower-right arc (bbox 300,185–444,415): stepped outer plates and conduit strip | same alloy palette |
| `boss_final_shell_c.svg` | 512 (layer) | Third containment crescent — lower-left arc (bbox 66,195–216,416), same language as `shell_b` | same alloy palette |
| `boss_final_anchor_a.svg` | 512 (layer) | Heavy primary anchor assembly, authored at the top position (bbox 212,34–298,121; instantiated six times rotated in `boss_final`): hexagonal steel housing, recessed dark eye with lilac slot, alloy lower block with purple conduit, side lugs | steel + alloy + `#D3D5EA` `#8065D9` |
| `boss_final_anchor_b.svg` | 512 (layer) | Secondary anchor assembly (smaller, bbox 219,41–287,121): rounder housing, `#AB91FF` slot, single side lug | steel + alloy + `#AB91FF` |
| `boss_final_anchor_c.svg` | 512 (layer) | Reinforced lower anchor assembly (largest, bbox 204,32–302,126): broader octagonal housing, double side lugs, alloy lower block, `#AB91FF` slot with `#EEE6FF` highlight | steel + alloy + `#AB91FF` `#EEE6FF` |
| `boss_final_lower_aperture.svg` | 512 (layer) | Directed attack aperture at the bottom (bbox 187,352–324,432): dark frame, two steel side jaws, central downward gold nozzle with `#FFF8D7` throat | `#17152B` `#211E3D` `#77749D` `#FF942B` `#FFE171` `#FFF8D7` |
| `boss_final_inner_lock.svg` | 512 (layer) | Final internal containment assembly: heavier lock ring (bbox 112,111–395,396) built from `<g id="lock">` + `<g id="joint">` — eight large hexagonal locks with lilac cores, eight small joints, purple segments, 14 `<use>` | `#17152B` `#211E3D` `#48436D` `#77749D` `#AAA9CC` + `#8065D9` |
| `boss_final_lock_closed.svg` | 128 | Protected lock: armoured octagonal cover with rivets, two vertical plates and a dark central slot with a small lilac light | alloy + `#8065D9` |
| `boss_final_lock_open.svg` | 128 | Active vulnerable lock: cover opened to reveal a bright radial `energy` gold core between two steel side rails with lilac slots | alloy + `#FFF8CF` `#FFE98C` `#D96028` |
| `boss_final_lock_damaged.svg` | 128 | Damaged vulnerable lock: open gold core crossed by orange fracture cracks, chipped plates | alloy + `#FFE98C` `#D96028` + `#F9792D` |
| `boss_final_lock_broken.svg` | 128 | Destroyed lock cavity: hollow dark recessed hole (`hole`) with jagged rim and debris fragments, no glow | `#17152B` `#302B50` `#5D587F` |
| `boss_final_socket_burned.svg` | 128 | Permanent heated attachment damage: charred dark socket (`char`, `hole`) with a glowing orange rim and scorch marks | `#241C31` `#392B39` `#594052` `#B94B29` `#F9792D` |
| `fx_final_shell_cracks_a.svg` | 512 (overlay) | First shell fracture pattern: glowing orange crack web across the upper shell (bbox 106,78–392,185), built from `<use>` segments | `#F9792D` `#B94B29` `#241C31` |
| `fx_final_shell_cracks_b.svg` | 512 (overlay) | Second fracture pattern over the lower-right shell (bbox 322,203–434,400) | same |
| `fx_final_shell_cracks_c.svg` | 512 (overlay) | Third fracture pattern over the lower-left shell (bbox 76,212–201,402) | same |
| `fx_final_inner_frame_damage.svg` | 512 (overlay) | Exposed structural damage on the inner frame: broken clamp pieces, orange fracture lines and dark gaps around the ring (bbox 124,119–389,390) | `#F9792D` `#B94B29` `#241C31` `#594052` |
| `fx_final_conduit_failure.svg` | 512 (overlay) | Disconnected containment energy: snapped violet conduit lines and dim purple fragments along the ring (bbox 104,105–409,391) | `#AB91FF` `#8065D9` `#302D55` |
| `fx_final_molten_edges.svg` | 512 (overlay) | Heated remaining attachment edges: glowing orange/amber linework along the clamp and anchor seat edges (bbox 117,114–395,386) | `#F9792D` `#FFDA59` `#B94B29` `#5B302E` |
| `fx_final_plasma_ribbon_a.svg` | 512 (overlay) | Broad internal plasma stream: S-curved gold ribbon (bbox 158,155–352,342) with `stream` gradient, bright core and dark rim | `#FFE171` `#FFC443` `#FF942B` `#E96B25` `#8B341E` |
| `fx_final_plasma_ribbon_b.svg` | 512 (overlay) | Secondary curved plasma stream: crescent arc (bbox 168,156–350,347) | same |
| `fx_final_plasma_prominence_a.svg` | 512 (overlay) | Major external energy extension — upper-left plume (bbox 45,39–201,166) that extends the baked upper-left prominence of `boss_final` | gold gradient `plume` |
| `fx_final_plasma_prominence_b.svg` | 512 (overlay) | Secondary external energy extension — lower-right plume (bbox 325,324–469,449), matches the lower-right tail | gold gradient `plume` |
| `fx_final_plasma_leak.svg` | 256 | Localized energy leakage: flame-like jet rising from a broken dark socket (bbox 55,30–208,223) | `#FF942B` `#FFC443` `#FFE171` `#8B341E` |
| `fx_final_energy_ring.svg` | 512 (overlay) | Expanding destruction energy ring: full-canvas concentric ring (bbox 25,30–485,484) with bright radial `wave` gradient and outer shard sparks | `#FFE171` `#FFF8D7` `#FF942B` `#FFFDF2` |
| `fx_final_emitter_charge.svg` | 128 | Localized firing-source charge: glowing radial `charge` node in a steel ring mount with two lilac side sockets and `spill` glow | alloy + `#FFE171` `#FF942B` `#FFFDF2` |
| `fx_final_beam_aperture.svg` | 256 | Major directed beam preparation: downward aperture housing (steel arch with lilac inner channel) emitting a gold cone with white throat (`frame`, `beam`, `flare`) | alloy + `#FFF8D7` `#FFE171` `#FF942B` |
| `fx_final_radial_charge.svg` | 512 (overlay) | Radial attack preparation: concentric thin gold rings and radial ticks spreading from the centre (bbox 56,55–456,456) with a soft radial `field` glow | `#FF942B` `#FFC443` `#FFE171` `#FFF1A1` |
| `fx_final_compression.svg` | 512 (overlay) | Core compression presentation: concentric contracting energy bands and inward-curving ribbons around the central cavity (bbox 124,123–388,388), radial `field` glow, swirling `stream`/`mass` lobes; transparent outside the inner ring | `#FFC443` `#FF942B` `#FFE171` `#FFF8D7` `#FFFDF2` `#E96B25` `#B84920` |
| `fx_final_anchor_charge.svg` | 128 | Active mechanical emitter preparation: gold-white radial `charge` node in a dark hexagonal anchor mount (alloy housing, lilac slot, steel side cheeks, four bolts) | alloy + `#FFB73E` `#FF942B` `#FFE171` `#FFF8CF` `#FFFDF2` |
| `fx_final_attack_origin.svg` | 128 ↓ | Energy projectile emission point: dark mechanical muzzle ring (steel housing, lilac slot, two lower jaws) with a downward teardrop jet (`jet` gradient) and white core, pointing DOWN | alloy + `#FF942B` `#FFE171` `#FFF1A1` `#FFFDF2` |
| `fx_final_debris_large_a.svg` | 256 | Large curved structural fragment: curved violet alloy hull arc (`plate`, `rail`) with layered plates, a purple conduit arc, torn heated break edge (`hot`) and two bent conduit stubs | alloy + `#8065D9` `#AB91FF` `#D5C5FF` + `#B94B29` `#F9792D` `#FFDA59` |
| `fx_final_debris_large_b.svg` | 256 | Broken anchor fragment: angular mechanical block (hexagonal core housing with a purple-lit socket, armour plates, side cheek) with a torn heated lower-right break, trailing cable stub and bolts | alloy + `#8065D9` `#AB91FF` + `#B94B29` `#F9792D` `#FFDA59` |
| `fx_final_stellar_point.svg` | 128 | Maximum compression point: tiny intense white-gold point (`point` radial, white core, gold rim) with a soft radial `aura` and two specular arcs | `#FFFDF2` `#FFF1A1` `#FFE171` `#FFC443` `#FF942B` |
| `fx_final_debris_small_a.svg` | 128 | Small dark mechanical debris chip: compact faceted violet-grey alloy plate chunk with layered plates, recessed slot, torn edge and two rivets | `#77749D` `#5D587F` `#48436D` `#302B50` `#211E3D` |
| `fx_final_debris_small_b.svg` | 128 | Heated mechanical debris chip: same chip family with a glowing ember lower edge (`ember`) and two ember cracks | alloy + `#B94B29` `#F9792D` `#FFDA59` |
| `fx_final_release_secondary.svg` | 512 (overlay) | Softer secondary release ring: thin amber ring (r ≈ 211–219) with a low-opacity radial `wave`, broken arc highlights, uneven fragments and small dots; clearly dimmer than `fx_final_energy_ring` | `#FF942B` `#FFC443` |
| `fx_final_residual_energy.svg` | 256 | Dissipating stellar energy: faint pale violet and amber wisps forming a loose spiral, very low opacity, sparse motes, no bright core | `#AB91FF` `#FFC443` |

Stellar Heart-art notes: Batch 6 delivered 34 of the 44 assets of §14.8 (all 21 P0 + 13 P1) and
**Batch 7 delivered the remaining 10 (6 P1 + 4 P2), so the Stellar Heart set is complete
(44/44; P0 21 / P1 19 / P2 4; canvases 512² × 28, 256² × 5, 128² × 11)** — no name deviation in
either batch. Batch 6 files: all 21 P0 files plus
`boss_final_core_critical`, `boss_final_inner_lock`, `boss_final_lock_damaged`,
`boss_final_socket_burned`, `fx_final_shell_cracks_a/b/c`, `fx_final_inner_frame_damage`,
`fx_final_conduit_failure`, `fx_final_molten_edges`, `fx_final_plasma_prominence_a/b`,
`fx_final_plasma_leak`; Batch 7 files: `fx_final_compression`, `fx_final_anchor_charge`,
`fx_final_attack_origin`, `fx_final_debris_large_a/b`, `fx_final_stellar_point`,
`fx_final_debris_small_a/b`, `fx_final_release_secondary`, `fx_final_residual_energy`. `boss_final.svg` is the flattened intact reference composition (it already bakes the ring,
7 clamps, 6 rotated anchors, heart, shells, lower aperture and both rear prominences); the modular
layers rebuild the same assembly. Stack (back to front, following §14.8 "Recommended rendering
order"): `boss_final_stellar_body` → `fx_final_plasma_ribbon_a/b` → `boss_final_core` (or
`boss_final_core_exposed` / `boss_final_core_critical`) → `boss_final_inner_frame` (or
`boss_final_inner_lock`) → `boss_final_shell_a` + `boss_final_shell_b` + `boss_final_shell_c`
→ `boss_final_anchor_a/b/c` (the three designs are authored at the same top position and are
rotated into six placements, as in `boss_final`) → `boss_final_lower_aperture` → damage overlays
(`fx_final_shell_cracks_a/b/c` on the matching shells, `fx_final_molten_edges`,
`fx_final_conduit_failure`, `fx_final_inner_frame_damage`) → front effects
(`fx_final_plasma_prominence_a/b`, `fx_final_plasma_leak`) → telegraphs (`fx_final_radial_charge`,
`fx_final_beam_aperture`, `fx_final_emitter_charge`) → `fx_final_energy_ring`. Composite checks in
`build-mingw/artcheck/`: `combo_boss_final_assembly.png` (modular rebuild with `anchor_a`,
`core`, `inner_frame`, three shells, lower aperture; `_64_up`), `combo_boss_final_open.png`
(`core_exposed`, shells and anchors removed; `_64_up`), `combo_boss_final_critical.png`
(`core_critical` + `fx_final_inner_frame_damage`), `combo_boss_final_damage.png`
(`boss_final` + three crack overlays + molten edges + conduit failure + inner frame damage;
`_64_up`), `combo_boss_final_charge.png` (`boss_final` + prominence a/b + `fx_final_radial_charge`),
`combo_boss_final_ring.png` (`stellar_body` + `core_critical` + `fx_final_energy_ring`) and
`combo_boss_final_locks.png` (five 128² lock states side by side). Registration checks: each
crack overlay lands on its matching shell (a → upper shell, b → lower-right shell, c → lower-left
shell), the two prominences extend the baked tails of `boss_final`, the radial-charge rings are
concentric on the pivot, and the lock states are all distinct at 128 px (armoured slot → glowing
gold core → cracked core → hollow dark cavity → charred socket with orange rim). 64 px: the
assembled boss still reads as a gold heart in a dark alloy ring with a white core dot; the open
state makes the exposed core pop; the full damage stack is the busiest state at 64 px (orange
crack speckle around the ring) — acceptable because shell cracks / molten edges are P1 overlays
and the reduced-effects mode of §14.7 can drop them. Registered-layer centre-offset warnings are
expected for `shell_a/b/c` (−119 / +116.5 / −114.5 px), `anchor_a/b/c` (≈ −176 px),
`lower_aperture` (+136.5 px), `fx_final_shell_cracks_a/b/c`, `fx_final_plasma_prominence_a/b`
(±130–150 px); the locks, emitter charge, beam aperture, radial charge and energy ring are
centred and warning-free. All 34 names are exempt from the symmetry check (`ASYMMETRIC`).
Signature colours in the manifest: containment alloy `#77749D` (structure, shells, anchors,
inner frame/lock, closed/broken lock, beam aperture), gold `#FFC443` (stellar body, core, energy
ring, prominences), hot orange `#FF942B` (exposed/critical core, open/damaged lock, ribbons,
plasma leak, emitter and radial charge), crack glow `#F9792D` (shell cracks, inner frame damage,
molten edges), conduit `#8065D9` (conduit failure) and burnt orange `#B94B29`
(`boss_final_socket_burned`). Batch 7 checks (composites in `build-mingw/artcheck/`):
`combo_boss_final_compression.png` — `fx_final_compression` over `boss_final` sits centred on the
heart, stays inside the containment ring (outer shells untouched) and reads as contracting bands;
`combo_boss_final_release_secondary.png` — `fx_final_release_secondary` around
`boss_final_stellar_body` + `boss_final_core_critical` reads as a thin, dimmer amber shockwave;
`combo_boss_final_debris.png` — the four debris pieces share the violet-alloy + heated-edge
language (two large curved/anchor wreck pieces, two small chips: dark and ember); the three
128² telegraph pieces (`combo_fx_final_telegraphs_2x.png`) read as anchor-mounted charge,
downward muzzle flare (`fx_final_attack_origin` points DOWN) and the white-gold compression
point. `fx_final_residual_energy` triggers the expected **signature warning** (`#AB91FF` 0.1% vs
the 2% gate) because the wisps are intentionally very low-opacity (pale violet/amber over
transparency); accepted as designed. Signature colours added in Batch 7: gold `#FFC443`
(compression, stellar point, release ring), hot orange `#FF942B` (anchor charge, attack origin),
alloy `#77749D` (all four debris pieces) and violet `#AB91FF` (residual energy). All 10 new names
are exempt from the symmetry check (`ASYMMETRIC`).

Phase 6d-2 campaign map art — ten chapter destination nodes (Document #1 chapter nodes; SVGs in
`assets/art/svg/`, manifest entries and `ASYMMETRIC` exemption in `tools/review_sprite.py`). Each
file is a standalone 256² canvas: only the destination world artwork, filling ≈ 80–88 % of the
canvas and centred; navigation brackets, completion markers, route lines and selection effects
are drawn by the interface at runtime:

| File | Canvas | Role / concept | Key colours |
| --- | --- | --- | --- |
| `map_vesper_reach.svg` | 256 | Blue twilight relay world: banded blue planet with a thin tilted relay ring carrying four relay structures, cloud bands, a handful of surface lights and a night-side shade | `#050C20` `#162D59` `#284E7A` `#9BCFFF` |
| `map_nymora.svg` | 256 | Emerald ocean world: teal-green planet with sweeping translucent turquoise cloud bands, bright cloud crests and soft shadow | `#04171D` `#0B3941` `#176256` `#8CE8CF` |
| `map_kharos_drift.svg` | 256 | Copper mineral world: dusty copper planet with cracked plate seams, glowing mineral highlights, impact craters and six drifting rock fragments around the disc | `#180F17` `#452536` `#70402E` `#FFD39B` |
| `map_velith_crown.svg` | 256 | Violet planet with fractured rings: violet world with a broken, tilted ring system (detached arc segments and debris blocks) passing in front of and behind the disc | `#0E0A24` `#30205A` `#593B84` `#D0B5FF` |
| `map_shatterveil.svg` | 256 | Broken crescent of lunar debris: grey-blue shattered moon forming a broken crescent with craters, a fracture web and a scatter of drifting shards to the right | `#090F19` `#203043` `#43566B` `#BDCEE4` |
| `map_ossyra.svg` | 256 | Cold industrial world: blue-grey machine planet covered in armour plates, panel seams, a horizontal equatorial conduit and a vertical spine, a central hub port and vent slots | `#07131D` `#173445` `#285966` `#8CE4F4` |
| `map_theryn_forge.svg` | 256 | Charcoal volcanic world: dark basalt plates separated by a glowing orange fissure network with bright lava pockets and heated rims | `#1A0B12` `#48202B` `#773326` `#FFB578` |
| `map_elaris_scar.svg` | 256 | Magenta ion fracture: dark magenta world cut diagonally by a bright ionised fracture with branching cracks, a glowing core line and drifting embers | `#120C25` `#392056` `#702F71` `#FFB7E6` |
| `map_caelith_gate.svg` | 256 | Gold-lit fortified orbit: concentric fortified station/gate — eight radial armour blocks around a segmented gold ring, a dark inner core with an octagonal aperture and four small port slots | `#171018` `#44272B` `#73502B` `#FFE0A1` |
| `map_aurevex.svg` | 256 | Golden stellar disc with a layered corona: golden star with a bright inner heart, swirling convection bands, asymmetric layered corona flares and a soft radial glow | `#230D14` `#692321` `#A84D21` `#FFE9B5` |

Map-art notes: all ten nodes pass `review_sprite.py` on their 256² canvas, are centred (offsets
≤ 1.5 px) and keep ≥ 13 px transparent margin; only `map_vesper_reach` (14/29/13/29 px) and
`map_velith_crown` (19/39/21/39 px) are non-circular because of the relay ring and the tilted
ring system, which is intended. All ten are exempt from the symmetry check (`ASYMMETRIC`) and
the signature colours are the mid-tone planet body colour (`#284E7A`, `#176256`, `#70402E`,
`#593B84`, `#43566B`, `#285966`, `#773326`, `#702F71`, `#73502B`, `#A84D21`; 24–56 % of opaque
pixels). Composite check `combo_map_nodes.png` (5×2 sheet at 256 px) and
`combo_map_nodes_64_up.png` (same grid rendered at 64 px): every node is distinguishable at a
glance — blue relay ring, emerald cloud bands, copper cracked world, violet broken rings, grey
lunar crescent, teal machine plates, charcoal lava cracks, magenta ion slash, gold octagonal
gate, golden corona star — none reads as a UI button, a Star Core pickup or a flat sun icon
(`map_aurevex` has asymmetric layered flares and a dense core); all ten still read at 64 px.

Phase 6d-3 presentation and UI art — parallax background layers, title key art and HUD/loadout
icons (SVGs in `assets/art/svg/`, manifest entries and `ASYMMETRIC` exemption in
`tools/review_sprite.py`; the three background layers and the key art are registered as
`FULL_BLEED` because they are full-screen artwork / overscan layers):

| File | Canvas | Role / concept | Key colours |
| --- | --- | --- | --- |
| `bg_space_far.svg` | 1024×576 | Parallax layer 0 (farthest): opaque full-bleed deep-space backdrop — navy-to-violet vertical gradient, teal nebula glow upper-left, warm nebula glow lower-right, layered soft nebula ellipses, ~190 star dots and a vignette | `#050816` `#0B1230` `#1A1640` `#124A5A` `#5A3418` `#B8D4FF` `#FFE2B0` |
| `bg_space_mid.svg` | 1024×576 | Parallax layer 1 (mid): transparent — ringed gas giant in the upper-left (centre ≈ 169,135) with a tilted teal ring, soft nebula veils (upper-right and lower-right) and scattered stars | planet `#050816` `#0B1230` `#124A5A`, ring `#1A1640` `#B8D4FF`, nebula `#124A5A` `#5A3418` |
| `bg_space_near.svg` | 1024×576 | Parallax layer 2 (nearest): transparent overscan layer — bright star glints, dust motes and dark asteroid silhouettes deliberately running off the top-right, bottom-left and right edges (tiles/scrolls past the screen edge) | glints `#B8D4FF` `#FFE2B0`, rock `#0B1230` `#050816` `#1A1640` |
| `menu_keyart.svg` | 1024×576 | Title-screen key illustration: the golden Stellar Heart boss (containment ring, six rotated anchors, three shells, prominences, drifting debris) on the right, the cyan Raptor banking toward it from centre-left with jet trails, planet horizon along the bottom, star glints and left/top shade gradients; the dark left third stays clear for menu text; opaque full-bleed | boss `#FF942B` `#FFC443` `#FFF8D7` `#48436D` `#17152B`, ship `#42BBEE` `#96E1FF` `#1979B5`, space `#050816` `#071426` |
| `ui_icon_pulse_repeater.svg` | 128 | Weapon icon — Pulse Repeater: three stacked cyan chevrons with dark contour and highlight | `#42BBEE` `#96E1FF` `#1979B5` `#071D35` |
| `ui_icon_nova_scatter.svg` | 128 | Weapon icon — Nova Scatter: fan of five amber shards bursting upward from a small core | `#FFD24A` `#F0A24E` `#8A5A1E` `#382313` |
| `ui_icon_prism_lance.svg` | 128 | Weapon icon — Prism Lance: tall magenta crystal lance flanked by two smaller shards | `#FF6BD6` `#D14FB0` `#6E2458` `#30142E` |
| `ui_icon_cinder_mortar.svg` | 128 | Weapon icon — Cinder Mortar: coral mortar shell with a curved fuse arc and spark burst | `#FF6A4A` `#D14A32` `#6E2418` `#351614` |
| `ui_icon_arc_coil.svg` | 128 | Weapon icon — Arc Coil: two teal coil stacks with a lightning arc jumping between them | `#5CF2C8` `#2FB89A` `#145E4E` `#092E2C` |
| `ui_icon_star_core.svg` | 128 | Currency / pickup icon — Star Core: segmented cyan ring with a white pearl sphere and three orbiting motes (same language as `pickup_star_core.svg`) | `#96E1FF` `#42BBEE` `#1979B5` `#FFFDF2` |
| `ui_icon_life.svg` | 128 | HUD icon — lives: top-down cyan Raptor silhouette | `#96E1FF` `#42BBEE` `#1979B5` `#071D35` |
| `ui_icon_heat.svg` | 128 | HUD icon — weapon heat: three rising bars (orange to red) with a flame on the tallest | `#FF942B` `#FF6A4A` `#FFC443` `#D14A32` |
| `ui_icon_boss.svg` | 128 | HUD / map icon — boss encounter: four broken dark ring segments around a glowing gold core | `#FFC443` `#FF942B` `#FFE171` `#241C31` |
| `ui_icon_supplies.svg` | 128 | HUD / map icon — supplies: pink crate with a star emblem plate and lid latches | `#FF609D` `#C43E74` `#762747` `#35152F` |

Presentation / UI art notes: `tools/review_sprite.py` was extended for this pack — `MANIFEST`
entries may now be `((width, height), signature)` for non-square canvases (the 1024×576 layers and
key art) and a `FULL_BLEED` set exempts full-screen artwork and overscan layers from the
edge-margin and centre-offset checks. Review results: `bg_space_far` (219 shapes, 7 gradients,
12,281 bytes) opaque 100% coverage, margins 0/0/0/0, signature `#050816` 100% → PASS;
`bg_space_mid` (105 shapes, 12 gradients, 12,339 bytes) coverage 34.6%, bbox (28,21)–(1001,549),
margins 28/21/22/26, centre (+3.0, −2.5) px, signature `#124A5A` 13.8% → PASS;
`bg_space_near` (149 shapes, 12 gradients, 15,419 bytes) coverage 7.2%, bbox (11,1)–(1022,574),
margins 11/1/1/1 (overscan by design), signature `#B8D4FF` 0.4% → WARN (the layer is mostly faint
dust with a few bright glints; accepted by eye on the bright preview) → PASS (with warnings);
`menu_keyart` (249 shapes, 24 gradients, 6 `<use>` for the rotated anchors, 30,111 bytes) opaque
100% coverage, signature `#FF942B` 2.0% → PASS. Icons (all 128², no gradients except
`ui_icon_star_core`'s `pearl` radial): coverage 29.9–64.6%, margins ≥ 7 px, centre offsets
≤ 4 px, signature share 11.9–48.8% — all ten PASS; the non-symmetric icons
(`ui_icon_cinder_mortar` 80.5%, `ui_icon_heat` 72.2%, `ui_icon_star_core` 92.9%,
`ui_icon_arc_coil` 95.0%, `ui_icon_boss` 96.3%) are asymmetric by design (fuse arc, flame,
motes, lightning, broken ring) and exempt via `ASYMMETRIC`. Composite checks in
`build-mingw/artcheck/`: `combo_bg_stack.png` (far + mid + near at 1024×576) — ringed planet
upper-left, nebula veils, glints and asteroid silhouettes at the top-right, bottom-left and right
edge; the centre stays dark and empty for the playfield and there are no visible seams; the bright
previews of `bg_space_mid` and `bg_space_near` show clean transparency (no opaque boxes);
`menu_keyart_1024x576.png` — golden Stellar Heart boss right, cyan Raptor centre-left, planet
horizon at the bottom, left third dark and empty for menu text; `combo_ui_icons_128.png` (5×2
sheet), `combo_ui_icons_64.png` and `combo_ui_icons_32_4x.png` (32 px, nearest-neighbour ×4) — all
ten icons are distinct at 128 px, stay readable at 64 px and remain identifiable at 32 px
(`ui_icon_life` is the thinnest silhouette and the first to lose interior detail; the crate,
flame-bars, broken ring, pearl ring and five weapon glyphs all survive).

## 3. SVG production rules (for the authoring model)

These constraints were sent to the design model and worked; reuse them for every
asset:

- Self-contained SVG 1.1, inline attributes only: no `<style>`, CSS classes,
  scripts, `<text>`, `<image>`, external links or fonts.
- `viewBox="0 0 512 512"` with matching `width`/`height` for ships and enemies;
  `"0 0 128 128"` for eggs. Transparent background, no ground shadow, nothing
  clipped outside the canvas.
- Orthographic top-down, centred, exact facing direction (ships UP, enemies and
  eggs DOWN).
- Layered `<path>`/`<polygon>`/`<ellipse>`/`<rect>` with `linearGradient`/
  `radialGradient` fills, opacity layers, thin rim-light strokes and internal
  ambient occlusion. Glows via radial gradients or at most one `feGaussianBlur`;
  avoid `mix-blend-mode`, masks and group filters.
- Output one asset per reply in a single code block headed by the filename, then
  stop and wait for "next".
- **Do not ask the model for `player_raptor_2.svg`:** derive it locally from
  `player_raptor.svg` by swapping only the emissive colour family (cyan
  `#96E1FF/#E2FAFF/#42BBEE/#1979B5/...` → amber `#FFC882/#FFF2D8/#B85D28/...`)
  so the geometry is guaranteed identical, then re-run the review tool.

Prompt used to get the first asset (reuse for later ones by changing the filename):

```text
Using the art-direction brief you produced above, deliver the artwork as vector code (SVG). You are the artist now: this is final production art for a premium stylized 2.5D arcade shooter, so invest your full effort into one asset per reply.

Start with `player_raptor.svg`. After each file, stop and wait for me to say "next" (order: player_raptor.svg, player_raptor_2.svg, enemy_drone.svg, enemy_weaver.svg, enemy_lancer.svg, projectile_egg_orange.svg, projectile_egg_green.svg, projectile_egg_purple.svg).

Strict SVG requirements:
- Self-contained SVG 1.1 with inline attributes only (no <style>, no CSS classes, no scripts, no <text>, no <image>, no external links or fonts).
- viewBox and width/height: "0 0 512 512" for ships/enemies, "0 0 128 128" for eggs. Transparent background; no ground shadow; nothing clipped outside the canvas.
- Orthographic top-down view, centered on the canvas, exact facing direction (player ships nose UP, enemies and eggs pointing DOWN).
- Follow your brief for each asset: silhouette, armor/uniform, weapons/muzzles, feather groups, canopy, emissives and the exact hex palette. Make it read clearly at 64x64 (16x16 for eggs): bold silhouette, strong value contrast, distinct signature color.
- Build the image from layered <path>/<polygon>/<ellipse>/<rect> shapes with linearGradient/radialGradient fills, opacity layers, thin rim-light strokes and internal ambient-occlusion shading. Add fine details (panel seams, bevels, reflections, feather groups, glowing vents) to reach a premium finished look. For glows use radial gradients or at most one feGaussianBlur; avoid mix-blend-mode, masks, filters on groups and anything that may not rasterize reliably.
- No watermark, no labels, no UI, no real-world insignia.

Output the complete SVG in a single code block headed by its filename, followed by two short lines: what the silhouette/weapon readability is, and what you would refine next. Do not output more than one asset per reply.
```

## 4. Review checklist

Automated (run `tools/review_sprite.py`; every item must pass):

| Check | Rule |
| --- | --- |
| XML | Parses as XML, root is `<svg>` |
| Canvas | `viewBox`, `width`, `height` match the manifest entry for the filename |
| Forbidden content | No `<text>`, `<tspan>`, `<image>`, `<script>`, `<foreignObject>` |
| References | Every `href` is local (`#id`); every `url(#id)` resolves |
| Clipping | Opaque pixels never touch the canvas edge (≥ 2 px margin) |
| Content | Not fully transparent; coverage typically 25–55% of the canvas |
| Centring | Visual centre within 5% of the canvas centre (registered overlays such as `fx_asteroid_heat_fragment` and `enemy_sentinel_armor` are off-centre by design → warning only, checked by composite) |
| Symmetry | Left/right alpha symmetry ≥ 97% for ships and enemies (eggs, asteroids, overlays, the courier and boss modular parts exempt via `ASYMMETRIC`: check by eye) |
| Signature colour | Signature hue covers ≥ 2% of opaque pixels (typically 4–10%) |

Manual (open the previews the tool writes):

1. **64 px readability** — silhouette and signature colour still read; not muddy or noisy (`*_preview_64_up.png`).
2. **Bright-background edges** — no white halo or fringe on the bright preview (`*_preview_bright.png`); this confirms straight alpha and clean anti-aliasing.
3. **Facing direction** — nose/beak/weapon points the right way (ships up, enemies/eggs down).
4. **Weapon telegraphing** — Drone: one orange muzzle; Weaver: green scope + one launcher; Lancer: three purple muzzles.
5. **Silhouette family** — Drone round, Weaver swept/narrow, Lancer broad/blocky; no two enemies share the same outline.
6. **Set consistency** — same key light, line weight, shading steps and bevel style as the accepted sprites.
7. **Brief fidelity** — concept details from §2 are present (F-22 cues, chicken + space-military armor, feather groups, palette hexes).

Engine constraints to keep in mind when integrating:

- `shaders/glsl/fs_sprite.sc` multiplies texture RGB by alpha at output, so
  textures must be **straight alpha** (PNG from `rsvg-convert` is straight alpha).
- `renderer::Texture` creates textures with `U_CLAMP | V_CLAMP` and **no
  mipmaps**; linear filtering only. The ship quad is 2.0 world units (≈ 68 px at
  1080p, ≈ 45 px at 720p), so rasterize runtime textures at **128 px** (256 px
  optional for high-DPI) rather than shipping the 512 px render.
- Sprites are drawn nose-up with `rotation = 0`; keep the nose at the top of the
  canvas so no draw-code changes are needed.
- Keep the gameplay collision radii unchanged when swapping art; if the new
  silhouette fills more of the canvas, adjust the draw size in `GameScene`, not
  the collision tuning.
- Load PNGs with a fallback to the procedural texture when a file is missing, so
  the game always runs from a partial art set.

## 5. Review log

| Asset | Date | Verdict | Automated result | Notes |
| --- | --- | --- | --- | --- |
| `player_raptor.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 217 shapes, 20 gradients, 6 `<use>`, 35 KB; coverage 42.1%; bbox (23,18)–(488,479); margins 23/18/23/32 px; symmetry 100%; centre offset (0, −7) px; signature cyan 5.9% of opaque pixels; no forbidden elements or filters | Premium top-down stealth fighter; cyan crystal canopy and glowing nozzles read clearly at 64 px; no halo on a bright background. F-22 cues (diamond delta wing, chined nose, twin canted fins, twin rectangular nozzles) are present but the type identity is moderate — the canted fins read partly as swept rear wing extensions and the canopy is a large gem rather than a Raptor-style bubble. Baked engine glow is acceptable because engine-trail particles still emit below the ship. Footprint fills ≈ 91% of the canvas, slightly larger than the old procedural ship at the same 2.0-unit quad — check draw size on integration. Authoring approach worth repeating: mirrored `<g>` halves referenced with `<use>`, radial-gradient glows instead of filters. |
| `enemy_drone.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 252 shapes, 24 gradients, 14 `<use>`, 51 KB; coverage 52.1%; bbox (22,23)–(489,486); margins 22/23/22/25 px; symmetry 100%; centre offset (0, −1) px; signature orange 5.4% of opaque pixels; no forbidden elements or filters | Compact armored chicken trooper, facing DOWN: three-lobed red comb at the crown, wraparound dark visor with glowing orange eyes, downward golden beak, flared white cheek/neck feathers, white wing-feather fans on both flanks, orange-striped shoulder pauldrons with vent slots, twin-thruster backpack, segmented graphite breastplate with orange trim, and a single round orange muzzle at the bottom centreline with a baked warm glow. At 64 px the comb, eyes, beak, white wings and orange muzzle all stay readable; feather separation softens into blobs but the silhouette holds. Clean on bright background (thin dark contour, no halo). Uses the same mirrored-group `<use>` technique as the Raptor. Footprint fills ≈ 89% of canvas (coverage 52.1% vs Raptor 42.1%), so at the existing 1.45-unit Drone quad it will look chunkier than before — trim `enemyDrawSize(Drone)` slightly on integration. No eggs drawn inside the sprite (correct). |
| `enemy_weaver.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 276 shapes, 23 gradients, 12 `<use>`, 50 KB; coverage 36.9%; bbox (17,24)–(494,482); margins 17/24/17/29 px; symmetry 100%; centre offset (0, −2.5) px; signature green 2.2% of opaque pixels (low end, still above the 2% gate); no forbidden elements or filters | Lean recon sniper chicken facing DOWN: long swept V wings with four staggered white primaries per side, green channel strips along the leading-edge recon spars, three-feather tail fan, tapered teardrop body with side harness, swept red crest, continuous dark visor with one narrow green slit eye on the left and an oversized green monocular scope over the right eye (attachment arm + adjustment wheel + segmented retaining ring + luminous lens with highlight), golden downward beak with red wattles and white cheek tufts, and a single long narrow launcher ending in a green focusing collar and a green-lit bore at the bottom centreline. Reads clearly as a different silhouette from the Drone: 36.9% coverage vs 52.1%, swept wings vs round body; at 64 px the V-wings, red crest, orange beak, green scope disc and green muzzle all survive, while the left slit eye merges into the visor (acceptable — the scope is the identity). Green is the sparsest signature so far; if more faction colour is wanted at runtime, brighten the wing channels or dorsal spine locally rather than re-requesting. At the existing 1.75-unit Weaver quad the 477 px wingspan will be the widest enemy on screen — trim `enemyDrawSize(Weaver)` slightly on integration. |
| `enemy_lancer.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 289 shapes, 20 gradients, 32 `<use>`, 56 KB; coverage 62.4%; bbox (11,24)–(500,479); margins 11/24/11/32 px; symmetry 100%; centre offset (0, −4.0) px; signature purple 3.1% of opaque pixels; no forbidden elements or filters | Heavy shock-trooper chicken facing DOWN: broad near-hexagonal torso, enormous chamfered shoulder pauldrons with purple outer bands and recessed bolts, squared cut-corner helmet with layered crown plates, red three-lobed comb through the crown rail, purple wraparound visor with two wide glowing optical slits and a reinforced bridge, gold armored downward beak with gunmetal side guards and red wattles, thick white cheek tufts, folded armored wings forming the widest silhouette. Three clearly separated purple-ringed muzzles at the bottom: two shoulder cannons rotated ±18° (each with breech, ribbed barrel, recoil clamp, flared faceted housing and a recessed dark bore) and one central belly launcher straight down. Reads unmistakably as the heavy class: 62.4% coverage vs Weaver 36.9% and Drone 52.1%; at 64 px the three purple rings, red comb, purple eyes and gold beak all survive while the armor detail collapses into a solid heavy mass. Chicken identity is carried mostly by the beak, comb and cheek feathers — the folded wings are nearly all armor, which is acceptable for the heavy archetype. Widest sprite so far (489 px): trim `enemyDrawSize(Lancer)` on integration. |
| `projectile_egg_orange.svg` (v1, egg shape — withdrawn) | 2026-12-21 | **Withdrawn** (direction reversed) | First render PASSed (34 shapes, 13 gradients, 11 KB; coverage 49.6%; margins 13/10/13/10 px; symmetry 100%; orange 20.9%) — file deleted | The first orange egg had a rounded top with a flame wake at the top and a tapered point at the bottom, so at gameplay size it read as an egg with flames on it rather than a projectile. Reversed by request: the sprite must be a **falling teardrop** — round white-hot bulb leading at the bottom, sharp point trailing at the top, short energy wake trailing upward from the tail. The three eggs are re-requested together in one reply (three code blocks) since each file is tiny. |
| `projectile_egg_orange.svg` (v2, teardrop — withdrawn) | 2026-12-21 | **Withdrawn** (wrong shape) | PASSed (28 shapes, 8 gradients, 6.7 KB; coverage 46.8%; margins 13/11/13/11 px; orange 20.6%) — files deleted | A pointed top with an upward flame wake and a round bottom made the projectile read as a **falling teardrop/comet**, not a chicken egg — the opposite of the brief. The "reverse it" request was misread: the requirement is simply that enemy bullets must look like **eggs**. Definitive rule: upright ovoid egg, broad rounded bottom (leading), narrower rounded top (trailing), both ends round, no point, no flame wake, no trail. |
| `projectile_egg_green.svg` (v2, teardrop — withdrawn) | 2026-12-21 | **Withdrawn** (wrong shape) | PASSed (identical geometry to orange v2, green 19.9%) — file deleted | Same teardrop problem; will be re-requested with the egg rule. |
| `projectile_egg_purple.svg` (v2, teardrop — withdrawn) | 2026-12-21 | **Withdrawn** (wrong shape) | PASSed (identical geometry to orange v2, purple 22.2%) — file deleted | Same teardrop problem; will be re-requested with the egg rule. |
| `projectile_egg_orange.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 21 shapes, 7 gradients, 0 `<use>`, 5.7 KB; coverage 44.1%; bbox (18,14)–(109,115); margins 18/14/18/12 px; symmetry 100%; centre offset (0, +1) px; signature orange 24.1% of opaque pixels; no forbidden elements or filters | Glowing **chicken egg** facing DOWN: continuous asymmetric ovoid (height ≈ 89 px, width ≈ 61 px, widest at y ≈ 77.5), broad smoothly rounded base at the bottom, narrower rounded crown at the top, no point, no flame wake, no trail. Dark warm contour (#2A0E12, 3 px), orange plasma shell gradient, white-hot core, soft upper-left reflections, contained outer bloom. At 64 px it reads unmistakably as a glowing egg. |
| `projectile_egg_green.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 21 shapes, 7 gradients, 0 `<use>`, 5.7 KB; coverage 44.1%; bbox (18,14)–(109,115); margins 18/14/18/12 px; symmetry 100%; centre offset (0, +1) px; signature green 24.5% of opaque pixels; no forbidden elements or filters | Identical egg geometry to the orange version (same 5,681 bytes), recoloured to the Weaver green family with dark contour #0E2A1C. |
| `projectile_egg_purple.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 21 shapes, 7 gradients, 0 `<use>`, 5.7 KB; coverage 44.1%; bbox (18,14)–(109,115); margins 18/14/18/12 px; symmetry 100%; centre offset (0, +1) px; signature purple 26.4% of opaque pixels; no forbidden elements or filters | Identical egg geometry to the orange version, recoloured to the Lancer purple family with dark contour #1A0E2E. All three share one geometry — one texture, three colours in code. |
| `player_raptor_2.svg` | 2026-12-21 | **Accepted** (derived locally) | PASS — 217 shapes, 20 gradients, 6 `<use>`, 35 KB; coverage 42.1%; bbox (23,18)–(488,479); margins 23/18/23/32 px; symmetry 100%; centre offset (0, −7) px; signature amber 4.8% of opaque pixels; no forbidden elements or filters | Raptor geometry untouched; only the 12 cyan emissive hex codes swapped to the amber family (#96E1FF→#FFC882, #E2FAFF→#FFF2D8, #1979B5→#B85D28, #42BBEE→#F0A24E, #3996CE→#D98B3A, #299AD6→#E08F3C, #4DB9ED→#F2AE62, #55C9FF→#FFDCA6, #146195→#8A4A1E, #103B60→#5A2E14, #124468→#6E3A18, #0C2134→#3A2110). Hull stays blue-grey; canopy, vents and nozzles read warm amber. |
| `player_bolt_cyan.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 14 shapes, 5 gradients, 0 `<use>`, 3.6 KB; coverage 28.2%; bbox (16,7)–(47,55); margins 16/7/16/8 px; symmetry 100%; centre offset (0, −0.5) px; signature cyan 13.5% of opaque pixels; no forbidden elements or filters | Player 1 laser bolt facing UP: narrow elongated lance (body ≈ 16 px wide, ≈ 49 px tall on the 64 canvas), sharp nose at the top, faceted leading edge, continuous white-hot axial filament, cyan plasma sheath and a contained additive halo fading at the tail. At 64 px it reads as a thin bright streak pointing up — clearly distinct from the round enemy eggs. No dark contour (bolts are drawn additively). |
| `player_bolt_amber.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 14 shapes, 5 gradients, 0 `<use>`, 3.6 KB; coverage 28.2%; bbox (16,7)–(47,55); margins 16/7/16/8 px; symmetry 100%; centre offset (0, −0.5) px; signature amber 15.4% of opaque pixels; no forbidden elements or filters | Identical geometry to the cyan bolt (same 3,610 bytes), recoloured to the Player 2 amber family. |
| `pickup_star_core.svg` (v1 — superseded) | 2026-12-21 | **Superseded** (excellent, kept as history) | PASS — 59 shapes, 13 gradients, 6 `<use>`, 13.7 KB; coverage 44.6%; bbox (14,11)–(113,110); margins 14/11/14/17 px; symmetry 100%; centre offset (0, −3.0) px; signature cyan 27.6% of opaque pixels; no forbidden elements or filters | First delivery. Faceted 12-sided energy ring (six 60° machined facet pairs stamped with `<use>`, three inset energy couplings) around a pearl-white sphere with softbox reflection and lower-hemisphere cyan refraction; three motes at 90°/210°/330° (gold top, cyan lower-left, white lower-right) with dark sockets. Read as a collectible core, not an atom logo; clean on a bright background. Replaced by v2, whose bolder 12-segment ring reads slightly cleaner at 64 px. |
| `pickup_star_core.svg` (v2 — current) | 2026-12-21 | **Accepted** (excellent) | PASS — 42 shapes, 12 gradients, 12 `<use>`, 12.4 KB; coverage 45.3%; bbox (15,11)–(112,111); margins 15/11/15/16 px; symmetry 100%; centre offset (0, −2.5) px; signature cyan 28.8% of opaque pixels; no forbidden elements or filters | Revised delivery: a twelve-sided structural ring (`fill-rule="evenodd"` outer ring + recessed inner edge, `#103B60` 2.4 px contour) with twelve identical chamfered energy-metal segments (`<use>` rotated every 30°) giving a machined, link-like silhouette with no gaps; continuous illuminated outer bevel (`url(#ringRim)`), white upper-left rim light, `#1979B5` lower-right depth stroke and a `#96E1FF` inner luminous channel. Pearl sphere (r 24.2) with `url(#pearlSphere)` + `url(#pearlLight)` overlays, terminator and `#42BBEE` reflected light. Three motes at 90°/210°/330° (gold `#FFD24A`, cyan `#96E1FF`, pearl-white `#FFFFFF`), each with its own glow gradient, `#103B60` socket, rim highlight and small reflected arc; the cyan mote now has a dedicated glow so it separates better from the aura. Clean on dark and light backgrounds (checked by eye), no clipping. Rasterised to `assets/art/png/pickup_star_core_64.png` and wired into `GameScene`: drawn untinted (the sprite carries its own palette), the baked motes replace the procedural orbiting dots, the additive pulse halo stays, and the procedural orb remains the fallback. |
| `pickup_beacon_pulse_repeater.svg` (master) | 2026-12-21 | **Accepted** (excellent) | PASS — 43 shapes, 6 gradients, 4 `<use>`, 6,175 bytes; coverage 41.5%; bbox (22,22)–(105,105); margins 22 px on all sides; symmetry 100%; centre offset (0, 0) px; signature cyan 25.4% of opaque pixels; no forbidden elements or filters | Chamfered square crate (84 px body) with a three-layer frame (outer body, inner plate, recessed panel), dark `#0B2232` contour, white upper-left rim light, `#123246` lower-right depth; two ribbon bands (`url(#silk)` + `#96E1FF` emissive channel on both edges, dark `#0B2232` channel outline) crossing at ±45° with a radial occlusion shadow under each band; small bow at the exact centre (two mirrored loops via `<use transform="translate(128 0) scale(-1 1)">` plus a rounded knot with highlight); four accent glow slots on the top/bottom/left/right edges. At 64 px the crate, the X ribbon, the bow and the cyan accent all read clearly. Clean on dark and light backgrounds. Rasterised to `assets/art/png/pickup_beacon_pulse_repeater_64.png`; drawn untinted, spun around its centre at 1.8 world units, additive accent pulse kept. |
| `pickup_beacon_nova_scatter.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — identical structure to the master (normalised markup byte-identical apart from hex values; 6,173 bytes); coverage 41.5%; margins 22 px; symmetry 100%; centre offset (0, 0) px; signature amber 17.3% of opaque pixels | Master geometry recoloured to the Nova Scatter family: box `#6A4A12` (shades `#956B20` / `#B28731` / `#C9A255` / `#49320B` / `#302007`), ribbon `#FFE9A8` (highlight `#FFF9DF`, shade `#D8B96E` / `#AB8841`), accent `#FFD24A`. Clear at 64 px; distinct from the ember beacon thanks to the pale gold ribbon vs coral ribbon. |
| `pickup_beacon_prism_lance.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — identical structure to the master (6,172 bytes); coverage 41.5%; margins 22 px; symmetry 100%; centre offset (0, 0) px; signature magenta 22.2% of opaque pixels | Master geometry recoloured to the Prism Lance family: box `#5C1E4C` (shades `#87316F` / `#A44388` / `#C365A9` / `#3D1232` / `#290B21`), ribbon `#FFB3EC` (highlight `#FFE5F9`, shade `#D17DBD` / `#A44E91`), accent `#FF6BD6`. Reads clearly at 64 px. |
| `pickup_beacon_cinder_mortar.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — identical structure to the master (6,174 bytes); coverage 41.5%; margins 22 px; symmetry 100%; centre offset (0, 0) px; signature ember 16.9% of opaque pixels (lowest of the set, still well above the 2% gate) | Master geometry recoloured to the Cinder Mortar family: box `#5E1E14` (shades `#8B3020` / `#A94530` / `#CB654C` / `#40130D` / `#2B0C08`), ribbon `#FFB39E` (highlight `#FFE6DD`, shade `#D7826F` / `#A85442`), accent `#FF6A4A`. Closest pair to Nova Scatter in hue; at 64 px the coral ribbon and deeper red body still separate it from the amber beacon. |
| `pickup_beacon_arc_coil.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — identical structure to the master (6,169 bytes); coverage 41.5%; margins 22 px; symmetry 100%; centre offset (0, 0) px; signature teal 20.0% of opaque pixels | Master geometry recoloured to the Arc Coil family: box `#125248` (shades `#20796A` / `#309580` / `#51B49E` / `#0B372F` / `#06251F`), ribbon `#B8FFEE` (highlight `#E5FFF8`, shade `#80D5C1` / `#4CA997`), accent `#5CF2C8`. Reads clearly at 64 px; the four non-starter weapons plus the cyan starter beacon are all distinguishable by colour pair. |
| `enemy_asteroid_big.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 78 shapes, 0 gradients, 0 `<use>`, 7.5 KB; coverage 57.0%; bbox (27,33)–(483,474); margins 27/33/28/37 px; centre offset (−0.5, −2.0) px; signature cold stone `#617690` 46.8% of opaque pixels; 64 px preview still reads as rock with craters | Batch 1 (6d-2 hazards P0). Three value planes and 3 major + minor craters as briefed; slightly round overall but the faceted contour and craters keep it a rock, not a circle. Asymmetric (95.6% alpha symmetry) — exempt from the symmetry check. |
| `enemy_asteroid_small.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 34 shapes, 0 gradients, 0 `<use>`, 3.3 KB; coverage 50.9%; bbox (35,37)–(475,469); margins 35/37/36/42 px; centre offset (−0.5, −2.5) px; signature 41.6% | Distinct angular broken chunk with one deep crater; not a scaled copy of the big rock; stronger relative outline reads at 64 px. |
| `fx_asteroid_heat_big.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 39 shapes, 0 gradients, 0 `<use>`, 4.7 KB; coverage 10.1%; bbox (65,50)–(454,452); margins 65/50/57/59 px; centre offset (+4.0, −4.5) px; fissure orange `#F36B2D` 22.3% | Registered overlay: composited over `enemy_asteroid_big.svg` the branching fissures sit inside the rock silhouette with no outer halo. |
| `fx_asteroid_heat_small.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 13 shapes, 0 gradients, 0 `<use>`, 1.9 KB; coverage 7.4%; bbox (82,64)–(435,416); margins 82/64/76/95 px; centre offset (+3.0, −15.5) px; fissure orange 27.8% | One branching fissure + offshoot, inside the small-rock silhouette when composited. |
| `enemy_courier.svg` | 2026-12-21 | **Accepted** (good) | PASS — 121 shapes, 2 gradients, 0 `<use>`, 13.2 KB; coverage 46.2%; bbox (35,40)–(471,455); margins 35/40/40/56 px; symmetry 93.4%; centre offset (−2.5, −8.0) px; signature pink `#FF609D` 28.0% | Inverted-horseshoe skiff: two curved cargo arms around the suspended cyan-white cargo, rear bridge, vents, lower muzzle. Reads as a vehicle at 64 px (pink hull + cyan cargo clear). Note: slightly more enclosed/round than the brief's open-sided crescent — accepted; a v2 could widen the lower opening if a rounder reading ever becomes a problem. |
| `bolt_courier.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 5 shapes, 0 gradients, 0 `<use>`, 615 bytes; coverage 33.4%; bbox (16,4)–(47,60); margins 16/4/16/3 px; symmetry 99.9%; centre offset (0, +0.5) px; signature `#FF7BAE` 32.9% | Short tapered pink pellet pointing down; no cyan cargo colours; crisp at 64 px. |
| `enemy_asteroid_fragment.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 20 shapes, 0 gradients, 0 `<use>`, 1,943 bytes; coverage 45.7%; bbox (37,45)–(466,456); margins 37/45/45/55 px; symmetry 87.3%; centre offset (−4.0, −5.0) px; signature cold stone `#617690` 41.2% of opaque pixels | Batch 2 (6d-2 hazards P1). Wedge-shaped faceted chunk with two small craters and a bright upper-left shelf; clearly distinct from the round big rock and the angular small rock at 64 px. Asymmetric — exempt from the symmetry check. |
| `fx_asteroid_heat_fragment.svg` | 2026-12-21 | **Accepted** (excellent) | PASS (with warnings) — 6 shapes, 0 gradients, 0 `<use>`, 775 bytes; coverage 4.6%; bbox (56,61)–(362,242); margins 56/61/149/269 px; symmetry 91.9%; centre offset (−46.5, −104.0) px → WARN (registered overlay); fissure orange `#F36B2D` 31.1% | Ember band along the upper-left fractured edge only. Composited over `enemy_asteroid_fragment.svg` the glow stays inside the rock silhouette with no outer spill. |
| `fx_asteroid_cracks_big.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 31 shapes, 0 gradients, 0 `<use>`, 3,971 bytes; coverage 7.3%; bbox (71,47)–(453,455); margins 71/47/58/56 px; symmetry 88.3%; centre offset (+6.5, −4.5) px; signature dark `#2A374F` 75.4% | Dark branching fracture web across the whole rock. Composited over `enemy_asteroid_big.svg` every crack terminates inside the silhouette and reads as structural fracture lines, not surface paint. |
| `enemy_sentinel.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 148 shapes, 2 gradients, 0 `<use>`, 14,555 bytes; coverage 52.7%; bbox (26,39)–(485,467); margins 26/39/26/44 px; symmetry 100.0%; centre offset (0.0, −2.5) px; signature cyan `#38D6E8` 3.3% | Broad symmetric armoured hover unit: two glowing cyan pods flanking a bright central core, layered bevel plates, top vent ridge and a bottom chin block with three cyan lights (front, facing DOWN). Reads clearly at 64 px and is clean on the bright background. Blocky silhouette distinct from Drone/Weaver/Lancer. |
| `enemy_sentinel_armor.svg` | 2026-12-21 | **Accepted** (excellent) | PASS (with warnings) — 53 shapes, 0 gradients, 0 `<use>`, 6,151 bytes; coverage 11.6%; bbox (64,344)–(447,489); margins 64/344/64/22 px; symmetry 100.0%; centre offset (0.0, +161.0) px → WARN (registered overlay, bottom 110° arc, pivot 256,256); signature cyan `#38D6E8` 6.2% | Three riveted armour segments with a bright cyan lower lip. Composited over `enemy_sentinel.svg` the arc hugs the lower hull edge with no gap; its two ends wrap just past the side-pod tips (reads as added frontal armour, accepted). |
| `bolt_sentinel.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 8 shapes, 0 gradients, 0 `<use>`, 732 bytes (64² canvas); coverage 29.5%; bbox (19,4)–(44,60); margins 19/4/19/3 px; symmetry 100.0%; centre offset (0, +0.5) px; signature `#42DBE6` 23.1% | Tapered cyan bolt pointing down: faceted bright head, long pointed tail, dark teal sheath. Distinct from the round eggs and from the pink courier pellet at 64 px. |
| `fx_sentinel_exposed.svg` | 2026-12-21 | **Accepted** (excellent) | PASS (with warnings) — 58 shapes, 0 gradients, 0 `<use>`, 4,976 bytes; coverage 13.0%; bbox (53,143)–(458,314); margins 53/143/53/197 px; symmetry 100.0%; centre offset (0.0, −27.0) px → WARN (registered overlay, upper-middle band); signature `#A4F5FA` 1.8% → WARN (just under the 2% gate; dark teal vent housing `#176779` dominates by design) | Batch 3 (6d-2 hazards P2). Two dimmed teal plates over the side pods + central mechanical housing opened with three bright vertical vents (the weak point) and a small top shutter tab. Composited over `enemy_sentinel.svg` it lands on the pods and the core; at 64 px the bright vent slot still reads at the centre. Mechanical vent geometry, not a colour swap — matches §7.6. |
| `fx_courier_hull_left.svg` | 2026-12-21 | **Accepted** (excellent) | PASS (with warnings) — 39 shapes, 1 gradient (`leftDebrisHull`), 0 `<use>`, 4,665 bytes; coverage 17.2%; bbox (35,95)–(225,455); margins 35/95/286/56 px; symmetry 65.7% (exempt debris piece); centre offset (−125.5, +19.5) px → WARN (debris piece sits on the left half); signature `#FF609D` 35.0% | Left curved hull half: crescent arm + upper pod with a jagged inner break edge. Registered on the courier canvas — composited over `enemy_courier.svg` it covers the left arm and pod. |
| `fx_courier_hull_right.svg` | 2026-12-21 | **Accepted** (excellent) | PASS (with warnings) — 41 shapes, 1 gradient (`rightDebrisHull`), 0 `<use>`, 4,820 bytes; coverage 14.6%; bbox (287,101)–(471,449); margins 287/101/40/62 px; symmetry 70.9% (exempt); centre offset (+123.5, +19.5) px → WARN (right half); signature `#FF609D` 29.4% | Right curved hull half: crescent arm + lower pod/nozzle with jagged break edge. Covers the right arm and pod when composited. Together with the left piece + cradle it reads at 64 px as two pink hull halves parting around a cyan centre. |
| `fx_courier_cradle.svg` (v1 — superseded) | 2026-12-21 | **Superseded** (excellent, kept as history) | PASS — 49 shapes, 1 gradient (`releasedCargo`), 0 `<use>`, 4,757 bytes; coverage 8.8%; bbox (150,159)–(362,341); margins 150/159/149/170 px; symmetry 99.6% (exempt); centre offset (+0.5, −5.5) px; signature `#5BE5F2` 14.8% | First of two blocks headed `fx_courier_cradle.svg` in the Batch 3 reply (the model delivered the file twice). Same geometry as v2 plus three extra shapes: a small cyan wedge over the inner core highlight and two extra white spark slivers beside the clamps. |
| `fx_courier_cradle.svg` (v2 — current) | 2026-12-21 | **Accepted** (excellent) | PASS — 46 shapes, 1 gradient (`cradleEnergy`), 0 `<use>`, 4,541 bytes; coverage 8.8%; bbox (150,159)–(362,341); margins 150/159/149/170 px; symmetry 99.6% (exempt); centre offset (+0.5, −5.5) px; signature `#5BE5F2` 14.7% | Last delivery taken as current. Octagonal grey-blue cradle housing with side clamps, six cyan spark slivers and a glowing hexagonal cyan cargo core. Composited between the two hull halves it reads clearly at 64 px; clean on the bright background. |
| `boss_warden.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 131 shapes, 2 gradients, 0 `<use>`, 13,333 bytes; coverage 48.0%; bbox (24,53)–(487,453); margins 24/53/24/58 px; symmetry 100.0%; centre offset (0.0, −2.5) px; signature copper `#E67532` 6.3% | Batch 4 (6d-2 boss art, Warden). Persistent chassis: armoured inverted fortress wedge (≈463×400, 1.16:1), two hexagonal upper engine housings, central spine with vent grille, steel shoulders with copper side accents, steel prow. No armour plate, cannons, furnace, core or damage present — clean base layer. |
| `boss_warden_armor_front.svg` | 2026-12-21 | **Accepted** (excellent) | PASS (with warnings) — 41 shapes, 1 gradient (`wardenFrontCopper`), 0 `<use>`, 4,417 bytes; coverage 11.8%; bbox (164,197)–(347,430); margins 164/197/164/81 px; symmetry 100.0%; centre offset (0.0, +58.0) px → WARN (layer, lower centre); signature `#E67532` 20.1% | Copper prow shield with reinforced rim, raised ridge, narrow blue reactor seam (cyan slit) and steel lower chevron. Sits cleanly over the chassis prow in the rev 1 composite. |
| `boss_warden_battery_left.svg` | 2026-12-21 | **Accepted** (excellent) | PASS (with warnings) — 55 shapes, 1 gradient (`wardenLeftBattery`), 0 `<use>`, 5,444 bytes; coverage 7.7%; bbox (38,214)–(183,399); margins 38/214/328/112 px; symmetry 84.7% (exempt); centre offset (−145.0, +51.0) px → WARN (layer, left side); signature `#E67532` 6.5% | Left cannon assembly: hexagonal joint housing with copper collar, twin vertical barrels with copper muzzle slits, clamp brackets. Mounted at the lower-left lateral position; no overlap with the centre plate. |
| `boss_warden_battery_right.svg` | 2026-12-21 | **Accepted** (excellent) | PASS (with warnings) — 55 shapes, 1 gradient (`wardenRightBattery`), 0 `<use>`, 5,619 bytes; coverage 7.7%; bbox (328,214)–(473,399); margins 328/214/38/112 px; symmetry 84.7% (exempt); centre offset (+145.0, +51.0) px → WARN (layer, right side); signature `#E67532` 6.5% | Right cannon assembly: same design language as the left, light still from the upper-left (not a mirrored shading copy). |
| `boss_warden_furnace.svg` | 2026-12-21 | **Accepted** (excellent) | PASS (with warnings) — 49 shapes, 0 gradients, 0 `<use>`, 4,376 bytes; coverage 6.5%; bbox (181,95)–(330,230); margins 181/95/181/281 px; symmetry 100.0%; centre offset (0.0, −93.0) px → WARN (layer, upper spine); signature `#E67532` 2.6% | Circular-industrial furnace / artillery mount at 256,163: dark aperture, segmented cooling ring, copper-hot inner ring, copper vent slot. Reads as heavy machinery, not a disc or eye. |
| `boss_warden_furnace_twin.svg` | 2026-12-21 | **Accepted** (excellent) | PASS (with warnings) — 62 shapes, 0 gradients, 0 `<use>`, 5,141 bytes; coverage 5.7%; bbox (117,119)–(394,217); margins 117/119/117/294 px; symmetry 100.0%; centre offset (0.0, −87.5) px → WARN (layer, upper spine); signature `#E67532` 4.2% | Revision 4 extension: two smaller furnace housings flanking the main furnace at ≈165,169 and ≈347,169; the trio interlocks cleanly in the rev 4 composite. |
| `boss_warden_thrusters.svg` | 2026-12-21 | **Accepted** (excellent) | PASS (with warnings) — 50 shapes, 0 gradients, 0 `<use>`, 4,381 bytes; coverage 6.8%; bbox (57,37)–(454,142); margins 57/37/57/369 px; symmetry 100.0%; centre offset (0.0, −166.0) px → WARN (layer, top corners); signature `#39A8DD` 4.3% | Two upper engine nodes with three blue-white exhaust slits each, steel housing and copper side vents; drop over the chassis engine housings as the assault-propulsion layer. |
| `boss_warden_core.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 49 shapes, 1 gradient (`wardenExposedEnergy`), 0 `<use>`, 5,013 bytes; coverage 4.7%; bbox (191,210)–(320,328); margins 191/210/191/183 px; symmetry 100.0%; centre offset (0.0, +13.5) px; signature `#39A8DD` 2.1% | Exposed reactor at 256,270: dark cavity, broad illuminated blue ring, three interrupted steel clamps (top, lower-left, lower-right), bright centre aperture, two asymmetric white-blue specular accents. Reads as a recessed mechanical reactor, not a collectible; obvious weak point at 64 px in the core-open composite. |
| `boss_warden_damage.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 68 shapes, 0 gradients, 0 `<use>`, 7,031 bytes; coverage 9.6%; bbox (50,62)–(476,444); margins 50/62/35/67 px; symmetry 87.9% (exempt); centre offset (+7.5, −2.5) px; signature burnt `#382D32` 75.8% | Burnt angular patches and cracks on both engine housings, both shoulders and the prow, missing copper gaps, three short blue electrical arcs, no smoke. Composited over the assembled hull the damage follows the structural seams naturally. |
| `boss_warden_core_shutter.svg` | 2026-12-21 | **Accepted** (excellent — extra asset) | PASS — 34 shapes, 1 gradient (`wardenShutterCopper`), 0 `<use>`, 3,539 bytes; coverage 5.9%; bbox (184,203)–(327,335); margins 184/203/184/176 px; symmetry 100.0%; centre offset (0.0, +13.5) px; signature `#E67532` 12.7% | Not in §12.8 — delivered as the 10th file in place of the omitted `boss_warden_armor_siege.svg`. Copper shutter with a blue slit sitting exactly over `boss_warden_core.svg` at 256,270 (closed reactor state); sits neatly in the shutter composite. Kept as an optional reactor-shutter layer. |
| `boss_warden_armor_siege.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 78 shapes, 6 gradients (`copperL/R`, `steelL/R`, `leading`, `rib`), 40 `<use>` (mirrored pairs + hex bolts), 13,101 bytes; coverage 19.3%; bbox (18,153)–(493,343); margins 18/153/18/168 px; symmetry 100.0%; centre offset (0.0, −7.5) px; signature `#E67532` 13.5% | Addendum delivery (after Batch 5). Two mirrored heavy siege pauldrons: layered copper-orange slabs with steel brackets, vent blocks, bracing ribs, hex bolts and dark leading edges. Composited into the rev 4 stack they sit exactly on the outer shoulder regions, cover the battery joint housings (twin barrels still visible below) and leave the spine, furnace trio, reactor and prow untouched; the heaviest Warden silhouette and still readable at 64 px. Slightly rounder than the angular chassis shoulders, accepted as layered siege armour. |
| `boss_hive.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 39 shapes, 2 gradients, 0 `<use>`, 4,716 bytes; coverage 51.0%; bbox (28,38)–(483,452); margins 28/38/28/59 px; symmetry 100.0%; centre offset (0.0, −10.5) px; signature `#51406C` 33.5% | Batch 5 (6d-2 boss art, Hive). Persistent carrier: broad crescent with curved rear spine, two outer arms, open circular production-chamber frame, lower mechanical support struts and hinge discs. Curved and organic-mechanical, clearly not a Warden copy. |
| `boss_hive_shell_outer.svg` | 2026-12-21 | **Accepted** (excellent) | PASS (with warnings) — 18 shapes, 3 gradients (`crown`, `port`, `starboard`), 0 `<use>`, 3,422 bytes; coverage 22.1%; bbox (28,38)–(483,329); margins 28/38/28/182 px; symmetry 100.0%; centre offset (0.0, −72.0) px → WARN (layer, crown + arms); signature `#B06CFF` 20.2% | Revision 1 armour: three large violet segments (crown + left/right arm shells) with rim light and panel seams. Leaves the central chamber open in the rev 1 composite. |
| `boss_hive_shell_fortress.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 29 shapes, 2 gradients (`fortress`, `cradle`), 0 `<use>`, 3,906 bytes; coverage 28.3%; bbox (24,62)–(487,403); margins 24/62/24/108 px; symmetry 100.0%; centre offset (0.0, −23.0) px; signature `#B06CFF` 11.8% | Revision 3 armour: thicker overlapping plates, lateral arm plating, launch cradles, struts and bolts. Adds mass over the rev 1 shell without closing the chamber. |
| `boss_hive_shell_sovereign.svg` | 2026-12-21 | **Accepted** (excellent) | PASS (with warnings) — 31 shapes, 2 gradients (`mantle`, `housing`), 0 `<use>`, 4,458 bytes; coverage 18.9%; bbox (23,22)–(488,244); margins 23/22/23/267 px; symmetry 100.0%; centre offset (0.0, −122.5) px → WARN (layer, upper mantle); signature `#B06CFF` 10.2% | Revision 4 mantle: second segmented armour mantle, four green-lit hatchery pods in two reinforced assemblies, paired emitter housings and heavier rear spine. The heaviest silhouette in the rev 4 composite. |
| `boss_hive_bay_left.svg` | 2026-12-21 | **Accepted** (excellent) | PASS (with warnings) — 21 shapes, 3 gradients (`leftBay`, `leftShutter`, `leftChamber`), 0 `<use>`, 3,198 bytes; coverage 4.9%; bbox (60,243)–(164,391); margins 60/243/347/120 px; symmetry 90.2% (exempt); centre offset (−143.5, +61.5) px → WARN (layer, left bay); signature `#B06CFF` 15.3% | Left launch bay: segmented violet shutters around a recessed green chamber glow with inner surface and clamp bolts. Sits on the left arm in the composites. |
| `boss_hive_bay_right.svg` | 2026-12-21 | **Accepted** (excellent) | PASS (with warnings) — 21 shapes, 3 gradients (`rightBay`, `rightShutter`, `rightChamber`), 0 `<use>`, 3,276 bytes; coverage 4.9%; bbox (347,243)–(451,391); margins 347/243/60/120 px; symmetry 90.2% (exempt); centre offset (+143.5, +61.5) px → WARN (layer, right bay); signature `#B06CFF` 10.5% | Right launch bay, mirrored placement; shading kept consistent with the upper-left key light. |
| `boss_hive_hatchery_ring.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 34 shapes, 2 gradients (`ringMetal`, `hatcheryPlate`), 0 `<use>`, 3,949 bytes; coverage 8.5%; bbox (157,154)–(354,351); margins 157/154/157/160 px; symmetry 100.0%; centre offset (0.0, −3.0) px; signature `#43B87E` 2.8% | Rotating hatchery ring centred on the production chamber: eight violet hatch plates, four green-lit apertures, dark inner track, corner hinges and bolts. Fits inside the chassis well in the open composite. |
| `boss_hive_incubator.svg` | 2026-12-21 | **Accepted** (excellent) | PASS (with warnings) — 20 shapes, 2 gradients (`incubatorFrame`, `incubatorShutter`), 0 `<use>`, 3,197 bytes; coverage 3.6%; bbox (185,328)–(326,414); margins 185/328/185/97 px; symmetry 100.0%; centre offset (0.0, +115.5) px → WARN (layer, lower centre); signature `#43B87E` 2.3% | Mine-release mechanism: two shutters with green inner sockets and a dark central block, mounted at the bottom of the chamber frame between the support struts. |
| `boss_hive_lattice.svg` | 2026-12-21 | **Accepted** (excellent) | PASS (with warnings) — 22 shapes, 2 gradients (`emitter`, `relay`), 0 `<use>`, 3,274 bytes; coverage 4.2%; bbox (34,95)–(477,235); margins 34/95/34/276 px; symmetry 99.8% (exempt); centre offset (0.0, −90.5) px → WARN (layer, upper band); signature `#B06CFF` 3.2% | Energy beam machinery: paired lateral lattice emitters (left/right) and a central diagonal green-channel emitter in violet/steel frames. |
| `boss_hive_core.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 22 shapes, 3 gradients (`manufacturingField` radial, `coreBracket`, `spindleMetal`), 0 `<use>`, 4,079 bytes; coverage 4.6%; bbox (194,191)–(317,311); margins 194/191/194/200 px; symmetry 100.0%; centre offset (0.0, −4.5) px; signature `#43B87E` 8.8% | Exposed manufacturing core at 256,251: rounded polygonal green energy enclosure with bright rim, four violet retaining brackets, dark spindle, nested green channels. Reads as a machine core, not a pickup; obvious green weak point at 64 px in the open composite. |
| `boss_hive_damage.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 56 shapes, 0 gradients, 0 `<use>`, 4,579 bytes; coverage 5.7%; bbox (42,69)–(464,404); margins 42/69/47/107 px; symmetry 92.0% (exempt); centre offset (−2.5, −19.0) px; signature `#43B87E` 4.0% | Angular fractures on the violet plates, green light escaping through damaged seams, dark inactive hatchery spots over the ring apertures, burnt edges; no smoke. Reads naturally in the damage composite. |
| `boss_final.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 103 shapes, 4 gradients (`alloy`, `metal`, `star`, `heart`), 13 `<use>` (`clamp` ×7, `anchorA/B/C` ×2 each), 14,117 bytes; coverage 46.4%; bbox (41,51)–(468,440); margins 41/51/43/71 px; symmetry 94.2% (exempt — two asymmetric rear prominences); centre offset (−1.0, −10.0) px; signature alloy `#77749D` 7.4% | Batch 6 (6d-2 boss art, Stellar Heart). Intact reference composition: alloy containment ring with 7 purple-lit clamps, 6 rotated anchor assemblies, gold convective heart with white-hot centre, three crescent shells, lower gold aperture and two rear prominences (upper-left, lower-right). Reads as a contained stellar heart, not a pickup or a coin, at 64 px; clean on the bright background. |
| `boss_final_inner_frame.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 11 shapes, 1 gradient (`metal`), 7 `<use>` (`clamp`), 1,884 bytes; coverage 12.0%; bbox (114,113)–(394,393); margins 114/113/117/118 px; symmetry 99.5%; centre offset (−1.5, −2.5) px; signature `#77749D` 13.6% | Inner containment structure: eight chamfered clamps with purple energy slots on a dark segmented band. Sits between core and shells in the assembly composite without covering the core. |
| `boss_final_stellar_body.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 10 shapes, 1 gradient (`star`), 0 `<use>`, 1,572 bytes; coverage 13.7%; bbox (150,149)–(364,361); margins 150/149/147/150 px; symmetry 99.4%; centre offset (+1.5, −0.5) px; signature gold `#FFC443` 62.3% | Main stellar plasma mass: round convective disc with bright upper-left swirl, deep-orange lower-right band and dark limb. Centred on the pivot; matches the heart baked into `boss_final`. |
| `boss_final_core.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 7 shapes, 1 gradient (`heart`), 0 `<use>`, 1,256 bytes; coverage 3.8%; bbox (199,198)–(312,310); margins 199/198/199/201 px; symmetry 99.8%; centre offset (0.0, −1.5) px; signature `#FFC443` 29.5% | Contained central cavity: dark iron ring, radial white-to-orange glow, white-hot highlight. Same position and size as the core inside `boss_final`. |
| `boss_final_core_exposed.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 12 shapes, 2 gradients (`plasma` radial, `rim`), 0 `<use>`, 2,438 bytes; coverage 4.9%; bbox (190,194)–(319,315); margins 190/194/192/196 px; symmetry 99.6%; centre offset (−1.0, −1.0) px; signature `#FF942B` 12.4% | Fully exposed core: larger white-hot burst with rotating petals and broken dark iron petals opening outward. In the open composite it reads clearly as the vulnerable centre once shells and anchors are removed. |
| `boss_final_core_critical.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 14 shapes, 3 gradients (`critical`, `pulse`, `iron`), 0 `<use>`, 2,999 bytes; coverage 5.1%; bbox (191,191)–(320,320); margins 191 px all sides; symmetry 99.9%; centre offset (0.0, 0.0) px; signature `#FF942B` 20.2% | Critically unstable core: spiky white star core with radiating orange cracks and dark iron fragments. Clearly distinct from `core` / `core_exposed` in the critical composite (white-hot spikes + crack rays). |
| `boss_final_shell_a.svg` | 2026-12-21 | **Accepted** (excellent) | PASS (with warnings) — 9 shapes, 1 gradient (`alloy`), 0 `<use>`, 1,765 bytes; coverage 7.6%; bbox (85,68)–(411,205); margins 85/68/100/306 px; symmetry 98.5% (exempt); centre offset (−7.5, −119.0) px → WARN (layer, upper arc); signature `#77749D` 11.1% | First containment crescent: layered alloy band from 9 o'clock over the top to 3 o'clock with purple conduit channel, seams and bolts. Closes the upper arc in the assembly composite. |
| `boss_final_shell_b.svg` | 2026-12-21 | **Accepted** (excellent) | PASS (with warnings) — 7 shapes, 1 gradient (`alloy`), 0 `<use>`, 1,438 bytes; coverage 5.1%; bbox (300,185)–(444,415); margins 300/185/67/96 px; symmetry 89.9% (exempt); centre offset (+116.5, +44.5) px → WARN (layer, lower-right arc); signature `#77749D` 10.3% | Second crescent: lower-right arc, stepped outer plates, conduit strip. Meets shell_a at the right shoulder and shell_c at the bottom. |
| `boss_final_shell_c.svg` | 2026-12-21 | **Accepted** (excellent) | PASS (with warnings) — 8 shapes, 1 gradient (`alloy`), 0 `<use>`, 1,578 bytes; coverage 5.2%; bbox (66,195)–(216,416); margins 66/195/295/95 px; symmetry 89.5% (exempt); centre offset (−114.5, +50.0) px → WARN (layer, lower-left arc); signature `#77749D` 16.7% | Third crescent: lower-left arc, same design language as shell_b. With shells a + b the ring is complete except the bottom aperture gap. |
| `boss_final_anchor_a.svg` | 2026-12-21 | **Accepted** (excellent) | PASS (with warnings) — 12 shapes, 2 gradients (`alloy`, `metal`), 0 `<use>`, 1,627 bytes; coverage 2.3%; bbox (212,34)–(298,121); margins 212/34/213/390 px; symmetry 99.9% (exempt); centre offset (−0.5, −178.0) px → WARN (layer, top position); signature `#77749D` 6.5% | Heavy primary anchor assembly authored at the top position (instantiated six times rotated in `boss_final`): hexagonal steel housing, recessed dark eye with lilac slot, alloy lower block, side lugs. Sits on the ring at the top in the assembly composite. |
| `boss_final_anchor_b.svg` | 2026-12-21 | **Accepted** (excellent) | PASS (with warnings) — 9 shapes, 1 gradient (`metal`), 0 `<use>`, 1,160 bytes; coverage 1.6%; bbox (219,41)–(287,121); margins 219/41/224/390 px; symmetry 99.7% (exempt); centre offset (−2.5, −174.5) px → WARN (layer, top position); signature `#77749D` 8.6% | Secondary anchor: rounder housing, `#AB91FF` slot, single side lug. Clearly smaller than anchor_a and anchor_c. |
| `boss_final_anchor_c.svg` | 2026-12-21 | **Accepted** (excellent) | PASS (with warnings) — 12 shapes, 2 gradients (`alloy`, `metal`), 0 `<use>`, 1,770 bytes; coverage 2.7%; bbox (204,32)–(302,126); margins 204/32/209/385 px; symmetry 99.7% (exempt); centre offset (−2.5, −176.5) px → WARN (layer, top position); signature `#77749D` 6.2% | Reinforced lower anchor: largest housing, double side lugs, alloy lower block, `#AB91FF` slot with `#EEE6FF` highlight. |
| `boss_final_lower_aperture.svg` | 2026-12-21 | **Accepted** (excellent) | PASS (with warnings) — 10 shapes, 2 gradients (`alloy`, `metal`), 0 `<use>`, 1,780 bytes; coverage 3.0%; bbox (187,352)–(324,432); margins 187/352/187/79 px; symmetry 100.0% (exempt); centre offset (0.0, +136.5) px → WARN (layer, bottom centre); signature `#77749D` 12.1% | Directed attack aperture: dark frame, two steel side jaws, central downward gold nozzle with white throat. Sits in the bottom gap of the ring in the assembly composite, matching `boss_final`. |
| `boss_final_inner_lock.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 20 shapes, 1 gradient (`steel`), 14 `<use>` (`lock`, `joint`), 3,381 bytes; coverage 12.3%; bbox (112,111)–(395,396); margins 112/111/116/115 px; symmetry 98.8% (exempt); centre offset (−2.0, −2.0) px; signature `#77749D` 8.0% | Final internal containment assembly: eight large hexagonal locks with lilac cores, eight small joints and purple segments — a heavier ring than `inner_frame`, same radius band. |
| `boss_final_lock_closed.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 19 shapes, 2 gradients (`metal`, `plate`), 0 `<use>`, 2,356 bytes; coverage 70.1%; bbox (5,5)–(122,122); margins 5 px all sides; symmetry 99.5% (exempt); centre offset (0.0, 0.0) px; signature `#77749D` 14.5% | Protected lock (128²): armoured octagonal cover with rivets, two vertical plates and a dark central slot with a small lilac light. |
| `boss_final_lock_open.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 19 shapes, 2 gradients (`metal`, `energy` radial), 0 `<use>`, 2,750 bytes; coverage 70.1%; bbox (5,5)–(122,122); margins 5 px all sides; symmetry 99.5% (exempt); centre offset (0.0, 0.0) px; signature `#FF942B` 5.1% | Active vulnerable lock: cover opened to reveal a bright gold radial core between two steel side rails with lilac slots. Reads as "shoot here" in the lock sheet. |
| `boss_final_lock_damaged.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 23 shapes, 2 gradients (`metal`, `energy` radial), 0 `<use>`, 3,401 bytes; coverage 70.1%; bbox (5,5)–(122,122); margins 5 px all sides; symmetry 99.5% (exempt); centre offset (0.0, 0.0) px; signature `#FF942B` 7.4% | Damaged lock: open gold core crossed by orange fracture cracks, chipped plates. Clearly distinct from `lock_open` in the sheet. |
| `boss_final_lock_broken.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 14 shapes, 2 gradients (`burned`, `hole` radial), 0 `<use>`, 2,223 bytes; coverage 67.8%; bbox (6,5)–(121,122); margins 6/5/6/5 px; symmetry 98.2% (exempt); centre offset (0.0, 0.0) px; signature `#77749D` 3.8% | Destroyed lock cavity: hollow dark recessed hole with jagged rim and debris fragments, no glow. Distinct "spent" state. |
| `boss_final_socket_burned.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 11 shapes, 2 gradients (`char`, `hole` radial), 0 `<use>`, 2,242 bytes; coverage 67.8%; bbox (6,5)–(121,122); margins 6/5/6/5 px; symmetry 98.2% (exempt); centre offset (0.0, 0.0) px; signature burnt orange `#B94B29` 6.0% | Permanent heated attachment damage: charred socket with a glowing orange rim and scorch marks. Reads as a burnt ring around the cavity, distinct from the plain broken lock. |
| `fx_final_shell_cracks_a.svg` | 2026-12-21 | **Accepted** (excellent) | PASS (with warnings) — 3 shapes, 0 gradients, 5 `<use>`, 1,452 bytes; coverage 1.6%; bbox (106,78)–(392,185); margins 106/78/119/326 px; symmetry 98.2% (exempt); centre offset (−6.5, −124.0) px → WARN (overlay, upper shell); signature crack glow `#F9792D` 22.6% | First shell fracture web; composited over `boss_final` every crack lies on the upper shell (matches `shell_a` bbox) and none floats in empty space. |
| `fx_final_shell_cracks_b.svg` | 2026-12-21 | **Accepted** (excellent) | PASS (with warnings) — 3 shapes, 0 gradients, 5 `<use>`, 1,382 bytes; coverage 1.4%; bbox (322,203)–(434,400); margins 322/203/77/111 px; symmetry 97.2% (exempt); centre offset (+122.5, +46.0) px → WARN (overlay, lower-right shell); signature `#F9792D` 23.4% | Second fracture web on the lower-right shell (`shell_b` region). |
| `fx_final_shell_cracks_c.svg` | 2026-12-21 | **Accepted** (excellent) | PASS (with warnings) — 3 shapes, 0 gradients, 5 `<use>`, 1,403 bytes; coverage 1.6%; bbox (76,212)–(201,402); margins 76/212/310/109 px; symmetry 96.8% (exempt); centre offset (−117.0, +51.5) px → WARN (overlay, lower-left shell); signature `#F9792D` 22.9% | Third fracture web on the lower-left shell (`shell_c` region). |
| `fx_final_inner_frame_damage.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 23 shapes, 1 gradient (`broken`), 0 `<use>`, 2,920 bytes; coverage 3.2%; bbox (124,119)–(389,390); margins 124/119/122/121 px; symmetry 98.0% (exempt); centre offset (+1.0, −1.0) px; signature `#F9792D` 3.9% | Exposed structural damage on the inner frame: broken clamp pieces, orange fracture lines and dark gaps around the ring. Reads as cracked inner containment in the critical composite. |
| `fx_final_conduit_failure.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 8 shapes, 0 gradients, 0 `<use>`, 2,146 bytes; coverage 4.2%; bbox (104,105)–(409,391); margins 104/105/102/120 px; symmetry 99.3% (exempt); centre offset (+1.0, −7.5) px; signature conduit `#8065D9` 11.5% | Disconnected containment energy: snapped violet conduit lines and dim purple fragments along the ring. Subtle under the damage stack, visible as purple breaks in the ring. |
| `fx_final_molten_edges.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 5 shapes, 0 gradients, 3 `<use>`, 2,222 bytes; coverage 3.1%; bbox (117,114)–(395,386); margins 117/114/116/125 px; symmetry 99.0% (exempt); centre offset (+0.5, −5.5) px; signature `#F9792D` 30.7% | Heated remaining attachment edges: orange/amber linework along the clamp and anchor seat edges. In the damage composite it traces the ring seams and makes the boss read as overheating. |
| `fx_final_plasma_ribbon_a.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 7 shapes, 1 gradient (`stream`), 0 `<use>`, 1,472 bytes; coverage 5.9%; bbox (158,155)–(352,342); margins 158/155/159/169 px; symmetry 95.0% (exempt); centre offset (−0.5, −7.0) px; signature `#FF942B` 51.1% | Broad internal plasma stream: S-curved gold ribbon confined to the central region (sits inside the stellar body, behind the core). |
| `fx_final_plasma_ribbon_b.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 7 shapes, 1 gradient (`stream`), 0 `<use>`, 1,333 bytes; coverage 4.3%; bbox (168,156)–(350,347); margins 168/156/161/164 px; symmetry 92.8% (exempt); centre offset (+3.5, −4.0) px; signature `#FF942B` 52.5% | Secondary curved plasma stream: crescent arc in the same central region, reads as a counter-swirl next to ribbon_a. |
| `fx_final_plasma_prominence_a.svg` | 2026-12-21 | **Accepted** (excellent) | PASS (with warnings) — 11 shapes, 1 gradient (`plume`), 0 `<use>`, 1,511 bytes; coverage 3.0%; bbox (45,39)–(201,166); margins 45/39/310/345 px; symmetry 94.0% (exempt); centre offset (−132.5, −153.0) px → WARN (overlay, upper-left plume); signature gold `#FFC443` 39.3% | Major external energy extension: upper-left plume. Composited over `boss_final` it extends the baked upper-left prominence along the same axis with no misalignment. |
| `fx_final_plasma_prominence_b.svg` | 2026-12-21 | **Accepted** (excellent) | PASS (with warnings) — 12 shapes, 1 gradient (`plume`), 0 `<use>`, 1,580 bytes; coverage 2.7%; bbox (325,324)–(469,449); margins 325/324/42/62 px; symmetry 94.6% (exempt); centre offset (+141.5, +131.0) px → WARN (overlay, lower-right plume); signature `#FFC443` 40.9% | Secondary external energy extension: lower-right plume, matches the lower-right tail of `boss_final`. |
| `fx_final_plasma_leak.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 13 shapes, 1 gradient (`leak`), 0 `<use>`, 1,788 bytes; coverage 20.8%; bbox (55,30)–(208,223); margins 55/30/47/32 px; symmetry 80.4% (exempt); centre offset (+4.0, −1.0) px; signature `#FF942B` 59.6% | Localized energy leakage (256²): flame-like jet rising from a broken dark socket. Reads as escaping plasma with no clipping; asymmetric by design. |
| `fx_final_energy_ring.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 12 shapes, 1 gradient (`wave` radial), 0 `<use>`, 2,307 bytes; coverage 21.5%; bbox (25,30)–(485,484); margins 25/30/26/27 px; symmetry 98.8% (exempt); centre offset (−0.5, +1.5) px; signature `#FFC443` 26.8% | Expanding destruction ring: full-canvas concentric ring with bright wave gradient and outer shard sparks. In the ring composite it reads as a shockwave around the critical core. |
| `fx_final_emitter_charge.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 14 shapes, 3 gradients (`socket`, `charge` radial, `spill` radial), 0 `<use>`, 2,091 bytes; coverage 54.3%; bbox (12,12)–(115,115); margins 12 px all sides; symmetry 99.4% (exempt); centre offset (0.0, 0.0) px; signature `#FF942B` 6.0% | Localized firing-source charge (128²): glowing radial node in a steel ring mount with two lilac side sockets. Reads as a charged emitter at 64 px. |
| `fx_final_beam_aperture.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 23 shapes, 3 gradients (`frame`, `beam`, `flare` radial), 0 `<use>`, 3,708 bytes; coverage 57.4%; bbox (20,13)–(234,240); margins 20/13/21/15 px; symmetry 99.5% (exempt); centre offset (−0.5, −1.0) px; signature `#77749D` 9.2% | Major directed beam preparation (256²): downward aperture housing (steel arch, lilac inner channel) emitting a gold cone with white throat. Reads as a charged beam aperture pointing DOWN. |
| `fx_final_radial_charge.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 13 shapes, 1 gradient (`field` radial), 0 `<use>`, 2,197 bytes; coverage 25.3%; bbox (56,55)–(456,456); margins 56/55/55/55 px; symmetry 98.0% (exempt); centre offset (+0.5, 0.0) px; signature `#FF942B` 12.6% | Radial attack preparation: concentric thin gold rings and radial ticks spreading from the centre. Composited over `boss_final` the rings are concentric on the pivot and read as a radial-attack telegraph. |
| `fx_final_compression.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 25 shapes, 3 gradients (`field`, `mass`, `stream`), 0 `<use>`, 4,549 bytes; coverage 20.8%; bbox (124,123)–(388,388); margins 124/123/123/123 px; symmetry 99.4% (exempt); centre offset (+0.5, 0.0) px; signature gold `#FFC443` 17.9% | Batch 7 (Stellar Heart P1 tail). Core compression presentation: concentric contracting energy bands and inward-curving ribbons around the central cavity, swirling lobes and pale centre. Composited over `boss_final` it sits centred on the heart, stays inside the containment ring (shells untouched) and reads as contracting bands. |
| `fx_final_anchor_charge.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 33 shapes, 3 gradients (`alloy`, `socket` radial, `charge` radial), 0 `<use>`, 3,626 bytes; coverage 58.7%; bbox (7,9)–(120,118); margins 7/9/7/9 px; symmetry 100.0% (exempt); centre offset (0.0, 0.0) px; signature `#FF942B` 2.4% | Active mechanical emitter preparation: gold-white radial charge node inside a dark hexagonal anchor mount (alloy housing, lilac slot, steel side cheeks, four bolts). Reads as an anchor-mounted emitter at 64 px. |
| `fx_final_attack_origin.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 24 shapes, 3 gradients (`metal`, `heat` radial, `jet`), 0 `<use>`, 3,238 bytes; coverage 47.8%; bbox (13,10)–(114,118); margins 13/10/13/9 px; symmetry 100.0% (exempt); centre offset (0.0, +0.5) px; signature `#FF942B` 6.0% | Energy projectile emission point: dark mechanical muzzle ring (steel housing, lilac slot, two lower jaws) with a downward teardrop jet and white core — points DOWN as briefed. |
| `fx_final_debris_large_a.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 34 shapes, 3 gradients (`plate`, `rail`, `hot`), 0 `<use>`, 4,625 bytes; coverage 34.4%; bbox (16,23)–(237,233); margins 16/23/18/22 px; symmetry 67.4% (exempt); centre offset (−1.0, +0.5) px; signature `#77749D` 16.4% | Large curved structural fragment: curved violet alloy hull arc with layered plates, a purple conduit arc, torn heated break edge and two bent conduit stubs. Reads as containment-alloy wreckage, not a ship. |
| `fx_final_debris_large_b.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 42 shapes, 3 gradients (`armor`, `side`, `wire`), 0 `<use>`, 5,134 bytes; coverage 47.9%; bbox (20,23)–(232,228); margins 20/23/23/27 px; symmetry 85.0% (exempt); centre offset (−1.5, −2.0) px; signature `#77749D` 9.2% | Broken anchor fragment: angular mechanical block with hexagonal core housing (purple-lit socket), armour plates, torn heated lower-right break, trailing cable stub and bolts. Matches the anchor design language. |
| `fx_final_stellar_point.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 7 shapes, 2 gradients (`aura`, `point` radial), 0 `<use>`, 1,253 bytes; coverage 16.3%; bbox (35,35)–(92,92); margins 35 px all sides; symmetry 100.0% (exempt); centre offset (0.0, 0.0) px; signature `#FFC443` 7.8% | Maximum compression point: tiny intense white-gold point (white core, gold rim) with soft radial aura and two specular arcs. Clean and compact. |
| `fx_final_debris_small_a.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 16 shapes, 1 gradient (`chip`), 0 `<use>`, 1,766 bytes; coverage 39.7%; bbox (14,16)–(112,112); margins 14/16/15/15 px; symmetry 94.1% (exempt); centre offset (−0.5, +0.5) px; signature `#77749D` 20.3% | Small dark mechanical debris chip: compact faceted violet-grey alloy chunk with layered plates, recessed slot, torn edge and two rivets. |
| `fx_final_debris_small_b.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 17 shapes, 2 gradients (`alloy`, `ember`), 0 `<use>`, 2,262 bytes; coverage 41.8%; bbox (12,17)–(113,112); margins 12/17/14/15 px; symmetry 93.5% (exempt); centre offset (−1.0, +1.0) px; signature `#77749D` 14.6% | Heated debris chip: same chip family with a glowing ember lower edge and two ember cracks. Distinct from the dark chip at 64 px. |
| `fx_final_release_secondary.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 38 shapes, 1 gradient (`wave` radial), 0 `<use>`, 3,061 bytes; coverage 16.6%; bbox (26,24)–(487,487); margins 26/24/24/24 px; symmetry 99.5% (exempt); centre offset (+1.0, 0.0) px; signature `#FFC443` 26.4% | Softer secondary release ring: thin amber ring (r ≈ 211–219) with broken arc highlights, uneven fragments and small dots. Around the critical core it reads as a dimmer secondary shockwave, clearly weaker than `fx_final_energy_ring`. |
| `fx_final_residual_energy.svg` | 2026-12-21 | **Accepted** (excellent) | PASS (with warning) — 25 shapes, 2 gradients (`violet`, `amber`), 0 `<use>`, 2,764 bytes; coverage 9.8%; bbox (25,30)–(230,227); margins 25/30/25/28 px; symmetry 88.8% (exempt); centre offset (0.0, +1.0) px; signature `#AB91FF` 0.1% → WARN (very low-opacity wisps by design) | Dissipating stellar energy (256²): faint pale violet and amber wisps forming a loose spiral, sparse motes, no bright core. The signature warning is expected — the wisps are intentionally low opacity over transparency; accepted by eye on the bright preview. |
| `map_vesper_reach.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 32 shapes, 3 gradients (`world`, `night`, `orbit`), 0 `<use>`, 3,950 bytes; coverage 48.3%; bbox (14,29)–(242,226); margins 14/29/13/29 px; symmetry 97.1% (exempt); centre offset (+0.5, 0.0) px; signature `#284E7A` 49.0% | Batch 8 (campaign map nodes, 256²). Blue twilight relay world: banded blue planet with a thin tilted relay ring carrying four relay structures, cloud bands, surface lights and night-side shade. Reads as a destination body, not a button; distinct at 64 px. |
| `map_nymora.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 18 shapes, 3 gradients (`sea`, `shadow`, `cloud`), 0 `<use>`, 3,276 bytes; coverage 56.1%; bbox (20,20)–(235,235); margins 20 px all sides; symmetry 100.0% (exempt); centre offset (0.0, 0.0) px; signature `#176256` 51.9% | Emerald ocean world: teal-green planet with sweeping translucent turquoise cloud bands, bright crests and soft shadow. Distinct emerald identity at 64 px. |
| `map_kharos_drift.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 30 shapes, 3 gradients (`mineral`, `shade`, `rock`), 0 `<use>`, 3,951 bytes; coverage 53.0%; bbox (19,22)–(239,233); margins 19/22/16/22 px; symmetry 91.1% (exempt); centre offset (+1.5, 0.0) px; signature `#70402E` 56.0% | Copper mineral world: dusty copper planet with cracked plate seams, glowing mineral highlights, craters and six drifting rock fragments around the disc. |
| `map_velith_crown.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 23 shapes, 3 gradients (`planet`, `shade`, `ring`), 0 `<use>`, 3,773 bytes; coverage 43.1%; bbox (19,39)–(234,216); margins 19/39/21/39 px; symmetry 89.7% (exempt); centre offset (−1.0, 0.0) px; signature `#593B84` 45.1% | Violet planet with a fractured ring system: broken tilted ring segments and debris blocks passing in front of and behind the disc. Clearly distinct from the intact ring of Vesper Reach. |
| `map_shatterveil.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 28 shapes, 2 gradients (`stone`, `shard`), 0 `<use>`, 4,019 bytes; coverage 43.3%; bbox (20,23)–(234,232); margins 20/23/21/23 px; symmetry 77.7% (exempt); centre offset (−0.5, 0.0) px; signature `#43566B` 33.7% | Broken crescent of lunar debris: grey-blue shattered moon forming a broken crescent with craters, a fracture web and drifting shards to the right. The only crescent silhouette in the set. |
| `map_ossyra.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 33 shapes, 3 gradients (`body`, `plate`, `shade`), 0 `<use>`, 4,114 bytes; coverage 54.9%; bbox (21,21)–(234,234); margins 21 px all sides; symmetry 100.0% (exempt); centre offset (0.0, 0.0) px; signature `#285966` 44.0% | Cold industrial world: blue-grey machine planet with armour plates, panel seams, an equatorial conduit and vertical spine, a central hub port and vent slots. Reads as an engineered world, distinct from the natural planets. |
| `map_theryn_forge.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 19 shapes, 3 gradients (`mantle`, `basalt`, `shade`), 0 `<use>`, 3,703 bytes; coverage 54.9%; bbox (21,21)–(234,234); margins 21 px all sides; symmetry 100.0% (exempt); centre offset (0.0, 0.0) px; signature `#773326` 37.4% | Charcoal volcanic world: dark basalt plates separated by a glowing orange fissure network with bright lava pockets and heated rims. Distinct charcoal + lava identity at 64 px. |
| `map_elaris_scar.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 18 shapes, 3 gradients (`world`, `shade`, `scar`), 0 `<use>`, 3,627 bytes; coverage 54.9%; bbox (22,22)–(233,233); margins 22 px all sides; symmetry 97.8% (exempt); centre offset (0.0, 0.0) px; signature `#702F71` 44.3% | Magenta ion fracture: dark magenta world cut diagonally by a bright ionised fracture with branching cracks, a glowing core line and drifting embers. |
| `map_caelith_gate.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 35 shapes, 3 gradients (`gold`, `armor`, `interior` radial), 0 `<use>`, 4,524 bytes; coverage 55.4%; bbox (17,19)–(237,237); margins 17/19/18/18 px; symmetry 99.3% (exempt); centre offset (−0.5, +0.5) px; signature `#73502B` 28.7% | Gold-lit fortified orbit: concentric station/gate — eight radial armour blocks around a segmented gold ring, dark inner core with an octagonal aperture and four port slots. Reads as a fortified gate, not a planet. |
| `map_aurevex.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 28 shapes, 4 gradients (`corona`, `star`, `flare`, `heart`), 0 `<use>`, 4,960 bytes; coverage 63.7%; bbox (15,15)–(240,240); margins 15 px all sides; symmetry 96.1% (exempt); centre offset (0.0, 0.0) px; signature `#A84D21` 24.5% | Golden stellar disc with a layered corona: bright inner heart, swirling convection bands, asymmetric layered corona flares and a soft radial glow. Distinct from a flat sun icon and from the boss heart; strongest node at 64 px. |
| `bg_space_far.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 219 shapes, 7 gradients, 0 `<use>`, 12,281 bytes (1024×576); opaque coverage 100%, margins 0/0/0/0; signature `#050816` 100% | Batch 9 (presentation pack). Opaque full-bleed deep-space backdrop: navy-to-violet vertical gradient, teal nebula upper-left, warm nebula lower-right, soft nebula ellipses, ~190 star dots, vignette. Registered as `FULL_BLEED` in `tools/review_sprite.py` (no edge-margin/centre check). No `<text>`, no filters. |
| `bg_space_mid.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 105 shapes, 12 gradients, 0 `<use>`, 12,339 bytes (1024×576); coverage 34.6%; bbox (28,21)–(1001,549); margins 28/21/22/26 px; centre (+3.0, −2.5) px; signature `#124A5A` 13.8% | Transparent mid parallax layer: ringed gas giant upper-left (≈169,135) with tilted teal ring, soft nebula veils upper-right and lower-right, scattered stars. Bright preview shows clean transparency. |
| `bg_space_near.svg` | 2026-12-21 | **Accepted** (excellent) | PASS (with warning) — 149 shapes, 12 gradients, 0 `<use>`, 15,419 bytes (1024×576); coverage 7.2%; bbox (11,1)–(1022,574); margins 11/1/1/1 px (overscan); symmetry 85.7% (exempt); signature `#B8D4FF` 0.4% → WARN (mostly faint dust, few bright glints; accepted by eye) | Transparent near parallax layer: star glints, dust motes, dark asteroid silhouettes running off the top-right, bottom-left and right edges (registered `FULL_BLEED` — the overscan is intended). |
| `menu_keyart.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 249 shapes, 24 gradients, 6 `<use>` (`anchorA/B/C` ×2), 30,111 bytes (1024×576); opaque coverage 100%; margins 0/0/0/0; signature `#FF942B` 2.0% | Title-screen key illustration: golden Stellar Heart boss right, cyan Raptor banking in from centre-left with jet trails, planet horizon bottom, star glints, left/top shade gradients; left third dark for menu text. Registered `FULL_BLEED`. |
| `ui_icon_pulse_repeater.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 9 shapes, 0 gradients, 717 bytes; coverage 40.3%; margins 22/8/22/9 px; symmetry 100.0% (exempt); centre (0, −0.5) px; signature `#42BBEE` 24.3% | Weapon icon: three stacked cyan chevrons. |
| `ui_icon_nova_scatter.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 17 shapes, 0 gradients, 1,087 bytes; coverage 37.5%; margins 8/8/8/9 px; symmetry 100.0% (exempt); centre (0, −0.5) px; signature `#FFD24A` 25.9% | Weapon icon: fan of five amber shards bursting upward from a small core. |
| `ui_icon_prism_lance.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 10 shapes, 0 gradients, 960 bytes; coverage 29.9%; margins 21/7/21/7 px; symmetry 100.0% (exempt); centre (0, 0) px; signature `#FF6BD6` 20.5% | Weapon icon: tall magenta crystal lance flanked by two smaller shards. |
| `ui_icon_cinder_mortar.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 11 shapes, 0 gradients, 1,287 bytes; coverage 43.2%; margins 9/14/14/8 px; symmetry 80.5% (exempt); centre (−2.5, +3.0) px; signature `#FF6A4A` 13.1% | Weapon icon: coral mortar shell with curved fuse arc and spark burst. |
| `ui_icon_arc_coil.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 14 shapes, 0 gradients, 1,272 bytes; coverage 37.3%; margins 8/8/8/11 px; symmetry 95.0% (exempt); centre (0, −1.5) px; signature `#5CF2C8` 13.3% | Weapon icon: two teal coil stacks with a lightning arc jumping between them. |
| `ui_icon_star_core.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 11 shapes, 1 gradient (`pearl` radial), 1,647 bytes; coverage 45.6%; margins 8/9/16/9 px; symmetry 92.9% (exempt); centre (−4.0, 0) px; signature `#96E1FF` 16.1% | Currency / pickup icon: segmented cyan ring with white pearl sphere and three orbiting motes — same language as `pickup_star_core.svg`. |
| `ui_icon_life.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 10 shapes, 0 gradients, 1,159 bytes; coverage 33.9%; margins 8/7/8/10 px; symmetry 100.0% (exempt); centre (0, −1.5) px; signature `#96E1FF` 11.9% | HUD icon: top-down cyan Raptor silhouette. Thinnest icon of the set — still identifiable at 32 px. |
| `ui_icon_heat.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 11 shapes, 0 gradients, 1,122 bytes; coverage 44.5%; margins 11/7/8/11 px; symmetry 72.2% (exempt); centre (+1.5, −2.0) px; signature `#FF942B` 41.3% | HUD icon: three rising bars (orange to red) with a flame on the tallest. |
| `ui_icon_boss.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 9 shapes, 0 gradients, 1,210 bytes; coverage 46.3%; margins 13/14/14/15 px; symmetry 96.3% (exempt); centre (−0.5, −0.5) px; signature `#FFC443` 48.8% | HUD / map icon: four broken dark ring segments around a glowing gold core. |
| `ui_icon_supplies.svg` | 2026-12-21 | **Accepted** (excellent) | PASS — 16 shapes, 0 gradients, 1,634 bytes; coverage 64.6%; margins 8/12/8/13 px; symmetry 100.0% (exempt); centre (0, −0.5) px; signature `#FF609D` 21.3% | HUD / map icon: pink crate with a star emblem plate and lid latches. |

## 6. Lessons and next steps

- **Runtime wiring (2026-12-21, presentation step 4):** the delivered rasters are now live in `GameScene` — `player_raptor` / `player_raptor_2` (P1 cyan, P2 amber, drawn untinted), `enemy_drone` / `enemy_weaver` / `enemy_lancer` (art quads trimmed ~10 % to 1.30 / 1.55 / 2.00 units), `player_bolt_cyan` / `player_bolt_amber` (additive, rotated along velocity), `projectile_egg_orange/green/purple` (alpha-blended, one per firing archetype, rotated +90° because the egg art faces down), the six pickups, and `bg_space_far/mid/near` as a three-layer parallax pass. `fs_sprite` v2 adds posterize, emissive/pulse, alpha-edge neon rim and spawn-in dissolve on top of the art, so the "graphical, neon" look comes from the shader without repainting the sprites. Procedural fallbacks remain for any missing PNG. The earlier note below about 128 px / 64 px PNGs is superseded by the 2× raster pipeline (`tools/rasterize_sprites.py`, TD-021). **Enemy articulation (2026-12-21, TD-025):** the three enemy SVGs are also split by `tools/derive_enemy_layers.py` into full-canvas layers in `assets/art/svg/layers/` (`base -> wing -> over -> head`; Lancer `base -> head`), rasterized to `enemy_*_{base,wing,over,head}_1024.png`. The runtime draws them in the original paint order, hinges the port/starboard wings around the wing root and rocks the head around the neck pivot, so the art itself stays untouched and rigid while the sprites animate.
- The SVG route worked: the model cannot output images, but it can write detailed
  vector art. Keep asking for one asset per reply.
- The SVG set is complete: 9 model-generated sprites (Raptor, Drone, Weaver,
  Lancer, three egg projectiles, two player bolts) plus `player_raptor_2.svg`
  derived locally. Remaining work is engineering, not art: rasterize runtime
  PNGs into `assets/art/png/` (128 px ships/enemies, 64 px projectiles and
  bolts, no mipmaps), load them in `GameScene` with the procedural fallback,
  use white tint for players (the sprite carries its own colour; keep the tint
  only for shield/aura), trim `enemyDrawSize` (Drone 1.45, Weaver 1.75, Lancer
  2.25) for the new footprints, swap enemy shots to the egg sprites and player
  shots to the bolt sprites (rotated by `atan2(vy, vx) − π/2`), rebuild, re-run
  the 92 tests and refresh the README screenshots.
- Requesting small assets in batches works: ask for all three projectiles in one
  reply (three SVG code blocks, ~6 KB each), identical geometry, palette only.
- **Projectile shape rule — definitive (took three attempts):** the enemy
  bullets are the chickens' **laser eggs**, and they must look like **eggs**.
  - Correct (v3, accepted): an upright **ovoid** — chicken egg on its broad
    end: widest around 60–65 % down, broad smoothly rounded bottom (leading),
    narrower but still **rounded** top (trailing). The accepted path is a single
    closed curve: `M64 19.5 C85 19.5 94.5 56.5 94.5 77.5 C94.5 94.62 80.84 108.5
    64 108.5 C47.16 108.5 33.5 94.62 33.5 77.5 C33.5 56.5 43 19.5 64 19.5 Z`.
  - Forbidden: any sharp point or tapered tip, any flame wake / comet tail /
    trail, teardrop silhouette, rocket or bullet shape. v1 (round top + flame
    wake + pointed bottom) read as an egg on fire; v2 (pointed top + wake +
    round bottom) read as a falling tear. Both were rejected.
  - Energy look: white-hot core, coloured plasma shell gradient, bold dark
    contour, soft outer bloom contained in the canvas, small specular arcs.
  - No eggshell cracks/spots, no text, no eyes; nothing that could be mistaken
    for a player laser bolt.
- All three enemies are accepted with the same recipe (one asset per reply,
  mirrored `<g>`/`<use>` groups, radial-gradient glows, and a shared `<g id="cannon">`
  stamped three times for the Lancer's spread-fire telegraph). The model's own
  "next refinement" note is a good seed for the following prompt (it asked to
  carry the emissive material language into the laser-egg projectiles).
- Silhouette hierarchy is now measurable: Drone 52.1% (round), Weaver 36.9%
  (swept), Lancer 62.4% (blocky). Keep these numbers when checking future art.
- Asymmetry is fine when it is a designed feature (the Weaver's monocular scope):
  the alpha-symmetry check still passes because the scope sits inside the body
  silhouette, and the 64 px check confirms it stays readable.
- For enemies, remind the model in each "next" message: **facing DOWN**, chicken +
  space-military armor, signature colour, muzzle count (1 / 1 aimed / 3), and the
  round vs swept vs blocky silhouette rule. Do not draw eggs inside the enemy
  sprite.
- If an asset fails the checklist, log it in §5 and either request one targeted
  revision or patch the SVG locally before integration.
- After each accepted asset: rasterize the runtime PNG into `assets/art/png/`,
  wire it into `GameScene` with procedural fallback, rebuild, re-run
  `ctest --preset windows-mingw`, and refresh the README screenshots.
- **Phase 6d-2 hazard art — Batch 1 (P0) accepted 2026-12-21:** the six P0 hazard SVGs
  (`enemy_asteroid_big/small`, `fx_asteroid_heat_big/small`, `enemy_courier`, `bolt_courier`)
  are stored in `assets/art/svg/` and pass `review_sprite.py` (see §5); they are **not wired**
  into `GameScene` yet because Phase 6d-2 gameplay does not exist (procedural fallbacks stay
  the runtime path).
- **Phase 6d-2 hazard art — Batch 2 (P1) accepted 2026-12-21:** the six P1 hazard SVGs
  (`enemy_asteroid_fragment`, `fx_asteroid_heat_fragment`, `fx_asteroid_cracks_big`,
  `enemy_sentinel`, `enemy_sentinel_armor`, `bolt_sentinel`) are stored in `assets/art/svg/`
  and pass `review_sprite.py`; the two registered overlays (`fx_asteroid_heat_fragment`,
  `enemy_sentinel_armor`) produce the expected centre-offset warning and were accepted by
  composite check (`combo_fx_asteroid_heat_fragment.png`,
  `combo_fx_asteroid_cracks_big.png`, `combo_enemy_sentinel_armor.png` in
  `build-mingw/artcheck/`). Not wired into `GameScene` yet.
- **Phase 6d-2 hazard art — Batch 3 (P2) accepted 2026-12-21:** the four P2 hazard SVGs
  (`fx_sentinel_exposed`, `fx_courier_hull_left`, `fx_courier_hull_right`, `fx_courier_cradle`)
  are stored in `assets/art/svg/` and pass `review_sprite.py`. `fx_courier_cradle.svg` was
  delivered twice in the same reply; the second (last, 46 shapes) version is stored. The
  off-centre warnings are expected (state overlay / debris pieces registered on the base canvas)
  and the signature warning on `fx_sentinel_exposed` (1.8% vs 2% gate) is accepted: the overlay
  is a dark mechanical housing with small bright vents. Composite checks:
  `combo_fx_sentinel_exposed.png`, `combo_fx_courier_hull_parts.png`,
  `combo_fx_courier_debris.png` and their `_64_up` versions in `build-mingw/artcheck/`.
- **Hazard art set complete:** all 16 hazard SVGs of Document #2 §7.8 are delivered and accepted
  (6 P0 + 6 P1 + 4 P2). None is wired into `GameScene` yet — Phase 6d-2 gameplay does not exist
  (procedural fallbacks stay the runtime path).
- **Phase 6d-2 boss art — Batch 4 (Warden) accepted 2026-12-21:** ten Warden SVGs delivered
  and stored in `assets/art/svg/`: `boss_warden`, `boss_warden_armor_front`,
  `boss_warden_battery_left/right`, `boss_warden_furnace`, `boss_warden_furnace_twin`,
  `boss_warden_thrusters`, `boss_warden_core`, `boss_warden_damage` and
  `boss_warden_core_shutter`. `tools/review_sprite.py` gained MANIFEST entries for all eleven
  Warden names (including the still-missing `boss_warden_armor_siege.svg`) and exempted them
  from the symmetry check. All ten pass; every part except the chassis, core, shutter and
  damage shows the expected centre-offset warning. Assembled composites verified
  (rev 1, rev 3, rev 4, core open, core shuttered, damage; 64 px enlargements). **Deviation:**
  the Batch 4 prompt listed nine named files but asked for ten, and the model filled the tenth
  slot with `boss_warden_core_shutter.svg` (not in §12.8); `boss_warden_armor_siege.svg`
  (§12.8 revision-4 heavy exterior) was therefore still pending at that point — it arrived as a
  one-file addendum the same day (19:18) and was accepted (see §5), so the **Warden set is now
  complete (11/11)**. Not wired into `GameScene` yet (Phase 6d-2 gameplay does not exist).
- **Phase 6d-2 boss art — Batch 5 (Hive) accepted 2026-12-21:** all eleven Hive SVGs delivered
  and stored in `assets/art/svg/`: `boss_hive`, `boss_hive_shell_outer`,
  `boss_hive_shell_fortress`, `boss_hive_shell_sovereign`, `boss_hive_bay_left`,
  `boss_hive_bay_right`, `boss_hive_hatchery_ring`, `boss_hive_incubator`,
  `boss_hive_lattice`, `boss_hive_core`, `boss_hive_damage` — exactly the eleven files of
  §13.10, no deviation. `tools/review_sprite.py` gained MANIFEST entries for all eleven names
  (structural violet `#51406C`, shell violet `#B06CFF`, manufacturing green `#43B87E`) and
  exempted them from the symmetry check. All eleven pass; shells, bays, incubator and lattice
  show the expected centre-offset warning. Assembled composites verified (rev 1, rev 3, rev 4,
  open chamber, damage, full stack; 64 px enlargements). Not wired into `GameScene` yet.
- **Phase 6d-2 boss art — Batch 6 (Stellar Heart, part 1) accepted 2026-12-21:** 34 of the 44
  Stellar Heart SVGs of §14.8 delivered and stored in `assets/art/svg/` — all 21 P0 files plus 13
  P1 files (`boss_final_core_critical`, `boss_final_inner_lock`, `boss_final_lock_damaged`,
  `boss_final_socket_burned`, `fx_final_shell_cracks_a/b/c`, `fx_final_inner_frame_damage`,
  `fx_final_conduit_failure`, `fx_final_molten_edges`, `fx_final_plasma_prominence_a/b`,
  `fx_final_plasma_leak`); canvases 512² × 26, 256² × 2, 128² × 6 as in §14.8, no name deviation.
  `tools/review_sprite.py` gained MANIFEST entries for all 34 names (alloy `#77749D`, gold
  `#FFC443`, hot orange `#FF942B`, crack glow `#F9792D`, conduit `#8065D9`, burnt `#B94B29`) and
  exempted them from the symmetry check. All 34 pass; the shells, anchors, lower aperture, three
  crack overlays and two prominences show the expected centre-offset warning. `boss_final.svg` is
  the flattened intact reference; the modular layers rebuild it in
  `combo_boss_final_assembly.png`. Composites verified: assembly (`_64_up`), open core
  (`_64_up`), critical core + inner-frame damage, full damage stack (`_64_up`), charge telegraph
  (prominences + radial charge), release ring, and the five-state lock sheet. The full damage
  stack is the busiest state at 64 px (acceptable; reduced-effects mode can drop the P1 crack
  overlays). Not wired into `GameScene` yet.
- **Phase 6d-2 boss art — Batch 7 (Stellar Heart, part 2 — set complete) accepted 2026-12-21:**
  the remaining 10 Stellar Heart SVGs delivered and stored in `assets/art/svg/` — P1
  `fx_final_compression` (512), `fx_final_anchor_charge` (128), `fx_final_attack_origin` (128),
  `fx_final_debris_large_a/b` (256), `fx_final_stellar_point` (128); P2 `fx_final_debris_small_a/b`
  (128), `fx_final_release_secondary` (512), `fx_final_residual_energy` (256) — no name deviation.
  `tools/review_sprite.py` gained MANIFEST entries for all ten names (gold `#FFC443`, hot orange
  `#FF942B`, alloy `#77749D`, violet `#AB91FF`) and exempted them from the symmetry check. All ten
  pass; `fx_final_residual_energy` shows the expected signature warning (0.1 % vs the 2 % gate)
  because the wisps are deliberately very low opacity — accepted. Composites verified:
  `combo_boss_final_compression.png` (overlay stays inside the containment ring),
  `combo_boss_final_release_secondary.png` (thin dimmer amber shockwave),
  `combo_boss_final_debris.png` (two large wreck pieces + two small chips share one alloy
  language) and `combo_fx_final_telegraphs_2x.png` (anchor charge, downward muzzle flare,
  white-gold point). **The Stellar Heart set is complete: 44/44** (P0 21 / P1 19 / P2 4;
  512² × 28, 256² × 5, 128² × 11). Not wired into `GameScene` yet.
- **Campaign map art — Batch 8 (10 chapter nodes) accepted 2026-12-21:** all ten 256² `map_*.svg`
  nodes delivered and stored in `assets/art/svg/` (`map_vesper_reach`, `map_nymora`,
  `map_kharos_drift`, `map_velith_crown`, `map_shatterveil`, `map_ossyra`, `map_theryn_forge`,
  `map_elaris_scar`, `map_caelith_gate`, `map_aurevex`) — no name deviation. `tools/review_sprite.py`
  gained MANIFEST entries for all ten names (signature = mid-tone body colour) and exempted them
  from the symmetry check. All ten pass, centred (≤ 1.5 px), margins ≥ 13 px, signature share
  24–56 %. Composite checks: `combo_map_nodes.png` (5×2 sheet at 256 px) and
  `combo_map_nodes_64_up.png` (same grid at 64 px) — every node is distinct at a glance and at
  64 px, none reads as a button/pickup/flat sun icon. Not wired into the UI yet (campaign map
  screen does not exist).
- **Presentation and UI art — Batch 9 (14 files) accepted 2026-12-21:** the optional pack requested
  for the 2.5D-modern presentation pass is stored in `assets/art/svg/`:
  `bg_space_far`, `bg_space_mid`, `bg_space_near` and `menu_keyart` (1024×576) plus ten 128² icons
  `ui_icon_pulse_repeater`, `ui_icon_nova_scatter`, `ui_icon_prism_lance`,
  `ui_icon_cinder_mortar`, `ui_icon_arc_coil`, `ui_icon_star_core`, `ui_icon_life`,
  `ui_icon_heat`, `ui_icon_boss`, `ui_icon_supplies` — no name deviation. `tools/review_sprite.py`
  gained `((width, height), signature)` manifest support for non-square canvases, a `FULL_BLEED`
  exemption set (edge-margin / centre-offset checks skipped for full-screen art and overscan
  layers) and 14 MANIFEST + `ASYMMETRIC` entries. All 14 pass; `bg_space_near` shows the expected
  signature warning (0.4% vs 2% gate; faint dust + a few glints). Composite checks:
  `combo_bg_stack.png` (three layers stacked — planet upper-left, nebula, glints, asteroid
  silhouettes at the edges, playfield centre dark, no seams), `menu_keyart_1024x576.png` (boss
  right, ship centre-left, dark left third for menu text), `combo_ui_icons_128.png` /
  `_64.png` / `_32_4x.png` (all ten distinct at 128 px, readable at 64 px, identifiable at 32 px).
  Not wired into the runtime yet — they belong to the presentation pass (sprite shader, bloom,
  parallax background, title screen, HUD icons).
- **Art delivery is complete:** all planned SVGs are now in `assets/art/svg/` (122 files):
  16 hazards + 11 Warden + 11 Hive + 44 Stellar Heart + 10 map nodes + 14 presentation/UI
  (3 parallax background layers, title key art, 10 icons) + the 16 base sprites
  (2 player ships, 3 enemies, 3 eggs, 2 bolts, 6 pickups) = 122; every name is in
  `tools/review_sprite.py` `MANIFEST`. What remains is integration, not art: rasterize runtime PNGs
  and wire the art into `GameScene` / the campaign map screen when the corresponding 6d-2 gameplay
  slices exist (procedural fallbacks stay the runtime path until then). Boss parts are registered
  overlays on a shared 512² canvas and currently rely on centre-offset warnings with symmetry
  skipped via `ASYMMETRIC` plus manual composite checks; a composite / overlay review mode in the
  tool is still an optional follow-up for the final assembly.
- **Phase 6a pickup briefs (§2 rows `pickup_*`)** are the current art request:
  six 128 px sprites (`pickup_star_core.svg` + five `pickup_beacon_<weapon>.svg`).
  `tools/review_sprite.py` already lists them in `MANIFEST` (canvas 128,
  signature colour = Star Core cyan `#96E1FF` / the weapon accent). Same rules
  as the eggs: transparent, centred, inline attributes only, nothing clipped,
  no `<text>`/`<image>`/`<style>`/filters; beacons share one geometry and differ
  only in box/ribbon/accent hexes. Status: **all six delivered, accepted and
  wired** — `pickup_star_core.svg` (v2) and the five `pickup_beacon_*.svg`
  (master + four recolours) are rasterised to `assets/art/png/<name>_64.png`;
  `GameScene` draws the PNGs untinted with the procedural stand-ins kept as
  fallback per asset. The Phase 6a pickup art set is complete.

- **Image-quality pass (2026-12-22, TD-027):** the look is now lifted in the presentation pipeline rather than in the art: HDR (RGBA16F) scene/bloom targets let the emissive headroom of `fs_sprite` survive into bloom and tonemap; the 5-level bloom chain gains tent upsample-combine passes (one smooth wide glow); `fs_post` adds a filmic shoulder tonemap, a subtle contrast S-curve, saturation + vibrance, and a contrast-adaptive sharpen (no halos), with lower grain (0.012), chromatic aberration (0.35) and vignette (0.24) defaults. Result: deeper space background, brighter stars, more saturated neon bolts/rims/engines and crisper sprites/HUD text at 1080p and 2K. The SVG art itself is unchanged.

- **Pseudo-3D sprites and blinking lamps (2026-12-22, TD-028):** the delivered 2D sprites are now oriented in pseudo-3D from the sprite pipeline: `SpriteBatch` rolls/pitches each quad (`bank`, `pitch`, `perspective`) with a curved-hull diffuse shade and a specular glint from a fixed upper-left key light, so the Raptor banks up to ~30° into lateral movement (and yaws its nose into the turn) and enemies lean into their weave/hover while all SVG-derived layers stay registered around one shared pivot. Bright, saturated, non-red painted lamps (Drone orange eyes/backpack/wing arcs, Weaver green lamps, Lancer purple lamps, Raptor cyan/amber cockpit and vents) blink on and off in soft asynchronous groups and feed the HDR bloom while lit; white feathers, grey armour and red combs stay steady. Art files are unchanged.

- **Smart lamps and the 3D Raptor (2026-12-22, TD-029):** light effects now follow explicit lamp maps (`assets/art/png/*_lamps_512.png`, derived by `tools/make_lamp_masks.py`): the blink and the emissive glow only touch painted indicator lamps — shoulder rings, wing strips, ear lights, vents, engine glow — while the ship cockpit glass and the enemies' eyes/visors/lens, golden beaks and firing tubes/muzzles stay dark and steady (they still read through the neon rim and hit flashes). The player ship is no longer a sprite: `assets/models/player_raptor.gltf` (generated by `tools/make_raptor_mesh.py`) is a real 3D Raptor in the same steel-blue/cyan style — chined fuselage, glossy bubble canopy tinted per player (cyan P1 / amber P2), delta wings with accent leading-edge bevels and lit strips, blinking wingtip nav lights, twin engine pods with glowing vents and pulsing nozzles, canted fins with tip lamps, slotted hull vents — rendered opaque with cel-banded lighting, gloss highlights and a fresnel rim, and rolled/pitched/yawed in true 3D from velocity. Enemies stay layered 2D sprites; the delivered Raptor sprite (with its lamp map) remains as the fallback.
- **Blender-authored Raptor (2026-12-22, TD-030):** the procedural low-poly ship read as flat and blobby next to the SVG art, so the player Raptor is now a Blender-built GLB (`assets/models/player_raptor.glb`, 33k triangles, 15 PBR materials): bevels on every hard edge, layered armour plates, a faceted glass canopy, recessed vents and hollow nozzles with turbine vanes, bolted greebles — palette taken straight from the SVG. Lesson: a detailed silhouette plus real bevel/plate depth reads far better in-game than shader tricks over a crude mesh; shader work (smooth lighting, roughness-driven gloss, accent-tinted trim/lamps, fresnel rim, bloom on emissive lamps) should support good geometry, not compensate for bad geometry.
- **Claude-authored Raptor with FX (2026-12-22, TD-031):** the ChatGPT Raptor read as dark and flat against the starfield, so it was replaced by the Claude GLB (19k tris, translucent canopy, glowing wing runes, animated engine plumes/pod jets/energy rings, baked AO) and the ship is now 3D only — the 2D sprite/procedural fallback path was deleted. Lesson: a dark steel hull needs a raised ambient fill and a strong player-coloured fresnel rim to separate from dark space, and emissive FX parts must be unlit + alpha-blended so they bloom without picking up diffuse lighting; play every animation clip together rather than one at a time.
- **Asteroid hazards in-game (2026-12-22, TD-032):** the delivered hazard rock sprites and heat overlays are now wired into the gameplay scene: cold rocks read as icy-blue faceted stone with a crisp cyan neon rim and posterized shading against the dark nebula; ember/solar rocks add a warm albedo tint plus the additive `fx_asteroid_heat_*` fissure overlay flickering over the rock (feeding bloom) so temperature is legible at a glance, even for small fragments. Lesson: registered overlay SVGs drop straight into the sprite pipeline as a second additive pass on the same quad transform — no new shader work needed; a temperature tint on the base albedo plus the glowing fissures separates hot from cold rocks far better than the overlay alone.
- **Courier encounter in-game (2026-12-22, TD-033):** the Orivyn Relay skiff now flies at local wave 9: pink hull with a crisp `#FF609D` rim, a cyan-white cargo cradle glowing additively in the centre, and pink bolts with an additive halo. Because the courier is a *target* and not just a threat, it carries a crisp vector marker — four corner brackets and a proportional health strip — that turns amber and pulses faster in the 3 s escape warning; the brackets are drawn from a 1×1 white texture because the soft radial glow made the thin lines invisible. On destruction the skiff is swapped for the registered `fx_courier_hull_left/right` debris pieces, which separate, rotate and fade around the `fx_courier_cradle` overlay while the shared rewards drop. Lesson: registered debris pieces double as a clean destruction animation with zero extra shader work, and diegetic UI (brackets + strip) needs a hard-edged untextured quad, not a blurred glow sprite.
- **Sentinel in-game (2026-12-22, TD-034):** the Keldrax Sentry keeps the turquoise `#38D6E8` faction signature on a dark blue-steel hull with a crisp rim; its armour plate is a *registered* full-canvas overlay rotated independently of the body (simulation arc 110°, art authored facing down → draw rotation `armorAngle + 90°`), and it disappears during the one-second vent so the additive exposed-core overlay can read as a bright open aperture. The three-shot burst is pre-announced by a sensor-charge halo that grows across the 0.55 s telegraph. Lesson: one registered overlay plus a pulse-textured additive pass gives readable mechanical state changes without a new shader or a second mesh; the HUD label stays small and below the chassis so it never hides the armour arc.
