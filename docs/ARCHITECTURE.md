# Architecture Overview

## Architectural principles

1. Keep gameplay independent of SDL3 and bgfx implementation details.
2. Use composition and small, testable modules.
3. Keep platform-specific code behind interfaces.
4. Treat two-player local co-op as a first-class mode.
5. Treat localization and RTL/LTR layout as foundational systems.
6. Avoid premature abstraction and premature optimization.

## Layers (current implementation status)

- App (`src/app/`): composition root (`Application`), SDL lifecycle, event loop, config loading, CLI flags (`--config`, `--players <1|2>`, `--demo`), gamepad hotplug handling, clean shutdown order (scene → shaders → renderer → window → SDL). `GameScene` is the default playable scene (Phase 3); `DemoScene` showcases the Phase 2 renderer and asset stack; `ProceduralTextures` holds shared procedural ship/glow textures. **Implemented (Phases 1–3, verified on `windows-mingw`).**
- Core (`src/core/`): `Log` (leveled stderr logger), `Config` (JSON key/value + defaults), `FixedTimestep`/`WallClock`. No SDL3/bgfx dependencies. **Implemented (Phase 1).**
- Platform (`src/platform/`): SDL3 RAII `Window`, hi-DPI pixel size, resize refresh, native handle accessor (`nativeHandle()`), `InputTranslation` (SDL scancode/gamepad button/axis → `input::` enums). Only this module and `app` include SDL3. **Implemented (Phases 1, 3).**
- Assets (`src/assets/`): CPU-side glTF 2.0 loader (`GltfAsset`) built on vendored `cgltf`: meshes, node hierarchy, materials (`baseColorFactor`) and TRS animation evaluation. No bgfx/SDL dependency. **Implemented (Phase 2, verified).**
- Renderer (`src/renderer/`): `Renderer` owns `bgfx::init`/`shutdown`/`reset`/`frame` and the two-view layout; `Camera2D` defines the 32×18 world playfield and pixel/NDC transforms; `ShaderLibrary` owns embedded shader programs and uniforms; `Texture` owns 2D textures (bimg decode or procedural RGBA8); `SpriteBatch` batches tinted quads; `ParticleSystem` simulates deterministic additive particles; `Background` renders the procedural starfield/nebula; `MeshRenderer` draws glTF meshes with lighting. Only this module includes bgfx. **Implemented (Phase 2, verified).**
- Input (`src/input/`): `InputTypes` (`Key`, `GamepadButton`, `GamepadAxis`, `PlayerAction`, `PlayerInput`), `ActionMap` (per-player remappable bindings, primary + secondary keys and gamepad equivalents), `InputRouter` (2 player slots, assigned gamepads, stick deadzone 0.25 / full 0.95, one-frame pressed edges, keyboard and controller OR-ed per action). SDL-free and bgfx-free. **Implemented (Phase 3).**
- Gameplay (`src/gameplay/`): `GameplayConfig` (data-driven tuning loaded from `assets/data/gameplay.json`, validated and clamped), `Player` (movement, playfield clamp, health/shield, weapon cooldown, overdrive special, respawn, per-player stats), `ProjectilePool` (fixed-capacity pool), `GameSession` (owns 1–2 players, shared lives, shared score + contribution stats, respawn/game-over rules, projectile spawning and retirement). SDL-free and bgfx-free. **Implemented (Phase 3).**
- Audio, Localization, UI, Persistence: planned (Phases 4–7).

## Dependency direction

`main -> app -> {core, platform, renderer, assets, input, gameplay}`. `core` depends only on the standard library + nlohmann/json. `platform` depends on SDL3. `renderer` depends on bgfx and GLM. `assets` depends on cgltf and GLM only. `input` and `gameplay` depend on `core` and the standard library only — never on SDL3, bgfx, or renderer headers. `app` is the only place where SDL events are translated into `input::` state (`platform::InputTranslation`) and where gameplay state is drawn (via `renderer::`).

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
  alpha-blended sprites → additive particles. `SpriteBatch` flushes when the
  vertex buffer is full or `end()` is called.

## Local co-op model

The initial release supports one or two local players in a shared playfield and shared camera. Each player owns independent input bindings, transform, health/shield, weapon state, upgrade state, ability state and animation state. Shared systems process both players; do not fork the game logic into Player1 and Player2 implementations.

## Rendering boundary

Gameplay submits render data or uses renderer-facing interfaces. Gameplay classes must not call bgfx directly. The renderer owns GPU resources and their lifetime.

## Localization boundary

Gameplay and UI request translated strings by stable keys. Never embed player-facing text literals in gameplay code. The UI layout system must respond to locale direction; text shaping and BiDi processing must be handled by a verified Unicode implementation.
