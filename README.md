# Project Cosmic Wings

**A local co-op 2.5D arcade space shooter written from scratch in C++20 — SDL3, bgfx, CMake, with English (LTR) and Persian (RTL) localization.**

Project Cosmic Wings is an original arcade shooter for one or two players sharing one screen and one life pool. Two ships fight scripted formations of Drones, Weavers and Lancers, chase a shared score across escalating waves, and do it in either English or Persian — with real Unicode shaping and bidirectional text layout. Every visual and every sound is generated procedurally in code; no third-party art or audio assets are shipped.

![Gameplay: Lancers, Weavers and Drones attacking two player ships](docs/screenshots/gameplay-lancers.png)

| Gameplay in English (LTR) | Gameplay in Persian (RTL) |
| :---: | :---: |
| ![English HUD](docs/screenshots/gameplay-en.png) | ![Persian HUD](docs/screenshots/gameplay-fa.png) |

## Highlights

- **Two-player local co-op** on a shared 32×18 playfield: independent ships, weapons, health/shield and HUD rows; shared lives, score and waves. Single-player runs the same session code with one active slot.
- **Three enemy archetypes** — Drones (straight-down fire), Weavers (sinusoidal weave, aimed shots at the nearest player) and Lancers (heavy hull, 3-way spread).
- **Data-driven waves** — formations (`Line`, `V`, `Arc`), spawn schedule, clear bonus and per-wave health scaling live in `assets/data/gameplay.json`.
- **Environmental hazards** — cold / ember / solar asteroids in three sizes (Big, Small, Fragment) with ten chapter profiles (drift, crossing, clusters, converging, alternating streams, ricochet), temperature and co-op scaling, Big rocks splitting into three Small children, full weapon interaction (pierce, splash, chain), and contact damage. All tuning lives in the `hazards` section of `assets/data/gameplay.json`.
- **Bonus encounters at wave 9 of every chapter** — the **Orivyn Relay** courier (chapter-authored HP/score/speed/fire interval/escorts, telegraphed aimed fire, 18 s escape deadline, Weapon Beacon + Star Core on destruction) and its fallback the **Drift Cache** Supply Run (scheduled shared pickups, reduced small-only hazards, no random drops); chapter 5 is always the Drift Cache. Configured in the `courier` and `supplyRun` sections of `assets/data/gameplay.json`.
- **Optional Keldrax Sentry** — an ordinary enemy with a 110° rotating mechanical armour plate (0.30× protected damage, Prism/Splash/Chain counters), a stationary or patrolling upper-lane anchor, a telegraphed three-shot burst and a 1 s exposed core; chapter caps 0/1/0/1/2/2/2/3 and elite modifiers. Enabled by `features.sentinel` and the `sentinel` config section.
- **English and Persian from day one** — FreeType rasterization, HarfBuzz shaping, FriBidi BiDi processing, per-codepoint font fallback (Oxanium + Vazirmatn), direction-relative HUD layout, and runtime language switching with `L`.
- **Procedural audio** — twenty sound effects synthesized at startup (oscillators + filtered noise) and mixed by a software mixer with 16 voices.
- **Procedural art** — starfield, nebula, ships, enemies, projectiles, shields and particles are all generated in code.
- **Tested** — 214 automated tests (GoogleTest) covering core, assets, renderer math, input, gameplay, localization/shaping, enemies/waves, weapons/pickups, hazards/asteroids, courier/Supply Run, Sentinel and audio.
- **Clean layering** — `gameplay`, `audio`, `input` and `localization` are free of SDL3 and bgfx; `renderer` is the only module that touches bgfx.

## Project status

Phase 5 of 8 is complete (cooperative vertical slice).

| Phase | Scope | Status |
| :---: | --- | --- |
| 0 | Repository and technical validation | Done |
| 1 | Application and platform foundation | Done |
| 2 | Renderer and asset foundation | Done |
| 3 | Player and local co-op foundation | Done |
| 4 | Localization foundation (English / Persian) | Done |
| 5 | Cooperative vertical slice (enemies, waves, collisions, audio, HUD) | Done |
| 6 | Content and progression (weapons, upgrades, power-ups, bosses) | Next |
| 7 | UX and presentation (menus, settings, pause, results, high scores) | Planned |
| 8 | Optimization and release | Planned |

Verified on Windows 11 with MSYS2 UCRT64: GCC 16.2.0, SDL3 3.4.22, bgfx 1.178.9690 (Direct3D 12 backend), FreeType 2.15.0, HarfBuzz 15.2.0, FriBidi 1.0.18. Configure, build and **214/214 tests pass**; the game and the `--demo` showcase run without errors. See [docs/ROADMAP.md](docs/ROADMAP.md) and [docs/TECHNICAL_DECISIONS.md](docs/TECHNICAL_DECISIONS.md) for the detailed status and verification logs.

## Controls

| Action | Player 1 (keyboard) | Player 2 (keyboard) | Gamepad (both players) |
| --- | --- | --- | --- |
| Move | `W A S D` | Arrow keys | D-pad or left stick |
| Fire | `Space` | `Enter` | South button (A / Cross) |
| Special (overdrive) | `Left Shift` | `Right Shift` | East button (B / Circle) |
| Switch language | `L` | `L` | — |
| Quit | `Esc` | `Esc` | — |

Up to two controllers are supported, one per player; keyboard and controller input combine per player. Bindings are remappable in code through `input::ActionMap`; a remapping UI is planned for Phase 7.

## Getting started

### Requirements

- CMake 3.25+, Git, and a C++20 compiler.
- One of the two dependency paths below:
  - **MinGW / MSYS2 UCRT64** (no Visual Studio required) — the verified path.
  - **Visual Studio 2022 + vcpkg** — configured in the presets, but not yet verified on the development host.

### Build on Windows with MinGW / MSYS2 UCRT64 (recommended)

Install MSYS2 and run the one-shot setup script, which installs the packages, fetches `bgfx.cmake`, configures, builds and runs the tests:

```powershell
cmd /c tools\setup_mingw.cmd
```

Or do it step by step:

```powershell
winget install --id MSYS2.MSYS2 -e --accept-package-agreements --accept-source-agreements
C:\msys64\usr\bin\pacman.exe -S --noconfirm --needed `
  mingw-w64-ucrt-x86_64-gcc `
  mingw-w64-ucrt-x86_64-ninja `
  mingw-w64-ucrt-x86_64-cmake `
  mingw-w64-ucrt-x86_64-sdl3 `
  mingw-w64-ucrt-x86_64-glm `
  mingw-w64-ucrt-x86_64-nlohmann-json `
  mingw-w64-ucrt-x86_64-gtest `
  mingw-w64-ucrt-x86_64-freetype `
  mingw-w64-ucrt-x86_64-harfbuzz `
  mingw-w64-ucrt-x86_64-fribidi `
  git
C:\msys64\usr\bin\bash.exe -lc "git clone --recursive --depth 1 https://github.com/bkaradzic/bgfx.cmake.git /c/temp/bgfx.cmake"
```

Then from the repository root:

```powershell
cmake --preset windows-mingw
cmake --build --preset windows-mingw
ctest --preset windows-mingw
.\build-mingw\cosmic_wings.exe
```

> **Runtime DLLs:** the executable needs the MSYS2 UCRT64 runtime DLLs (including `SDL3.dll`). Run it from an MSYS2 UCRT64 shell, or add `C:\msys64\ucrt64\bin` to `PATH` first:
>
> ```powershell
> $env:PATH = "C:\msys64\ucrt64\bin;$env:PATH"
> .\build-mingw\cosmic_wings.exe
> ```

The build locates bgfx via a CMake package, pkg-config, `find_library` under `C:/msys64/ucrt64`, or — when none is installed — builds it from `C:/temp/bgfx.cmake` (override with `COSMIC_WINGS_BGFX_SOURCE_DIR`).

### Build with Visual Studio + vcpkg

```powershell
$env:VCPKG_ROOT = "C:\src\vcpkg"
cmake --preset windows-vcpkg
cmake --build --preset windows-debug
ctest --preset windows-debug
.\build\Debug\cosmic_wings.exe
```

Without presets:

```powershell
cmake -S . -B build `
  -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT\scripts\buildsystems\vcpkg.cmake" `
  -DCMAKE_BUILD_TYPE=Debug
cmake --build build --config Debug
```

Optional CMake flags: `-DCOSMIC_WINGS_WARNINGS_AS_ERRORS=ON`, `-DCOSMIC_WINGS_BUILD_TESTS=OFF`.

### Runtime options

| Option | Description |
| --- | --- |
| `--players <1\|2>` | Number of active player slots (default 2; `game.players` in the config file is also honoured). |
| `--demo` | Runs the renderer/asset showcase scene instead of gameplay. |
| `--locale <en\|fa>` | Startup language: English (LTR) or Persian (RTL). |
| `--config <path>` | Core JSON config file (missing file is non-fatal; defaults are used). |
| `--width <px>` / `--height <px>` | Override `window.width` / `window.height` for this run (presets: 1280×720, 1920×1080, 2560×1440, 3840×2160; clamped to 320–7680 × 180–4320). |
| `--fullscreen` | Start in desktop fullscreen (overrides `window.fullscreen`). |
| `--scale <f>` | Internal render scale 0.5–2.0 (overrides `renderer.scale`; 1.5 = supersampling, 0.75 = performance). |
| `--autofire` | Holds Fire on every slot for the whole run (visual checks / combat-FX screenshots; no movement or special). |
| `--start-wave <n>` | Starts the run at wave `n` (clamped 1–100000; e.g. `--start-wave 9` jumps to the chapter-1 courier, `--start-wave 49` to the chapter-5 Drift Cache). |
| `--screenshot <path>` | Captures an in-app frame to `<path>.tga` and exits — useful for headless/CI visual checks. |
| `--screenshot-frame <n>` | Frame to capture with `--screenshot` (default 30; the process exits 10 frames later, e.g. `--screenshot-frame 420` captures the Weaver wave). |

### Configuration

**Core config** (`--config <path>`, JSON object):

| Key | Default | Meaning |
| --- | --- | --- |
| `locale` | `"en"` | Startup language (`en` or `fa`). |
| `audio.enabled` | `true` | Enable sound output. |
| `audio.volume` | `60` | Master volume, 0–100. |
| `game.players` | `2` | Active player count, clamped to 1–2. |
| `window.title` | `"Project Cosmic Wings"` | Window title. |
| `window.width` / `window.height` | `1920` / `1080` | Initial window size in logical pixels (Full HD default; 2560×1440 / 3840×2160 supported). |
| `window.resizable` / `window.highDpi` | `true` | Window flags. |
| `window.fullscreen` | `false` | Start in desktop fullscreen (borderless). |
| `renderer.vsync` | `true` | Vertical sync. |
| `renderer.scale` | `1.0` | Internal render scale, clamped to 0.5–2.0. The scene target is `backbuffer × scale` (logged as `render scale 1.00 (scene target WxH)`); the post pass resamples it to the backbuffer (1.5 = supersampling, 0.75 = performance). |
| `renderer.post.bloom` | `0.55` | Bloom strength of the combined 5-level bloom chain added in the composite pass (0–4). |
| `renderer.post.threshold` | `0.60` | Bright-pass threshold for bloom (0–2); only pixels brighter than this glow. |
| `renderer.post.knee` | `0.20` | Soft-knee width of the bright-pass threshold (0.001–1). |
| `renderer.post.exposure` | `1.0` | Exposure applied before the filmic shoulder tonemap (0.1–4). |
| `renderer.post.vignette` | `0.24` | Screen-edge darkening (0–1). |
| `renderer.post.grain` | `0.012` | Animated film grain amount (0–0.25). |
| `renderer.post.chromaticAberration` | `0.35` | Radial RGB channel offset in scene texels at the screen edge (0–8). |
| `renderer.post.scanlines` | `0.0` | Optional CRT scanline darkening (0–0.5). |
| `renderer.post.saturation` | `1.18` | Luma-preserving colour saturation after tonemapping (0–2, 1 = unchanged). |
| `renderer.post.vibrance` | `0.12` | Extra saturation for low-chroma pixels so pastel/neon surfaces gain colour without clipping (0–1). |
| `renderer.post.contrast` | `0.18` | Subtle smoothstep S-curve contrast around mid-grey (0–1). |
| `renderer.post.sharpen` | `0.35` | Contrast-adaptive sharpen (CAS-style, clamped to local min/max so no halos) (0–1.5, 0 = off). |
| `renderer.post.fxaa` | `true` | Luma-based FXAA in the composite pass. |
| `log.level` | `"info"` | Log level. |

**Gameplay tuning** lives in [`assets/data/gameplay.json`](assets/data/gameplay.json) and is always loaded from the fixed asset paths (it is not overridden by `--config`). It holds ship and weapon tuning, session rules (shared lives, respawn and invulnerability timers), per-archetype enemy tuning (`enemies.drone`, `enemies.weaver`, `enemies.lancer`), the wave script (`wave.clearDelay`, `wave.clearBonus`, `wave.healthScalePerWave`, `wave.formations[]`), the asteroid catalogue (`hazards`), the bonus encounters (`courier`, `supplyRun`) and the optional Sentinel (`features.sentinel`, `sentinel`). Missing keys fall back to built-in defaults; malformed values are rejected with a log message.

## Project structure

```
src/
  core/          logging, config, fixed timestep / wall clock        (no SDL3, no bgfx)
  platform/      SDL3 window + native handle, input translation, audio stream backend
  audio/         procedural sound bank + software mixer              (SDL-free, bgfx-free)
  assets/        CPU-side glTF 2.0 loader (GltfAsset) + vendored cgltf
  renderer/      bgfx device, camera, shaders, textures, sprite batch, text renderer, particles
  input/         player actions, remappable action maps, two-slot input router
  gameplay/      config, player, projectiles, enemies, waves, co-op session, collisions
  localization/  locales, catalog loader/validation, service, text shaping (FreeType/HarfBuzz/FriBidi)
  app/           composition root, event loop, GameScene, DemoScene, procedural textures
shaders/         GLSL shader sources (compiled to committed embedded headers)
assets/          gameplay.json, localization catalogs (en, fa), OFL fonts, glTF models (demo + 3D Raptor)
docs/            architecture, roadmap, decisions, co-op, localization, asset pipeline, screenshots
tests/           GoogleTest suites
tools/           MinGW setup script, shader compiler script, asset generators (demo model, Raptor mesh, lamp maps)
third_party/     vendored cgltf
```

- `src/app/` — `Application` owns SDL, window, renderer, input, localization and audio, and runs `GameScene` (default) or `DemoScene` (`--demo`).
- `src/renderer/` — the only module that includes bgfx; public headers expose plain handles and data types.
- `src/gameplay/` — `GameSession` runs the full simulation (players, projectiles, wave director, enemy AI, collisions) and emits a `GameEvent` queue that the scene turns into particles and sound; it never calls renderer or audio code.
- `docs/` — start with [ARCHITECTURE.md](docs/ARCHITECTURE.md), [ROADMAP.md](docs/ROADMAP.md) and [TECHNICAL_DECISIONS.md](docs/TECHNICAL_DECISIONS.md).

## Testing

```powershell
ctest --preset windows-mingw   # MinGW / MSYS2 UCRT64
ctest --preset windows-debug   # Visual Studio + vcpkg
```

Current suites (214 tests):

| Suite | Tests | Covers |
| --- | :---: | --- |
| `core_tests.cpp` | 9 | config, fixed timestep, wall clock, logging |
| `assets_tests.cpp` | 8 | glTF loading, animation evaluation, simultaneous multi-clip evaluation, emissive/accent channels, material roughness gloss, malformed input |
| `renderer_tests.cpp` | 22 | camera/playfield conventions, mip chain, particles, sprite packing, text density, post defaults and view layout, sprite 3D transform, 3D ship pose, mesh shading params |
| `input_tests.cpp` | 12 | bindings, two-player isolation, deadzone, edges, remapping |
| `gameplay_tests.cpp` | 15 | player tuning, co-op rules, projectiles, score, game over |
| `localization_tests.cpp` | 21 | catalogs, validation, locale switch, shaping and BiDi cases |
| `enemy_tests.cpp` | 17 | formations, enemy AI/fire, collisions, wave flow, co-op stats |
| `audio_tests.cpp` | 5 | sound bank determinism, mixing, voices, volume, clamping |
| `weapon_tests.cpp` | 17 | weapon catalog and volley tables, heat/overheat, pickups, drops, relief, death penalty |
| `hazard_tests.cpp` | 27 | asteroid bands/temperature modifiers, hazard profiles + JSON, spawn director and movement modes, caps, splitting, weapon traits (pierce/splash/chain), contact rules, retirement |
| `courier_tests.cpp` | 34 | campaign chapter mapping, chapter courier stats, `courier`/`supplyRun` JSON, wave-9 eligibility and master switch, path states/travel region, aimed fire and co-op targeting, deadline/arbitration, pierce/splash/chain/contact, escorts, shared rewards, Drift Cache deliveries, hazard limits and drop suppression |
| `sentinel_tests.cpp` | 27 | chapter HP table/caps, config validation and shipped JSON, deployment gates/fallback/limits, stationary and patrol movement, armour arc/weapon multipliers/min damage, burst telegraph/shot budget/venting, elite modifiers, catalog parity |

Visual checks can be automated with `--screenshot <path> [--screenshot-frame <n>] [--locale en|fa]`; the TGA frame can be converted with any image tool.

## Localization

- Catalogs: `assets/localization/en/strings.json` and `assets/localization/fa/strings.json` — flat UTF-8 JSON with validated keys (`[A-Z][A-Z0-9_]*`), placeholder extraction and catalog-drift checks.
- Pipeline: `localization::TextShaper` decodes UTF-8, resolves BiDi embedding levels with FriBidi, splits visual runs by level and font, shapes each run with HarfBuzz, and returns glyphs with visual positions and cluster maps. `renderer::TextRenderer` rasterizes glyphs with FreeType into a mutable glyph atlas and draws them through `SpriteBatch`. The atlas is resolution-aware: sizes are authored as design pixels at the 1080p reference density and re-rasterized to the actual scene-target density (26 px at 1080p → 35 px at 2K → 52 px at 4K, and it follows `renderer.scale` and window resizes), so text keeps its world-space layout while staying pixel-sharp.
- Fonts: `Oxanium` (Latin primary) and `Vazirmatn` (Persian fallback), both SIL OFL 1.1, with license texts in [`assets/fonts/`](assets/fonts/).
- Layout: alignment is direction-relative (`Start`/`Center`/`End`); the HUD mirrors score/lives corners, player rows and hint per direction. Persian text is never manually reversed.
- Runtime: press `L` to switch between English and Persian without restarting; `--locale` or the `locale` config key selects the startup language.

If FreeType, HarfBuzz or FriBidi are not found at configure time, the project still builds and runs, but text rendering is disabled.

## Showcase scene

![Renderer showcase with localized menu sample](docs/screenshots/showcase-demo.png)

`cosmic_wings.exe --demo` runs the Phase 2 showcase: procedural starfield and nebula, two ships with engine particles, an animated glTF model (`assets/models/demo_ship.gltf`, generated by `tools/make_demo_asset.py`) drawn through the mesh renderer, and a localized menu sample. The menu entries are a layout sample, not interactive yet.

## Roadmap

- **Phase 6 — Content and progression:** slice 6a (weapons, power-ups, heat/overheat, drops, relief) is implemented, Phase 6d-2 asteroids (§1 of the hazard design: profiles, movement, splitting, contact, weapon interaction) in TD-032, and the bonus courier + Drift Cache Supply Run (§3/§4.2) in TD-033, and the optional Keldrax Sentry (§4) in TD-034; hazard drops/salvage, Nova Bomb (6b), Wingman pods (6c), boss waves and difficulty tiers are next.
- **Phase 7 — UX and presentation:** main menu and mode selection, settings and control remapping, pause/results/high-score screens, UI animation and polish.
- **Phase 8 — Optimization and release:** profiling and budgets, automated tests and memory checks, packaging, build matrix and release documentation.

Full details and acceptance criteria: [docs/ROADMAP.md](docs/ROADMAP.md).

## Known limitations

- One wave script loops with scaled enemy health; additional waves, boss fights, Nova Bomb (6b) and Wingman pods (6c) arrive in later Phase 6 slices.
- Hazards (TD-032) implement the asteroid section of `docs/HAZARDS_ENCOUNTERS_DESIGN.md`: the ten-profile catalogue is selected by campaign chapter band (waves 1–10 → profile 1, 11–20 → profile 2, … wrapping after chapter 10), standard difficulty multiplier 1.0 (difficulty tiers are not implemented yet), no hazard drops/salvage or guaranteed Fracture Field core, no encounter-specific scripts (`meteor_stream`, `asteroid_field`, Shatterveil overrides/finale), no side-entry warning indicator, and the `ricochet` movement mode exists in the engine/tests but no catalogue profile uses it yet. The `fx_asteroid_cracks_big` overlay is not drawn.
- Bonus encounters (TD-033) implement the courier and Supply Run of the same document on the existing endless wave loop (no 6d-1 campaign director yet): the courier appears at local wave 9 of chapters with authored stats (all but chapter 5), the Drift Cache at chapter 5 or when the 6b Nova Bomb hook has fired; `phase6bEnabled` is false in the shipped config and difficulty scaling is fixed at 1.0. The courier/Drift Cache are not shown in the `--demo` showcase, `HUD_COURIER_CARGO` is defined but not drawn, and the courier's 18 s countdown can overlap the wave row briefly.
- The optional Sentinel (TD-034) is deployed deterministically by chapter from the endless wave loop (no authored wave scripts yet): chapters 1–3 and 5 have none, chapter 4 one stationary, chapter 6 one patrol + stationary, chapters 7–9 two, chapter 10 three; `features.sentinel` is true in shipped config but false in bare defaults. `withdrawRequested` has no script caller, `reflectProjectiles` is parsed but false, `SentinelEnter` is synthesised but not yet triggered, and elite seams are represented by scale/rim rather than a separate overlay.
- Art wiring: all planned SVGs are delivered and reviewed in `assets/art/svg/` (16 base sprites, 16 hazards, 11 Warden, 11 Hive, 44 Stellar Heart, 10 campaign map nodes, plus a presentation/UI pack of 3 parallax background layers, title key art and 10 HUD/loadout icons; 122 files total, all listed in `tools/review_sprite.py`). `tools/rasterize_sprites.py` renders them at 2x canvas into `assets/art/png/` (1024 px hero/boss sprites, 2048x1152 backgrounds and key art, 512 px map nodes, 256 px icons and pickups), and every uploaded texture carries a full mip chain (trilinear filtering). The three enemy sprites are additionally split by `tools/derive_enemy_layers.py` into full-canvas layers (`assets/art/svg/layers/`, 10 derived SVGs) so the runtime can hinge the Drone/Weaver wings at the wing root and rock the head of all three enemies at the neck pivot as rigid cut-out pieces instead of deforming the sprite. Wired into the runtime (with procedural fallbacks): the two Raptor ships (P1 cyan, P2 amber), the three enemy archetypes, player bolts (cyan/amber), enemy eggs (orange/green/purple per archetype), the six pickups, the asteroid hazards (`enemy_asteroid_{big,small,fragment}_1024.png` with additive `fx_asteroid_heat_*` fissure overlays for ember/solar rocks, TD-032), the courier (`enemy_courier_1024.png`, `bolt_courier_128.png`, `fx_courier_cradle_1024.png`, `fx_courier_hull_left/right_1024.png` for the destruction split, TD-033), the Sentinel (`enemy_sentinel_1024.png`, `enemy_sentinel_armor_1024.png`, `fx_sentinel_exposed_1024.png`, `bolt_sentinel_128.png`, TD-034), and the three-layer parallax background (`bg_space_far/mid/near_2048x1152.png`). Bosses, the campaign map, the title key art and the 10 UI icons are not wired yet (their gameplay screens do not exist); the demo scene still uses the procedural starfield and stand-in sprites. Lamp maps for the ships and enemy sprites (`assets/art/png/*_lamps_512.png`, 15 masks derived by `tools/make_lamp_masks.py`) restrict lamp blink and emissive glow to painted indicator lamps, keeping cockpit glass, eyes, beaks and firing tubes dark. The player ship is ONLY the real 3D glTF binary model `assets/models/player_raptor.glb` (19,172 triangles across 84 primitives, 15 PBR materials, baked AO map), built in Blender by `tools/make_raptor_blender.py` directly in engine space: bevelled, layered delta-wing Raptor in the SVG palette with a translucent glass canopy, glowing wing runes, lamps, hollow nozzles and greebles, plus separate emissive FX parts (engine plumes, pod jets, spinning energy rings, wing runes, energy crystal, halos) driven by six looping 2 s clips sampled together; trim, lamp and FX materials follow the player accent (cyan P1 / amber P2). There is no 2D ship sprite or procedural ship fallback any more.
- Presentation: the scene renders into an HDR offscreen target (RGBA16F when the backend supports it, RGBA8 fallback) sized `backbuffer × renderer.scale`. Bloom runs a 5-level 13-tap downsample chain followed by 4 tent-filtered upsample-combine passes into a single wide, smooth glow; the `fs_post` composite applies FXAA (optional), radial chromatic aberration, contrast-adaptive sharpen, exposure + bloom, a filmic shoulder tonemap (linear mids, exponential HDR highlight roll-off), a smoothstep contrast S-curve, saturation + vibrance, vignette, optional scanlines and film grain. Sprites carry per-sprite FX in `fs_sprite` (posterize bands, saturation, bloom-feeding emissive with pulse, alpha-edge neon rim, UV scroll, dissolve with burn edge), and emissive output above 1.0 is preserved by the HDR scene target for the tonemap. Sprites also support a pseudo-3D card transform: the player Raptor banks into lateral movement (up to ~30° roll with pseudo-perspective, hull-curvature diffuse shading, a specular glint and a slight nose yaw), enemies lean into their weave/hover, and bright saturated hull lamps (visor eyes, backpack strips, wing lamps, vents) blink on and off asynchronously and feed the bloom while lit; flat sprites keep the plain 2D path. Enemies are articulated from SVG-derived layers: Drone and Weaver wings hinge around the wing root (mirrored port art for the starboard wing), every enemy head sways on a neck pivot, and the Lancer hull rocks as a rigid gunship; the whole-sprite fallback keeps the rigid hull motion. The player ship is now a real 3D glTF mesh (`MeshRenderer` + `fs_mesh` v2: key light + hemisphere ambient, cel-banded diffuse, gloss Blinn-Phong specular, fresnel rim, per-player accent tint and emissive lamps with pulse/blink) rotated in true 3D by velocity (bank around the forward axis, pitch, nose yaw), while enemies stay layered 2D sprites whose blink/emissive effects are restricted to explicit lamp maps (cockpit glass, eyes, beaks and firing tubes never glow). HUD, title and menu text use a resolution-aware glyph atlas: design sizes at the 1080p reference are re-rasterized to the scene target's density (1080p 26 px, 2K 35 px, 4K 52 px, and 20/39 px at render scale 0.75/1.5), so the HUD keeps the same world-space layout and stays sharp at every resolution.
- Audio output is covered by unit tests and initializes on the default playback device (`audio ready (volume 60%)`), but has not been verified by ear on all hardware; without an audio device the game runs silently.
- `--config` applies to core settings only; gameplay tuning is always read from `assets/data/gameplay.json`.
- The Visual Studio + vcpkg path is configured but unverified; the MinGW/UCRT64 path is the tested one.
- Menus, settings, pause/results screens, control-remapping UI, high-score persistence and persisted locale preference are not implemented yet.
- Hands-on controller testing on physical gamepads is still pending.
- Enemies spawning at the top edge briefly overlap the centered wave label in the HUD.

## Documentation

| Document | Contents |
| --- | --- |
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) | Layers, dependency direction, tick/event flow, audio pipeline, rendering conventions |
| [docs/ROADMAP.md](docs/ROADMAP.md) | Phase-by-phase plan, acceptance criteria and verification status |
| [docs/TECHNICAL_DECISIONS.md](docs/TECHNICAL_DECISIONS.md) | Decision register (TD-001 … TD-034) with rationale, defects and verification logs |
| [docs/WEAPONS_POWERUPS_DESIGN.md](docs/WEAPONS_POWERUPS_DESIGN.md) | Phase 6 weapons, power-ups and progression design (weapons, heat, pickups, 6b/6c plan) |
| [docs/CAMPAIGN_DESIGN.md](docs/CAMPAIGN_DESIGN.md) | Phase 6d-1 campaign design — 10 chapters, 100 waves, boss slots, difficulty tiers, named bonuses, Endless (design accepted, not implemented) |
| [docs/HAZARDS_ENCOUNTERS_DESIGN.md](docs/HAZARDS_ENCOUNTERS_DESIGN.md) | Phase 6d-2 hazard and encounter design — asteroids, hazard profiles, bonus courier, Supply Run, optional Sentinel (asteroids §1 in TD-032, courier/Supply Run §3 in TD-033, Sentinel §4 in TD-034; drops and encounter scripts are not implemented yet) |
| [docs/BOSSES_DESIGN.md](docs/BOSSES_DESIGN.md) | Phase 6d-2 boss framework and three bosses — Varkhul the Iron Warden, The Myrath Broodforge, Aurexion the Stellar Heart; 9 encounters, layered HP, attacks, rewards, HUD, SVG briefs (design accepted, not implemented) |
| [docs/MULTIPLAYER_DESIGN.md](docs/MULTIPLAYER_DESIGN.md) | Local co-op rules and adopted defaults |
| [docs/LOCALIZATION_DESIGN.md](docs/LOCALIZATION_DESIGN.md) | Localization requirements, shaping pipeline and RTL notes |
| [docs/ASSET_PIPELINE.md](docs/ASSET_PIPELINE.md) | Asset sources, shader compilation, glTF pipeline |
| [docs/ART_DIRECTION.md](docs/ART_DIRECTION.md) | Final ship/enemy art brief, palettes, SVG sprite rules, review checklist and review log |
| [docs/PHASE_0_ASSESSMENT.md](docs/PHASE_0_ASSESSMENT.md) | Initial repository and toolchain assessment |
| [tests/README.md](tests/README.md) | Test suite descriptions and how to run them |
| [MASTER_PROMPT.md](MASTER_PROMPT.md) | Original project brief and production requirements |

## Third-party components and assets

| Component | Used for | License |
| --- | --- | --- |
| [SDL3](https://github.com/libsdl-org/SDL) | windowing, input, audio device | zlib |
| [bgfx](https://github.com/bkaradzic/bgfx) / bimg | rendering abstraction, image decoding | BSD-2-Clause |
| [GLM](https://github.com/g-truc/glm) | vector/matrix math | MIT |
| [nlohmann/json](https://github.com/nlohmann/json) | JSON parsing | MIT |
| [GoogleTest](https://github.com/google/googletest) | unit tests (optional) | BSD-3-Clause |
| [cgltf](https://github.com/jkuhlmann/cgltf) | glTF 2.0 loading (vendored in `third_party/`) | MIT |
| [FreeType](https://freetype.org/) | glyph rasterization | FreeType License (FTL) |
| [HarfBuzz](https://github.com/harfbuzz/harfbuzz) | text shaping | MIT |
| [FriBidi](https://github.com/fribidi/fribidi) | Unicode Bidirectional Algorithm | LGPL-2.1 |
| [Oxanium](https://fonts.google.com/specimen/Oxanium) | Latin font (`assets/fonts/`) | SIL OFL 1.1 |
| [Vazirmatn](https://fonts.google.com/specimen/Vazirmatn) | Persian font (`assets/fonts/`) | SIL OFL 1.1 |

All ships, enemies, projectiles, backgrounds, particles, UI layout and sound effects are original and generated procedurally in this repository. No third-party art or audio assets are included.

## License

This repository does not include a `LICENSE` file yet. Until one is added, all rights are reserved by the author. If you plan to share or accept contributions, add a license (for example MIT or Apache-2.0) and update this section.

## Development rule

Do not implement the entire game in one pass. Follow `docs/ROADMAP.md`, build and test after each milestone, and keep the architecture documents current.
