# Development Tools

- `setup_mingw.cmd` — one-shot setup for the Visual Studio-free build path: installs MSYS2 UCRT64 packages (if missing), clones `bgfx.cmake` to `C:\temp\bgfx.cmake`, then configures, builds and tests with the `windows-mingw` preset.
- `build_shaderc.cmd` — configures and builds bgfx `shaderc` from `C:\temp\bgfx.cmake` into `build-shaderc/` (reusing the bx/bimg/bgfx sources already fetched into `build-mingw/_deps` when present) and then runs `compile_shaders.cmake`. Only needed when shader sources change.
- `compile_shaders.cmake` — compiles `shaders/glsl/*.sc` with bgfx `shaderc` into embedded C headers in `src/renderer/shaders_generated/` for all bgfx profiles (dxbc, dxil, glsl, essl, spv, wgsl). Usage:
  ```powershell
  cmake -DSHADERC=C:/path/to/shaderc.exe `
        -DBGFX_SHADER_INCLUDE=C:/path/to/bgfx/src `
        -P tools/compile_shaders.cmake
  ```
  The generated headers are committed under `src/renderer/shaders_generated/`
  (36 headers, produced 2026-12-20 for dxbc/dxil/glsl/essl/spv/wgsl), so normal
  builds do not run this. Run `build_shaderc.cmd` again only when shader sources
  change. Requires MSYS2 UCRT64 on `PATH` (`export PATH="/c/msys64/ucrt64/bin:$PATH"`).
- `make_demo_asset.py` — regenerates the original low-poly showcase model
  `assets/models/demo_ship.gltf` (embedded-mesh glTF, 36 vertices / 12 triangles,
  with a looping hover animation). Requires Python 3.
- `rasterize_sprites.py` — renders every SVG in `assets/art/svg/` to a
  high-resolution RGBA PNG in `assets/art/png/` at `--scale` x its canvas
  (default 2x: 512 -> 1024 px, 1024x576 -> 2048x1152), named
  `<stem>_<size>.png` (square) or `<stem>_<w>x<h>.png` (non-square). Incremental
  (skips PNGs newer than their SVG; `--force` re-renders, `--only a,b` filters,
  `--list` prints the plan). Requires `rsvg-convert`
  (`mingw-w64-ucrt-x86_64-librsvg`). Run it after adding or editing an SVG; the
  engine uploads every texture with a mip chain. Usage:
  ```bash
  export PATH="/c/msys64/ucrt64/bin:$PATH"
  python tools/rasterize_sprites.py
  ```
- `review_sprite.py` — rasterizes and reviews an SVG sprite against
  `docs/ART_DIRECTION.md`: validates the SVG rules (canvas, forbidden elements,
  local references), renders 512/256/128/64 px previews with `rsvg-convert`,
  measures coverage, bounding box, margins, clipping, mirror symmetry, centre
  offset and signature-colour share, and writes dark/bright/64 px previews to
  `build-mingw/artcheck/`. Requires `rsvg-convert`
  (`mingw-w64-ucrt-x86_64-librsvg`), `ffmpeg` and Python 3. Usage:
  ```bash
  export PATH="/c/msys64/ucrt64/bin:$PATH"
  python tools/review_sprite.py assets/art/svg/player_raptor.svg
  ```

Future tools may include:
- Asset validation.
- Localization catalog validation.
- Wave/enemy data validation.
- Build and packaging scripts.

Keep tools deterministic and document required versions.
