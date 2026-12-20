#pragma once

#include <glm/glm.hpp>

namespace cw::renderer {

/// 2D camera and 2.5D coordinate conventions.
///
/// World space:
///   - X to the right, Y up, Z towards the viewer (gameplay plane is z = 0).
///   - The canonical playfield is 32 x 18 world units (16:9) centred on the
///     origin: x in [-16, 16], y in [-9, 9].
///   - The camera expands the visible area on wider/narrower viewports so the
///     full playfield is always visible (expand-to-fill), never cropping it.
///
/// Screen space (pixels) uses the SDL/window convention: origin top-left,
/// Y down. NDC uses x in [-1, 1], y in [-1, 1] with Y up.
class Camera2D final {
public:
    static constexpr float kPlayfieldWidth = 32.0f;
    static constexpr float kPlayfieldHeight = 18.0f;
    static constexpr float kDesignAspect = kPlayfieldWidth / kPlayfieldHeight;

    /// Distance from the camera to the z = 0 gameplay plane.
    static constexpr float kCameraDistance = 20.0f;
    static constexpr float kNearPlane = 0.1f;
    static constexpr float kFarPlane = 100.0f;

    Camera2D() = default;

    /// Sets the framebuffer size in pixels. Non-positive values are clamped to 1.
    void setViewport(int pixelWidth, int pixelHeight) noexcept;

    int pixelWidth() const noexcept { return pixelWidth_; }
    int pixelHeight() const noexcept { return pixelHeight_; }
    float aspect() const noexcept;

    /// Camera focus in world space (the point at the centre of the viewport).
    void setPosition(const glm::vec2& center) noexcept { position_ = center; }
    glm::vec2 position() const noexcept { return position_; }

    /// Visible world-space rectangle; at 16:9 it equals the playfield exactly.
    glm::vec2 visibleMin() const noexcept;
    glm::vec2 visibleMax() const noexcept;

    /// The always-visible gameplay safe area (32 x 18 centred on the origin).
    static constexpr glm::vec2 playfieldMin() noexcept {
        return {-kPlayfieldWidth * 0.5f, -kPlayfieldHeight * 0.5f};
    }
    static constexpr glm::vec2 playfieldMax() noexcept {
        return {kPlayfieldWidth * 0.5f, kPlayfieldHeight * 0.5f};
    }

    /// World-space size of one framebuffer pixel.
    glm::vec2 worldPerPixel() const noexcept;

    /// Right-handed view matrix looking down -Z at the gameplay plane.
    glm::mat4 view() const noexcept;

    /// Orthographic projection. bgfx backends differ in clip-space depth:
    /// homogeneousDepth == true means OpenGL-style depth [-1, 1] (use
    /// bgfx::Caps::homogeneousDepth), false means Direct3D-style [0, 1].
    glm::mat4 projection(bool homogeneousDepth) const noexcept;
    glm::mat4 viewProjection(bool homogeneousDepth) const noexcept;

    /// World <-> NDC (normalised device coordinates, Y up).
    glm::vec2 worldToNdc(const glm::vec2& world, bool homogeneousDepth) const noexcept;
    glm::vec2 ndcToWorld(const glm::vec2& ndc, bool homogeneousDepth) const noexcept;

    /// World <-> pixel coordinates (origin top-left, Y down).
    glm::vec2 worldToPixel(const glm::vec2& world, bool homogeneousDepth) const noexcept;
    glm::vec2 pixelToWorld(const glm::vec2& pixel, bool homogeneousDepth) const noexcept;

private:
    int pixelWidth_ = 1280;
    int pixelHeight_ = 720;
    glm::vec2 position_{0.0f, 0.0f};
};

}  // namespace cw::renderer
