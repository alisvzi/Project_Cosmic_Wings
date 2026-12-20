#pragma once

#include "localization/Locale.h"

#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace cw::localization {

/// One positioned glyph produced by the shaping pipeline. Coordinates are in
/// pixels at the shaper's pixel size: x grows to the right from the line start
/// (visual order), y is the baseline-relative offset (positive up).
struct ShapedGlyph {
    std::uint32_t glyphId = 0;
    std::uint32_t cluster = 0;  // UTF-8 byte offset of the cluster in the source line
    int fontIndex = 0;          // index into the font stack passed to initialize()
    float x = 0.0f;             // glyph origin (already includes x_offset)
    float y = 0.0f;             // baseline-relative offset (y_offset)
    float advance = 0.0f;       // horizontal advance in pixels
};

struct ShapedLine {
    std::vector<ShapedGlyph> glyphs;  // visual order, left to right
    float width = 0.0f;
    float baseline = 0.0f;  // distance from the line top to the baseline, pixels
    bool rtl = false;       // resolved paragraph direction of this line
};

struct ShapedText {
    std::vector<ShapedLine> lines;
    float width = 0.0f;       // widest line
    float height = 0.0f;      // total block height
    float lineHeight = 0.0f;  // baseline-to-baseline distance
    Direction baseDirection = Direction::Ltr;
    bool usedFallback = false;  // at least one glyph came from a non-primary font
    bool valid = false;         // false when shaping is unavailable or empty input failed
};

/// Rasterized glyph coverage bitmap (FreeType, 8-bit gray), used by the renderer
/// to fill its texture atlas.
struct GlyphBitmap {
    int width = 0;
    int height = 0;
    int bearingX = 0;  // bitmap left edge relative to the pen origin, pixels
    int bearingY = 0;  // bitmap top edge above the baseline, pixels (up positive)
    std::vector<std::uint8_t> coverage;  // width * height, rows top-down, 0..255
};

/// Implementation state (defined in TextShaper.cpp).
struct TextShaperImpl;

/// Text shaping pipeline: FreeType faces + HarfBuzz shaping + FriBidi Unicode
/// Bidirectional Algorithm. CPU-only (no SDL3, bgfx or GPU dependency), so it
/// is unit-testable in isolation. When the libraries were not found at build
/// time the shaper reports isInitialized() == false and shape() returns an
/// invalid ShapedText.
class TextShaper final {
public:
    TextShaper();
    ~TextShaper();

    TextShaper(const TextShaper&) = delete;
    TextShaper& operator=(const TextShaper&) = delete;

    /// Loads font faces in priority order: the first is the primary font, the
    /// rest are fallbacks used per character when the primary lacks a glyph.
    bool initialize(const std::vector<std::filesystem::path>& fontFiles, float pixelSize,
                    std::string* errorOut = nullptr);
    void shutdown() noexcept;
    bool isInitialized() const noexcept;

    /// Shapes one paragraph; '\n' (or "\r\n") starts a new line. Mixed
    /// scripts, BiDi runs, punctuation and digits are handled by FriBidi and
    /// HarfBuzz — strings are never reversed manually.
    ShapedText shape(std::string_view utf8, Direction baseDirection) const;

    /// Index of the first font in the stack that contains `codepoint`, or -1.
    int fontFor(char32_t codepoint) const;

    /// Rasterizes a glyph from a font in the stack into an 8-bit coverage
    /// bitmap. Space and other empty glyphs succeed with width/height == 0.
    bool rasterizeGlyph(int fontIndex, std::uint32_t glyphId, GlyphBitmap* out) const;

    int fontCount() const noexcept;
    float pixelSize() const noexcept;
    float ascent() const noexcept;    // primary font ascender at pixelSize (positive, up)
    float descent() const noexcept;   // distance below the baseline (positive, down)
    float lineHeight() const noexcept;
    const std::string& fontName(int fontIndex) const;

private:
    std::unique_ptr<TextShaperImpl> impl_;
};

}  // namespace cw::localization
