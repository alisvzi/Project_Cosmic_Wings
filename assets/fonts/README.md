# Bundled fonts

Both fonts are distributed under the SIL Open Font License 1.1 (OFL-1.1).
License texts are committed next to the font files.

| File | Role | Source |
| --- | --- | --- |
| `Oxanium.ttf` | Primary Latin font (HUD, menus, numbers) | Oxanium by Severin Meyer — Google Fonts (`ofl/oxanium`) |
| `Vazirmatn-Regular.ttf` | Persian fallback font (Arabic script shaping) | Vazirmatn by Saber Rastikerdar — Google Fonts (`ofl/vazirmatn`) |

`Oxanium.ttf` and `Vazirmatn-Regular.ttf` are variable-weight TTFs; the text
pipeline uses the default instance at the requested pixel size via FreeType.
The font stack order in `app::AssetPaths::defaultFontFiles()` is
`[Oxanium.ttf, Vazirmatn-Regular.ttf]`: `localization::TextShaper` selects the
first font that has a nominal glyph for each codepoint, so Latin text uses
Oxanium and Persian text falls back to Vazirmatn. Glyphs shared by both
(e.g. digits, punctuation) use the primary font; ZWNJ/ZWJ and bidi marks
inherit the neighbouring font so joining is preserved.

License files:
- `OFL-Oxanium.txt`
- `OFL-Vazirmatn.txt`
