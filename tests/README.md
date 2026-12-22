# Tests

Automated tests live here and are built by CMake when GoogleTest is available
(`find_package(GTest CONFIG QUIET)`).

Current suites (214 tests total):
- `core_tests.cpp` (9) — Config defaults/load/save/malformed JSON, FixedTimestep
  stepping/cap/negative delta, WallClock monotonicity, Log level setter.
- `assets_tests.cpp` (8) — glTF loading (meshes, node hierarchy, materials, data
  URIs), COLOR_0 gloss / COLOR_1 accent channels and emissiveFactor (with
  KHR_materials_emissive_strength), material roughness feeding gloss when no
  vertex colours exist, looping/step/cubic-spline/slerp animation evaluation,
  simultaneous multi-clip evaluation (`evaluateAllAnimations`), malformed input.
- `renderer_tests.cpp` (23) — `Camera2D` playfield/aspect/pixel-NDC conventions,
  deterministic `ParticleSystem` emission/update/expiry/pool capacity,
  `SpriteBatch` packed colour order, mip chain, text density, post-processing
  defaults and view layout, sprite pseudo-3D transform and lamp FX defaults,
  `meshShipRootTransform` 3D ship pose (bank/pitch/yaw composition) and
  `MeshRenderParams` defaults.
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
- `enemy_tests.cpp` (17) — formation offsets for Line/V/Arc; `GameplayConfig`
  defaults include enemy tunings and the wave script and JSON loading of the
  `enemies`/`wave` sections; formations spawn on schedule; Drone fires straight
  down; Weaver weaves and fires a single aimed shot at the nearest active
  player; Lancer fires a 3-way spread; player projectile damages/destroys an
  enemy and awards score; enemy shot hits a player and is retired; invulnerable
  players ignore shots and body collisions; enemy body collision damages the
  player and destroys the enemy without score; wave completion awards the
  bonus and starts the next wave with scaled enemy health; single-player
  completes a wave without a co-op partner; two-player co-op tracks
  contributions independently; enemies leaving the bottom despawn without
  score; game over freezes wave simulation and emits events; `EnemyPool`
  respects capacity and reuses retired slots.
- `audio_tests.cpp` (5) — `SoundBank` generates deterministic audible buffers
  for every effect; `AudioMixer` play/mix retires finished voices; master
  volume, polyphony recycling and invalid input handling; output clamping when
  voices stack; safe behaviour while uninitialized.
- `hazard_tests.cpp` (27) — asteroid band statistics and temperature modifiers
  (Ember/Solar HP, speed, score); ten-profile default catalogue, name parsing
  and round-trips; `profileForWave` progression/wrap; shipped `hazards` JSON
  matches defaults; malformed hazard JSON rejection and normalisation; pool
  spawn/retire/clear/capacity; director disabled by default; root spawn above
  the top edge with size/HP/score/rotation and downward drift; ember and co-op
  HP/score scaling; 2–4 rock clusters; 48-active and 8-Big caps; alternating
  stream flip every 4 s and spawn sign; ricochet capped at two reflections
  with 92% horizontal retention and downward clamp; lifetime and retirement
  margin; projectile destruction/score; one shot never hits the same rock
  twice; Big → three Small split geometry (~120°), velocity, HP/score, contact
  grace and child shootability; same-resolution pierce/splash never hits
  children; Arc chain between nearby rocks; contact damage/no-split/no-score;
  invulnerable player skip; contact grace window; earliest-contact wins in
  co-op; wave completion retires remaining rocks without score.
- `courier_tests.cpp` (34) — campaign chapter/local-wave mapping; default
  chapter courier stats and chapter-5 prohibition; encounter/state/pickup name
  parsing; shipped `courier`/`supplyRun` JSON matches built-in defaults and
  malformed input is rejected/normalised; courier spawns at local wave 9,
  ordinary waves have none, master switch disables bonus encounters; higher
  chapters use authored stats; co-op health scaling applied once; chapter 5
  falls back to Supply Run; Nova Bomb hook selects Supply Run only with
  `phase6bEnabled` and is ignored otherwise; session reset restarts the
  encounter; path state clock, travel-region containment, aimed shot at the
  captured position, co-op target alternation/skip of defeated players, no
  fire during entry/departure; escape at the deadline without score/rewards;
  destruction wins at the deadline; destruction score + shared rewards;
  entry-pulse damage block; pierce/splash/chain include the courier; escorts
  guard, withdraw silently and never drop pickups; chapter-4 two escorts;
  contact damages the player once per pass; Supply Run deliveries on schedule
  and resolution at duration, co-op extra Star Core, small-only hazard cap,
  suppressed random drops.
- `sentinel_tests.cpp` (27) — chapter HP multipliers/deployment caps/state names;
  shipped `features.sentinel` + `sentinel` JSON defaults and malformed input
  rejection/normalisation; chapter gating, disabled-feature Lancer/Weaver
  fallback, per-chapter active limits, authored HP without double wave scaling;
  stationary anchor and patrol bounds; independent armour rotation; 110°
  arc coverage, 30% protected / full unprotected / minimum-one damage, Prism
  70%, Cinder splash 80%, Arc chain 85%, no reflection; three-shot burst,
  captured aim point, post-burst venting and its duration, whole-burst deferral
  when shot slots are unavailable; elite HP/score/cycle modifiers with the
  normal arc, telegraph and venting; both catalogs carry the Sentinel keys.

Status (2026-12-22): `ctest --preset windows-mingw` passes **214/214** (GCC 16.2.0,
SDL3 3.4.22, bgfx 1.178.9690 D3D12, FreeType 2.15.0, HarfBuzz 15.2.0,
FriBidi 1.0.18). The `windows-vcpkg` / Visual Studio path has not been run.
See `docs/TECHNICAL_DECISIONS.md` TD-011–034.

Run after building:
```powershell
ctest --preset windows-mingw   # MinGW / MSYS2 UCRT64 path
ctest --preset windows-debug   # Visual Studio + vcpkg path
```

Future test priorities:
- Nova Bomb, Wingman pods and boss phases (Phase 6b/6c/6d).
- Hazard drops/salvage and encounter scripts (6d-2 §2, §1.9); authored Sentinel deployments and campaign wave scripts (6d-1).
- Wave variety and difficulty/scoring curves.
- Locale preference persistence, high scores and pluralization.
- Visual regression captures for RTL layouts (using `--screenshot` /
  `--screenshot-frame`).
