# Development Tools

- `setup_mingw.cmd` — one-shot setup for the Visual Studio-free build path: installs MSYS2 UCRT64 packages (if missing), clones `bgfx.cmake` to `C:\temp\bgfx.cmake`, then configures, builds and tests with the `windows-mingw` preset.

Future tools may include:
- Asset validation.
- Localization catalog validation.
- Shader compilation wrappers.
- Wave/enemy data validation.
- Build and packaging scripts.

Keep tools deterministic and document required versions.
