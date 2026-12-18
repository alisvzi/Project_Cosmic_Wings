# Tests

Automated tests live here and are built by CMake when GoogleTest is available
(`find_package(GTest CONFIG QUIET)`).

Current suite:
- `core_tests.cpp` — Config defaults/load/save/malformed JSON, FixedTimestep
  stepping/cap/negative delta, WallClock monotonicity, Log level setter.

Run after building:
```powershell
ctest --preset windows-mingw   # MinGW / MSYS2 UCRT64 path
ctest --preset windows-debug   # Visual Studio + vcpkg path
```
Status (2026-12-18): 9/9 tests pass with `ctest --preset windows-mingw` (GoogleTest 1.18.0, GCC 16.2.0).

Future test priorities:
- Player input isolation.
- Two-player simultaneous movement and firing.
- Independent health and weapon state.
- Shared wave and score state.
- Translation-key completeness.
- Persian shaping/BiDi test cases.
- Locale switching and persistence.
