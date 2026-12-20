#include "renderer/TextRenderer.h"

#include "core/Log.h"

#include <algorithm>
#include <cstddef>
#include <unordered_map>
#include <utility>

namespace cw::renderer {
namespace {

constexpr const char* kLogCategory = "text";

int nextPowerOfTwoAtLeast(int value) {
    int result = 256;
    while (result < value && result < 2048) {
        result *= 2;
    }
    return std::min(result, 2048);
}

std::uint64_t glyphKey(int fontIndex, std::uint32_t glyphId) {
    return (static_cast<std::uint64_t>(static_cast<std::uint32_t>(fontIndex)) << 32) |
           static_cast<std::uint64_t>(glyphId);
}

}  // namespace

struct GlyphEntry {
    bool rasterized = false;
    int atlasX = 0;
    int atlasY = 0;
    int width = 0;
    int height = 0;
    int bearingX = 0;
    int bearingY = 0;
};

struct TextRendererImpl {
    localization::TextShaper shaper;
    Texture atlas;
    std::vector<std::uint8_t> pixels;
    int atlasWidth = 0;
    int atlasHeight = 0;
    int penX = 0;
    int penY = 0;
    int shelfHeight = 0;
    bool dirty = false;
    bool atlasUploaded = false;
    bool atlasFullWarned = false;
    std::unordered_map<std::uint64_t, GlyphEntry> glyphs;
    float pixelSize = 0.0f;
    float ascent = 0.0f;
    float descent = 0.0f;
    float lineHeight = 0.0f;
};

namespace {

/// Rasterizes and packs one glyph into the atlas on first use.
void ensureGlyph(TextRendererImpl& impl, int fontIndex, std::uint32_t glyphId) {
    const std::uint64_t key = glyphKey(fontIndex, glyphId);
    auto found = impl.glyphs.find(key);
    if (found != impl.glyphs.end() && found->second.rasterized) {
        return;
    }

    GlyphEntry entry;
    localization::GlyphBitmap bitmap;
    if (!impl.shaper.rasterizeGlyph(fontIndex, glyphId, &bitmap)) {
        entry.rasterized = false;
        impl.glyphs[key] = entry;
        return;
    }
    entry.bearingX = bitmap.bearingX;
    entry.bearingY = bitmap.bearingY;
    entry.width = bitmap.width;
    entry.height = bitmap.height;

    // Empty glyphs (space, zero-width marks) need no atlas space.
    if (bitmap.width <= 0 || bitmap.height <= 0) {
        entry.rasterized = true;
        impl.glyphs[key] = entry;
        return;
    }

    const int cellWidth = bitmap.width + 1;
    const int cellHeight = bitmap.height + 1;
    if (impl.penX + cellWidth > impl.atlasWidth) {
        impl.penX = 0;
        impl.penY += impl.shelfHeight;
        impl.shelfHeight = 0;
    }
    if (impl.penY + cellHeight > impl.atlasHeight) {
        if (!impl.atlasFullWarned) {
            impl.atlasFullWarned = true;
            core::Log::warn(kLogCategory, "glyph atlas is full; further glyphs are skipped");
        }
        entry.rasterized = false;
        impl.glyphs[key] = entry;
        return;
    }

    entry.atlasX = impl.penX;
    entry.atlasY = impl.penY;
    for (int row = 0; row < bitmap.height; ++row) {
        const std::uint8_t* source = bitmap.coverage.data() +
                                     static_cast<std::size_t>(row) *
                                         static_cast<std::size_t>(bitmap.width);
        std::uint8_t* destination =
            impl.pixels.data() +
            (static_cast<std::size_t>(entry.atlasY + row) *
                 static_cast<std::size_t>(impl.atlasWidth) +
             static_cast<std::size_t>(entry.atlasX)) *
                4u;
        for (int col = 0; col < bitmap.width; ++col) {
            const std::uint8_t coverage = source[col];
            destination[col * 4 + 0] = 255;
            destination[col * 4 + 1] = 255;
            destination[col * 4 + 2] = 255;
            destination[col * 4 + 3] = coverage;
        }
    }
    impl.penX += cellWidth;
    impl.shelfHeight = std::max(impl.shelfHeight, cellHeight);
    impl.dirty = true;
    entry.rasterized = true;
    impl.glyphs[key] = entry;
}

const GlyphEntry* findGlyph(const TextRendererImpl& impl, int fontIndex, std::uint32_t glyphId) {
    const auto found = impl.glyphs.find(glyphKey(fontIndex, glyphId));
    if (found == impl.glyphs.end() || !found->second.rasterized) {
        return nullptr;
    }
    return &found->second;
}

}  // namespace

TextRenderer::TextRenderer() : impl_(std::make_unique<TextRendererImpl>()) {}

TextRenderer::~TextRenderer() {
    shutdown();
}

bool TextRenderer::initialize(const std::vector<std::filesystem::path>& fontFiles, float pixelSize,
                              std::string* errorOut) {
    shutdown();
    std::string error;
    if (!impl_->shaper.initialize(fontFiles, pixelSize, &error)) {
        if (errorOut != nullptr) {
            *errorOut = error;
        }
        return false;
    }
    impl_->pixelSize = impl_->shaper.pixelSize();
    impl_->ascent = impl_->shaper.ascent();
    impl_->descent = impl_->shaper.descent();
    impl_->lineHeight = impl_->shaper.lineHeight();
    impl_->atlasWidth = nextPowerOfTwoAtLeast(static_cast<int>(impl_->pixelSize * 16.0f));
    impl_->atlasHeight = impl_->atlasWidth;
    impl_->pixels.assign(static_cast<std::size_t>(impl_->atlasWidth) *
                             static_cast<std::size_t>(impl_->atlasHeight) * 4u,
                         0);
    impl_->penX = 0;
    impl_->penY = 0;
    impl_->shelfHeight = 0;
    impl_->dirty = false;
    impl_->atlasUploaded = false;
    impl_->atlasFullWarned = false;
    impl_->glyphs.clear();
    ready_ = true;
    return true;
}

void TextRenderer::shutdown() noexcept {
    if (!impl_) {
        return;
    }
    impl_->atlas.destroy();
    impl_->pixels.clear();
    impl_->glyphs.clear();
    impl_->shaper.shutdown();
    impl_->atlasWidth = 0;
    impl_->atlasHeight = 0;
    impl_->penX = 0;
    impl_->penY = 0;
    impl_->shelfHeight = 0;
    impl_->dirty = false;
    impl_->atlasUploaded = false;
    ready_ = false;
}

localization::ShapedText TextRenderer::layout(std::string_view utf8,
                                              localization::Direction direction) const {
    if (!ready_) {
        return {};
    }
    return impl_->shaper.shape(utf8, direction);
}

glm::vec2 TextRenderer::draw(SpriteBatch& batch, const ShaderHandles& shaders, std::uint8_t viewId,
                             const localization::ShapedText& text, const glm::vec2& anchor,
                             TextAlign align, std::uint32_t color, float depth,
                             float pixelsPerWorldUnit, float scale) {
    if (!ready_ || !text.valid || !(pixelsPerWorldUnit > 0.0f)) {
        return {0.0f, 0.0f};
    }
    TextRendererImpl& impl = *impl_;
    const float worldPerPixel = scale / pixelsPerWorldUnit;
    const glm::vec2 blockSize{text.width * worldPerPixel, text.height * worldPerPixel};

    for (const localization::ShapedLine& line : text.lines) {
        for (const localization::ShapedGlyph& glyph : line.glyphs) {
            ensureGlyph(impl, glyph.fontIndex, glyph.glyphId);
        }
    }

    if (!impl.atlasUploaded) {
        std::string error;
        if (!impl.atlas.createMutableRGBA8(impl.atlasWidth, impl.atlasHeight, &error) ||
            !impl.atlas.updateRGBA8(impl.pixels.data(), &error)) {
            core::Log::warn(kLogCategory, "glyph atlas upload failed: " + error);
            return blockSize;
        }
        impl.dirty = false;
        impl.atlasUploaded = true;
    } else if (impl.dirty) {
        // Update in place: destroying/recreating the texture mid-frame would
        // invalidate draws already submitted with the previous handle.
        std::string error;
        if (!impl.atlas.updateRGBA8(impl.pixels.data(), &error)) {
            core::Log::warn(kLogCategory, "glyph atlas update failed: " + error);
            return blockSize;
        }
        impl.dirty = false;
    }

    batch.begin(viewId, shaders, impl.atlas, BlendMode::Alpha);
    for (std::size_t lineIndex = 0; lineIndex < text.lines.size(); ++lineIndex) {
        const localization::ShapedLine& line = text.lines[lineIndex];
        const float lineTop =
            anchor.y - static_cast<float>(lineIndex) * impl.lineHeight * worldPerPixel;
        const float baseline = lineTop - impl.ascent * worldPerPixel;

        float x0 = 0.0f;
        switch (align) {
            case TextAlign::Start:
                x0 = line.rtl ? -line.width : 0.0f;
                break;
            case TextAlign::End:
                x0 = line.rtl ? 0.0f : -line.width;
                break;
            case TextAlign::Center:
                x0 = -line.width * 0.5f;
                break;
        }

        for (const localization::ShapedGlyph& glyph : line.glyphs) {
            const GlyphEntry* entry = findGlyph(impl, glyph.fontIndex, glyph.glyphId);
            if (entry == nullptr || entry->width <= 0 || entry->height <= 0) {
                continue;
            }
            const float left =
                anchor.x + (x0 + glyph.x + static_cast<float>(entry->bearingX)) * worldPerPixel;
            const float top =
                baseline + (glyph.y + static_cast<float>(entry->bearingY)) * worldPerPixel;
            const float width = static_cast<float>(entry->width) * worldPerPixel;
            const float height = static_cast<float>(entry->height) * worldPerPixel;

            SpriteDraw sprite;
            sprite.position = {left + width * 0.5f, top - height * 0.5f};
            sprite.size = {width, height};
            // SpriteBatch assigns uvMin to the quad's bottom edge and uvMax
            // to its top edge, while the atlas stores glyph rows top-down.
            // Swap V so glyphs render upright.
            sprite.uvMin = {static_cast<float>(entry->atlasX) /
                                static_cast<float>(impl.atlasWidth),
                            static_cast<float>(entry->atlasY + entry->height) /
                                static_cast<float>(impl.atlasHeight)};
            sprite.uvMax = {static_cast<float>(entry->atlasX + entry->width) /
                                static_cast<float>(impl.atlasWidth),
                            static_cast<float>(entry->atlasY) /
                                static_cast<float>(impl.atlasHeight)};
            sprite.color = color;
            sprite.depth = depth;
            batch.draw(sprite);
        }
    }
    batch.end();
    return blockSize;
}

const localization::TextShaper& TextRenderer::shaper() const noexcept {
    return impl_->shaper;
}

}  // namespace cw::renderer
