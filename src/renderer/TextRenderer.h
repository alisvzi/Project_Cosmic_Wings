#pragma once

#include "localization/Locale.h"
#include "localization/TextShaper.h"
#include "renderer/ShaderLibrary.h"
#include "renderer/SpriteBatch.h"
#include "renderer/Texture.h"

#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include <glm/glm.hpp>

namespace cw::renderer {

/// Horizontal alignment. Start/End follow the resolved direction of each line:
/// Start is the leading edge (left in LTR, right in RTL), End the trailing edge.
/// This mirrors layout for RTL locales without hard-coding left/right.
enum class TextAlign {
    Start,
    Center,
    End,
};

/// Implementation state (defined in TextRenderer.cpp).
struct TextRendererImpl;

/// Renders shaped text (FreeType + HarfBuzz + FriBidi through
/// localization::TextShaper) as textured quads in a SpriteBatch, using a
/// dynamically packed glyph atlas owned by this renderer. One instance handles
/// one design pixel size; create separate instances for HUD and title sizes.
///
/// Resolution awareness (TD-026): the pixel size passed to initialize() is a
/// *design* size authored for the 1080p reference layout, where the 18-unit
/// playfield spans 1080 px (60 px per world unit). The glyph atlas is
/// rasterized at `designSize * pixelsPerWorldUnit / 60`, so text keeps the same
/// world-space size at any resolution while its glyphs are rasterized at the
/// real scene-target density (26 design px -> 26 px at 1080p, 35 px at 1440p,
/// 52 px at 2160p, 20 px at render scale 0.75). setPixelsPerWorldUnit() (also
/// called from draw()) re-rasterizes the atlas when the rounded size changes.
class TextRenderer final {
public:
    /// Design density: the 18-unit playfield at 1080p = 60 px per world unit.
    static constexpr float kDesignPixelsPerWorldUnit = 60.0f;
    static constexpr int kMinRasterPixelSize = 8;
    static constexpr int kMaxRasterPixelSize = 256;

    TextRenderer();
    ~TextRenderer();

    TextRenderer(const TextRenderer&) = delete;
    TextRenderer& operator=(const TextRenderer&) = delete;

    /// Loads the font stack (primary first, then fallbacks) and prepares the
    /// shaper and atlas. Text drawing is skipped when this fails. `pixelSize`
    /// is the design pixel size at the 1080p reference density.
    bool initialize(const std::vector<std::filesystem::path>& fontFiles, float pixelSize,
                    std::string* errorOut = nullptr);
    void shutdown() noexcept;
    bool isReady() const noexcept { return ready_; }

    /// Raster pixel size for a design size at a given scene density
    /// (pixelsPerWorldUnit = 1 / camera.worldPerPixel().x). Rounded to whole
    /// pixels and clamped to [kMinRasterPixelSize, kMaxRasterPixelSize]; an
    /// invalid density falls back to the 1080p reference density.
    static int rasterPixelSizeFor(float designPixelSize, float pixelsPerWorldUnit) noexcept;

    /// Updates the raster pixel size for the current scene density and
    /// re-rasterizes the glyph atlas when the rounded pixel size changed.
    /// Cheap when unchanged; call it before layout math that reads
    /// shaper().lineHeight() so line steps use the current raster size.
    void setPixelsPerWorldUnit(float pixelsPerWorldUnit);

    /// Current raster pixel size of the atlas (design size at 1080p density).
    float rasterPixelSize() const noexcept;

    /// Shapes text with the owned shaper (never touches the GPU).
    localization::ShapedText layout(std::string_view utf8,
                                    localization::Direction direction) const;

    /// Draws shaped text. `anchor` is the top edge of the text block and the
    /// horizontal reference point selected by `align`, in world units.
    /// `pixelsPerWorldUnit` converts glyph pixels to world units (for example
    /// `1.0f / camera.worldPerPixel().x`). Returns the block size in world units.
    glm::vec2 draw(SpriteBatch& batch, const ShaderHandles& shaders, std::uint8_t viewId,
                   const localization::ShapedText& text, const glm::vec2& anchor,
                   TextAlign align, std::uint32_t color, float depth, float pixelsPerWorldUnit,
                   float scale = 1.0f);

    const localization::TextShaper& shaper() const noexcept;

private:
    std::unique_ptr<TextRendererImpl> impl_;
    bool ready_ = false;
};

}  // namespace cw::renderer
