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
- Camera and 2.5D coordinate conventions.
- Shader compilation pipeline.
- Texture/model/material loading.
- glTF asset loading and animation evaluation.
- Background layers and basic particles.

Acceptance: polished test scene with documented asset import path.

## Phase 3 — Player and local co-op foundation
- Shared player entity/controller implementation.
- Player slots 1 and 2.
- Keyboard action maps and controller assignment.
- Shared camera/playfield.
- Independent movement, firing, health and weapon state.

Acceptance: two players move and shoot simultaneously with no input cross-talk.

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
