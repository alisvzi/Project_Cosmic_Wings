# Tests

Automated tests live here and are built by CMake when GoogleTest is available
(`find_package(GTest CONFIG QUIET)`).

Current suites (70 tests total):
- `core_tests.cpp` (9) — Config defaults/load/save/malformed JSON, FixedTimestep
  stepping/cap/negative delta, WallClock monotonicity, Log level setter.
- `assets_tests.cpp` (5) — glTF loading (meshes, node hierarchy, materials, data
  URIs), looping/step/cubic-spline/slerp animation evaluation, malformed input.
- `renderer_tests.cpp` (8) — `Camera2D` playfield/aspect/pixel-NDC conventions,
  deterministic `ParticleSystem` emission/update/expiry/pool capacity,
  `SpriteBatch` packed colour order.
- `input_tests.cpp` (12) — default bindings per player, two keyboard players
  acting simultaneously without cross-talk, key isolation, diagonal
  normalisation, single-frame pressed edges, remapping, secondary bindings,
  gamepad isolation to its assigned player, stick deadzone/clamp,
  keyboard+controller combination, reassignment/disconnect cleanup,
  `clearState()` keeping bindings and assignments.
- `gameplay_tests.cpp` (15) — `GameplayConfig` defaults and JSON overrides,
  independent spawns, simultaneous move+fire, playfield clamping, fire-rate
  cooldown, overdrive boost, shield→health→invulnerability, shared life +
  respawn, game-over rules, projectile expiry/cleanup, shared score and
  per-player contribution, session reset.
- `localization_tests.cpp` (21 active in the shaping build, plus 1 fallback
  test compiled when shaping libraries are absent) — locale codes/directions and
  code parsing; catalog key format, placeholder extraction, valid flat JSON,
  malformed catalog rejection (9 cases) leaving output untouched, catalog drift
  comparison; shipped `en`/`fa` catalogs load and validate clean; runtime
  switching bumps generation; switching by code rejects unknown/unloaded
  locales; fallback chain and missing-key recording; placeholder formatting;
  validation detects missing keys/placeholder drift; both-script coverage;
  shaper input validation; font stack/coverage-based fallback; Latin shaping in
  visual order; Persian contextual joining and fallback font selection; BiDi
  reordering of mixed Persian/Latin/digits; punctuation and numbers; multi-line
  + CRLF metrics; glyph rasterization; no-shaping-library fallback report.

Status (2026-12-20): `ctest --preset windows-mingw` passes **70/70** (GCC 16.2.0,
SDL3 3.4.22, bgfx 1.178.9690 D3D12, FreeType 2.15.0, HarfBuzz 15.2.0,
FriBidi 1.0.18). The `windows-vcpkg` / Visual Studio path has not been run.
See `docs/TECHNICAL_DECISIONS.md` TD-011/012/013/014.

Run after building:
```powershell
ctest --preset windows-mingw   # MinGW / MSYS2 UCRT64 path
ctest --preset windows-debug   # Visual Studio + vcpkg path
```

Future test priorities:
- Enemy archetypes, formations and collision resolution (Phase 5).
- Shared wave progression and score persistence.
- Locale preference persistence and pluralization.
- Visual regression captures for RTL layouts (using `--screenshot`).
