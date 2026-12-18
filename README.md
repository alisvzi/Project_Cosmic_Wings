# Project Cosmic Wings — Starter

An original 2.5D arcade space shooter inspired by classic cooperative arcade shooters.

## Project decisions

- C++20
- SDL3 for windowing, events, and input
- bgfx as the cross-platform rendering abstraction
- CMake + vcpkg
- Windows-first, with portable architecture
- Single-player and two-player local co-op
- One shared camera / playfield; no split-screen in the initial release
- English (LTR) and Persian (RTL) from the beginning

## Current status (Phase 1 — Application Foundation)

Implemented and documented:

- Layered `src/` layout: `core/` (Log, Config, FixedTimestep/WallClock), `platform/` (SDL3 Window RAII + native handle + hi-DPI pixel size), `renderer/` (bgfx lifecycle + clear-screen render), `app/` (composition root + event loop).
- `CMakeLists.txt`: builds `cosmic_core` static library and `cosmic_wings` executable, links `SDL3::SDL3`, bgfx, `nlohmann_json::nlohmann_json`; optional GoogleTest target `cosmic_core_tests`.
- `vcpkg.json` manifest with the pinned dependency set (versions to be frozen with a `builtin-baseline` once vcpkg is installed).
- Phase 0 assessment in `docs/PHASE_0_ASSESSMENT.md`.
- Build verification on the MinGW/UCRT64 path (GCC 16.2.0, SDL3 3.4.22, bgfx from bgfx.cmake, GoogleTest 1.18.0): configure and build succeed, 9/9 unit tests pass via `ctest --preset windows-mingw`. See `docs/TECHNICAL_DECISIONS.md` TD-011.

Not yet implemented (do not assume otherwise): gameplay, players/co-op, localization runtime, HarfBuzz/FriBidi integration, shaders/models, audio. See `docs/ROADMAP.md`.

## Requirements

- CMake 3.25+
- Git
- A C++20 compiler and one of the two dependency paths below:
  - **Visual Studio path**: Visual Studio 2022 with the **Desktop development with C++** workload (MSVC v143 + Windows SDK) and vcpkg (`VCPKG_ROOT` set).
  - **MinGW path (no Visual Studio required)**: MSYS2 UCRT64 with GCC, Ninja and the packages below.

## Configure / Build / Test — MinGW path (no Visual Studio)

Install MSYS2, then install the toolchain packages. bgfx is not packaged in MSYS2, so it is built from source via [bgfx.cmake](https://github.com/bkaradzic/bgfx.cmake). The one-shot script `tools\setup_mingw.cmd` does all of the following steps for you:

```powershell
winget install --id MSYS2.MSYS2 -e --accept-package-agreements --accept-source-agreements
C:\msys64\usr\bin\pacman.exe -S --noconfirm --needed `
  mingw-w64-ucrt-x86_64-gcc `
  mingw-w64-ucrt-x86_64-ninja `
  mingw-w64-ucrt-x86_64-cmake `
  mingw-w64-ucrt-x86_64-sdl3 `
  mingw-w64-ucrt-x86_64-glm `
  mingw-w64-ucrt-x86_64-nlohmann-json `
  mingw-w64-ucrt-x86_64-gtest `
  git
C:\msys64\usr\bin\bash.exe -lc "git clone --recursive --depth 1 https://github.com/bkaradzic/bgfx.cmake.git /c/temp/bgfx.cmake"
```

Or run the whole setup (MSYS2 install if missing, packages, bgfx source, configure, build, tests) in one go:

```powershell
cmd /c tools\setup_mingw.cmd
```

Then from the project directory in PowerShell:

```powershell
cmake --preset windows-mingw
cmake --build --preset windows-mingw
ctest --preset windows-mingw
.\build-mingw\cosmic_wings.exe
```

The build finds bgfx via a CMake package, pkg-config, `find_library` in `C:/msys64/ucrt64`, or — when none is installed — builds it from `C:/temp/bgfx.cmake` (or `COSMIC_WINGS_BGFX_SOURCE_DIR`) as a subdirectory.

## Configure / Build / Test — Visual Studio + vcpkg path

```powershell
$env:VCPKG_ROOT = "C:\src\vcpkg"
cmake --preset windows-vcpkg
cmake --build --preset windows-debug
ctest --preset windows-debug
.\build\Debug\cosmic_wings.exe
```

If the presets are not used:

```powershell
cmake -S . -B build `
  -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT\scripts\buildsystems\vcpkg.cmake" `
  -DCMAKE_BUILD_TYPE=Debug
cmake --build build --config Debug
```

Optional flags: `-DCOSMIC_WINGS_WARNINGS_AS_ERRORS=ON`, `-DCOSMIC_WINGS_BUILD_TESTS=OFF`.

Runtime options: `cosmic_wings.exe --config path\to\config.json` (missing file is non-fatal; defaults are used). Press `Esc` or close the window to exit.

> Note: the starter host has no Visual Studio and cannot install it, so the `windows-mingw` preset (MSYS2 UCRT64) is the verified build path. `windows-vcpkg` is kept for machines with Visual Studio + vcpkg but is untested here. See `docs/PHASE_0_ASSESSMENT.md` §7 and `docs/TECHNICAL_DECISIONS.md` TD-011.

## Repository map

- `src/core/` — logging, configuration, timing (no SDL3/bgfx)
- `src/platform/` — SDL3 window & native handle boundary
- `src/renderer/` — bgfx device, clear-screen render
- `src/app/` — application composition root & event loop
- `assets/localization/` — translation catalogs
- `docs/` — architecture, roadmap, decisions, co-op, localization, asset pipeline, Phase 0 assessment
- `tests/` — GoogleTest suites (`core_tests.cpp`)
- `tools/` — development utilities
- `MASTER_PROMPT.md` — instruction set for Claude Code

## Development rule

Do not implement the entire game in one pass. Follow `docs/ROADMAP.md`, build and test after each milestone, and keep the architecture documents current.
