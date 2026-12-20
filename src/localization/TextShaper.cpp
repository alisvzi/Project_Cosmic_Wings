#include "localization/TextShaper.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <numeric>
#include <utility>

#if defined(COSMIC_WINGS_HAS_TEXT_SHAPING)
#include <ft2build.h>
#include FT_FREETYPE_H

#include <fribidi/fribidi.h>
#include <harfbuzz/hb-ft.h>
#include <harfbuzz/hb.h>
#endif

namespace cw::localization {
namespace {

void setError(std::string* errorOut, const std::string& message) {
    if (errorOut != nullptr) {
        *errorOut = message;
    }
}

struct DecodedCodepoint {
    char32_t codepoint = 0;
    std::uint32_t byteOffset = 0;
};

/// Minimal UTF-8 decoder: invalid sequences become U+FFFD and consume one byte.
std::vector<DecodedCodepoint> decodeUtf8(std::string_view text) {
    std::vector<DecodedCodepoint> out;
    out.reserve(text.size());
    std::size_t i = 0;
    while (i < text.size()) {
        const auto b0 = static_cast<unsigned char>(text[i]);
        char32_t cp = 0xFFFD;
        std::size_t len = 1;
        if (b0 < 0x80) {
            cp = b0;
        } else if ((b0 & 0xE0) == 0xC0) {
            len = 2;
            cp = b0 & 0x1Fu;
        } else if ((b0 & 0xF0) == 0xE0) {
            len = 3;
            cp = b0 & 0x0Fu;
        } else if ((b0 & 0xF8) == 0xF0) {
            len = 4;
            cp = b0 & 0x07u;
        }
        bool ok = i + len <= text.size();
        if (ok) {
            for (std::size_t k = 1; k < len; ++k) {
                const auto bk = static_cast<unsigned char>(text[i + k]);
                if ((bk & 0xC0) != 0x80) {
                    ok = false;
                    break;
                }
                cp = (cp << 6) | (bk & 0x3Fu);
            }
        }
        if (!ok || cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) {
            cp = 0xFFFD;
            len = 1;
        }
        out.push_back({cp, static_cast<std::uint32_t>(i)});
        i += len;
    }
    return out;
}

/// ZWNJ/ZWJ and explicit direction marks: they carry no glyph of their own and
/// inherit the font of their neighbour so they stay inside the shaping run.
bool isFormattingControl(char32_t cp) {
    return cp == 0x200C || cp == 0x200D || (cp >= 0x200E && cp <= 0x200F) ||
           (cp >= 0x202A && cp <= 0x202E) || (cp >= 0x2066 && cp <= 0x2069) || cp == 0xFEFF;
}

}  // namespace

#if defined(COSMIC_WINGS_HAS_TEXT_SHAPING)

namespace {

struct FontEntry {
    std::vector<std::uint8_t> data;
    FT_Face face = nullptr;
    hb_font_t* hbFont = nullptr;
    std::string name;
};

}  // namespace

struct TextShaperImpl {
    FT_Library library = nullptr;
    std::vector<FontEntry> fonts;
    float pixelSize = 0.0f;
    float ascent = 0.0f;
    float descent = 0.0f;
    float lineHeight = 0.0f;
    bool initialized = false;
};

namespace {

int fontIndexForCodepoint(const TextShaperImpl& impl, char32_t cp) {
    for (std::size_t i = 0; i < impl.fonts.size(); ++i) {
        hb_codepoint_t glyph = 0;
        if (hb_font_get_nominal_glyph(impl.fonts[i].hbFont, static_cast<hb_codepoint_t>(cp),
                                      &glyph) &&
            glyph != 0) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

ShapedLine shapeLine(const TextShaperImpl& impl, std::string_view line,
                     Direction baseDirection, bool& usedFallback) {
    ShapedLine result;
    result.baseline = impl.ascent;
    result.rtl = baseDirection == Direction::Rtl;

    const std::vector<DecodedCodepoint> decoded = decodeUtf8(line);
    const int count = static_cast<int>(decoded.size());
    if (count == 0) {
        return result;
    }

    std::vector<FriBidiChar> logical(static_cast<std::size_t>(count));
    for (int i = 0; i < count; ++i) {
        logical[static_cast<std::size_t>(i)] =
            static_cast<FriBidiChar>(decoded[static_cast<std::size_t>(i)].codepoint);
    }

    // Font selection per logical codepoint (first font in the stack wins).
    std::vector<int> fonts(static_cast<std::size_t>(count), -1);
    for (int i = 0; i < count; ++i) {
        fonts[static_cast<std::size_t>(i)] =
            fontIndexForCodepoint(impl, decoded[static_cast<std::size_t>(i)].codepoint);
    }
    for (int i = 0; i < count; ++i) {
        if (fonts[static_cast<std::size_t>(i)] >= 0) {
            continue;
        }
        if (!isFormattingControl(decoded[static_cast<std::size_t>(i)].codepoint)) {
            continue;
        }
        if (i > 0 && fonts[static_cast<std::size_t>(i - 1)] >= 0) {
            fonts[static_cast<std::size_t>(i)] = fonts[static_cast<std::size_t>(i - 1)];
        } else if (i + 1 < count && fonts[static_cast<std::size_t>(i + 1)] >= 0) {
            fonts[static_cast<std::size_t>(i)] = fonts[static_cast<std::size_t>(i + 1)];
        }
    }
    for (int i = 0; i < count; ++i) {
        if (fonts[static_cast<std::size_t>(i)] < 0) {
            fonts[static_cast<std::size_t>(i)] = 0;  // .notdef from the primary font
        }
    }

    // Unicode Bidirectional Algorithm: types, bracket pairs, embedding levels.
    std::vector<FriBidiCharType> types(static_cast<std::size_t>(count));
    std::vector<FriBidiBracketType> brackets(static_cast<std::size_t>(count));
    std::vector<FriBidiLevel> levels(static_cast<std::size_t>(count), 0);
    fribidi_get_bidi_types(logical.data(), count, types.data());
    fribidi_get_bracket_types(logical.data(), count, types.data(), brackets.data());

    FriBidiParType paragraphType =
        baseDirection == Direction::Rtl ? FRIBIDI_PAR_RTL : FRIBIDI_PAR_LTR;
    FriBidiLevel maxLevel = fribidi_get_par_embedding_levels_ex(
        types.data(), brackets.data(), count, &paragraphType, levels.data());
    if (maxLevel == 0) {
        // Should not happen for valid input; degrade to a single-direction line.
        paragraphType = baseDirection == Direction::Rtl ? FRIBIDI_PAR_RTL : FRIBIDI_PAR_LTR;
        std::fill(levels.begin(), levels.end(),
                  static_cast<FriBidiLevel>(paragraphType == FRIBIDI_PAR_RTL ? 1 : 0));
    }
    result.rtl = FRIBIDI_IS_RTL(paragraphType) != 0;

    // Visual order of the codepoints for the line (logical indices stay in `map`).
    std::vector<FriBidiChar> visual = logical;
    std::vector<FriBidiStrIndex> map(static_cast<std::size_t>(count));
    std::iota(map.begin(), map.end(), 0);
    fribidi_reorder_line(FRIBIDI_FLAGS_DEFAULT, types.data(), count, 0, paragraphType,
                         levels.data(), visual.data(), map.data());

    // Split the visual sequence into runs of equal embedding level and font.
    float penX = 0.0f;
    int runStart = 0;
    while (runStart < count) {
        const int logicalStart = map[static_cast<std::size_t>(runStart)];
        const FriBidiLevel level = levels[static_cast<std::size_t>(logicalStart)];
        const int fontIndex = fonts[static_cast<std::size_t>(logicalStart)];
        int runEnd = runStart + 1;
        while (runEnd < count) {
            const int logicalIndex = map[static_cast<std::size_t>(runEnd)];
            if (levels[static_cast<std::size_t>(logicalIndex)] != level ||
                fonts[static_cast<std::size_t>(logicalIndex)] != fontIndex) {
                break;
            }
            ++runEnd;
        }

        const int runLength = runEnd - runStart;
        const bool runRtl = (level & 1u) != 0;
        std::vector<hb_codepoint_t> runCodepoints(static_cast<std::size_t>(runLength));
        std::vector<int> runVisualPosition(static_cast<std::size_t>(runLength));
        for (int j = 0; j < runLength; ++j) {
            const int visualPosition = runRtl ? (runEnd - 1 - j) : (runStart + j);
            runVisualPosition[static_cast<std::size_t>(j)] = visualPosition;
            runCodepoints[static_cast<std::size_t>(j)] =
                static_cast<hb_codepoint_t>(visual[static_cast<std::size_t>(visualPosition)]);
        }

        hb_buffer_t* buffer = hb_buffer_create();
        hb_buffer_add_utf32(buffer, runCodepoints.data(), runLength, 0, runLength);
        hb_buffer_set_direction(buffer, runRtl ? HB_DIRECTION_RTL : HB_DIRECTION_LTR);
        hb_buffer_guess_segment_properties(buffer);
        hb_shape(impl.fonts[static_cast<std::size_t>(fontIndex)].hbFont, buffer, nullptr, 0);

        unsigned glyphCount = 0;
        const hb_glyph_info_t* infos = hb_buffer_get_glyph_infos(buffer, &glyphCount);
        const hb_glyph_position_t* positions = hb_buffer_get_glyph_positions(buffer, &glyphCount);
        for (unsigned g = 0; g < glyphCount; ++g) {
            ShapedGlyph glyph;
            glyph.glyphId = infos[g].codepoint;
            glyph.fontIndex = fontIndex;
            const int runIndex =
                std::clamp(static_cast<int>(infos[g].cluster), 0, runLength - 1);
            const int visualPosition = runVisualPosition[static_cast<std::size_t>(runIndex)];
            const int logicalIndex = map[static_cast<std::size_t>(visualPosition)];
            glyph.cluster = decoded[static_cast<std::size_t>(logicalIndex)].byteOffset;
            glyph.x = penX + static_cast<float>(positions[g].x_offset) / 64.0f;
            glyph.y = static_cast<float>(positions[g].y_offset) / 64.0f;
            glyph.advance = static_cast<float>(positions[g].x_advance) / 64.0f;
            penX += glyph.advance;
            result.glyphs.push_back(glyph);
            if (fontIndex != 0) {
                usedFallback = true;
            }
        }
        hb_buffer_destroy(buffer);
        runStart = runEnd;
    }

    result.width = penX;
    return result;
}

}  // namespace

#else  // !COSMIC_WINGS_HAS_TEXT_SHAPING

struct TextShaperImpl {
    std::vector<std::string> fontNames;
    float pixelSize = 0.0f;
    float ascent = 0.0f;
    float descent = 0.0f;
    float lineHeight = 0.0f;
    bool initialized = false;
};

#endif

TextShaper::TextShaper() : impl_(std::make_unique<TextShaperImpl>()) {}

TextShaper::~TextShaper() {
    shutdown();
}

bool TextShaper::initialize(const std::vector<std::filesystem::path>& fontFiles, float pixelSize,
                            std::string* errorOut) {
    shutdown();
    if (fontFiles.empty()) {
        setError(errorOut, "no font files supplied");
        return false;
    }
    if (!(pixelSize >= 1.0f)) {
        setError(errorOut, "pixel size must be at least 1");
        return false;
    }

#if defined(COSMIC_WINGS_HAS_TEXT_SHAPING)
    if (FT_Init_FreeType(&impl_->library) != 0) {
        impl_->library = nullptr;
        setError(errorOut, "FreeType initialization failed");
        return false;
    }
    impl_->pixelSize = static_cast<float>(std::lround(pixelSize));

    for (const std::filesystem::path& path : fontFiles) {
        std::ifstream file(path, std::ios::binary | std::ios::ate);
        if (!file) {
            setError(errorOut, "cannot open font file: " + path.string());
            shutdown();
            return false;
        }
        const std::streamsize size = file.tellg();
        if (size <= 0) {
            setError(errorOut, "font file is empty: " + path.string());
            shutdown();
            return false;
        }
        file.seekg(0, std::ios::beg);
        FontEntry entry;
        entry.data.resize(static_cast<std::size_t>(size));
        if (!file.read(reinterpret_cast<char*>(entry.data.data()), size)) {
            setError(errorOut, "cannot read font file: " + path.string());
            shutdown();
            return false;
        }
        if (FT_New_Memory_Face(impl_->library, entry.data.data(),
                               static_cast<FT_Long>(entry.data.size()), 0,
                               &entry.face) != 0) {
            setError(errorOut, "unsupported font file: " + path.string());
            shutdown();
            return false;
        }
        if (FT_Set_Pixel_Sizes(entry.face, 0, static_cast<FT_UInt>(impl_->pixelSize)) != 0) {
            FT_Done_Face(entry.face);
            entry.face = nullptr;
            setError(errorOut, "cannot set pixel size for font: " + path.string());
            shutdown();
            return false;
        }
        entry.hbFont = hb_ft_font_create_referenced(entry.face);
        if (entry.hbFont == nullptr) {
            FT_Done_Face(entry.face);
            entry.face = nullptr;
            setError(errorOut, "HarfBuzz font creation failed: " + path.string());
            shutdown();
            return false;
        }
        if (entry.face->family_name != nullptr) {
            entry.name = entry.face->family_name;
        } else {
            entry.name = path.stem().string();
        }
        impl_->fonts.push_back(std::move(entry));
    }

    float maxAscent = 0.0f;
    float maxDescent = 0.0f;
    for (const FontEntry& entry : impl_->fonts) {
        const FT_Size_Metrics& metrics = entry.face->size->metrics;
        maxAscent = std::max(maxAscent, static_cast<float>(metrics.ascender) / 64.0f);
        maxDescent = std::max(maxDescent, static_cast<float>(-metrics.descender) / 64.0f);
    }
    impl_->ascent = maxAscent;
    impl_->descent = maxDescent;
    impl_->lineHeight = std::max(1.0f, maxAscent + maxDescent);
    impl_->initialized = true;
    return true;
#else
    (void)fontFiles;
    (void)pixelSize;
    setError(errorOut,
             "text shaping unavailable: build with FreeType, HarfBuzz and FriBidi installed");
    return false;
#endif
}

void TextShaper::shutdown() noexcept {
    if (!impl_) {
        return;
    }
#if defined(COSMIC_WINGS_HAS_TEXT_SHAPING)
    for (FontEntry& entry : impl_->fonts) {
        if (entry.hbFont != nullptr) {
            hb_font_destroy(entry.hbFont);
            entry.hbFont = nullptr;
        }
        if (entry.face != nullptr) {
            FT_Done_Face(entry.face);
            entry.face = nullptr;
        }
        entry.data.clear();
    }
    impl_->fonts.clear();
    if (impl_->library != nullptr) {
        FT_Done_FreeType(impl_->library);
        impl_->library = nullptr;
    }
#endif
    impl_->pixelSize = 0.0f;
    impl_->ascent = 0.0f;
    impl_->descent = 0.0f;
    impl_->lineHeight = 0.0f;
    impl_->initialized = false;
}

bool TextShaper::isInitialized() const noexcept {
    return impl_ && impl_->initialized;
}

ShapedText TextShaper::shape(std::string_view utf8, Direction baseDirection) const {
    ShapedText result;
    result.baseDirection = baseDirection;
    if (!isInitialized()) {
        return result;
    }
#if defined(COSMIC_WINGS_HAS_TEXT_SHAPING)
    result.valid = true;
    result.lineHeight = impl_->lineHeight;
    bool usedFallback = false;

    std::size_t start = 0;
    while (true) {
        const std::size_t newline = utf8.find('\n', start);
        std::string_view line = newline == std::string_view::npos
                                    ? utf8.substr(start)
                                    : utf8.substr(start, newline - start);
        if (!line.empty() && line.back() == '\r') {
            line.remove_suffix(1);
        }
        ShapedLine shaped = shapeLine(*impl_, line, baseDirection, usedFallback);
        result.width = std::max(result.width, shaped.width);
        result.lines.push_back(std::move(shaped));
        if (newline == std::string_view::npos) {
            break;
        }
        start = newline + 1;
    }
    result.usedFallback = usedFallback;
    result.height = result.lineHeight * static_cast<float>(result.lines.size());
#else
    (void)utf8;
    (void)baseDirection;
#endif
    return result;
}

int TextShaper::fontFor(char32_t codepoint) const {
#if defined(COSMIC_WINGS_HAS_TEXT_SHAPING)
    if (!isInitialized()) {
        return -1;
    }
    return fontIndexForCodepoint(*impl_, codepoint);
#else
    (void)codepoint;
    return -1;
#endif
}

bool TextShaper::rasterizeGlyph(int fontIndex, std::uint32_t glyphId, GlyphBitmap* out) const {
#if defined(COSMIC_WINGS_HAS_TEXT_SHAPING)
    if (!isInitialized() || out == nullptr || fontIndex < 0 ||
        fontIndex >= static_cast<int>(impl_->fonts.size())) {
        return false;
    }
    FT_Face face = impl_->fonts[static_cast<std::size_t>(fontIndex)].face;
    if (FT_Load_Glyph(face, static_cast<FT_UInt>(glyphId), FT_LOAD_DEFAULT) != 0) {
        return false;
    }
    if (FT_Render_Glyph(face->glyph, FT_RENDER_MODE_NORMAL) != 0) {
        return false;
    }
    const FT_GlyphSlot slot = face->glyph;
    const FT_Bitmap& bitmap = slot->bitmap;
    out->width = static_cast<int>(bitmap.width);
    out->height = static_cast<int>(bitmap.rows);
    out->bearingX = slot->bitmap_left;
    out->bearingY = slot->bitmap_top;
    out->coverage.clear();
    if (bitmap.width == 0 || bitmap.rows == 0) {
        return true;
    }
    if (bitmap.pixel_mode != FT_PIXEL_MODE_GRAY) {
        return false;
    }
    const std::size_t rowBytes = static_cast<std::size_t>(bitmap.width);
    out->coverage.resize(rowBytes * static_cast<std::size_t>(bitmap.rows));
    for (unsigned row = 0; row < bitmap.rows; ++row) {
        const unsigned char* source =
            bitmap.buffer + static_cast<std::ptrdiff_t>(row) * bitmap.pitch;
        std::memcpy(out->coverage.data() + static_cast<std::size_t>(row) * rowBytes, source,
                    rowBytes);
    }
    return true;
#else
    (void)fontIndex;
    (void)glyphId;
    (void)out;
    return false;
#endif
}

int TextShaper::fontCount() const noexcept {
#if defined(COSMIC_WINGS_HAS_TEXT_SHAPING)
    return static_cast<int>(impl_->fonts.size());
#else
    return 0;
#endif
}

float TextShaper::pixelSize() const noexcept {
    return impl_ ? impl_->pixelSize : 0.0f;
}

float TextShaper::ascent() const noexcept {
    return impl_ ? impl_->ascent : 0.0f;
}

float TextShaper::descent() const noexcept {
    return impl_ ? impl_->descent : 0.0f;
}

float TextShaper::lineHeight() const noexcept {
    return impl_ ? impl_->lineHeight : 0.0f;
}

const std::string& TextShaper::fontName(int fontIndex) const {
    static const std::string kEmpty;
#if defined(COSMIC_WINGS_HAS_TEXT_SHAPING)
    if (impl_ && fontIndex >= 0 && fontIndex < static_cast<int>(impl_->fonts.size())) {
        return impl_->fonts[static_cast<std::size_t>(fontIndex)].name;
    }
#else
    (void)fontIndex;
#endif
    return kEmpty;
}

}  // namespace cw::localization
