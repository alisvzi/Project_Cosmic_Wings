# Asset Pipeline

## Intended workflow
1. Create original models and animation in Blender.
2. Export models as glTF 2.0 (`.gltf` with external/embedded buffers or `.glb`).
3. Validate scale, orientation, naming, materials and animation clips.
4. Import through a deterministic asset pipeline.
5. Generate optimized runtime textures and meshes where appropriate.
6. Keep source assets separate from generated build artifacts.

## Art direction
Stylized 2.5D sci-fi arcade. Preserve gameplay readability and strong silhouettes. Use original ships, enemies, environments, effects, audio and UI assets.

## Initial asset categories
- Player ships and modular weapon attachments.
- Enemy archetypes and boss models.
- Projectiles and pickups.
- Space backgrounds, nebula layers and planets.
- Materials, shaders and particle textures.
- UI icons, fonts and audio.

Do not use unlicensed assets in a distributable build.

> Final ship, enemy and projectile sprites follow the SVG art pipeline, palettes and
> review checklist in `docs/ART_DIRECTION.md` (sources in `assets/art/svg/`,
> reviewed with `tools/review_sprite.py`). The procedural textures in
> `src/app/ProceduralTextures.cpp` remain the fallback until each sprite is replaced.

## Runtime asset import (Phase 2)

### glTF 2.0 models — `src/assets/GltfAsset.*`
- Parsed with the vendored single-header `cgltf` (`third_party/cgltf/cgltf.h`,
  implementation in `src/assets/cgltf_impl.cpp`). No bgfx/SDL dependency.
- Supported: meshes (triangle primitives with POSITION, optional NORMAL,
  TEXCOORD_0, COLOR_0 and COLOR_1), node TRS or matrix transforms, parent/child
  node hierarchy, PBR `baseColorFactor`, material `emissiveFactor` (scaled by
  `KHR_materials_emissive_strength`), and TRS animations with LINEAR, STEP and
  CUBICSPLINE interpolation. For the mesh shader, `COLOR_0.a` is the surface
  gloss (0 matte .. 1 mirror) and `COLOR_1` (`Vertex::accent`) carries accent
  tint weight, lamp blink weight, blink phase and emissive pulse weight.
- `GltfAsset::loadFromFile(path)` / `loadFromMemory(bytes, size, basePath)`
  resolve external buffers relative to the source path; embedded base64 data
  URIs work standalone.
- `GltfAsset::evaluateAnimation(clipIndex, timeSeconds)` loops the clip at its
  duration and updates node world matrices. Passing `-1` restores the rest pose.
- Coordinate convention: glTF is right-handed, Y-up, +Z towards the viewer —
  the same as the Cosmic Wings 2.5D world space (see `renderer/Camera2D.h`).
  Ship assets should point along +Y in the XY gameplay plane.
- Textures referenced by glTF materials are currently reported via
  `Mesh::hasTexture` but not decoded into the model (materials render with
  `baseColorFactor` and vertex colors). Material texture binding is deferred
  until the content phase; the renderer already exposes `Texture` decoding.

### GPU mesh rendering — `src/renderer/MeshRenderer.*`
- `MeshRenderer::initialize(asset)` uploads every mesh into static vertex/index
  buffers (64-byte vertex: position, normal, texcoord, color0 = paint + gloss,
  color1 = accent/lamp controls); `render(viewId, shaders, asset, texture,
  rootTransform, params)` draws each node primitive with `vs_mesh`/`fs_mesh`
  using the current node world matrices. Pass a white texture for untextured
  materials. `MeshRenderParams` carries the per-submission shading controls:
  `accent` (rgb player accent, w tint strength), `rimColor` (rgb, w strength),
  `emissiveGain`, `blinkStrength`, `celBands` (0 = smooth), `specularGain` and
  `timeSeconds`; neutral defaults (no accent, no blink, no cel bands) keep the
  DemoScene showcase look. `meshShipRootTransform(position, bank, pitch, yaw)`
  composes the ship model matrix (yaw around Z, pitch around X, bank around Y)
  with the same conventions as the 2.5D sprite bank/pitch.

### Textures — `src/renderer/Texture.*`
- `Texture::loadFromFile` / `loadFromMemory` decode PNG/JPEG/TGA/BMP/... to
  RGBA8 through `bimg` when the build has it (true for bgfx built from source
  via `bgfx.cmake`); otherwise those calls fail gracefully and procedural
  textures (`createRGBA8`) still work.
- `Texture::createRGBA8` (and therefore `loadFromFile` / `loadFromMemory`)
  uploads a **full mip chain** built by `src/renderer/MipChain.*`
  (`buildMipChainRGBA8`: alpha-weighted box filter, half size per level down to
  1x1, non-power-of-two safe). The sampler uses clamp addressing and bgfx's
  default linear/trilinear filtering, so sprites stay crisp when large and
  shimmer-free when small. `Texture::mipLevels()` reports the chain length
  (0 for `createMutableRGBA8`, which stays single-level for the dynamic glyph
  atlas). The Phase 2 demo scene uses generated procedural textures (ship
  sprite, radial glow, 1x1 white), so it needs no binary art files.

### Derived enemy animation layers — `tools/derive_enemy_layers.py`
- The three enemy sprites are split into rigid, hinged layers so wings can
  flap around the wing root and the head can rock at the neck (TD-025). The
  tool reads `assets/art/svg/enemy_{drone,weaver,lancer}.svg`, copies the
  source `<defs>` into every output and writes full-canvas 512x512 layers to
  `assets/art/svg/layers/`:
  - `enemy_drone_{base,wing,over,head}.svg`
  - `enemy_weaver_{base,wing,over,head}.svg`
  - `enemy_lancer_{base,head}.svg`
  Layers keep the original paint order (base -> wing -> over -> head); the
  mirrored `<use>` copies are dropped and the runtime mirrors the port wing
  layer for the starboard wing. `--check` validates that every top-level node
  of the source is assigned to exactly one layer (or deliberately dropped).
  Pivots (wing root, neck) are in the tool's `PIVOTS` table and mirrored by
  `k*Pivot` constants in `src/app/GameScene.cpp`; edit the source SVGs, not
  the derived files, then re-run the tool. The source SVGs are never modified.
- Usage: `python tools/derive_enemy_layers.py` (idempotent), then
  `python tools/rasterize_sprites.py --force --only enemy_drone_base,...` (or
  just the default rasterizer run, which now also discovers `layers/*.svg`).

### Vector sprite rasters — `tools/rasterize_sprites.py`
- The 122 source SVGs in `assets/art/svg/` (plus the 10 derived layer SVGs in
  `assets/art/svg/layers/`) are the single source of truth. The tool
  rasterizes every SVG with `rsvg-convert` at **2x its authored canvas**
  (512 -> 1024 px, 256 -> 512 px, 128 -> 256 px, 64 -> 128 px;
  1024x576 -> 2048x1152) into `assets/art/png/`:
  `<stem>_<size>.png` for square canvases and `<stem>_<w>x<h>.png` for
  non-square ones (e.g. `player_raptor_1024.png`, `pickup_star_core_256.png`,
  `bg_space_far_2048x1152.png`, `enemy_drone_wing_1024.png`). The rasterized
  set is 132 PNGs ≈ 14.3 MiB (122 source sprites + 10 derived enemy layers);
  the directory also keeps the six legacy 64 px pickup fallbacks.
- Usage: `python tools/rasterize_sprites.py` (incremental: outputs newer than
  their SVG are skipped; `--force` re-renders everything, `--only a,b` limits
  the set, `--scale` changes the multiplier, `--list` prints the plan).
  Requires `rsvg-convert` (MSYS2: `mingw-w64-ucrt-x86_64-librsvg`).
- The committed 64 px pickups (`pickup_*_64.png`) remain as a fallback;
  `GameScene` now prefers the 256 px rasters (`_256.png`) and logs
  `loaded sprite art: ... (256x256, 9 mips)`.

### Asteroid hazard art — `enemy_asteroid_*`, `fx_asteroid_heat_*` (TD-032)
- Three rock sprites and their registered fissure overlays are wired into
  `GameScene::drawHazards`: `enemy_asteroid_{big,small,fragment}_1024.png`
  (alpha-blended, quad size = `Hazard::visualDiameter`, rotated by the
  hazard's own angular speed, posterized + temperature rim + hit flash) and
  `fx_asteroid_heat_{big,small,fragment}_1024.png` (drawn additively over
  ember/solar rocks with a temperature flicker so the cracks feed bloom; cold
  rocks draw no overlay). Heated rocks also get a warm albedo tint
  (`hazardTint`: ember `(1.0, 0.86, 0.74)`, solar `(1.0, 0.76, 0.58)`).
- Art is loaded per size with `loadArtTexture(..., "_1024.png")`; a missing
  rock PNG simply draws nothing for that size (no procedural asteroid
  stand-in). `fx_asteroid_cracks_big_1024.png` exists but is not drawn yet
  (structural fracture overlay, not a temperature state). The Sentinel art
  stays unwired until that gameplay slice exists.

### Courier encounter art — `enemy_courier`, `bolt_courier`, `fx_courier_*` (TD-033)
- Five sprites are wired into `GameScene` for the Orivyn Relay and its Drift
  Cache presentation: `enemy_courier_1024.png` (the pink/magenta
  inverted-horseshoe cargo skiff facing down), `bolt_courier_128.png` (pink
  pellet pointing down; drawn with rotation `atan2(v) + π/2` like the enemy
  eggs), `fx_courier_cradle_1024.png` (octagonal cradle overlay, centred in
  its canvas, alpha-blended over the skiff after destruction) and
  `fx_courier_hull_left_1024.png` / `fx_courier_hull_right_1024.png` (debris
  halves registered on the courier canvas, drawn in place with the same
  transform and then drifting apart/rotating/fading for 1.5 s).
- `drawCourier` draws the skiff in the alpha batch (posterize 5, pink neon rim
  `#FF609D`, hit flash, warning emissive pulse), then an additive pass adds a
  pink halo and the cradle glow. A crisp additive target marker (four corner
  brackets + proportional health strip) is built from a 1×1 white
  `markerTexture_` created in `createTextures` — the soft radial glow texture
  made the thin lines too faint. The courier bolt gets a pink additive halo
  (`packRgba(255, 123, 174)`). Missing courier art degrades gracefully (the
  skiff is skipped, courier bolts fall back to the pink procedural pellet).

### Keldrax Sentry art — `enemy_sentinel`, `enemy_sentinel_armor`, `fx_sentinel_exposed`, `bolt_sentinel` (TD-034)
- Four sprites are wired into `GameScene` for the optional Sentinel:
  `enemy_sentinel_1024.png` (turquoise/blue-steel mechanical hull),
  `enemy_sentinel_armor_1024.png` (a curved plate registered on the same
  canvas, authored facing down), `fx_sentinel_exposed_1024.png` (the glowing
  machinery revealed during venting) and `bolt_sentinel_128.png` (cyan bolt).
  The bolt is loaded through the per-archetype enemy-shot array with the
  `_128.png` suffix instead of the eggs' `_256.png`.
- `drawSentinels` uses three passes: the hull alone in the alpha batch with a
  turquoise rim and hit flash; the armour overlay as a second alpha pass
  rotated by `armorAngle + 90°` (the art's down-facing plate corresponds to
  -90° in the simulation's `atan2` convention) and omitted entirely while
  venting; and the exposed core as an additive pass with an 18 Hz pulse. A
  fourth additive glow pass grows through the 0.55 s sensor telegraph, so the
  burst is announced visually. Missing Sentinel art skips the Sentry rather
  than drawing a procedural stand-in.

### Player Raptor 3D model — `assets/models/player_raptor.glb` (TD-030, replaced in TD-031)
- The player ship is a Blender-authored, high-detail 3D mesh: 22 nodes, 84
  primitives, 19,172 triangles, 15 PBR materials, a baked 1024 px AO map
  (1.92 MB GLB). It follows the `player_raptor` SVG art: bevelled layered hull,
  translucent glass canopy with vertex-colour gradient, delta wings with pale
  leading-edge bevels, glowing rune lines, inset panels and service seams,
  wingtip lamps, twin outrigger pods, hollow nozzles, swept tail fins, vent
  slats, greebles — plus separate emissive FX objects (`FX_Thruster_L/R`,
  `FX_PodJet_L/R`, `FX_Ring_L/R`, `FX_Runes`, `FX_Crystals`, `FX_Halos`) and
  six 2 s looping clips (plume scale, pod-jet scale, ring rotation).
- Colours live in the materials (hull steel `#91A9C0 → #202936`, bevel
  `#D1E1F0`, glass `#1979B5`, glow cyan/core, FX flame/energy/rune/halo).
  `Blue_*`, `Lamp_*`, `Raptor_Glow_*` and `Raptor_FX_*` materials are
  re-tinted to the player accent colour at draw time (P1 cyan, P2 amber).
- Reproduce: `blender -b --factory-startup --python tools/make_raptor_blender.py`
  (Blender 4.x, Cycles CPU for the AO bake; the script has `EXPORT_YUP = False`
  so the GLB is written directly in engine mesh space: nose +Y, up +Z, right
  +X, matching node translations and animation axes; `FANTASY_FX = False`
  builds the hull without the FX objects; `BAKE_AO = False` skips the AO bake).
  It writes `assets/models/player_raptor.glb`. Blender is not a build
  dependency. The earlier ChatGPT-authored model (33k triangles, TD-030) was
  replaced.
- Rendering (`MeshRenderer`): two passes — opaque meshes first, then
  translucent meshes (glass alpha 0.85, flames, halos) with alpha blending and
  no depth write. Meshes with `Raptor_FX_*` materials are unlit
  (`u_meshMaterial.y = 1`): the shader outputs only their emissive colour
  (which feeds the HDR bloom), skipping diffuse/specular/rim. Meshes without
  `COLOR_0` take their gloss from material roughness (`1 − roughnessFactor`).
  `MeshRenderParams::showFlames = false` hides `FX_Thruster_*`/`FX_PodJet_*`
  nodes. The ship is the only renderer for players — no 2D sprite or
  procedural fallback exists; if the GLB is missing the scene logs a warning
  and draws no ship.

### Lamp maps — `tools/make_lamp_masks.py`
- Generates `assets/art/png/<stem>_lamps_512.png` for the player Raptor
  sprites, the three enemy whole sprites and all 10 derived enemy layers
  (15 masks, ~150 KB total). Each mask is the painted-lamp heuristic (bright +
  saturated + non-red pixels, feathered) minus the `EXCLUDE` boxes: enemy
  eyes/visors/lens, beaks, firing tubes/muzzles and the Raptor cockpit glass.
  The sprite shader samples it via `s_texLamp` (same UVs as the sprite) and
  restricts lamp blink and emissive glow to it. Requires `ffmpeg` on PATH;
  re-run after repainting an eye/beak/tube region or adding an art stem.
  `GameScene` binds each enemy layer's own mask and treats a missing mask as
  "no lamp map" (old luma-based emissive, no blink).

### Demo model — `assets/models/demo_ship.gltf`
- Original low-poly ship with per-face vertex colors and a looping `hover`
  translation clip. Regenerate deterministically with:
  `python tools/make_demo_asset.py`
- The demo scene looks for it relative to the working directory
  (`assets/models/demo_ship.gltf`, then `../` and `../../`). If the file is
  missing, the scene falls back to an identical glTF document embedded in
  `DemoScene.cpp` (loaded through `GltfAsset::loadFromMemory`), so the animated
  model always renders without depending on the working directory. If even the
  embedded path fails (for example malformed data), the scene logs a warning
  and still draws the sprites/particles/background.

## Shader pipeline

- GLSL sources live in `shaders/glsl/*.sc`; shared attribute/varying
  declarations are in `shaders/varying.def.sc`.
- `tools/compile_shaders.cmake` runs bgfx `shaderc` for every shader and every
  embedded profile (`dxbc` s_5_0, `dxil` s_6_0, `glsl` 330, `essl` 300_es,
  `spv` spirv, `wgsl` wgsl) and writes C headers to
  `src/renderer/shaders_generated/`.
- The generated headers are meant to be committed to the repository, so normal
  builds do not require `shaderc`. To regenerate after editing a shader:
  ```powershell
  cmake -DSHADERC=C:/path/to/shaderc.exe -DBGFX_SHADER_INCLUDE=C:/path/to/bgfx/src `
        -P tools/compile_shaders.cmake
  ```
- First-time setup / rebuilding `shaderc` itself: run `tools\build_shaderc.cmd`.
  It configures and builds bgfx `shaderc` from `C:\temp\bgfx.cmake` into
  `build-shaderc/` (reusing the bx/bimg/bgfx sources already in
  `build-mingw/_deps` when present), then runs `compile_shaders.cmake`.
  Note: `src/renderer/shaders_generated/` is populated and committed (all
  built-in programs × six profiles); `build_shaderc.cmd` is only needed to
  rebuild `shaderc` itself.
- `ShaderLibrary` selects the right embedded binary for the active bgfx
  backend at runtime (`bgfx::createEmbeddedShader`) and owns the programs and
  uniforms.

## Built-in shader programs
| Program | Shaders | Purpose |
|---|---|---|
| Sprite | `vs_sprite` + `fs_sprite` | Textured, tinted quads via `SpriteBatch` (alpha or additive, premultiplied output) with per-sprite FX: posterize, saturation, lamp-map-restricted emissive + pulse, alpha-edge neon rim, UV scroll, dissolve with burn edge, pseudo-3D bank/pitch/perspective with diffuse shade + specular glint, and blinking hull lamps (masked by `s_texLamp`) |
| Background | `vs_fullscreen` + `fs_starfield` | Procedural starfield + nebula fullscreen quad in clip space |
| Mesh | `vs_mesh` + `fs_mesh` | glTF meshes with base color, material texture, vertex paint + gloss (or material roughness gloss), key light + hemisphere ambient, optional cel bands, Blinn-Phong gloss specular, fresnel rim, player accent tint and emissive lamps with pulse/blink |
| Bloom prefilter | `vs_fullscreen` + `fs_bloom_prefilter` | Half-resolution bright-pass of the scene target with a soft-knee threshold → bloom level 0 (HDR when the targets are RGBA16F) |
| Bloom downsample | `vs_fullscreen` + `fs_bloom_downsample` | 13-tap tent downsample, each level half the previous (levels 1–4) |
| Bloom upsample | `vs_fullscreen` + `fs_bloom_upsample` | 3×3 tent upsample of the next smaller level, combined with the current level's downsample target (levels 3 → 0, 4 passes) |
| Post composite | `vs_fullscreen` + `fs_post` | FXAA, radial chromatic aberration, contrast-adaptive sharpen, exposure + combined bloom, filmic shoulder tonemap, smoothstep contrast S-curve, saturation + vibrance, vignette, optional scanlines, film grain → backbuffer |
| Parallax background | `vs_fullscreen` + `fs_parallax` | Composites the three `bg_space_far/mid/near` layers (far opaque, mid and near alpha-over) with per-layer horizontal drift, cover-fit aspect and mirror wrap |

**Sprite FX attributes (TD-023 / TD-028):** every sprite vertex carries `a_fxParams0 : TEXCOORD1`
(posterize bands, saturation, emissive gain, rim strength), `a_fxParams1 : TEXCOORD2`
(scrollU, scrollV, dissolve, pulse), `a_color1 : COLOR1` (rim/burn RGB + tint
alpha) and `a_fxParams2 : TEXCOORD3` (diffuse shade, specular glint, lamp blink
strength, lamp blink rate); `SpriteFx` / `SpriteDraw` in `SpriteBatch.h` fill
them and defaults are neutral. The 3D transform (bank, pitch, perspective,
pivotOffset) is evaluated per corner on the CPU by `transformSpriteCorner3D`
and written into the vertex positions and the shade/spec channels; a flat
sprite (`bank == 0 && pitch == 0`) keeps the plain 2D path. Per-flush uniforms:
`u_spriteParams = (V-flip, time, lamp-map bound flag, 0)`,
`u_spriteTexel = (1/W, 1/H, W, H)`; sampler slot 0 is `s_texColor`, slot 1 is
`s_texLamp` (the batch's lamp map, or a built-in 1×1 white texel when the
batch has none and the flag is 0).
`fs_parallax` uses `u_parallaxParams = (time, aspect, drift scale, 0)` and
samplers `s_farLayer`, `s_midLayer`, `s_nearLayer`.

**Mesh shading channels (TD-029 / TD-030 / TD-031):** `vs_mesh` passes `a_color0` (paint rgb,
gloss alpha) as `v_color0` and `a_color1` (accent tint weight, lamp blink
weight, blink phase, emissive pulse weight) as `v_accent : COLOR2`.
`fs_mesh` uniforms: `u_meshColor` (material base rgb, gloss multiplier a),
`u_lightDir` (xyz key
light, w ambient), `u_meshEmissive` (material emissive rgb, gain),
`u_meshParams` (rim rgb, strength), `u_meshParams2` (time, blink strength,
cel bands, specular gain), `u_meshAccent` (accent rgb, tint strength),
`u_meshMaterial` (output alpha, unlit emissive-only FX flag, 0, 0).

**View layout (presentation pipeline, TD-022 / TD-027):** view 0 background and
view 1 world render into the offscreen scene target (RGBA16F when the backend
can render to it, otherwise RGBA8, + D24S8, `renderWidth() × renderHeight()`);
view 2 prefilter → bloom level 0; views 3–6 downsample → bloom levels 1–4;
views 7–10 upsample-combine → combined bloom levels 3, 2, 1, 0; view 12
composites scene + combined bloom (level 0) to the backbuffer at
`pixelWidth() × pixelHeight()`. When the post shaders are unavailable the
renderer falls back to the original single pass (views 0/1 straight to the
backbuffer).
