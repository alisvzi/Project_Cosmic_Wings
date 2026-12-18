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
