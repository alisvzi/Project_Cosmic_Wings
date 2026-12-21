# Technical Decisions Register

| ID | Decision | Status |
|---|---|---|
| TD-001 | C++20 | Accepted |
| TD-002 | SDL3 for platform/window/input foundation | Accepted |
| TD-003 | bgfx as rendering abstraction | Accepted; integrated and build-verified (MinGW/UCRT64) |
| TD-004 | CMake build system | Accepted |
| TD-005 | Windows-first, portable architecture | Accepted |
| TD-006 | 2.5D visuals with primarily 2D gameplay plane | Accepted |
| TD-007 | Local co-op for up to two players | Accepted |
| TD-008 | Shared camera, no initial split-screen | Accepted |
| TD-009 | Persian RTL and English LTR | Accepted |
| TD-010 | HarfBuzz + FriBidi evaluation for text | Proposed; strategy documented in Phase 0 assessment; integration in Phase 4 |
| TD-011 | Phase 1 verification on the developer host | Resolved — MinGW/UCRT64 path built and tested; see below |
| TD-012 | Phase 2 renderer, camera and asset conventions | Accepted — see below |
| TD-013 | Phase 3 input, player and local co-op session rules | Accepted — see below |
| TD-014 | Phase 4 localization, text shaping and RTL rendering | Accepted — see below |
| TD-015 | Phase 5 cooperative vertical slice (enemies, waves, collisions, events, audio) | Accepted — see below |
| TD-016 | Phase 6a weapons, power-ups and progression (weapon catalog, heat/overheat, Star Core, Weapon Beacon, drops, relief, HUD, sounds) | Accepted — see below |
| TD-017 | Phase 6d-1 campaign design (10 chapters, 100 waves, 9 boss slots, 4 difficulty tiers, 10 named bonuses, Endless) | Accepted as design — see below; not implemented |
| TD-018 | Phase 6d-2 hazards, bonus courier and optional Sentinel design (asteroid family, hazard profiles, Orivyn Relay, Drift Cache, Keldrax Sentry) | Accepted as design — see below; not implemented |
| TD-019 | Phase 6d-2 boss framework and three bosses design (Varkhul the Iron Warden, The Myrath Broodforge, Aurexion the Stellar Heart; 9 encounters, layered HP, 16 attacks, HUD, localisation, SVG briefs) | Accepted as design — see below; not implemented |
| TD-020 | Presentation pipeline step 1: Full HD (1920×1080) default window, resolution presets + desktop fullscreen, internal render scale | Implemented (step 1 of 5) — see below |
| TD-021 | Presentation pipeline step 2: 2x vector sprite rasters (`tools/rasterize_sprites.py`) and mipmapped, trilinearly sampled textures | Implemented (step 2 of 5) — see below |
| TD-022 | Presentation pipeline step 3: offscreen scene target, 5-level bloom chain and `fs_post` composite (FXAA, chromatic aberration, tonemap, vignette, scanlines, grain) | Implemented (step 3 of 5) — see below |

Update this register when a decision changes. Record rationale, alternatives and consequences for significant changes.

## TD-011 — Build toolchain and Phase 1 verification (updated 2026-12-18)

**Original observation:** The machine used to author Phase 0/1 had no Visual Studio C++ toolchain, no CMake, no vcpkg checkout or `VCPKG_ROOT`, and the developer could not install Visual Studio. The Visual Studio + vcpkg preset (`windows-vcpkg`) therefore could not be used on this host.

**Decision:** Keep the CMake + Ninja + GCC build as a first-class, documented, Visual-Studio-free path via the `windows-mingw` / `windows-mingw-release` presets, backed by MSYS2 UCRT64 packages. The `windows-vcpkg` preset remains in `CMakePresets.json` for machines with Visual Studio + vcpkg, but is unverified on this host.

**Toolchain and dependency versions observed (MSYS2 UCRT64 via pacman, 2026-12-18):**

| Component | Version / source |
|---|---|
| CMake (host) | 4.4 (`C:\Program Files\CMake\bin\cmake.exe`) |
| CMake (UCRT64 package) | 4.5.1 (`mingw-w64-ucrt-x86_64-cmake`) |
| Ninja | 1.13.2 (`mingw-w64-ucrt-x86_64-ninja`) |
| GCC / g++ | 16.2.0 (`mingw-w64-ucrt-x86_64-gcc`) |
| SDL3 | 3.4.22 (`mingw-w64-ucrt-x86_64-sdl3`) |
| nlohmann/json | 3.12.0 (`mingw-w64-ucrt-x86_64-nlohmann-json`) |
| GLM | 1.0.3 (`mingw-w64-ucrt-x86_64-glm`; installed, unused by Phase 1 code) |
| GoogleTest | 1.18.0 (`mingw-w64-ucrt-x86_64-gtest`) |
| bgfx | Not packaged in MSYS2; built from source via `bgfx.cmake` cloned to `C:/temp/bgfx.cmake` and added with `add_subdirectory` (`EXCLUDE_FROM_ALL`) |
| git (MSYS2) | 2.56.1 (`git`) |

**Findings from the first real builds:**

1. bgfx is **not** available as an MSYS2 package (`error: target not found: mingw-w64-ucrt-x86_64-bgfx`). Using `pacman -S` with that name aborts the whole transaction; `tools/setup_mingw.cmd` now installs each package separately and clones `bgfx.cmake` instead.
2. Current bgfx master has moved the window binding from `bgfx::PlatformData::nwh` + `Init::resolution` to `Init::swapChain` (`nwh`, `ndt`, `width`, `height`, `flags`), and `bgfx/platform.h` no longer exists (all public API in `<bgfx/bgfx.h>`). `bgfx::reset(flags, &swapChain)` replaces `bgfx::reset(width, height, flags)`. `src/renderer/Renderer.cpp` was updated to this verified API.
3. GCC correctly rejected two latent portability issues that MSVC had not yet been asked to compile: `Log.cpp` parameter shadowing `Log::level()`, and a forward declaration `struct SDL_Event;` conflicting with SDL3's `union SDL_Event` (now `#include <SDL3/SDL_events.h>`).
4. `src/core/Config.cpp` was missing from the `cosmic_core` source list; added.

**Verification results (2026-12-18, `windows-mingw` preset, Debug, GCC 16.2.0):**
- `cmake --preset windows-mingw`: configured successfully (bgfx built as subproject from `C:/temp/bgfx.cmake`).
- `cmake --build --preset windows-mingw`: built `cosmic_wings.exe` and `cosmic_core_tests.exe`.
- `ctest --preset windows-mingw`: **9/9 tests passed** (Config defaults/fallback/JSON round-trip/malformed JSON, FixedTimestep steps/cap/negative delta, WallClock, LogLevel).
- Interactive launch (developer host, NVIDIA GTX 1660 SUPER, Windows 11):
  - `[INFO] [platform] window created 1280x720 (pixels 1280x720)` — SDL3 window created, HWND passed to bgfx via `Init::swapChain.nwh`.
  - bgfx **Version 1.178.9690 (commit 51e597e)** initialised with the **Direct3D 12** backend (auto-selected; D3D11, OpenGL 4.3 and Vulkan also reported as supported). V-sync enabled; back-buffer 1280x720 BGRA8 + D24S8, 2 back buffers.
  - `keyboards detected: 2`, `gamepads detected: 0` logged.
  - Resize events handled live: window dragged/resized through 1282x720, 1282x570, 755x411, 1206x697; `bgfx::reset(flags, &swapChain)` re-created the swap chain each time without error.
  - Esc / window close exited cleanly: `shutting down after 1223 frames` → `bgfx Shutdown complete` → process exited normally.
  - Caveat observed: SDL emits `SDL_EVENT_WINDOW_RESIZED`/`PIXEL_SIZE_CHANGED` twice per resize, so the log prints duplicate `resized to ...` lines; benign but can be coalesced later.
  - Caveat observed: bgfx debug build prints very verbose init diagnostics to stdout; consider quieting the bgfx callback in a later phase.

**Phase 1 acceptance summary:** window opens, SDL3 init/shutdown clean, bgfx initialised on the SDL3 HWND and presents a cleared view, resize/hi-DPI path exercised without crash, input/quit events work, CMake build + tests documented for Windows without Visual Studio. Phase 1 is **verified** on the MinGW/UCRT64 path.

**Still open / follow-up:**
1. Optional: run `windows-mingw-release` preset to verify a Release build.
2. On a machine with Visual Studio 2022 + vcpkg, verify the `windows-vcpkg` preset and the target name exported by the vcpkg `bgfx` port; note that current bgfx master also changed `bgfx::PlatformData::nwh` to `Init::swapChain`, so a pinned/older vcpkg bgfx port may need a compatible shim.
3. High-DPI behaviour on an actual >100% DPI display is still unverified (host is 100% scaling, 1920x1080); the `SDL_GetWindowSizeInPixels` / pixel-size event path is implemented and resize-tested at 1:1.

## TD-012 — Phase 2 renderer, camera and asset conventions

**Coordinate system and camera (`renderer::Camera2D`):**
- World space is right-handed, X right, Y up, Z towards the viewer; gameplay
  is on the z = 0 plane. The canonical playfield is 32 × 18 world units centred
  on the origin. `Camera2D` expands the view on non-16:9 viewports so the full
  playfield always remains visible (no cropping, no fixed letterbox).
- The camera sits `kCameraDistance = 20` units in front of the plane with an
  orthographic projection (near 0.1, far 100). Projection honours
  `bgfx::Caps::homogeneousDepth` so OpenGL-style [-1, 1] and D3D-style [0, 1]
  clip depth both work.
- Screen/pixel coordinates follow the SDL convention (origin top-left, Y down).

**bgfx view layout:**
- View 0 = fullscreen background (clip-space shader, clear colour + depth).
- View 1 = 2.5D world: depth cleared, orthographic view-projection uploaded by
  `Renderer::beginFrame(camera)`. Submission order is background → opaque glTF
  meshes (depth test/write) → alpha sprites → additive particles.
- Gameplay/scene code never includes bgfx; only `src/renderer/*.cpp` does, and
  the public renderer headers expose 16-bit handles instead of bgfx types.

**Shaders:**
- Shader sources are GLSL `.sc` files in `shaders/glsl/`, compiled by bgfx
  `shaderc` into embedded C arrays for dxbc/dxil/glsl/essl/spv/wgsl. Generated
  headers live in `src/renderer/shaders_generated/` and are committed so the
  normal build does not need `shaderc`. `ShaderLibrary` picks the active
  backend's binary via `bgfx::createEmbeddedShader`.
- `SpriteBatch` outputs premultiplied alpha so one fragment shader serves both
  alpha (`ONE, INV_SRC_ALPHA`) and additive (`ONE, ONE`) blending.

**Assets:**
- `cgltf` is vendored under `third_party/cgltf/` (single-header, public domain /
  MIT) with its implementation compiled as `src/assets/cgltf_impl.cpp`.
- `GltfAsset` is a CPU-only loader (meshes, node hierarchy, baseColor material
  factor, LINEAR/STEP/CUBICSPLINE TRS animations). Material textures referenced
  by glTF are flagged (`hasTexture`) but not decoded into the model yet; the
  renderer binds a supplied texture (white for untextured meshes).
- Texture decoding from files uses `bimg` when available (true for the
  `bgfx.cmake` source build); otherwise procedural RGBA8 textures still work.
- The Phase 2 test scene (`app::DemoScene`) combines the procedural starfield
  background, procedural ship/glow textures, a two-ship sprite showcase,
  deterministic additive engine particles and the original animated glTF demo
  model (`assets/models/demo_ship.gltf`). All art is generated or original.

**Verification status — accepted 2026-12-20 (MinGW/UCRT64, `windows-mingw`):**
- `shaderc` was built from `C:/temp/bgfx.cmake` into `build-shaderc/` and `tools/compile_shaders.cmake` generated all 36 embedded shader headers in `src/renderer/shaders_generated/` (dxbc, dxil, glsl, essl, spv, wgsl). Headers are committed so normal builds never need `shaderc`.
- `cmake --preset windows-mingw`, `cmake --build --preset windows-mingw`: OK (GCC 16.2.0, SDL3 3.4.22, bgfx 1.178.9690, D3D12 backend selected at runtime).
- `ctest --preset windows-mingw`: **49/49 passed** (core 9, assets 5, renderer 8, input 12, gameplay 15 — the last two belong to Phase 3, TD-013).
- Runtime: `cosmic_wings.exe` and `cosmic_wings.exe --demo` start, create the 1280×720 window, initialize bgfx D3D12, load shaders and run until killed by the 5 s test timeout (exit 124, no crash). `--demo` log: `loaded demo glTF: assets/models/demo_ship.gltf (1 meshes, 1 animations)`.
- Defects found and fixed during verification:
  1. `renderer::ParticleSystem::emit` mutated the pool cursor inside the spawn loop, so a burst of N particles could spawn fewer than N. Fixed by snapshotting the start index (`const std::uint32_t start = cursor_;` and `index = (start + attempt) % capacity`).
  2. `tools/make_demo_asset.py` computed the triangle base vertex as `len(positions)` instead of `len(positions) // 3`, writing out-of-range indices into `assets/models/demo_ship.gltf` (the loader reported 0 meshes). Fixed and regenerated the asset (36 vertices, 12 triangles, indices 0..35).
  3. `cosmic_core` linked `bimg` but not `bimg_decode`, causing `undefined reference to bimg::imageParse` with the current `bgfx.cmake` split targets. `CMakeLists.txt` now links both when present.
- `Camera2D` aspect expectations in `tests/renderer_tests.cpp` were corrected (4:3 expands to ±16×±12; ultrawide to ±(9·aspect)×±9) — the implementation was right, the original test values were wrong.
- Not yet verified: visual confirmation of the rendered frame on a display (runs were headless/timeout-driven), and the `windows-vcpkg` / Visual Studio path.

## TD-013 — Phase 3 input, player and local co-op session rules

**Layering:** `input` and `gameplay` are plain C++ (no SDL3, no bgfx, no renderer headers). SDL scancodes/buttons/axes are translated only in `platform::InputTranslation`; `app::Application` owns `SDL_Gamepad` objects and feeds the `InputRouter`. `app::GameScene` is the only place that maps gameplay state to renderer submissions.

**Input model (`src/input/`):**
- `PlayerAction` = `Up, Down, Left, Right, Fire, Special`; `PlayerInput` carries an analog `move` vector plus `fire`, `firePressed`, `special`, `specialPressed`.
- `ActionMap` is per player and holds multiple bindings per action: a primary key, optional secondary keys, and gamepad button/axis equivalents. Defaults: P1 = WASD / Space / Left Shift; P2 = Arrows / Enter / Right Shift; both pads use D-pad or left stick, South (A/Cross) to fire, East (B/Circle) for special.
- `InputRouter` supports `kMaxPlayers = 2` slots. Each player samples only their own `ActionMap` and (if assigned) their own gamepad, so keyboard and controller for the same player are OR-ed while players never see each other's devices. Sticks apply a 0.25 deadzone and are rescaled from 0.25–0.95 to 0–1; diagonal movement is normalized. `firePressed`/`specialPressed` are true for exactly one `update()` tick. A gamepad belongs to at most one player; disconnect/reassignment clears ownership and held state. `clearState()` drops held keys/buttons but keeps bindings and gamepad assignments (used on window focus loss).

**Gameplay model (`src/gameplay/`):**
- `GameplayConfig` loads `assets/data/gameplay.json` (tuning for ship speed, fire interval, projectile speed/lifetime/damage, overdrive multiplier/duration/cooldown, shield, invulnerability, lives, respawn delay) and clamps/validates values; missing or malformed file falls back to built-in defaults matching the documented co-op rules.
- `Player` is one shared implementation for all slots: velocity from `PlayerInput::move`, clamped to the 32×18 playfield, health + regenerating shield, `WeaponState` (fire cooldown, overdrive-modified interval and damage), `SpecialState` (overdrive: 3 s duration, 8 s cooldown), `takeDamage`, respawn timing, `isDefeated`, and per-player stats (shots fired, damage dealt, deaths).
- `ProjectilePool` is a fixed-capacity pool with deterministic update/expiry; projectiles carry their owner slot so hits can be credited.
- `GameSession` owns the players and the shared rules adopted from `docs/MULTIPLAYER_DESIGN.md`: shared pool of 3 lives per session, 2.0 s respawn delay, 1.5 s respawn invulnerability, 1.5 s initial invulnerability, shared score plus per-player contribution stats. A destroying hit consumes one shared life; if lives remain the ship respawns after the delay, otherwise it is `Defeated`; the session enters `GameOver` when all active ships are defeated. `update(dt, inputs)` advances players, spawns projectiles and resolves the session; `damagePlayer(slot, amount)` is the single entry point for enemy/future collision damage.

**Scene:** `app::GameScene` draws the procedural background, ship sprites, shield/overdrive halos, additive projectiles, engine trails, muzzle flash and respawn flash; it reads `GameSession` state only. `Application` accepts `--players <1|2>` (also `game.players` in config, clamped 1–2), `--demo` for the Phase 2 showcase and `--config <path>`.

**Verification (2026-12-20, `windows-mingw`):** configure/build OK; `ctest` 49/49 passed including `input_tests.cpp` (12 tests: default bindings, simultaneous keyboard play without cross-talk, key isolation, diagonal normalization, single-frame edges, remapping, secondary bindings, gamepad isolation, deadzone/clamp, keyboard+controller combination, reassignment/disconnect, `clearState` keeps bindings) and `gameplay_tests.cpp` (15 tests: config defaults/JSON overrides, two independent spawns, simultaneous move+fire, playfield clamp, fire-rate cooldown, overdrive boost, shield→health→invulnerability, shared life + respawn, game over rules, projectile expiry/cleanup, shared score + contribution, session reset). Runtime launch logs `loaded gameplay data: assets/data/gameplay.json` and `game scene ready (2 player(s), 3 shared lives)` and runs 5 s without errors. Interactive visual confirmation and hands-on controller testing remain open.

**Known limits / follow-ups for Phase 4+:** no enemy/collision layer yet (damage is applied through `GameSession::damagePlayer`), no on-screen HUD or score/lives text yet (Phase 5), no settings screen for remapping yet (Phase 7) though the `ActionMap` API already supports it, and audio is not present.

## TD-014 — Phase 4 localization, text shaping and RTL rendering

**Layering:** `localization` depends on `core` and the standard library, plus FreeType/HarfBuzz/FriBidi when detected by CMake. It never includes bgfx or SDL3. `renderer::TextRenderer` consumes `localization::TextShaper` and submits glyph quads through `SpriteBatch`; `app` owns the `Localization` service and decides when to switch locale.

**Dependencies and build:**
- Text shaping uses FreeType 2.15.0 (glyph rasterization and font faces), HarfBuzz 15.2.0 (shaping) and FriBidi 1.0.18 (Unicode Bidirectional Algorithm) installed through MSYS2 UCRT64 (`mingw-w64-ucrt-x86_64-freetype`, `-harfbuzz`, `-fribidi`; added to `tools/setup_mingw.cmd` and `vcpkg.json` `"freetype"`).
- `CMakeLists.txt` discovers headers/libraries with `find_path`/`find_library` and defines `COSMIC_WINGS_HAS_TEXT_SHAPING=1` **PUBLIC** on `cosmic_core` when all three are found. Without them the project still builds: `TextShaper` reports `isInitialized() == false` and `TextRenderer` draws nothing (a unit test asserts this fallback).
- Fonts (OFL, committed under `assets/fonts/`): `Oxanium.ttf` (Latin primary, variable) and `Vazirmatn-Regular.ttf` (Persian fallback, variable). Licenses in `assets/fonts/OFL-Oxanium.txt` and `assets/fonts/OFL-Vazirmatn.txt`.

**Catalog format and loader (`src/localization/Catalog.*`):**
- Flat JSON object `{ "KEY": "value" }` in UTF-8; keys must match `[A-Z][A-Z0-9_]*`. The SAX-based loader rejects invalid keys, duplicate keys, non-string values, nested containers and empty values, and leaves the catalog unchanged on failure.
- `extractPlaceholders()` finds `{name}` tokens; `compareCatalogs()` reports missing keys and placeholder drift between a catalog and its fallback.
- `Localization::loadFromDirectory()` loads `assets/localization/<code>/strings.json` for each locale, records load errors/warnings in the log, and `validate()` reports missing keys / placeholder mismatches once at startup.

**Service (`src/localization/Localization.*`):**
- `setLocale()` / `setLocaleFromCode()` switch in memory; `generation()` increments only on an effective switch so callers can detect changes.
- `translate()` resolves active locale → fallback locale → key itself; missing keys are logged once (category `localization`). `format()` substitutes `{name}` placeholders, leaving unknown tokens intact.

**Shaping (`src/localization/TextShaper.*`):**
- FreeType faces are loaded from the font stack; `fontFor()` picks the first font whose `hb_font_get_nominal_glyph()` covers a codepoint.
- FriBidi computes embedding levels and bracket types per paragraph; runs are split by embedding level and font. RTL runs are reversed to logical order before `hb_shape()`, and glyph positions are converted to visual left-to-right x coordinates with `fribidi_reorder_line()` used for visual ordering.
- Cluster values are UTF-8 byte offsets into the original string. ZWNJ/ZWJ/bidi control characters inherit the neighbouring font so Persian joining and ligatures are preserved (e.g. `سلام` shapes to 3 glyphs with a lam-alef ligature).
- `shape()` handles `\n`/`\r\n` line splitting, returns per-line glyphs/width and block width/height/lineHeight/baseDirection, and marks `valid=false` for invalid input (empty font stack, bad pixel size, empty text still valid with zero size).

**Rendering (`src/renderer/TextRenderer.*`, `Texture.*`):**
- Glyph atlas: RGBA8 coverage atlas (white RGB + alpha), shelf-packed, sized from the pixel size (clamped to 2048²), cached by `(fontIndex, glyphId)`.
- Textures created with pixel data are immutable in bgfx, and recreating the atlas mid-frame invalidated earlier draws in the same frame. Added `Texture::createMutableRGBA8()` (nullptr data) and `Texture::updateRGBA8()` (`bgfx::updateTexture2D`, pitch = width×4); the atlas is created once and updated in place only on frames that rasterized new glyphs.
- `TextAlign::{Start, Center, End}` is direction-relative (`Start` = left for LTR / right for RTL). Glyph quads swap V because `SpriteBatch` maps `uvMin` to the quad's bottom edge while the atlas stores rows top-down.
- `SpriteBatch` now uses `bgfx::allocTransientVertexBuffer()` per flush instead of one dynamic vertex buffer updated with `bgfx::update()` multiple times per frame. With the old buffer, only the last update of a frame rendered reliably, so with multiple `begin()/end()` segments (ships, glow, particles, 7 HUD text draws) most geometry vanished. Transient buffers are per-frame and let any number of batches coexist in one frame.

**Runtime and verification hooks:**
- `--locale <en|fa>` and config key `locale` select the startup locale; pressing `L` toggles En↔Fa at runtime without restart (log line `locale=<code> (<ltr|rtl>)`).
- `--screenshot <path>` requests `bgfx::requestScreenShot()` at frame 30 and exits at frame 40, writing `<path>.tga`; used for deterministic in-app captures.
- `app::AssetPaths` resolves `assets/...` from the working directory, `../`, or `../../` so the executable works from the repo root or `build-mingw/`.
- `GameScene` HUD and `DemoScene` menu render from keys only: score, wave, lives, player labels (+ overdrive state), locale hint + language name, and the menu entries. The mixed-script sample line (`HUD_SAMPLE_MIXED`) is drawn in the `DemoScene` menu only; the in-game HUD shows real gameplay values (Phase 5 removed the sample line from `GameScene` so the gameplay HUD no longer displays a placeholder score). HUD corners mirror per direction; the demo menu block is anchored at the logical start edge (right for RTL) and aligned inward so nothing runs off-screen.

**Defects found and fixed during verification:**
1. UTF-8 decoder in `TextShaper` treated single-byte ASCII as invalid (`len > 1` guard) — fixed; this had made every Latin codepoint decode as U+FFFD.
2. `SpriteBatch` dynamic vertex buffer was updated multiple times per frame (only the last batch survived) — switched to per-flush transient vertex buffers (above).
3. Glyph atlas texture was destroyed/recreated whenever a new glyph appeared, invalidating already-submitted draws in the same frame — switched to a mutable texture updated in place.
4. Glyph quads rendered upside-down due to the V-axis convention — V coordinates swapped.
5. Bottom HUD row was anchored by its top edge below the viewport and clipped — anchored one line height above the bottom margin.
6. Persian demo menu used `End` alignment at the right-edge anchor and ran off-screen — switched to `Start` (logical start) at the right anchor.

**Verification (2026-12-20, `windows-mingw`):** configure/build OK; `ctest --preset windows-mingw` passes **70/70**, including `tests/localization_tests.cpp` (21 active tests: locale codes/parsing, key validation, placeholder extraction, malformed catalog rejection with output untouched, catalog drift comparison, shipped catalogs load/validate clean, runtime switching + generation, fallback/missing recording, formatting, validation drift detection, both-script coverage, shaper input rejection, font stack/fallback selection, Latin shaping order, Persian contextual joining + fallback font, mixed Persian/Latin/digit BiDi reordering, punctuation/numbers, multi-line + CRLF metrics, glyph rasterization, and the no-shaping fallback test). In-app screenshots via `--screenshot` verified upright, correctly shaped and directionally laid-out text in `--locale en` and `--locale fa` for both the game HUD and the demo menu (including `امتیاز 1,250 — Cosmic Wings • موج 3 (Wave 3)` and `Cosmic Wings — Score 1,250 • 3 موج (Wave 3)`).

**Known limits / follow-ups:** locale preference is not persisted to disk yet (config key is read at startup only); pluralization is not implemented (catalogs use explicit keys); the glyph atlas is fixed-size with a warning-and-skip policy if full; no kerning/ligature cache beyond HarfBuzz defaults; the `windows-vcpkg` path remains untested; text rendering requires the three shaping libraries to be present at configure time for glyph output (otherwise the fallback path draws no text).

## TD-015 — Phase 5 cooperative vertical slice

**Layering:** `gameplay` remains plain C++ (depends on `input/InputTypes`, GLM and the standard library; no SDL3, bgfx, renderer or audio headers). `audio` is a standalone SDL-free module (standard library only). `platform::SdlAudio` is the only SDL3 audio boundary and pulls from an `audio::AudioMixer`. `app::GameScene` is the only place that turns simulation state and events into renderer submissions, particles and sound requests. Gameplay never plays sounds or draws anything itself.

**Enemy model (`src/gameplay/Enemy.*`):**
- `EnemyArchetype { Drone, Weaver, Lancer }` (`kEnemyArchetypeCount = 3`). Per-archetype tuning lives in `GameplayConfig::enemies` (`EnemyTunings`, `EnemyTuning`: health, speed, radius, score, fireInterval, projectileSpeed, projectileDamage, swayAmplitude, swayFrequency) and is mirrored in the `enemies` section of `assets/data/gameplay.json`; `defaultEnemyTuning()` provides the same values when no data file is loaded.
- Defaults: Drone 20 HP, speed 2.1, radius 0.55, 100 pts, fires every 2.4 s straight down (8.0 speed, 10 damage); Weaver 30 HP, speed 2.6, 150 pts, fires every 1.9 s a single aimed shot at the nearest active player (9.5 speed, 12 damage) and adds its own sinusoidal weave (`swayAmplitude` 2.2, `swayFrequency` 2.0); Lancer 90 HP, speed 1.2, radius 0.8, 300 pts, fires every 2.8 s a 3-way spread (±0.26 rad around the aim vector, 9.0 speed, 15 damage).
- An enemy's position is recomputed each tick from its formation anchor plus its slot offset plus the individual weave, so formations stay coherent while Weavers drift. Enemies fire only inside the playfield bounds (`y < half.y + 0.6` and `y > -half.y + 1.0`) and start with a staggered initial cooldown (`fireInterval * (0.45 + 0.12 * (slot % 5))`). Enemies leaving the bottom despawn without awarding score.
- `EnemyPool` and `EnemyShotPool` are fixed-capacity pools (128 each by default, `enemyPoolCapacity` / `enemyShotPoolCapacity` in config) with cursor-based reuse; `spawn()` returns the slot index or -1 when full.

**Wave director (`src/gameplay/Wave.*`, `GameSession`):**
- `FormationShape { Line, V, Arc }`; `formationOffsets(shape, count, spacing)` returns slot offsets relative to the formation anchor (Line centred; V with the leader at the apex and pairs alternating ±x, y = pair * step * 0.72; Arc y = -0.14 x²). `FormationSpec` carries time, archetype, shape, count, origin, spacing and weave overrides; `WaveConfig` carries the formation script plus `clearDelay`, `clearBonus` and `healthScalePerWave`.
- Default script (mirrored in `assets/data/gameplay.json`): V of 5 Drones at 0.8 s from (0, 10.5) spacing 1.7; line of 4 Weavers at 4.5 s from (-6, 10.5) spacing 2.4; arc of 3 Lancers at 8.5 s from (5.5, 10.5) spacing 2.6. `clearDelay` 2.5 s, `clearBonus` 250, `healthScalePerWave` 0.15.
- `WaveState { Spawning, Clearing, Intermission }`: formations are released at their scheduled time (up to `kMaxFormations = 16` live formations per wave); once every formation has spawned the director waits for the playfield to empty, then awards the clear bonus (unattributed: `playerIndex = -1`), enters `Intermission` for `clearDelay` and starts the next wave. Enemy health scales as `1 + healthScalePerWave * (wave - 1)`; the single script loops with that scaling.
- Config parsing rejects malformed types and clamps ranges (non-negative times, counts ≥ 1, positive spacing, etc.), keeping defaults on missing keys.

**Collisions and scoring (`GameSession::resolveCollisions`):**
- Player projectile vs enemy: damage is applied (overdrive multiplier already baked into the projectile), `hitFlash` is set, the shot is retired; when health reaches zero the enemy is destroyed, the owning player is credited with the score and `damageDealt`, and `EnemyDestroyed` is emitted. `EnemyHit` is emitted for non-lethal hits.
- Enemy shot vs player: the shot is retired and `damagePlayer(slot, shot.damage)` is applied (shield → health → life). Enemy body vs player: the enemy is destroyed without score and the player takes `enemyCollisionDamage` (30 by default).
- Invulnerable ships (initial spawn, respawn) ignore shots and body collisions without consuming the enemy or the shot. `damagePlayer` ignores non-alive and invulnerable ships and emits `PlayerHit`, `PlayerDestroyed` and `GameOver` events.
- `GameOver` freezes wave simulation and enemy updates while the session stays in `SessionState::GameOver`.

**Events (`GameEvent`):** `GameEventType { PlayerShot, EnemyShot, EnemyHit, EnemyDestroyed, PlayerHit, PlayerDestroyed, WaveStarted, WaveCompleted, GameOver }`; `GameEvent { type, position, playerIndex, value, archetype }`. `value` = score for `EnemyDestroyed`, damage for hit events, wave number for `WaveStarted`, clear bonus for `WaveCompleted` (`playerIndex = -1`); `archetype` = `EnemyArchetype` for enemy events. `GameSession::events()` returns the list since the last `clearEvents()`; `GameScene::update()` drains it after the tick.

**Audio (`src/audio/Audio.*`, `src/platform/SdlAudio.*`):**
- `SoundEffect { PlayerShot, EnemyShot, EnemyHit, EnemyDestroyed, PlayerHit, PlayerDestroyed, WaveStart, WaveClear, GameOver }`. `SoundBank::generate(sampleRate)` synthesizes every effect once (deterministic LCG noise plus sine/square/triangle/saw tones with decay envelopes) into mono float buffers in [-1, 1]; no audio assets are shipped.
- `AudioMixer` is a mutex-protected software mixer: `initialize(sampleRate, maxVoices = 16)`, `play(effect, gain)` (oldest voice recycled when full; ignored when uninitialized), `mix(stereoOut, frames)` (interleaved stereo S16, real-time safe, no allocations), `setMasterVolume`, `stopAll`, `activeVoices`, `shutdown`.
- `platform::SdlAudio` initializes SDL audio, opens an `SDL_AudioStream` (44.1 kHz, stereo, S16) on the default playback device and pulls from the mixer in `streamCallback`. Failures are non-fatal and logged as warnings. `Application` reads `audio.enabled` (default true) and `audio.volume` (default 60, clamped 0–100) from the config; log line `audio ready (volume N%)`.
- Event → sound/gain mapping in `GameScene::processSessionEvents()`: PlayerShot 0.5, EnemyShot 0.4, EnemyHit 0.5, EnemyDestroyed 0.65 (Lancer 0.8), PlayerHit 0.7, PlayerDestroyed 0.85, WaveStart 0.6, WaveClear 0.7, GameOver 0.8. The same handler emits particle bursts (enemy destruction uses the archetype colour and a larger burst for Lancers; player destruction uses the player's colour).

**Presentation (`app::ProceduralTextures`, `app::GameScene`):**
- `ProceduralTextures` gained `EnemyShape { Drone, Weaver, Lancer }` and `makeEnemyTexture(shape, w, h)` via a shared `bakeTexture` helper: Drone = orange inverted dart with a yellow core; Weaver = green narrow fuselage with swept wings; Lancer = purple heavy hexagonal hull with side pods and an orange core. Textures are 96×96 and drawn grouped per archetype.
- `GameScene` draws enemies (with additive hit-flash glow when `hitFlash > 0`), enemy shots (orange bolts) and player/enemy particles; HUD wave number comes from `session_.wave()`, each player row shows `HUD_HP` / `HUD_SHIELD` / `HUD_OVERDRIVE` or `HUD_RESPAWN {seconds}` / `HUD_DEFEATED`; during `Intermission` the centered `WAVE_CLEAR` title and `WAVE_CLEAR_BONUS {points}` line are drawn; `GAME_OVER` is drawn when the session ends.
- New catalog keys in both `en` and `fa`: `HUD_HP`, `HUD_SHIELD`, `HUD_RESPAWN`, `HUD_DEFEATED`, `WAVE_CLEAR`, `WAVE_CLEAR_BONUS`. The Persian bonus line is phrased `امتیاز جایزه: {points}` (leading `+` in an RTL paragraph is a BiDi neutral and would visually attach to the wrong side of the number).

**Runtime hooks:** `--screenshot-frame <n>` (default 30, clamped 1–1,000,000) selects the frame captured by `--screenshot`; the process exits 10 frames later. This is how the later gameplay frames (e.g. Weavers at ~4.5 s, Lancers at ~8.5 s) were captured.

**Defects found and fixed during verification:**
1. `SdlAudio.cpp` used `SDL_INIT_AUDIO`, `SDL_InitSubSystem`, `SDL_QuitSubSystem` without including `<SDL3/SDL_init.h>` — added.
2. `WaveCompleted` initially carried the wave number in `value` and the bonus in `archetype`, so the bonus was read as 1 — the event now carries `value = clearBonus`, `playerIndex = -1`, `archetype = 0`.
3. `PlayerProjectileDamagesDestroysEnemyAndAwardsScore` saw a score of 350 instead of 100 because destroying the only enemy also cleared the wave and added the 250 clear bonus — that test config now sets `clearBonus = 0` with a 5 s `clearDelay`, and the wave-completion test sets `clearBonus = 250` explicitly.
4. `WeaverWeavesAndFiresAimedAtNearestPlayer` broke out of its frame loop at the first aimed shot (observed weave range 0.048) — the loop now runs all frames and checks the full x range.
5. The wave-clear banner drew the bonus line at y = 0.7 while the 54 px title anchored at y = 1.9 extends to ≈ 0.3 world units, overlapping the title; the bonus is now placed one title line height below the title anchor (`titleText_.shaper().lineHeight() / pixelsPerWorldUnit`).
6. The Persian bonus string `+{points} امتیاز جایزه` rendered with the `+` at the far right (`250+`) because a leading `+` (bidi class ES) is resolved to the paragraph direction in an RTL line — this is correct UBA behaviour, not a shaper bug; the Persian catalog now uses `امتیاز جایزه: {points}`.

**Verification (2026-12-20, `windows-mingw`):** configure/build OK; `ctest --preset windows-mingw` passes **92/92** (core 9, assets 5, renderer 8, input 12, gameplay 15, localization 21, enemy 17, audio 5). `tests/enemy_tests.cpp` covers formation offsets for all shapes, config defaults/JSON loading, scheduled spawning, Drone straight fire, Weaver weave + aimed fire at the nearest active player, Lancer 3-way spread, player-shot damage/destruction/score, enemy-shot hit + retirement, invulnerability against shots and body collisions, ram damage without score, wave completion + bonus + next-wave health scaling, single-player wave completion, two-player independent contribution tracking, bottom despawn without score, game-over freeze/events, and pool capacity/slot reuse. `tests/audio_tests.cpp` covers deterministic audible buffers for every effect, play/mix/retire, master volume, polyphony recycling, invalid input handling, output clamping and uninitialized safety. In-app screenshots verified: Drones (V formation), Weavers (line), Lancers (arc, entering), enemy bolts damaging each player independently (HUD shows different HP/SH per player), single-player HUD, the localized wave-clear banner in `en` and `fa`, and RTL HUD ordering.

**Known limits / follow-ups:** audio output has not been verified by ear on a physical device (the mixer is unit-tested and `audio ready (volume 60%)` is logged, but no one listened); `--config` feeds only `core::Config` (locale/window/audio) and does **not** override `assets/data/gameplay.json`, which is always loaded from the fixed asset paths; only one wave script loops (no wave variety, no bosses, no power-ups yet — Phase 6); enemies spawn at the top edge behind the centered `Wave 1` HUD text (minor overlap); no pause/results/high-score persistence yet (Phase 7); the `windows-vcpkg` path remains untested.

## TD-016 — Phase 6a weapons, power-ups and progression

**Scope:** turn the single fixed gun of Phase 5 into the arcade weapon/power-up loop: five original weapons with per-level volley tables, per-player heat/overheat, Star Core and Weapon Beacon drops, a per-wave drop budget, owner-only relief drops, the death penalty and the "Full Power!" bonus. Design and CI research summary: `docs/WEAPONS_POWERUPS_DESIGN.md`. Slices 6b (Nova Salvage → Nova Bomb), 6c (Wingman pods), 6d (boss waves, bonus scoring, difficulty tiers) and 6e (pickup SVG art) are designed/planned but not implemented in this slice.

**Layering:** unchanged. `gameplay` stays plain C++ (GLM + standard library; no SDL3, bgfx, renderer or audio headers). The new `gameplay/Weapon.*` and `gameplay/Pickup.*` modules are pure simulation; `app::GameScene` remains the only place that turns pickups, volleys and events into sprites, particles and sounds.

**Weapon model (`src/gameplay/Weapon.*`):**
- `WeaponType { PulseRepeater, NovaScatter, PrismLance, CinderMortar, ArcCoil }` (`kWeaponCount = 5`); `ShotVisual { Bolt, Heavy, Lance, Mortar, Arc }` is presentation-only and travels in the simulation so events/renderer can pick an effect.
- `ShotSpec { offsetX, offsetY, angleDeg, speedScale, damageScale, radiusScale, pierce, splashRadius, splashDamageScale, chainCount, chainRange, chainDamageScale, visual }`; `WeaponLevel { shots }`; `WeaponDef { type, id, nameKey, accent, box, ribbon, baseDamage, fireInterval, projectileSpeed, projectileRadius, projectileLifetime, heatPerShot, giftScore, splashDamageScale, chainDamageScale, levels }`; `WeaponCatalog { defs, starter, maxLevel = 10 }` with `defaultWeaponCatalog()`, `defaultWeaponDef()`, `weaponId()`, `weaponNameKey()`, `parseWeaponType()`, `parseShotVisual()`.
- Every weapon has `maxLevel + 1 = 11` explicit levels; the JSON parser normalises each weapon to exactly `maxLevel + 1` levels (pad with the last or truncate) and clamps all values. Built-in defaults in `Weapon.cpp` match `assets/data/gameplay.json` (`weapons` section) so the game runs without data files (same policy as TD-013).
- Defaults: **Pulse Repeater** (starter) dmg 10, interval 0.16 s, speed 26, heat 0.035, gift 1,000, accent `#96E1FF`, box `#1C4A66`, ribbon `#D6F4FF`; **Nova Scatter** 8 / 0.34 / 24 / 0.070 / 1,000, `#FFD24A` / `#6A4A12` / `#FFE9A8`; **Prism Lance** 26 / 0.42 / 34 / 0.120 / 1,200, `#FF6BD6` / `#5C1E4C` / `#FFB3EC`; **Cinder Mortar** 18 / 0.55 / 20 / 0.160 / 1,200, `#FF6A4A` / `#5E1E14` / `#FFB39E`; **Arc Coil** 12 / 0.22 / 22 / 0.060 / 1,200, `#5CF2C8` / `#125248` / `#B8FFEE`. Default splash/chain damage fractions 0.6.
- Every level changes the **firing pattern** (outlet count, angles, pellet count, pierce, splash radius, chain count/range, a heavy shot at level 10), never only the damage number — the key feel of the reference model, with original names, palettes and numbers.

**Pickups (`src/gameplay/Pickup.*`):**
- `PickupType { StarCore, WeaponBeacon }`. `PickupTuning` mirrors the `pickups` JSON section: `dropChance` 0.10, `maxDropsPerWave` 2, `coreChance` 0.5 (max 1 Star Core per wave, fixed rule), `fallSpeed` 2.6, `swayAmplitude` 0.9, `swayFrequency` 1.3, `pickupRadius` 0.62, `lifetime` 14 s, `coreScoreBase` 500, `coreScorePerLevel` 100, `maxPowerBonus` 5,000, `giftScore` 1,000, `pickupPoolCapacity` 32, `deathPenaltyHighThreshold` 0.5, `deathPenaltyHighLoss` 3, and the relief-drop fields (`charityBaseLevel` 0, `charityPerWave` 1, `charityBatch` 6, `charityFallSpeed` 2.2, `charitySpawnSpread` 12, `charityStartHeight` 10.5, `charityRowSpacing` 1.6).
- `Pickup { type, weapon, position, radius, age, lifetime, fallSpeed, swayAmplitude, swayFrequency, phase, owner, fromCharity, alive }`; `PickupPool` is a fixed-capacity pool (`spawn`, `retire`, `update(dt, halfExtents)`) with no allocations in the update path; pickups fall and sway, despawn below the playfield or after their lifetime without score or penalty, and a pickup is collected when its radius overlaps a living player's ship radius (an `owner >= 0` relief drop ignores every other player).

**Player and session rules (`Player.*`, `GameSession.*`):**
- `Player` gains `WeaponState { type, level, damage, fireInterval, projectileSpeed }`, `heat` (0–1), overheat lockout (`overheatDuration` 3 s, cooling `heatCoolPerSecond` 0.10 / s), `equipWeapon`, `upgradeWeapon`, `applyDeathPenalty`, `resetHeat`; `canFire()` is false while overheated.
- **Star Core:** +1 power level of the current weapon (cap 10), resets heat and cancels an overheat lockout, score `500 + 100 × new level`, emits `PickupCollected` (+ `PowerUpgraded` if the level rose); first time a player reaches level 10 in a session awards `maxPowerBonus` (5,000) once and emits `MaxPowerReached`.
- **Weapon Beacon:** same weapon equipped → identical to a Star Core but scored with the weapon's `giftScore`; otherwise swaps the weapon in at level 0, resets heat, scores `giftScore`, emits `WeaponChanged`.
- **Overheat:** the shot that pushes `heat` to 1.0 still fires, then the weapon locks out for 3 s and `PlayerOverheated` is emitted; when the lockout ends heat resets to 0. Any pickup resets heat and cancels the lockout. Overdrive still obeys `canFire()`, so it cannot bypass an overheat lockout.
- **Death penalty:** on ship loss, level > 5 → lose 3 levels, otherwise `floor(level / 2)`; the weapon itself is kept.
- **Drops:** rolled only for enemies destroyed by player fire (not ramming), while the wave budget remains (max 2 drops, max 1 Star Core). **Relief drops:** at wave start a player below `min(10, 1 × (wave − 1))` receives 6 owner-only Star Cores falling slower and spread across the top of the playfield.
- **Volley traits:** `pierce` (enemies a shot passes through before retiring), `splashRadius` + `splashDamageScale` (impact damage to other enemies in radius), `chainCount` + `chainRange` + `chainDamageScale` (arcs to nearest un-hit enemies on impact), tracked through `ProjectilePool` traits (`pierce`, `splashRadius`, `chainCount`, `visual`, `hitMask`).
- **Co-op:** weapon, power level, heat and Full Power bonus are per player; shared score receives every pickup's points credited to the collecting player's contribution; normal cores/beacons can be grabbed by either player — the fairness lever is the per-player relief drop (documented in `docs/WEAPONS_POWERUPS_DESIGN.md` §2.5).

**Events, audio, HUD, localisation:**
- New `GameEventType` values: `PickupCollected` (`value` = score, `archetype` = `PickupType`), `WeaponChanged` (`value` = `WeaponType`, `archetype` = new level), `PowerUpgraded` (`value` = new level, `archetype` = `WeaponType`), `MaxPowerReached` (`value` = bonus, `archetype` = `WeaponType`), `PlayerOverheated`, `ProjectileBurst` (`value` = splash radius × 100, `archetype` = shot `visual`).
- Two new synthesised sounds in `audio::SoundBank`: `Pickup` (bright two-note chime) and `Overheat` (short descending buzz); `GameScene::processSessionEvents()` maps pickup/overheat/weapon events to sounds and particle bursts.
- HUD row 3 per player: `WEAPON_<ID>` + `HUD_POWER` (`{level}/{max}`), with `HUD_OVERHEAT` appended while locked out. New keys in both `en` and `fa`: `WEAPON_PULSE_REPEATER`, `WEAPON_NOVA_SCATTER`, `WEAPON_PRISM_LANCE`, `WEAPON_CINDER_MORTAR`, `WEAPON_ARC_COIL`, `HUD_POWER`, `HUD_OVERHEAT`, `PICKUP_STAR_CORE`, `PICKUP_WEAPON_BEACON`, `BONUS_FIREPOWER`, `BONUS_WEAPON_SWITCH`, `BONUS_FULL_POWER`, `BONUS_RELIEF`.
- Until the pickup SVGs arrive (6e), `GameScene` draws procedural stand-ins from `ProceduralTextures` (`makePickupTexture`): a glowing orb with orbiting motes for Star Cores and a tinted crate + ribbon for beacons (beacon spin, colour-coded per weapon from `WeaponDef::box`/`ribbon`/`accent`).

**Rationale and alternatives considered:**
- *Data-driven with built-in defaults* (chosen) vs. hard-coded tables: keeps balance in `gameplay.json` while the game still runs from a partial asset set.
- *Explicit per-level volley tables* (chosen) vs. procedural pattern formulas: every upgrade is reviewable in data and tests; the cost is a larger JSON section (165 added lines).
- *Own fiction* ("salvage from the aliens": Star Core, Weapon Beacon, Relief drop) vs. borrowing the reference game's names/art: required by `MASTER_PROMPT.md`; only the system design is reused.
- *Owner-only relief drops as the only restricted pickup* (chosen) vs. per-player ownership of all drops: keeps co-op pickup sharing and "stealing" like the reference game, while still guaranteeing an under-powered player a recovery path.
- *Overdrive stays bound to `canFire()`* (chosen) vs. letting the special bypass heat: overheat stays a real constraint; overdrive simply heats faster.
- *Defer 6b/6c* (chosen) vs. implementing everything in one slice: keeps 6a reviewable and testable.

**Verification (2026-12-21, `windows-mingw`, GCC 16.2.0):** `cmake --build --preset windows-mingw --target cosmic_core_tests` OK (no work to do — build up to date); `./build-mingw/cosmic_core_tests.exe --gtest_brief=1` → **109 tests from 23 test suites ran, 109 PASSED** (92 prior + 17 new in `tests/weapon_tests.cpp` covering the weapon catalog defaults/JSON parsing/clamping, volley tables per level, heat and overheat lockout/reset, Star Core upgrade and score, max-level "Full Power!" bonus once per player, Weapon Beacon switch vs. same-weapon upgrade, drop budget, relief drops owner-only, death penalty, splash/chain/pierce traits, co-op independence). Not verified in this slice: interactive play-through / screenshot of the new pickup loop in the running game, and the procedural stand-in sprites by eye.

**Known limits / follow-ups:** all six pickup sprites are delivered, accepted (see `docs/ART_DIRECTION.md` §5) and wired as `assets/art/png/pickup_*_64.png`: `pickup_star_core_64.png` (untinted, baked motes replace the procedural orbiting dots) and one `pickup_beacon_<weapon>_64.png` per weapon (drawn untinted, spun at 1.8 world units; `GameScene` keeps `std::array<Texture, kWeaponCount> pickupBeaconTextures_` with per-weapon `pickupBeaconArt_` flags). Missing or broken PNGs fall back to the procedural orb / crate + ribbon stand-ins per asset; verified by launch log listing all six `loaded sprite art: ...` lines, tests still 109/109; Nova Salvage → Nova Bomb (6b) and Wingman pods (6c) are designed but not implemented; boss waves, multi-kill/no-pickup/clean-sweep bonuses and difficulty tiers (6d) are planned; bonus events are emitted and scored but the banner UI is Phase 7; the `windows-vcpkg` path remains untested.

## TD-017 — Phase 6d-1 campaign, chapters and wave architecture (design accepted)

**Scope:** design decision only. The external text model (ChatGPT) delivered "Document #1 — Phase 6d-1 Campaign, Chapters and Wave Architecture"; the full text is stored in `docs/CAMPAIGN_DESIGN.md` (§1–§9 verbatim apart from heading levels, §10 local review notes). No source file, data file or test changed in this step; the code remains at Phase 6a + 6e (109/109).

**What the design fixes:**
- **Topology:** 10 original chapters — Vesper Reach, Nymora, Kharos Drift, Velith Crown, The Shatterveil, Ossyra, Theryn Forge, Elaris Scar, Caelith Gate, Aurevex — 100 numbered waves (10 per chapter), 9 boss slots (`warden` rev 1–4 in chapters 1/2/3/7, `hive` rev 1–4 in chapters 4/6/8/9, `final` rev 1 in chapter 10), The Shatterveil (chapter 5) hazard-only with no boss; global wave numbers derived from chapter order.
- **Wave architecture:** 10-wave chapter template (Arrival, Crosscurrent, Iron Formation, Meteor Passage, Convergence, Broken Orbit, Vanguard, Fracture Field, Intercept, Stronghold), 15 wave archetypes, 16 reusable formations, elite modifier (HP 1.75×, score 2.0×), courier → supply-run fallback when a Nova Bomb was used in the chapter, optional Hidden Signal secret encounters (disabled by default).
- **Data model:** `campaign` section in `assets/data/gameplay.json` plus identical built-in defaults (same policy as TD-013/TD-016), validation rules, operating budgets 64 enemies / 104 enemy shots inside the existing 128/128 pools.
- **Progression:** director state machine (CampaignIntro … GameOver), 2.5 s wave intermission, 7 s chapter-clear warp, chapter-clear score 5,000 + 500 × (chapter − 1), campaign-completion bonus 50,000, Endless mode with capped scaling per cycle.
- **Balance:** chapter HP multiplier 1.00 → 2.22, local-wave HP factor `1 + 0.012 × (wave − 1)`, chapter fire rate `1 + 0.035 × (chapter − 1)`, difficulty tiers Drift / Standard / Tempest / Eclipse, co-op multipliers (ordinary HP 1.18×, population 1.25×, fire rate 1.06×, boss HP 1.55×), fairness caps (fire rate 1.95×, projectile speed 1.30×, movement 1.45×, hazard density 1.80×), per-chapter relief target table replacing `min(10, wave − 1)`.
- **Scoring:** 10 named bonuses (Flash Cascade, Silent Cargo, Perfect Orbit, Lightbreak, Precision Burn, Untouched Sky, Sealed Nova, Twin Horizon, Cold Reactor, Faultbreaker) with exact qualification rules, score attribution, difficulty/Endless multipliers applied once.
- **Presentation:** 20 new campaign event types, 14 synthesised sounds, top-centre chapter/wave HUD, banner art direction, 10 campaign-map SVG briefs (256×256), 85–170 new `en`/`fa` keys.

**Review (2026-12-21, against commit `de9c6ee`):** accepted as design. Numeric claims checked against the code hold: base HP 20/30/90 reproduce the §5.2 table exactly (chapter 10 wave 7 = 48/71/214); the opening wave equals `defaultWaveConfig()` (5-Drone V, 4-Weaver line, 3-Lancer arc); 250 clear bonus, 2.5 s clear delay, 10% drop chance, 2 drops per wave, 3 shared lives and 128/128 pools all match; the relief target really is `min(10, wave − 1)`, so the document's premise is correct. Twelve name/contract conflicts were found and resolved in `docs/CAMPAIGN_DESIGN.md` §10.2 (C1–C12). The two that touch existing contracts: `HUD_WAVE` already exists with placeholder `{number}` (used at `GameScene.cpp:967`) → keep it and add `HUD_WAVE_PROGRESS`; `WaveCompleted` already exists with `value` = clear bonus → it stays the single wave-clear event and the proposed `WaveCleared` is dropped. `GameEvent::archetype` is an `int`, so the document's string references (chapter/wave/formation/difficulty/secret ids) become stable numeric ids in the event payload. `BONUS_*` is already the pickup-toast prefix, so the named-bonus family should use `SCORE_*`. Open questions (§9.4) answered as recommendations in §10.4: no mid-campaign checkpoints in the first release, sequential Tempest/Eclipse unlocks, secret encounters built as extension points and enabled later.

**Rationale:** a finite 100-wave campaign replaces the endless single-wave loop and gives bosses, hazards and difficulty tiers a frame; data-driven definitions with built-in defaults keep the game runnable from a partial asset set; the slice order 6d-1A…F keeps each step testable and lets 6d-2 (hazards, courier, Sentinel, bosses) plug into a stable director.

**Known limits / follow-ups:** nothing implemented yet. Boss ids (`warden`, `hive`, `final`) and the `meteor_stream` / `asteroid_field` / `courier` / `supply_run` archetypes do not exist in code (`EnemyArchetype { Drone, Weaver, Lancer }` only) — they are 6d-2 content; 6d-1 ships the slots, ids and validator, and `CampaignRejectsMissingRequiredBoss` is written against the validator. 6b (Nova Bomb) and 6c (Wingman) remain optional hooks. The 10 campaign-map SVGs are an art deliverable for the external SVG model through the same pipeline as 6e (`tools/review_sprite.py`, 64 px PNG).

## TD-018 — Phase 6d-2 hazards, bonus courier and optional Sentinel (design accepted)

**Scope:** design decision only. The external text model (ChatGPT) delivered "Document #2 — Asteroids, the bonus courier and optional Sentinel bot" in two parts (the first paste ended mid-sentence in §9.3 B; §9.3 B–E and §10 arrived in a follow-up paste); the complete text is stored in `docs/HAZARDS_ENCOUNTERS_DESIGN.md` (§1–§10 verbatim apart from heading levels, §11 local review notes). No source, data or test change; the code stays at Phase 6a + 6e (109/109).

**What the design fixes:**
- **Hazard entity family:** `asteroid_big`, `asteroid_small`, `asteroid_fragment` with a temperature property (`cold`, `ember`, `solar`: HP 1.15× / 1.30×, speed 1.10× / 1.18×, score 1.20× / 1.40×, contact always one hit); five chapter bands (big rock HP 54 → 182); big splits into exactly 3 small children (55 % velocity inheritance, 65–105 outward impulse, 0.30 s contact grace, no further split, no drops); dedicated hazard pool 96 with operating limit 48 and 2 reserved slots per live big rock; max 8 big, 6 ricocheting; 18 s lifetime; lateral ricochet only (2 bounces, 92 % retention); no homing; never elite; no Nova Salvage; Nova Bomb destroys without splitting or drops.
- **Hazard profile catalogue:** 10 chapter profiles (`cold_sparse`, `cold_crossing`, `cold_dense`, `ring_converging`, `shatterveil_mix`, `mixed_temperature`, `ember_stream`, `ember_alternating`, `ember_dense`, `solar_heated`) plus 5 Shatterveil overrides (`shatterveil_cold`, `shatterveil_clusters`, `shatterveil_first_ember`, `shatterveil_ember`, `shatterveil_finale`); movement modes drift / stream / crossing / cluster / converging / alternating / ricochet; Shatterveil waves 41–50 progression with the 55 s "Break the Veil" finale; safe-navigation constraints (0.65 s warning, 0.90 s before reversal, 96/144-unit corridors, 1.2 s horizon, 48 active hazards).
- **Rewards:** root-only random drops (big 10 %, small 5 %, fragment 0 %) sharing the existing wave budget; one guaranteed Fracture Field Star Core (reserved core allowance, timeout fallback, Nova-Bomb-proof); Shatterveil explicit supply schedule (8–9 shared cores + 3 beacons solo, extra cores in co-op); ordinary relief unchanged.
- **Courier "Orivyn Relay":** wave 9 bonus target with 9 chapter HP entries (160 → 540), 18 s escape deadline with 3 s warning, aimed snapshots, optional escorts, `courierResolved` completion, guaranteed Weapon Beacon + shared Star Core on destruction, nothing on escape; "Drift Cache" Supply Run fallback (14 s, 2 cores + 1 beacon solo, +1 core co-op).
- **Sentinel "Keldrax Sentry"** (optional, `features.sentinel = false`): 125 HP base, rotating 110° armour (0.30× protected damage, min 1; Prism Lance 0.70, Cinder Mortar splash 0.80, Arc Coil chain 0.85), 3-shot aimed burst (0.55 s telegraph, 0.16 s spacing, 3.20 s cycle, 1.00 s vent), stationary/patrol configurations, chapter 4+ only (never 5), elite-eligible, fallback Lancer/Weaver.
- **Data and presentation:** `hazards`, `hazardProfiles`, `courier`, `supplyRun`, `sentinel`, `hazardRewards`, `features.sentinel` in `gameplay.json` + built-in defaults; 11 new events (N+0 … N+10), 20 new sounds, 29 new en/fa keys, 16 SVG art briefs (512² / 128² / 64²) with palettes.

**Review (2026-12-21, against commit `96c8fba` and `docs/CAMPAIGN_DESIGN.md`):** accepted as design. Verified: worked example 228 HP (chapter 7 big ember, Tempest, 2P co-op: 138 × 1.15 × 1.12 × 1.28 = 227.512), Sentinel HP 169 / 199 / 216 / 235 / 255 / 278, elite numbers and chapter gating match Document #1, courier eligibility matches §2.8, the 29 localisation keys collide with neither the 40 existing keys nor Document #1's proposed keys, and the event rules follow the C3/C4 resolutions (no second wave-clear event, numeric ids, append-only). Ten conflicts/gaps recorded in `docs/HAZARDS_ENCOUNTERS_DESIGN.md` §11.2: **D1** the reference playfield is 720 × 1280 (9:16 portrait) while the game's playfield is 32 × 18 world units (16:9) — a conversion convention must be chosen at 6d-2A; **D2** difficulty hazard density differs from Document #1 (0.85/1.00/1.10/1.18 vs 0.75/1.00/1.18/1.32) → Document #1 wins; **D3** co-op hazard density (1.06 vs 1.12) → 1.12; **D4** co-op pickup caps are tier default + 1; **D5** Shatterveil supply table lists 9 solo / 13 co-op cores but the text and tests say 8 / 12; **D6** size-based drop chance vs difficulty chance; **D7** enemy projectile assets (128² `projectile_*` vs 64² `bolt_*`); **D8** `enemies` JSON is an object map, not an array; **D9** generic `BANNER_HAZARD` vs specific `BANNER_HAZARD_*`; **D10** (resolved) the first paste was truncated mid-sentence in §9.3 B — the remainder (§9.3 B–E playtest targets and §10 implementation order + definition of done) arrived in a follow-up paste, so the document is complete. The document's own 13-step order (§10.1) maps onto the slice order in §11.5.

**Known limits / follow-ups:** nothing implemented. The 6b-dependent tests (`AsteroidWeaponTest.NovaBomb*`, `HazardsNeverGenerateNovaSalvage`, `CourierTest.CourierDoesNotGenerateNovaSalvage`) wait for 6b. The document was received in two parts and is now complete (§9.3 B–E tuning targets and §10 implementation order + definition of done included). Art assets are briefs only; `fx_*` overlays will need relaxed `review_sprite.py` thresholds. Boss framework and the three bosses are Document #3 (next).


## TD-019 — Phase 6d-2 boss framework and three bosses (design accepted)

**Scope:** design decision only. The external text model (ChatGPT) delivered "Document #3 — Boss Framework and Three Bosses" on 2026-12-21 in two parts: the first paste (§1–§14.2, flattened to plain text with no Markdown markers, cut off mid-sentence) and the second paste at 18:03 (§14.2 Avoid list – §17, ending "End of Document #3", delivered as formatted Markdown). The complete text is stored in `docs/BOSSES_DESIGN.md` (§1–§17, first part with reconstructed headings / tables / bullets, second part with heading levels demoted one step, §18 local review notes). No source, data or test change; the code stays at Phase 6a + 6e (109/109).

**What the design fixes:**
- **Roster and encounters:** three archetypes — `warden` Varkhul, the Iron Warden (copper-orange gunship), `hive` The Myrath Broodforge (violet carrier fortress), `final` Aurexion, the Stellar Heart (solar-gold containment construct) — and nine encounters: Warden R1 ch1 6,400 HP / 2 phases, R2 ch2 10,800 / 3, R3 ch3 17,200 / 3, R4 ch7 46,000 / 4; Hive R1 ch4 28,000 / 3, R2 ch6 38,000 / 4, R3 ch8 58,000 / 4, R4 ch9 78,000 / 4; Stellar Heart ch10 138,000 / 7. Chapter 5 stays hazard-only (null boss).
- **HP scaling:** authored HP × difficulty (0.80 / 1.00 / 1.18 / 1.36) × co-op (1.00 / 1.55) × Endless (1.00 + 0.10 per cycle, cap 1.60), rounded once; no chapter, enemy, elite, hazard or wave multiplier. Worked example: Hive R3 Tempest 2P Endless cycle 2 = 58,000 × 1.18 × 1.55 × 1.20 = 127,298.4 → 127,298.
- **Framework:** lifecycle states `pending → entering → presenting → active → shell_breaking → transitioning → defeated → destroying → rewarding → retired` with per-family timings; one authoritative HP pool split into phase layers by weights, overflow capped at 20 % of the next layer; damage multipliers normal 1.00 / reinforced 0.65 / weak point 1.35 / major weak 1.50 / final core 1.25; weapon caps (pierce max 2 regions with 45 % second, splash 1 full + 25 %, chain max 2 with 50 %); 16 attacks (`spread_fan … solar_convergence`), 7 projectile families (`boss_bolt … stellar_shard`), concurrency groups, minimum telegraphs, 9 movement patterns, beam rules (warning 5, active 28–36, max 2 volumes), enrage timers 90–225 s (cooldown 0.90×, speed 1.08×, projectile 1.05×, boss takes 1.10×); independent boss difficulty timings.
- **Bosses:** Warden W1–W10 (Copper Fan, Lock Volley, Twin Battery, Hammer Rounds, Cross Rails, Furnace Sweep, Breach Dash, Overdrive Fan, Reactor Burst, Twin Furnace); Hive H1–H10 (Seed Volley, Violet Petals, Bay Crossfire, Spindle Rotation, Launch Sequence, Incubator Mines 35 HP, Lattice Sweep, Split Bloom, Constriction, Core Discharge); Stellar Heart A1–A13 in 7 phases (Dawn Ring, Solar Lance, Orbital Crossfire, Corona Spiral, Plasma Cascade, Stellar Sweep, Twin Horizon, Foundry Launch, Solar Convergence, Broken Orbit, Flare Pulse, Heartbeat, Final Radiance) with a 7 s authored destruction duration (7.5 s presentation timeline, E11) and a 7-state visual progression.
- **Rewards and score:** 6 owner-only cores per player at boss-wave entry (12 in co-op; enabled on Eclipse, replacing ordinary relief), 1 shared Star Core per non-final shell break (6 for the Stellar Heart), 1 Weapon Beacon + 2 shared Star Cores on final defeat, no random drops from boss parts, summons capped at 24 score kills / 25 salvage units; defeat score 5,000 / 8,000 / 12,000 / 18,000 / 24,000 / 30,000 / 38,000 / 52,000 / 100,000 (30 % across shell breaks, 70 % on defeat).
- **Data and presentation:** `bosses` section (`version, enabled, maxActive, scaling, limits, combat, attackDefinitions, rewardProfiles, definitions, difficultyTimings`) in `gameplay.json` + built-in defaults; limits (max 1 controller, 32/24 collision regions, 16/12 weapon mounts, 4/2 beams, 6 mines, 8 orbitals, shared shot budget 104, combined actor budget 64, 1 major attack, 24 summon kills, 25 salvage); 13 new events B+0 … B+12 (`BossSpawned … BossRewardReleased`), numeric ids boss 1–3 / encounters 1–9; 41 `sfx_*` ids and 7 `music_*` cues; segmented boss HUD (78–84 % width, 22–28 units, max 7 segments, fixed palette); 44 new en/fa keys.
- **Art briefs:** `boss_warden.svg` + 9 parts (§12.8), `boss_hive.svg` + 10 parts (§13.10), Stellar Heart 44 assets (§14.8: P0 21 / P1 19 / P2 4; 512² × 28, 256² × 5, 128² × 11) with a 36-colour palette in five tables (§14.4), 7 phase appearance states (§14.5), weak-point readability matrix and telegraph separation (§14.6), an 8-step 1.10 s shell-break presentation and a 9-stage 7.5 s destruction sequence plus the reduced-effects table (§14.7), and 96 px / 64 px acceptance tests (§14.9) — 65 modular SVG assets in total.
- **Production plan:** risk register of 39 risks (28 High, 11 Medium) with mitigations (§15); 30-step implementation order, milestones A–G with exit criteria and minimum playable scope of 20 mandatory systems + 9 refinements (§16); §17 audit tables (10 chapters with Document #1 ids, 3 archetypes, 4 + 4 + 1 configurations, 9 slots, 1 hazard-only finale, 9 × 4 × 2 = 72 basic combinations × 5 weapons = 360), scaling audit and three definitions of done (gameplay, presentation, technical integration).

**Review (2026-12-21, against commit `c5d69f6`, `docs/CAMPAIGN_DESIGN.md` and `docs/HAZARDS_ENCOUNTERS_DESIGN.md`; first pass on the flattened §1–§14.2, second pass on §14.2–§17):** accepted as design for slice 6d-2D. Verified programmatically: encounter registry matches Document #1 §3.8 (9 slots, revisions, chapter 5 null); all 9 phase tables sum to base HP with contiguous HP ranges; all 72 HP reference-table cells equal round-half-up(base × difficulty × co-op); worked example 127,298.4 → 127,298; Final weights 16/15/15/14/14/14/12 = 100 %; score example 1,200 + 1,200 + 5,600 = 8,000; relief/Eclipse rules match Document #1 §4.5 / §5.5; 13 events append-only with `WaveCompleted` as the sole clear event; budgets 64 / 104 / 25 match Documents #1–#2; 44 localisation keys collide with none of the 40 existing keys and keep placeholders identical; SVG rules match `docs/ART_DIRECTION.md`; Stellar Heart 44 assets have no duplicate names, 36 palette hexes are valid and unique, palette hierarchies sum to 100 %, the shell-break timeline fits the authored shell-break + transition windows for all three families, the destruction timeline stages are contiguous, §15 has 39 risks, §16 has 30 steps / 7 milestones, §17.1 audits the 10 chapter ids against the registry. Eleven conflicts/gaps recorded in `docs/BOSSES_DESIGN.md` §18.2: **E1** reference playfield 720 × 1280 again (resolve with D1 at 6d-2A); **E2** (resolved 18:03) the first paste was truncated mid-sentence in §14.2 — the remainder (§14.2 Avoid list – §17) arrived in a follow-up paste, the document is complete; **E3** §8.5 restores a ship for a same-step tie on every boss vs Document #1 §4.7 (final boss only); **E4** `contactDamage = 1` means one normal hit (30 through `enemyCollisionDamage`), not 1 HP; **E5** 17 `BOSS_PHASE_*` keys vs 34 authored phase names; **E6** `SCORE_*` assumes resolution C8; **E7** Persian/English copy nits (`اوروکس` vs `اورِوِکس`, `سلامتی فرمانده`, `HUD_BOSS_ENRAGED` = "Overdrive" = `HUD_OVERDRIVE`, duplicate "Supplies Released"); **E8** `bosses` arrays with immutable numeric ids vs the existing object-map style; **E9** boss difficulty timings are a third independent scale; **E10** enrage damage-taken 1.10× applied after caps and before the overflow cap; **E11** Stellar Heart destruction presentation 7.5 s (§14.7 E) vs 7.0 s authored destruction duration (§1.4 / §9.5) — presentation-only, resolve at 6d-2D4. The document's own 30-step order (§16.1) and milestones A–G (§16.2) map onto the slice order in §18.5; the definitions of done (§17.4–§17.6) are the acceptance checklist.

**Known limits / follow-ups:** nothing implemented. The document is complete. The 65 modular boss SVGs (21 for Warden and Hive + 44 for the Stellar Heart) need an overlay mode in `tools/review_sprite.py`; the §14.8 P0 minimum composition (21 Stellar Heart assets) is the first art target and procedural fallbacks are mandatory. With Document #3 the three design documents total 158 new localisation keys (198 per language including the current 40) and 69 event enum values once implemented. Next: SVG prompts (Document #2 P0 hazards first, then the boss assets) and implementation slices 6d-1A, 6d-2A … 6d-2D1–D5.

## TD-020 — Presentation pipeline step 1: Full HD default, resolution presets, fullscreen and render scale

**Scope:** first slice of the agreed 2.5D-modern presentation pass (quality bar set by the user on 2026-12-21: minimum Full HD 1920×1080, ideally 2K 2560×1440 / 4K). This slice removes the resolution blockers found in the code audit; the visual-effect slices follow (vector→mipmap rasterization, offscreen scene target + bloom/post FX, sprite FX shader, parallax background + art wiring).

**What changed:**
- **Default window is now 1920×1080** (`Config::defaults()` `window.width` / `window.height`; `WindowDesc` and `RendererDesc` fallbacks match). Presets 1280×720, 1920×1080, 2560×1440, 3840×2160 are plain `window.width` / `window.height` values; CLI `--width <px>` / `--height <px>` override the config file for a run (clamped to 320–7680 × 180–4320).
- **Desktop fullscreen:** `window.fullscreen` config key (default `false`) and CLI `--fullscreen` set `SDL_WINDOW_FULLSCREEN` at window creation (SDL3 fullscreen is borderless desktop fullscreen; the logical and pixel sizes are re-read from the window, so the backbuffer follows the desktop resolution).
- **Internal render scale:** `renderer.scale` config key (default `1.0`) and CLI `--scale <f>` feed `RendererDesc::renderScale`. `Renderer` clamps it to `[0.5, 2.0]` (`kMinRenderScale` / `kMaxRenderScale`; non-positive / NaN falls back to `1.0`), stores it (`setRenderScale` / `renderScale`) and exposes `pixelWidth()/pixelHeight()` (backbuffer) plus `renderWidth()/renderHeight()` (scene target = backbuffer × scale, rounded, minimum 1 px). Startup logs `render scale 1.00 (scene target WxH)`.
- The scene still renders directly to the backbuffer in this slice, so `renderer.scale` only sizes the scene target that the offscreen presentation pass (next slice) will allocate; `applyViewRects()` continues to use the full backbuffer.

**Rationale:** the audit showed the quality ceiling was set by code, not by art: 1280×720 default window, no fullscreen option, no resolution-independent render target and no place to hang bloom/AA. Separating "what resolution the game runs at" from "at what resolution the scene is rendered" also gives a performance escape hatch (0.75× on weak GPUs) and a supersampling path (1.5× at 2K/4K) for free once the scene target exists.

**Verification (2026-12-21, MinGW/UCRT64):** build clean; `cosmic_core_tests.exe --gtest_brief=1` **109/109** (the `Config.DefaultsProvideExpectedValues` test now asserts 1920×1080, `window.fullscreen=false`, `renderer.scale=1.0`). Runtime checks with `--screenshot` (frame 90): default run logs `window created 1920x1080 (pixels 1920x1080)` and `render scale 1.00 (scene target 1920x1080)`; `--width 2560 --height 1440` logs `window created 2560x1440` and writes a 2560×1440 TGA; `--scale 1.5` logs `render scale 1.50 (scene target 2880x1620)`; `--scale 0.75` logs `render scale 0.75 (scene target 1440x810)`; `--fullscreen` creates a fullscreen window at the desktop size. 1080p and 1440p frames reviewed: HUD stays pinned to the corners, ships sit at the same world positions, no clipping or letterboxing. As expected before the next slices, the procedural placeholder sprites (flat triangles) and single-pixel-size glyph atlas are visibly soft at 1440p.

**Known limits / follow-ups:** steps 2–5 of the presentation pass: (2) `tools/rasterize_sprites.py` (SVG → 2× canvas PNG) + mipmap chain in `Texture::createRGBA8` + trilinear sampling; (3) offscreen scene target sized `renderWidth() × renderHeight()` + bright-pass/bloom chain + `fs_post` (tonemap, FXAA, chromatic aberration, vignette, grain); (4) `fs_sprite` v2 with per-sprite FX attributes + wiring the delivered SVGs and the three-layer parallax background; (5) resolution-aware HUD text atlas and 1080p/2K screenshot verification of the full pipeline.

## TD-021 — Presentation pipeline step 2: 2x vector rasters and mipmapped textures

**Scope:** second slice of the 2.5D-modern presentation pass (see TD-020). Removes the two texture-quality blockers from the audit: sprites were uploaded from 64/96 px sources and `Texture::createRGBA8` created textures with `hasMips=false`, so every sprite either blurred when enlarged or shimmered when minified.

**What changed:**
- **`tools/rasterize_sprites.py`** rasterizes every SVG in `assets/art/svg/` with `rsvg-convert` at **2x its authored canvas** into `assets/art/png/` (512 -> 1024 px, 256 -> 512 px, 128 -> 256 px, 64 -> 128 px; 1024x576 -> 2048x1152). Names: `<stem>_<size>.png` for square canvases, `<stem>_<w>x<h>.png` for non-square ones. Incremental (skips outputs newer than their SVG), `--force`, `--only a,b`, `--scale`, `--list`, `--out-dir`. All 122 SVGs rendered: **122 PNGs, 12.3 MiB total** (largest: `menu_keyart_2048x1152.png` 0.9 MiB, `bg_space_far_2048x1152.png` 0.6 MiB, `player_raptor_1024.png` 0.5 MiB). The vector sources remain the single source of truth, so 2K/4K only need a re-run with a larger `--scale`.
- **`src/renderer/MipChain.h/.cpp`** (pure CPU, bgfx-free, unit-tested): `mipLevelCount`, `mipChainBytes` and `buildMipChainRGBA8` — a full RGBA8 chain where level 0 is the source and every next level is half size (each dimension clamped to >= 1, non-power-of-two safe) produced by an **alpha-weighted box filter** (colours weighted by alpha, averaged alpha written back as straight alpha) so transparent texels never bleed dark fringes into sprite edges.
- **`Texture::createRGBA8`** (and therefore `loadFromFile` / `loadFromMemory`) now builds that chain and calls `bgfx::createTexture2D(..., hasMips=true, ...)` with the existing clamp flags; bgfx's default linear min/mag/mip filters give trilinear sampling. `Texture::mipLevels()` exposes the chain length (0 for `createMutableRGBA8`, which stays single-level for the dynamic glyph atlas). `Texture` move operations carry `mipLevels_`.
- **`GameScene`** pickup loading now prefers the 2x rasters (`pickup_*_256.png`, 256x256 with 9 mips) and falls back to the original `pickup_*_64.png`, logging `loaded sprite art: ... (256x256, 9 mips)`.

**Rationale:** the vector art can be rasterized at any resolution, so the texture-size ceiling was self-imposed. A 2x raster covers the worst case at 2K (a 512-canvas sprite drawn at 8 world units = 640 px on a 2560x1440 screen, from a 1024 px source) with headroom for 1.5x supersampling, and the mip chain makes the same texture clean when a pickup or bolt is drawn at 32-60 px. 12 MiB of committed PNGs keeps the checkout small and avoids requiring `rsvg-convert` on build machines; the engine's procedural fallbacks remain for missing files.

**Verification (2026-12-21, MinGW/UCRT64):** build clean; `cosmic_core_tests.exe --gtest_brief=1` **112/112** (3 new `MipChain` tests: level counts / byte sizes for 256², 1024², 256x128, 2048x1152; alpha-weighted 2x2 filter keeping pure red with 50 % alpha instead of a darkened average; 3x1 strip averaging and all-transparent input; invalid arguments rejected). `python tools/rasterize_sprites.py` rendered 122/122 with 0 failures (12.3 MiB); a second run reports `rasterized 0, up-to-date 122`. Runtime: the game starts at 1920x1080 and logs `loaded sprite art: assets/art/png/pickup_star_core_256.png (256x256, 9 mips)` plus the five `pickup_beacon_*_256.png` lines, no bgfx errors or asserts, screenshot at frame 90 captured (`build-mingw/shots/step2_1080.tga`).

**Known limits / follow-ups:** steps 3-5: (3) offscreen scene target sized `renderWidth() x renderHeight()` + bright-pass/bloom chain + `fs_post` (tonemap, FXAA, chromatic aberration, vignette, grain); (4) `fs_sprite` v2 with per-sprite FX attributes + wiring the delivered SVGs (ships, enemies, bolts, pickups) and the three-layer parallax background into the scenes; (5) resolution-aware HUD text atlas and 1080p/2K screenshot verification of the full pipeline. Until step 4 the 2x rasters other than pickups are generated but unused by the runtime.

## TD-022 — Presentation pipeline step 3: offscreen scene target, bloom chain and `fs_post` composite

**Scope:** third slice of the 2.5D-modern presentation pass (see TD-020/TD-021). Removes the remaining audit blocker "single forward pass straight to the backbuffer": the scene is now rendered into an offscreen target sized `renderWidth() × renderHeight()`, a bright-pass/bloom pyramid is built from it, and one fullscreen composite pass writes the backbuffer. This is the hook every later effect (per-sprite FX, neon rim, parallax) plugs into, and it makes `renderer.scale` functional (0.75× = performance, 1.5× = supersampling).

**What changed:**
- **New shaders** (GLSL in `shaders/glsl/`, compiled for all six profiles, headers committed in `src/renderer/shaders_generated/`, registered in `tools/compile_shaders.cmake`):
  - `fs_bloom_prefilter.sc` — half-resolution bright-pass: 4-tap 2×2 downsample of the scene target with a soft-knee threshold (`u_bloomParams = threshold, knee, 1/W, 1/H`); contribution is `max(soft, brightness - threshold) / max(brightness, eps)` so sub-threshold pixels stay dark.
  - `fs_bloom_downsample.sc` — 13-tap tent filter (centre 0.125, edges 0.0625, diagonals 0.125, corners 0.03125), each level half the previous.
  - `fs_post.sc` — composite: optional luma-based 5-tap FXAA, radial chromatic aberration (red/blue sampled ±offset scaled by distance from centre), additive sum of the five bloom levels (weights 0.32/0.28/0.24/0.20/0.16) × `bloomStrength`, exposure, soft-shoulder tonemap (shoulder 0.75), vignette, optional scanlines, animated film grain (`hash12` seeded by frame). Uniforms: `u_postParams` (bloom, exposure, vignette, grain), `u_postParams2` (aberration texels, grain seed, fxaa flag, scanlines), `u_sceneTexel` (1/W, 1/H, W, H); samplers `s_sceneColor` + `s_bloom0..4`.
- **`ShaderLibrary`** owns the three new programs (all paired with `vs_fullscreen`), the sampler uniforms and the vec4 uniforms; `ShaderHandles` exposes them (`bloomPrefilterProgram`, `bloomDownsampleProgram`, `postProgram`, `sceneColorUniform`, `bloomSourceUniform`, `bloomUniforms[5]`, `bloomParamsUniform`, `postParamsUniform`, `postParams2Uniform`, `sceneTexelUniform`).
- **`Renderer`** (views `0` background and `1` world → scene framebuffer RGBA8 + D24S8; view `2` bloom prefilter; views `3–6` downsample; view `8` composite → backbuffer):
  - `PostSettings` struct with defaults: `bloomStrength 0.85`, `bloomThreshold 0.60`, `bloomKnee 0.20`, `exposure 1.0`, `vignette 0.30`, `grain 0.025`, `chromaticAberration 1.0`, `scanlines 0.0`, `fxaa true`. `setPostSettings()` clamps and stores; `setPostShaders(const ShaderHandles&)` validates the program/uniform handles, creates the targets (bloom level `i` is `max(1, sceneW >> (i+1))` wide, 5 levels), names the views and logs `post pipeline enabled: scene target WxH, 5 bloom levels, backbuffer WxH`. `postEnabled()` reports whether the offscreen path is active.
  - `resize()` / `setRenderScale()` recreate the targets; `applyViewRects()` binds the scene FB to views 0/1 at `sceneW × sceneH`, each bloom FB to its view at its own size, and view 8 to the backbuffer at `pixelWidth × pixelHeight`. When the post path is not available (no embedded shaders) the old single-pass path to the backbuffer is used unchanged.
  - `endFrame()` runs `applyViewRects()` → `submitPostPasses()` → `bgfx::frame()`; `submitPostPasses()` sets uniforms/textures and submits `vs_fullscreen` + each program with `BGFX_STATE_WRITE_RGB | WRITE_A`; the grain seed is `frameCount_ * 0.37`. `shutdown()` destroys targets and the fullscreen quad before `bgfx::shutdown()`.
- **`Application`** builds `PostSettings` from config keys `renderer.post.bloom/threshold/knee/exposure/vignette/grain/chromaticAberration/scanlines/fxaa` (each clamped in code: bloom 0–4, threshold 0–2, knee 0.001–1, exposure 0.1–4, vignette 0–1, grain 0–0.25, aberration 0–8, scanlines 0–0.5), calls `setPostSettings()` then `setPostShaders(shaders_.handles())` before scene init. The camera viewport now uses `renderer_.renderWidth()/renderHeight()` (also after resize), so the world maps onto the scene target and the composite pass resamples it to the backbuffer.
- **`Config::defaults()`** gains the nine `renderer.post.*` keys listed above.

**Rationale:** a single forward pass to the backbuffer cannot do bloom, anti-aliasing, colour grading or supersampling, and per-sprite effects cannot fake a coherent glow. Rendering the scene at `renderWidth() × renderHeight()` and compositing in one pass separates scene resolution from presentation resolution: the bloom pyramid is cheap (levels are 1/2 … 1/32 of the scene), and the same composite chain serves 1080p, 2K, 4K and 0.75×/1.5× scale without shader changes. Defaults are deliberately conservative (bloom 0.85, threshold 0.60) so the effect reads as light/energy bloom rather than a washed-out haze; the nine keys let a preset or the player tune it.

**Verification (2026-12-21, MinGW/UCRT64):** build clean; `cosmic_core_tests.exe --gtest_brief=1` **112/112**. Runtime: default 1920×1080 run logs `render scale 1.00 (scene target 1920x1080)` and `post pipeline enabled: scene target 1920x1080, 5 bloom levels, backbuffer 1920x1080`, no bgfx errors/asserts; frame 90 (`step3_1080.png`) upright, HUD readable, nebula glow softened; frame 600 with post on vs off (`step3_compare.png`) shows a subtle but real difference (bloom lifts bright pixels, slight vignette); an exaggerated test config (`bloom 2.5, threshold 0.35`, `step3_strong_crop.png`) shows a clear glow halo around ships and nebula → the bloom chain and composite are wired correctly; `--demo` runs with post enabled and the glTF model loaded, no errors; `--width 2560 --height 1440 --scale 1.5` logs `render scale 1.50 (scene target 3840x2160)` and `post pipeline enabled: scene target 3840x2160, 5 bloom levels, backbuffer 2560x1440` (4K internal supersampling at 2K output).

**Known limits / follow-ups:** on the current procedural placeholder art the default bloom is subtle by design; it will matter once real sprites/FX are wired (step 4). Bloom levels are single-pass downsample only (no separable upsample/combine blur) — sufficient for glow, can be upgraded if the look needs wider halos. Steps 4–5 remain: `fs_sprite` v2 per-sprite FX attributes + wiring delivered SVGs and the three-layer parallax background; resolution-aware HUD text atlas and 1080p/2K verification of the full pipeline.
