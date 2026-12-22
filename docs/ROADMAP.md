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
- [x] Translation catalog loader and key validation — `localization::TranslationCatalog` (SAX JSON loader; rejects invalid keys `[A-Z][A-Z0-9_]*`, duplicates, non-strings, nested objects, empty values; leaves output untouched on failure), `extractPlaceholders`, `compareCatalogs` drift check, `localization::Localization` service (fallback → key, `{name}` formatting, missing-key diagnostics, `validate()`).
- [x] English LTR and Persian RTL — `Locale::{En, Fa}`, `Direction::{Ltr, Rtl}`, `assets/localization/en/strings.json`, `assets/localization/fa/strings.json`.
- [x] HarfBuzz shaping and FriBidi BiDi processing — `localization::TextShaper` on FreeType + HarfBuzz + FriBidi: contextual joining, ligatures, per-codepoint font fallback, embedding-level runs, visual reordering, cluster mapping to UTF-8 byte offsets (degrades to "shaping unavailable" when the libraries are absent).
- [x] Font fallback and glyph coverage — Oxanium (Latin primary) + Vazirmatn (Persian fallback), both OFL; per-codepoint fallback via `hb_font_get_nominal_glyph`; ZWNJ/ZWJ/bidi marks inherit the neighbour font (`assets/fonts/`).
- [x] Runtime language switching — `Application` key `L` toggles En↔Fa without restart; `Localization::generation()` bumps on effective switch; `--locale <en|fa>` and config key `locale`.
- [x] RTL-aware UI layout — `renderer::TextRenderer` glyph atlas + direction-relative `TextAlign::{Start, Center, End}`; `GameScene` HUD and `DemoScene` menu mirror per direction (score/lives corners, player labels, bottom hint), mixed-script sample line.
- [x] Tests — `tests/localization_tests.cpp` (21 active in the shaping build, plus a no-shaping fallback test); ctest 70/70 pass on `windows-mingw` (2026-12-20, TD-014).

Acceptance: all sample strings render correctly, including mixed Persian/Latin text, punctuation and numbers; switching language does not restart the app. **Status: Phase 4 accepted on the MinGW/UCRT64 path (2026-12-20). Verified by automated tests (catalogs, validation, locale switch, shaping/BiDi cases) and in-app screenshots for both locales in the game scene and demo scene (`--screenshot`, TD-014). Remaining follow-ups: locale preference is not persisted yet, and pluralization is not implemented (both catalog files cover every current key with identical placeholders).**

## Phase 5 — Cooperative vertical slice
- [x] Three enemy archetypes — `gameplay::EnemyArchetype::{Drone, Weaver, Lancer}` with per-archetype tuning in `GameplayConfig::enemies` (`assets/data/gameplay.json` `enemies` section): Drone (straight-down shots, 20 HP, 100 pts), Weaver (sinusoidal weave, single aimed shot at the nearest active player, 30 HP, 150 pts), Lancer (3-way spread, 90 HP, 300 pts). Fixed-capacity `EnemyPool` / `EnemyShotPool` (128 each).
- [x] Formations and projectiles — `gameplay::FormationShape::{Line, V, Arc}` + `formationOffsets()`, `FormationSpec`, `WaveConfig` and the `wave` JSON section; player shots vs enemies and enemy shots vs players, enemy body ramming, expiry/despawn without score.
- [x] Collision and destruction — `GameSession::resolveCollisions()` credits destroying hits to the owning player (shared score + per-player damage), `hitFlash`, enemy ram damage (`enemyCollisionDamage`), invulnerable ships ignore shots and body collisions, `GameEvent` list drained by the presentation layer for particles/audio.
- [x] One complete wave — wave director (`WaveState::{Spawning, Clearing, Intermission}`): a V of 5 Drones (0.8 s), a line of 4 Weavers (4.5 s), an arc of 3 Lancers (8.5 s); on clear the bonus (250, unattributed) is awarded and the same script loops after `clearDelay` (2.5 s) with enemy health scaled by `1 + 0.15·(wave-1)`.
- [x] Shared score and independent player HUD states — one shared score plus per-player contribution stats; HUD shows `HUD_HP`/`HUD_SHIELD`, overdrive, or `HUD_RESPAWN {seconds}` / `HUD_DEFEATED` per player, plus the localized `WAVE_CLEAR` + `WAVE_CLEAR_BONUS` intermission banner and `GAME_OVER`.
- [x] Basic audio — SDL-free `audio::SoundBank` (procedural synthesis of 9 effects) + thread-safe `audio::AudioMixer` (16 voices, oldest recycled, stereo S16, master volume) and `platform::SdlAudio` (SDL3 44.1 kHz stereo stream); config keys `audio.enabled` (default true) and `audio.volume` (default 60); failures are non-fatal.
- [x] Both locales — new keys `HUD_HP`, `HUD_SHIELD`, `HUD_RESPAWN`, `HUD_DEFEATED`, `WAVE_CLEAR`, `WAVE_CLEAR_BONUS` in both catalogs; RTL layout verified in-app.
- [x] Single-player regression coverage — `SinglePlayerCompletesWaveWithoutCoopPartner`, one-player HUD, `--players 1` launch.

Acceptance: one complete playable segment for one and two players, in both languages. **Status: Phase 5 accepted on the MinGW/UCRT64 path (2026-12-20). Verified by automated tests (`tests/enemy_tests.cpp` 17, `tests/audio_tests.cpp` 5; ctest 92/92) and in-app screenshots of the game scene for one/two players in `en`/`fa` (Drones/Weavers/Lancers, enemy fire damaging each player independently, RTL HUD, wave-clear banner). Not verified: audible output on a physical device (mixer output is covered by tests; the SDL3 stream initializes and logs `audio ready`), and `--config` still does not override the gameplay data file (always `assets/data/gameplay.json`).**

## Phase 6 — Content and progression
- [x] Weapons and upgrades — **6a** (five original weapons × 11 power levels with explicit volley tables, projectile traits `pierce`/`splash`/`chain`, per-player heat/overheat, death penalty).
- [x] Power-ups — **6a** (Star Core, Weapon Beacon, drop budget of 2 per wave, owner-only relief drops, "Full Power!" bonus, `Pickup`/`Overheat` sounds, HUD row, en/fa keys).
- [ ] More enemy archetypes — 6d-2 (hazards/asteroids, courier, Sentinel). **Design accepted (TD-018): `docs/HAZARDS_ENCOUNTERS_DESIGN.md`** — asteroid family (`asteroid_big`/`small`/`fragment` × cold/ember/solar) + 10 chapter hazard profiles + 5 Shatterveil overrides, Orivyn Relay courier, Drift Cache Supply Run fallback, Keldrax Sentry (optional); 10 conflicts/gaps resolved in §11.2. **Implemented so far:** asteroids §1 (TD-032, 2026-12-22), the bonus courier + Drift Cache Supply Run §3/§4.2 (TD-033, 2026-12-22) and the optional Keldrax Sentry §4 (TD-034, 2026-12-22); hazard drops/salvage §2 and encounter scripts remain.
- [ ] Bosses and phases — 6d-2 / slice 6d-2D. **Design accepted (TD-019): `docs/BOSSES_DESIGN.md`** — three bosses (Varkhul the Iron Warden rev 1–4, The Myrath Broodforge rev 1–4, Aurexion the Stellar Heart rev 1) across nine encounters (6,400 → 138,000 HP, 2–7 phases), layered HP with 20 % overflow cap, 16 attacks / 7 projectile families, enrage, rewards and score, `bosses` data section, 13 events B+0 … B+12, segmented boss HUD, 44 en/fa keys, modular SVG briefs; 11 conflicts/gaps in §18.2 (E2 resolved — document complete in two parts, §1–§17 + review §18); not implemented.
- [ ] Difficulty tuning and scoring — 6d-1 (4 difficulty tiers and 10 named bonuses; designed in `docs/CAMPAIGN_DESIGN.md` §5–§6).
- [ ] **6b** — Nova Salvage → Nova Bomb (designed in `docs/WEAPONS_POWERUPS_DESIGN.md` §5, not implemented).
- [ ] **6c** — Wingman pods (designed in `docs/WEAPONS_POWERUPS_DESIGN.md` §5, not implemented).
- [ ] **6d** — Campaign, boss waves, bonus scoring and difficulty tiers. **Design accepted (TD-017): `docs/CAMPAIGN_DESIGN.md`** — 10 chapters / 100 numbered waves / 9 boss slots (chapter 5 The Shatterveil is hazard-only), 15 wave archetypes, 16 formations, 4 difficulty tiers (Drift/Standard/Tempest/Eclipse), 10 named bonuses, Endless mode, 10 campaign-map SVG briefs; 12 conflicts with existing names/contracts resolved in §10.2. Not implemented; next step is slice 6d-1A (campaign definitions + loader/validator + built-in defaults + parity test). The enemy/encounter layer was accepted on 2026-12-21 (TD-018, `docs/HAZARDS_ENCOUNTERS_DESIGN.md`) and the boss framework and three bosses the same day (TD-019, `docs/BOSSES_DESIGN.md`, slice 6d-2D; complete in two parts: §1–§17 delivered + §18 local review). None of the three documents is implemented yet.
- [x] **6e** — Pickup sprites from the external SVG model (`pickup_star_core.svg`, five `pickup_beacon_*.svg`), rasterised to 64 px PNGs and loaded in `GameScene` (briefs in `docs/WEAPONS_POWERUPS_DESIGN.md` §4). All six delivered, review PASS, accepted and wired: `assets/art/svg/pickup_*.svg` + `assets/art/png/pickup_*_64.png`; drawn untinted with procedural fallbacks kept per asset.

**Status: Phase 6 in progress — slices 6a and 6e implemented on the MinGW/UCRT64 path (2026-12-21); Phase 6d-2 asteroids (TD-032), the bonus courier + Drift Cache Supply Run (TD-033) and the optional Keldrax Sentry (TD-034) implemented 2026-12-22.** `cosmic_core_tests.exe --gtest_brief=1`: **214/214** pass from 51 suites (TD-034 log; TD-033/TD-032 logs for earlier slices; TD-016 for slice 6a). The six pickup sprites are delivered, accepted and wired (`assets/art/png/pickup_*_64.png`, procedural fallback kept), as are the asteroid and courier art sets. Remaining in Phase 6: 6b Nova Salvage → Nova Bomb (only the `notifyNovaBombLaunched` hook exists), 6c Wingman pods, 6d campaign / boss waves / bonus scoring / difficulty tiers — the 6d-1 campaign design (10 chapters, 100 waves, 9 boss slots, 4 difficulty tiers, 10 named bonuses, Endless) was accepted on 2026-12-21 (TD-017, `docs/CAMPAIGN_DESIGN.md`), the 6d-2 hazard/courier/Sentinel design on the same day (TD-018, `docs/HAZARDS_ENCOUNTERS_DESIGN.md`) and the boss framework and three bosses the same day (TD-019, `docs/BOSSES_DESIGN.md`); the campaign mapping used by TD-033 is a minimal header (`src/gameplay/Campaign.h`), not the full 6d-1 director. Interactive play-through of the pickup loop has not been captured in a screenshot yet.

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
