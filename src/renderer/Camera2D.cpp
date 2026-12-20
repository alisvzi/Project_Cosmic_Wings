#include "renderer/Camera2D.h"

#include <glm/gtc/matrix_transform.hpp>

namespace cw::renderer {
namespace {

struct HalfExtents {
    float halfWidth;
    float halfHeight;
};

HalfExtents halfExtentsFor(int pixelWidth, int pixelHeight) {
    const float aspect = static_cast<float>(pixelWidth) / static_cast<float>(pixelHeight);
    const float playfieldHalfW = Camera2D::kPlayfieldWidth * 0.5f;
    const float playfieldHalfH = Camera2D::kPlayfieldHeight * 0.5f;
    if (aspect >= Camera2D::kDesignAspect) {
        // Wider than 16:9: keep the full height, extend horizontally.
        return {playfieldHalfH * aspect, playfieldHalfH};
    }
    // Taller than 16:9: keep the full width, extend vertically.
    return {playfieldHalfW, playfieldHalfW / aspect};
}

}  // namespace

void Camera2D::setViewport(int pixelWidth, int pixelHeight) noexcept {
    pixelWidth_ = pixelWidth > 0 ? pixelWidth : 1;
    pixelHeight_ = pixelHeight > 0 ? pixelHeight : 1;
}

float Camera2D::aspect() const noexcept {
    return static_cast<float>(pixelWidth_) / static_cast<float>(pixelHeight_);
}

glm::vec2 Camera2D::visibleMin() const noexcept {
    const HalfExtents ext = halfExtentsFor(pixelWidth_, pixelHeight_);
    return {position_.x - ext.halfWidth, position_.y - ext.halfHeight};
}

glm::vec2 Camera2D::visibleMax() const noexcept {
    const HalfExtents ext = halfExtentsFor(pixelWidth_, pixelHeight_);
    return {position_.x + ext.halfWidth, position_.y + ext.halfHeight};
}

glm::vec2 Camera2D::worldPerPixel() const noexcept {
    const HalfExtents ext = halfExtentsFor(pixelWidth_, pixelHeight_);
    return {(ext.halfWidth * 2.0f) / static_cast<float>(pixelWidth_),
            (ext.halfHeight * 2.0f) / static_cast<float>(pixelHeight_)};
}

glm::mat4 Camera2D::view() const noexcept {
    const glm::vec3 eye(position_.x, position_.y, kCameraDistance);
    const glm::vec3 target(position_.x, position_.y, 0.0f);
    return glm::lookAtRH(eye, target, glm::vec3(0.0f, 1.0f, 0.0f));
}

glm::mat4 Camera2D::projection(bool homogeneousDepth) const noexcept {
    const HalfExtents ext = halfExtentsFor(pixelWidth_, pixelHeight_);
    if (homogeneousDepth) {
        return glm::orthoRH_NO(-ext.halfWidth, ext.halfWidth, -ext.halfHeight,
                               ext.halfHeight, kNearPlane, kFarPlane);
    }
    return glm::orthoRH_ZO(-ext.halfWidth, ext.halfWidth, -ext.halfHeight,
                           ext.halfHeight, kNearPlane, kFarPlane);
}

glm::mat4 Camera2D::viewProjection(bool homogeneousDepth) const noexcept {
    return projection(homogeneousDepth) * view();
}

glm::vec2 Camera2D::worldToNdc(const glm::vec2& world, bool homogeneousDepth) const noexcept {
    const glm::vec4 clip = viewProjection(homogeneousDepth) *
                           glm::vec4(world.x, world.y, 0.0f, 1.0f);
    return {clip.x / clip.w, clip.y / clip.w};
}

glm::vec2 Camera2D::ndcToWorld(const glm::vec2& ndc, bool homogeneousDepth) const noexcept {
    const glm::mat4 inv = glm::inverse(viewProjection(homogeneousDepth));
    const glm::vec4 world = inv * glm::vec4(ndc.x, ndc.y, 0.0f, 1.0f);
    return {world.x / world.w, world.y / world.w};
}

glm::vec2 Camera2D::worldToPixel(const glm::vec2& world, bool homogeneousDepth) const noexcept {
    const glm::vec2 ndc = worldToNdc(world, homogeneousDepth);
    return {(ndc.x * 0.5f + 0.5f) * static_cast<float>(pixelWidth_),
            (0.5f - ndc.y * 0.5f) * static_cast<float>(pixelHeight_)};
}

glm::vec2 Camera2D::pixelToWorld(const glm::vec2& pixel, bool homogeneousDepth) const noexcept {
    const glm::vec2 ndc(pixel.x / static_cast<float>(pixelWidth_) * 2.0f - 1.0f,
                        1.0f - pixel.y / static_cast<float>(pixelHeight_) * 2.0f);
    return ndcToWorld(ndc, homogeneousDepth);
}

}  // namespace cw::renderer
