# Localization Design

## Supported locales
- `en`: English, LTR.
- `fa`: Persian/Farsi, RTL.

## Requirements
- UTF-8 translation catalogs.
- Stable string keys.
- Runtime language switching.
- Persistent locale preference.
- Missing-key diagnostics and fallback.
- Parameterized strings and pluralization support.
- Correct Persian joining/shaping.
- Unicode Bidirectional Algorithm support.
- Mixed RTL/LTR runs, punctuation, digits and symbols.
- Font fallback and verified font licensing.
- RTL-aware layout mirroring, without incorrectly mirroring universal icons.

## Recommended implementation direction
Evaluate HarfBuzz for shaping and FriBidi for Unicode BiDi processing. Confirm their API/version compatibility and integrate them with the selected text rendering pipeline. UTF-8 storage alone does not provide shaping or BiDi layout.

Do not reverse strings manually. Do not assume that right-aligning text is sufficient for Persian.

## Catalog examples
See `assets/localization/en/strings.json` and `assets/localization/fa/strings.json`.

All user-facing text must come from localization keys, including menus, HUD, tutorials, notifications, settings, errors and results.

## Implementation status (Phase 4, 2026-12-20)

Implemented and verified on `windows-mingw` (see TD-014):

- **Catalogs** — `assets/localization/{en,fa}/strings.json`, flat UTF-8 JSON `{ "KEY": "text" }`. Keys are validated against `[A-Z][A-Z0-9_]*`; duplicate keys, non-string values, nested objects and empty values are rejected without modifying the loaded catalog. Current keys cover menu entries, HUD labels (score, wave, lives, player labels, overdrive, locale hint, language name), the mixed-script sample line and `GAME_OVER`.
- **Loader and service** — `localization::TranslationCatalog` (SAX JSON loader, `extractPlaceholders`, `compareCatalogs`), `localization::Localization` (`loadFromDirectory`, `setLocale`/`setLocaleFromCode`, `translate` with active → fallback → key resolution, `format` for `{name}` placeholders, `validate()`, missing-key diagnostics, `generation()` counter).
- **Shaping and BiDi** — `localization::TextShaper` on FreeType + HarfBuzz + FriBidi: UTF-8 decode, FriBidi embedding levels/brackets, run splitting by level and font, HarfBuzz shaping with RTL runs converted to logical order, visual reordering, cluster mapping to UTF-8 byte offsets. Do not reverse strings manually — the shaper handles ordering.
- **Fonts and fallback** — `Oxanium.ttf` (Latin primary) and `Vazirmatn-Regular.ttf` (Persian fallback), both OFL; per-codepoint selection via nominal glyph coverage. ZWNJ/ZWJ/bidi marks inherit the neighbour font so joining and ligatures survive.
- **Rendering** — `renderer::TextRenderer` with a mutable shelf-packed glyph atlas and direction-relative `TextAlign::{Start, Center, End}`. `app::GameScene` draws the localized HUD (mirrored per direction), `app::DemoScene` draws the localized menu block anchored at the logical start edge. The atlas is resolution-aware (TD-026): glyphs are rasterized at the scene target's pixels-per-world-unit (`designPx × ppu / 60`) and the atlas is rebuilt when that density changes, so shaped text keeps its world-space layout at 1080p, 2K, 4K and any render scale.
- **Runtime switching** — `L` toggles English ↔ Persian without restart; `--locale <en|fa>` and config key `locale` set the startup locale. `Localization::generation()` increments on effective switches.
- **Mixed-script sample** — `HUD_SAMPLE_MIXED` (`امتیاز 1,250 — Cosmic Wings • موج 3 (Wave 3)` / `Cosmic Wings — Score 1,250 • 3 موج (Wave 3)`) is rendered in the `DemoScene` menu in both locales and verified via screenshots. Since Phase 5 the in-game HUD shows only real gameplay values (the sample line was removed from `GameScene`).

Still open from the requirements above: persistent locale preference (Phase 7 persistence), pluralization support, and locale selection UI (Phase 7 settings).

## Phase 5 additions (2026-12-20)

- New keys in both catalogs: `HUD_HP`, `HUD_SHIELD`, `HUD_RESPAWN` (`Respawn {seconds}s` / `بازگشت {seconds} ثانیه`), `HUD_DEFEATED` (`Out` / `خارج`), `WAVE_CLEAR` (`Wave Clear!` / `موج تمام شد!`), `WAVE_CLEAR_BONUS` (`+{points} bonus` / `امتیاز جایزه: {points}`).
- The Persian bonus line deliberately avoids a leading `+`: U+002B has bidi class ES, so in an RTL paragraph a leading `+` before digits resolves to the paragraph direction and is placed at the far right (`250+`). This is correct UBA behaviour; the phrase `امتیاز جایزه: {points}` reads naturally and keeps the number at the end of the RTL sentence.
- The wave-clear banner is centered and identical in both directions; per-player HUD rows remain anchored to each player's side and mirror with the locale. Verified in-app for `en` and `fa`.
