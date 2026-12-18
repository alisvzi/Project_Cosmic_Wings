# Architecture Overview

## Architectural principles

1. Keep gameplay independent of SDL3 and bgfx implementation details.
2. Use composition and small, testable modules.
3. Keep platform-specific code behind interfaces.
4. Treat two-player local co-op as a first-class mode.
5. Treat localization and RTL/LTR layout as foundational systems.
6. Avoid premature abstraction and premature optimization.

## Layers (current implementation status)

- App (`src/app/`): composition root (`Application`), SDL lifecycle, event loop, config loading, clean shutdown order (renderer → window → SDL). **Implemented (Phase 1).**
- Core (`src/core/`): `Log` (leveled stderr logger), `Config` (JSON key/value + defaults), `FixedTimestep`/`WallClock`. No SDL3/bgfx dependencies. **Implemented (Phase 1).**
- Platform (`src/platform/`): SDL3 RAII `Window`, hi-DPI pixel size, resize refresh, native handle accessor (`nativeHandle()`). **Implemented (Phase 1).**
- Renderer (`src/renderer/`): `Renderer` owns `bgfx::init`/`shutdown`/`reset`/`frame`, platform data from `Window::nativeHandle()`, clear-screen on view 0. Only this module includes bgfx. **Implemented (Phase 1).**
- Input, Gameplay, Multiplayer, Audio, Localization, UI, Persistence: planned (Phases 2–7).

## Dependency direction

`main -> app -> {core, platform, renderer}`. `core` depends only on the standard library + nlohmann/json. `platform` depends on SDL3. `renderer` depends on bgfx. Gameplay modules (future) depend on `core` and renderer-facing interfaces, never on SDL3/bgfx headers.

## Local co-op model

The initial release supports one or two local players in a shared playfield and shared camera. Each player owns independent input bindings, transform, health/shield, weapon state, upgrade state, ability state and animation state. Shared systems process both players; do not fork the game logic into Player1 and Player2 implementations.

## Rendering boundary

Gameplay submits render data or uses renderer-facing interfaces. Gameplay classes must not call bgfx directly. The renderer owns GPU resources and their lifetime.

## Localization boundary

Gameplay and UI request translated strings by stable keys. Never embed player-facing text literals in gameplay code. The UI layout system must respond to locale direction; text shaping and BiDi processing must be handled by a verified Unicode implementation.
