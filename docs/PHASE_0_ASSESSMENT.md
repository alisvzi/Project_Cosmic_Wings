# Phase 0 — Repository and Technical Validation Assessment

## 1. Starter inventory

| Path | Status | Notes |
|---|---|---|
| `src/main.cpp` | Starter SDL3 shell | Opens 1280×720 resizable hi-DPI window, polls quit, sleeps. No renderer, no logging, no config, no input discovery. |
| `CMakeLists.txt` | Minimal | `find_package(SDL3 CONFIG REQUIRED)`, single `cosmic_wings` executable, MSVC `/W4 /permissive-`, post-build DLL copy. |
| `CMakePresets.json` | Starter | `windows-vcpkg` preset (VS 17 2022, x64), Debug/Release build presets. |
| `vcpkg.json` | Starter manifest | Unpinned: `sdl3`, `bgfx`, `glm`, `entt`, `nlohmann-json`, `harfbuzz`, `fribidi`. No `builtin-baseline`. |
| `assets/localization/{en,fa}/strings.json` | Sample catalogs | 15 keys; both locales complete for those keys; Persian uses ZWNJ. |
| `docs/*.md` | Starter docs | Architecture, roadmap, decisions, multiplayer, localization, asset pipeline. |
| `tests/README.md`, `tools/README.md` | Placeholders | No tests or tools yet. |
| `.gitignore` | Present | Ignores `/build/`, `/out/`, binaries. |

No `.git` directory exists yet — the repository is not under version control.

## 2. Toolchain and dependency verification

Observed on this machine (Windows 11 Pro 10.0.22631):

- `git` 2.45.2.windows.1 available.
- No `cmake`, `cl`, `ninja`, or `vcpkg` on PATH.
- No Visual Studio installation found under `C:\Program Files\Microsoft Visual Studio` or `C:\Program Files (x86)\Microsoft Visual Studio\2022`; only the VS Installer (`vswhere.exe`, `setup.exe`) is present.
- No CMake install at `C:\Program Files\CMake`.
- No vcpkg checkout at `C:\vcpkg`, `C:\src\vcpkg`, or `C:\Users\Ali\vcpkg`.
- Python 3.13 is installed under `%LOCALAPPDATA%\Programs\Python\Python313\`.

**Consequence (original):** A native configure/build/test run was not possible on this host until the documented prerequisites are installed (CMake 3.25+, Visual Studio 2022 with the Desktop development with C++ workload, vcpkg + `VCPKG_ROOT`). This was recorded in `docs/TECHNICAL_DECISIONS.md` and `docs/ROADMAP.md`.

**Resolution (2026-12-18):** The developer host has no Visual Studio and cannot install it, so a Visual-Studio-free path was added: MSYS2 UCRT64 (GCC 16.2.0, Ninja 1.13.2, CMake 4.5.1) with `windows-mingw` / `windows-mingw-release` presets, SDL3 3.4.22, nlohmann/json 3.12.0, GLM 1.0.3, GoogleTest 1.18.0 from MSYS2, and bgfx built from source via `bgfx.cmake` (cloned to `C:/temp/bgfx.cmake` by `tools/setup_mingw.cmd`; bgfx is not an MSYS2 package). Configure, build, 9/9 unit tests, and an interactive launch (Direct3D 12 backend, resize path, clean exit) have been verified. Full details and remaining follow-ups are in `docs/TECHNICAL_DECISIONS.md` TD-011.

## 3. SDL3 API verification (against pinned upstream)

Verified from SDL3 public headers/documentation semantics:

- `SDL_Init(SDL_InitFlags)` returns `bool` (`true` on success) — starter is correct.
- `SDL_CreateWindow(title, w, h, SDL_WindowFlags)` returns `SDL_Window*`; flags used: `SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY` — correct for SDL3.
- Native Win32 handle: `SDL_GetPointerProperty(SDL_GetWindowProperties(window), SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr)` returns `HWND` bit-cast to `void*`. This is the verified SDL3 property path (there is no `SDL_SysWMinfo` in SDL3).
- Events: `SDL_EVENT_QUIT`, `SDL_EVENT_WINDOW_RESIZED`, `SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED`, `SDL_EVENT_WINDOW_CLOSE_REQUESTED`.
- High-DPI: `SDL_GetWindowSizeInPixels(window, &w, &h)` gives framebuffer pixel dimensions; `SDL_GetWindowSize` gives logical size.

## 4. bgfx integration requirements (verified upstream)

- bgfx on Windows links against a WSI backend: `bgfx::PlatformData` is populated from `src/bgfx/platform.h`:
  - `nwh` = `HWND` (Win32), `ndt` = `HINSTANCE` (nullptr acceptable), `context` = nullptr, `backBufferHdr` = nullptr.
- bgfx must be initialized on the main thread with `bgfx::Init init; init.type = bgfx::RendererType::Count; init.resolution.width/height = framebuffer pixel size; init.platformData = pd; bgfx::init(init);`.
  - **Update (verified against bgfx master 1.178.9690 during Phase 1 build):** the public API is now all in `<bgfx/bgfx.h>` (`bgfx/platform.h` was removed); the window is passed in `Init::swapChain` (`nwh`, `ndt`, `width`, `height`, `flags`), and resize uses `bgfx::reset(flags, &swapChain)` with a `SwapChain` descriptor. `src/renderer/Renderer.cpp` implements this verified API.
- Frame loop: `bgfx::frame()` once per presented frame. Resize: `bgfx::reset(flags, &swapChain)` on `SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED`/`SDL_EVENT_WINDOW_RESIZED`.
- Shutdown: `bgfx::shutdown()` before destroying the SDL window.
- Renderer selection: Vulkan/D3D11/D3D12/OpenGL with automatic fallback via `RendererType::Count`; shader binaries require `bgfx::createEmbeddedShader` or compiled `.bin` from `shaderc`. For Phase 1 clear-screen, `bgfx::setViewClear` + `bgfx::touch` + `bgfx::frame` needs no shader programs.
- vcpkg port considerations: `bgfx` in vcpkg provides CMake targets; must be verified after install. `bgfx`'s CMake support in vcpkg exports `bgfx::bgfx` (needs confirmation once installed). Plan: add a small `verify_bgfx_target` step in CMake once toolchain is available.

## 5. Text stack verification strategy (HarfBuzz + FriBidi)

- HarfBuzz and FriBidi are available as vcpkg ports (`harfbuzz`, `fribidi`), both permissively licensed (MIT / LGPL-2.1).
- HarfBuzz shaping will consume Unicode code points with script/language/direction and produce glyph IDs + advances/clusters.
- FriBidi will run the Unicode Bidirectional Algorithm to split paragraph text into visual runs (`FriBidiParType` base direction for `fa` = `FRIBIDI_PAR_RTL`, `en` = `FRIBIDI_PAR_LTR`).
- Text rasterization backend is not yet chosen; deferred to Phase 4. Phase 0 only records the strategy and verifies the ports exist in the manifest.
- Font evaluation: Vazirmatn (SIL OFL 1.1) covers Persian + Latin; not bundled yet (no binary assets added in Phase 1).

## 6. Phase 1 implementation plan (smallest safe slice)

1. Restructure into layered modules under `src/` with clear include dirs:
   - `src/core/` — `Log` (leveled logging to stderr/file), `Config` (key-value settings + defaults), `Clock`/fixed-timestep helper.
   - `src/platform/` — `Window` RAII wrapper over SDL3 window, high-DPI pixel-size query, native handle accessor (Win32 HWND / generic void*), resize/close event translation.
   - `src/renderer/` — `Renderer` RAII wrapper around bgfx init/shutdown/reset/frame, clear-screen rendering via view 0. Gameplay never includes bgfx.
   - `src/app/` — `Application` owning Window + Renderer + event loop + clean shutdown ordering.
   - `src/main.cpp` — thin entry calling `app::run`.
2. CMake: create static lib `cosmic_core` (core, platform, renderer, app) linked by `cosmic_wings`; link `SDL3::SDL3`, bgfx target (guarded verification), add tests via CTest when GTest present.
3. Logging & config: structured log lines with timestamps and levels; default config loaded from an optional `config.json` (nlohmann/json) with sensible defaults; log active locale placeholder.
4. Event loop: quit, window resize/pixel-size change (bgfx reset), basic key/input discovery logging (keyboard + gamepads attached/detached), Escape/quitting.
5. Tests: add GoogleTest test for core utilities (Config parsing, log level filtering, fixed timestep) — compiled only when `find_package(GTest)` succeeds; document how to run.

## 7. Known risks / blockers — resolved status

- ~~Toolchain (MSVC/CMake/vcpkg) absent on this host; cannot execute build/test here.~~ **Resolved:** MinGW/UCRT64 path (`windows-mingw` presets) configured, built, tested (9/9) and run on 2026-12-18; see TD-011.
- bgfx target resolution: CMake supports a CMake package (`bgfx::bgfx` or `bgfx`), pkg-config, `find_library`, or a `bgfx.cmake` source checkout (`C:/temp/bgfx.cmake` or `COSMIC_WINGS_BGFX_SOURCE_DIR`). Verified with the `bgfx.cmake` source path.
- The `windows-vcpkg` (Visual Studio + vcpkg) path remains untested on this host (no Visual Studio); it requires a machine with VS 2022 + vcpkg.
- High-DPI scaling above 100% has not been exercised on the 1920x1080 / 100% host; the pixel-size event path is implemented and resize was exercised at 1:1.
