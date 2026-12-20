# Development Roadmap

## Phase 0 — Repository and technical validation
- [x] Inspect repository and toolchain (see `docs/PHASE_0_ASSESSMENT.md`).
- [ ] Pin dependency versions (needs vcpkg baseline on a toolchain host; MSYS2 path records exact package versions in `docs/TECHNICAL_DECISIONS.md` TD-011).
- [x] Verify SDL3/bgfx integration and native-window handle requirements (documented from upstream APIs; verified against bgfx 1.178.9690 in Phase 1).
- [x] Verify HarfBuzz and FriBidi integration strategy.
- [x] Record decisions and risks (`docs/TECHNICAL_DECISIONS.md`, TD-010, TD-011).

Acceptance: documented architecture, reproducible dependency plan, successful baseline build. **Status: documented; baseline build verified on the MinGW/UCRT64 path (TD-011); Visual Studio + vcpkg path still pending.**

## Phase 1 — Application and platform foundation
- [x] SDL3 initialization and lifecycle (RAII `platform::Window`, `app::Application`).
- [x] Window creation, resizing, high-DPI handling (pixel-size tracking + bgfx reset).
- [x] Event loop and input-device discovery (keyboard/gamepad counts + hotplug logs).
- [x] Logging and configuration (`core::Log`, `core::Config` JSON + defaults).
- [x] bgfx initialization and clear-screen rendering (`renderer::Renderer`, view 0 clear + touch).
- [x] GoogleTest suite for core (`tests/core_tests.cpp`, built when GTest is found).
- [x] Native configure/build/test/run verification on `windows-mingw` (GCC 16.2.0, SDL3 3.4.22, bgfx 1.178.9690 D3D12 backend): build OK, 9/9 tests pass, window runs and exits cleanly (TD-011).

Acceptance: buildable application opens, renders through bgfx, handles resize/input, and exits cleanly. **Status: Phase 1 accepted on the MinGW/UCRT64 path (2026-12-18); see TD-011 for notes and follow-ups.**

## Phase 2 — Renderer and asset foundation
- [x] Camera and 2.5D coordinate conventions — `renderer::Camera2D` (TD-012), unit tests.
- [x] Shader compilation pipeline — `shaders/glsl/*.sc`, `tools/compile_shaders.cmake`, `tools/build_shaderc.cmd`, `renderer::ShaderLibrary`; 36 embedded headers generated in `src/renderer/shaders_generated/` (dxbc/dxil/glsl/essl/spv/wgsl).
- [x] Texture/model/material loading — `renderer::Texture` (procedural RGBA8 + bimg decode), `renderer::MeshRenderer`.
- [x] glTF asset loading and animation evaluation — `assets::GltfAsset` (vendored `cgltf`), unit tests.
- [x] Background layers and basic particles — `renderer::Background`, `renderer::SpriteBatch`, `renderer::ParticleSystem`, `app::DemoScene`.
- [x] Native verification on `windows-mingw` (2026-12-20): configure/build OK, ctest 49/49 pass, `--demo` scene loads the generated model (`1 meshes, 1 animations`) and runs without errors (TD-012).

Acceptance: polished test scene with documented asset import path (`app::DemoScene`, `docs/ASSET_PIPELINE.md`).

**Status: Phase 2 accepted on the MinGW/UCRT64 path (2026-12-20); see TD-012 for the verification log and the three defects fixed during verification (particle cursor, demo-asset indices, `bimg_decode` link).**

## Phase 3 — Player and local co-op foundation
- [x] Shared player entity/controller implementation — `gameplay::Player` (movement, clamp, health/shield, weapon state, "overdrive" special, respawn, stats).
- [x] Player slots 1 and 2 — `input::InputRouter` (2 slots, per-player `ActionMap`, gamepad ownership) and `gameplay::GameSession` (1–2 active players).
- [x] Keyboard action maps and controller assignment — `input::ActionMap` (WASD / Arrows defaults, remappable primary + secondary bindings), `input::InputRouter` (assigned gamepads, deadzone 0.25 / full 0.95, edge detection, keyboard + controller OR-ed).
- [x] Shared camera/playfield — single `Camera2D` 32×18 playfield, `GameSession` clamps both ships to the same bounds.
- [x] Independent movement, firing, health and weapon state — separate `Player` instances, pooled projectiles (`gameplay::ProjectilePool`), data-driven tuning in `assets/data/gameplay.json` (`gameplay::GameplayConfig`).
- [x] Co-op session rules — shared lives (3), respawn delay 2.0 s, respawn invulnerability 1.5 s, initial invulnerability 1.5 s, shared score + per-player contribution stats (see `docs/MULTIPLAYER_DESIGN.md`, TD-013).
- [x] Playable scene integration — `app::GameScene` renders background, ships, shields/overdrive halos, additive projectiles, trails, muzzle flash and respawn flash; `Application` handles gamepad hotplug, focus-loss input clearing, `--players <1|2>`, `--demo`, `--config`.
- [x] Tests — `tests/input_tests.cpp` (12) and `tests/gameplay_tests.cpp` (15); ctest 49/49 pass on `windows-mingw` (2026-12-20, TD-013).

Acceptance: two players move and shoot simultaneously with no input cross-talk. **Status: Phase 3 accepted on the MinGW/UCRT64 path (2026-12-20). Verified by automated tests (input isolation, simultaneous move+fire, independent health/weapon state) and a 5 s runtime launch; interactive visual confirmation on screen is still pending (headless/automated run only).**

## Phase 4 — Localization foundation
- Translation catalog loader and key validation.
- English LTR and Persian RTL.
- HarfBuzz shaping and FriBidi BiDi processing (or verified equivalent).
- Font fallback and glyph coverage.
- Runtime language switching.
- RTL-aware UI layout.

Acceptance: all sample strings render correctly, including mixed Persian/Latin text, punctuation and numbers; switching language does not restart the app.

## Phase 5 — Cooperative vertical slice
- Three enemy archetypes.
- Formations and projectiles.
- Collision and destruction.
- One complete wave.
- Shared score and independent player HUD states.
- Basic audio.
- Both locales.
- Single-player regression coverage.

Acceptance: one complete playable segment for one and two players, in both languages.

## Phase 6 — Content and progression
- Weapons and upgrades.
- Power-ups.
- More enemy archetypes.
- Bosses and phases.
- Difficulty tuning and scoring.

## Phase 7 — UX and presentation
- Main menu and mode selection.
- Settings and control remapping.
- Pause/results/high-score screens.
- UI animation, accessibility and polish.

## Phase 8 — Optimization and release
- Profiling and performance budgets.
- Automated tests and memory checks.
- Packaging and installer.
- Build matrix and release documentation.
