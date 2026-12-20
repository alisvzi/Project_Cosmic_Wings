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
/// one pixel size; create separate instances for HUD and title sizes.
class TextRenderer final {
public:
    TextRenderer();
    ~TextRenderer();

    TextRenderer(const TextRenderer&) = delete;
    TextRenderer& operator=(const TextRenderer&) = delete;

    /// Loads the font stack (primary first, then fallbacks) and prepares the
    /// shaper and atlas. Text drawing is skipped when this fails.
    bool initialize(const std::vector<std::filesystem::path>& fontFiles, float pixelSize,
                    std::string* errorOut = nullptr);
    void shutdown() noexcept;
    bool isReady() const noexcept { return ready_; }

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
