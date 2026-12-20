# Architecture Overview

## Architectural principles

1. Keep gameplay independent of SDL3 and bgfx implementation details.
2. Use composition and small, testable modules.
3. Keep platform-specific code behind interfaces.
4. Treat two-player local co-op as a first-class mode.
5. Treat localization and RTL/LTR layout as foundational systems.
6. Avoid premature abstraction and premature optimization.

## Layers (current implementation status)

- App (`src/app/`): composition root (`Application`), SDL lifecycle, event loop, config loading, CLI flags (`--config`, `--players <1|2>`, `--demo`, `--locale <en|fa>`, `--screenshot <path>`), gamepad hotplug handling, runtime locale toggle (`L`), clean shutdown order (scene → shaders → renderer → window → SDL). `GameScene` is the default playable scene (Phase 3) with the localized HUD (Phase 4); `DemoScene` showcases the Phase 2 renderer/asset stack plus a localized menu sample; `ProceduralTextures` holds shared procedural ship/glow textures; `AssetPaths` resolves assets relative to the working directory/executable. **Implemented (Phases 1–4, verified on `windows-mingw`).**
- Core (`src/core/`): `Log` (leveled stderr logger), `Config` (JSON key/value + defaults), `FixedTimestep`/`WallClock`. No SDL3/bgfx dependencies. **Implemented (Phase 1).**
- Platform (`src/platform/`): SDL3 RAII `Window`, hi-DPI pixel size, resize refresh, native handle accessor (`nativeHandle()`), `InputTranslation` (SDL scancode/gamepad button/axis → `input::` enums). Only this module and `app` include SDL3. **Implemented (Phases 1, 3).**
- Assets (`src/assets/`): CPU-side glTF 2.0 loader (`GltfAsset`) built on vendored `cgltf`: meshes, node hierarchy, materials (`baseColorFactor`) and TRS animation evaluation. No bgfx/SDL dependency. **Implemented (Phase 2, verified).**
- Renderer (`src/renderer/`): `Renderer` owns `bgfx::init`/`shutdown`/`reset`/`frame`, the two-view layout and `requestScreenshot`; `Camera2D` defines the 32×18 world playfield and pixel/NDC transforms; `ShaderLibrary` owns embedded shader programs and uniforms; `Texture` owns 2D textures (bimg decode, procedural RGBA8, or mutable RGBA8 updated in place via `updateRGBA8`); `SpriteBatch` batches tinted quads into per-flush transient vertex buffers; `TextRenderer` shapes UTF-8 through `localization::TextShaper`, packs glyphs into a shelf-packed dynamic atlas and draws them through `SpriteBatch` with direction-relative alignment; `ParticleSystem` simulates deterministic additive particles; `Background` renders the procedural starfield/nebula; `MeshRenderer` draws glTF meshes with lighting. Only this module includes bgfx. **Implemented (Phases 2, 4, verified).**
- Input (`src/input/`): `InputTypes` (`Key`, `GamepadButton`, `GamepadAxis`, `PlayerAction`, `PlayerInput`), `ActionMap` (per-player remappable bindings, primary + secondary keys and gamepad equivalents), `InputRouter` (2 player slots, assigned gamepads, stick deadzone 0.25 / full 0.95, one-frame pressed edges, keyboard and controller OR-ed per action). SDL-free and bgfx-free. **Implemented (Phase 3).**
- Gameplay (`src/gameplay/`): `GameplayConfig` (data-driven tuning loaded from `assets/data/gameplay.json`, validated and clamped), `Player` (movement, playfield clamp, health/shield, weapon cooldown, overdrive special, respawn, per-player stats), `ProjectilePool` (fixed-capacity pool), `GameSession` (owns 1–2 players, shared lives, shared score + contribution stats, respawn/game-over rules, projectile spawning and retirement). SDL-free and bgfx-free. **Implemented (Phase 3).**
- Localization (`src/localization/`): `Locale`/`Direction` (`En`/`Fa`, `Ltr`/`Rtl`), `TranslationCatalog` (flat JSON, key validation, placeholder extraction, catalog drift comparison), `Localization` (catalog loading from `assets/localization/<code>/strings.json`, fallback chain, `{name}` formatting, missing-key diagnostics, `validate()`, generation counter for runtime switches), `TextShaper` (FreeType + HarfBuzz + FriBidi: contextual shaping, BiDi runs, per-codepoint font fallback, cluster mapping; compiles to a no-op fallback when the shaping libraries are unavailable). No SDL3/bgfx dependency. **Implemented (Phase 4).**
- Audio, UI, Persistence: planned (Phases 5–7).

## Dependency direction

`main -> app -> {core, platform, renderer, assets, input, gameplay, localization}`. `core` depends only on the standard library + nlohmann/json. `platform` depends on SDL3. `renderer` depends on bgfx, GLM and `localization` (text shaping); `localization` depends on `core` and, when available, FreeType/HarfBuzz/FriBidi — never on bgfx or SDL3. `assets` depends on cgltf and GLM only. `input` and `gameplay` depend on `core` and the standard library only — never on SDL3, bgfx, or renderer headers. `app` is the only place where SDL events are translated into `input::` state (`platform::InputTranslation`) and where gameplay state is drawn (via `renderer::`).

## Gameplay tick and input flow (Phase 3)

1. `Application` pumps SDL events; `SDL_EVENT_GAMEPAD_*` events connect/disconnect gamepads and assign them to free player slots; `SDL_EVENT_WINDOW_FOCUS_LOST` calls `InputRouter::clearState()` so keys do not stick.
2. `platform::InputTranslation` maps raw SDL scancodes/gamepad buttons/axes into `input::` enums and feeds `InputRouter::setKey/setGamepadButton/setGamepadAxis`.
3. `InputRouter::update()` computes one-frame pressed edges; `GameSession::update(dt, input_.inputs())` samples both players' `PlayerInput` from their own `ActionMap` and assigned gamepad.
4. `GameSession` advances each `Player` (movement clamp, fire cooldown, overdrive timer, shield regen, respawn timers), spawns projectiles from the owning player's muzzle, updates the `ProjectilePool` and applies the shared-lives rule through `damagePlayer()`.
5. `GameScene::render()` reads `GameSession` state and submits background, ships, halos, projectiles and particle effects through `renderer::` only.

## Rendering views and coordinate conventions (Phase 2)

- **World space**: X right, Y up, Z towards the viewer; the gameplay plane is
  z = 0. The canonical playfield is 32 × 18 world units centred on the origin
  (x ∈ [-16, 16], y ∈ [-9, 9]). `Camera2D` expands the view on non-16:9
  viewports so the full playfield stays visible.
- **View 0** (`Renderer::kBackgroundView`): fullscreen clip-space background
  shader; no view transform.
- **View 1** (`Renderer::kWorldView`): 2.5D world. `Renderer::beginFrame(camera)`
  sets the view rectangle, clears depth and uploads the orthographic
  view-projection (honouring `bgfx::Caps::homogeneousDepth`). Scene content is
  submitted between `beginFrame()` and `endFrame()`.
- **Submission order**: background → opaque glTF meshes (depth-tested) →
  alpha-blended sprites → additive particles → HUD text. `SpriteBatch` flushes
  when full or on `end()`; every flush allocates its own per-frame transient
  vertex buffer (`bgfx::allocTransientVertexBuffer`), so several batches and
  several `begin()`/`end()` segments can be submitted in one frame without
  overwriting each other's vertex data.

## Text pipeline (Phase 4)

1. `Localization::translate()` (or `format()`) resolves a key for the active locale, falling back to the fallback catalog and finally the key itself.
2. `TextRenderer::layout()` calls `TextShaper::shape()`, which decodes UTF-8, resolves BiDi embedding levels with FriBidi, splits the paragraph into visual runs by embedding level and font, shapes each run with HarfBuzz (RTL runs converted to logical order first), and returns glyphs with visual x positions, cluster indices (UTF-8 byte offsets) and font indices.
3. Per-codepoint font fallback picks the first font in the stack with a nominal glyph (`Oxanium` for Latin, `Vazirmatn` for Persian); ZWNJ/ZWJ/bidi control characters inherit the neighbouring font so joining is preserved.
4. `TextRenderer::draw()` rasterizes unseen glyphs with FreeType into an RGBA8 coverage atlas (shelf packing, uploaded once via `createMutableRGBA8` and updated in place with `updateRGBA8` when new glyphs are added), then emits one `SpriteBatch` quad per glyph. Alignment is direction-relative: `Start` = left edge for LTR and right edge for RTL; `Center` is shared.
5. `app::GameScene` draws the HUD from localization keys and mirrors corners per direction (`score`/`hint` at the logical start, `lives` at the logical end, player labels under their side). `app::DemoScene` draws a localized menu block anchored at the logical start edge.
6. Switching locale (`L` key, `--locale`, config `locale`) calls `Localization::setLocale()`; the next frame shapes with the new direction and the same text renderers, with no restart. Atlas entries are keyed by `(fontIndex, glyphId)` and shared across locales.

## Local co-op model

The initial release supports one or two local players in a shared playfield and shared camera. Each player owns independent input bindings, transform, health/shield, weapon state, upgrade state, ability state and animation state. Shared systems process both players; do not fork the game logic into Player1 and Player2 implementations.

## Rendering boundary

Gameplay submits render data or uses renderer-facing interfaces. Gameplay classes must not call bgfx directly. The renderer owns GPU resources and their lifetime.

## Localization boundary

Gameplay and UI request translated strings by stable keys. Never embed player-facing text literals in gameplay code. The UI layout system must respond to locale direction; text shaping and BiDi processing must be handled by a verified Unicode implementation. Catalogs live in `assets/localization/<locale>/strings.json`; `Localization::validate()` and `compareCatalogs()` report missing keys and placeholder drift. Locale preference persistence is still pending (Phase 7 settings/persistence).
