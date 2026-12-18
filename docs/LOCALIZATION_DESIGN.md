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
