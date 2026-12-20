#include "app/ProceduralTextures.h"

#include <algorithm>
#include <array>
#include <cmath>

#include <glm/glm.hpp>

namespace cw::app {
namespace {

struct ColorRgba {
    float r;
    float g;
    float b;
    float a;
};

bool pointInPolygon(float x, float y, const std::array<glm::vec2, 4>& poly, int count) {
    bool inside = false;
    for (int i = 0, j = count - 1; i < count; j = i++) {
        const glm::vec2& a = poly[static_cast<std::size_t>(i)];
        const glm::vec2& b = poly[static_cast<std::size_t>(j)];
        const bool crosses = ((a.y > y) != (b.y > y)) &&
                             (x < (b.x - a.x) * (y - a.y) / (b.y - a.y) + a.x);
        if (crosses) {
            inside = !inside;
        }
    }
    return inside;
}

/// Stylised arrowhead ship silhouette in normalised [-1, 1] space (y up).
/// Returns 0 outside, 1 body, 2 wing, 3 canopy.
int shipRegion(float x, float y) {
    static const std::array<glm::vec2, 4> kBody = {
        glm::vec2(0.0f, 0.95f), glm::vec2(0.24f, -0.32f), glm::vec2(0.15f, -0.62f),
        glm::vec2(-0.15f, -0.62f)};
    static const std::array<glm::vec2, 4> kWing = {
        glm::vec2(0.17f, -0.02f), glm::vec2(0.94f, -0.46f), glm::vec2(0.82f, -0.70f),
        glm::vec2(0.16f, -0.46f)};

    if (pointInPolygon(x, y, kBody, 4)) {
        const float ex = (x / 0.14f);
        const float ey = ((y - 0.18f) / 0.26f);
        if (ex * ex + ey * ey <= 1.0f) {
            return 3;
        }
        return 1;
    }
    if (pointInPolygon(std::fabs(x), y, kWing, 4)) {
        return 2;
    }
    return 0;
}

}  // namespace

std::vector<std::uint8_t> makeShipTexture(int width, int height) {
    std::vector<std::uint8_t> pixels(static_cast<std::size_t>(width) * height * 4, 0);
    constexpr int kSamples = 4;
    for (int py = 0; py < height; ++py) {
        for (int px = 0; px < width; ++px) {
            ColorRgba accum{0.0f, 0.0f, 0.0f, 0.0f};
            int covered = 0;
            for (int sy = 0; sy < kSamples; ++sy) {
                for (int sx = 0; sx < kSamples; ++sx) {
                    const float fx = (static_cast<float>(px) + (sx + 0.5f) / kSamples) /
                                     static_cast<float>(width);
                    const float fy = (static_cast<float>(py) + (sy + 0.5f) / kSamples) /
                                     static_cast<float>(height);
                    const float nx = fx * 2.0f - 1.0f;
                    const float ny = 1.0f - fy * 2.0f;
                    const int region = shipRegion(nx, ny);
                    if (region == 0) {
                        continue;
                    }
                    ++covered;
                    ColorRgba sample{};
                    if (region == 3) {
                        // Canopy: bright glass with top-left highlight.
                        const float glow =
                            std::clamp(1.0f - (nx * 0.4f + (ny - 0.2f) * 0.5f), 0.0f, 1.0f);
                        sample = {0.55f + 0.35f * glow, 0.9f + 0.1f * glow, 1.0f, 1.0f};
                    } else if (region == 2) {
                        // Wing: darker with a bright leading edge.
                        const float shade = 0.52f + 0.18f * (ny + 0.5f);
                        sample = {shade, shade * 1.06f, shade * 1.22f, 1.0f};
                    } else {
                        // Fuselage: vertical panel gradient plus nose highlight.
                        const float shade = std::clamp(0.72f + 0.26f * ny, 0.0f, 1.0f);
                        const float side = std::clamp(1.0f - std::fabs(nx) * 1.4f, 0.0f, 1.0f);
                        sample = {shade * (0.88f + 0.12f * side), shade * (0.94f + 0.08f * side),
                                  shade, 1.0f};
                    }
                    accum.r += sample.r * sample.a;
                    accum.g += sample.g * sample.a;
                    accum.b += sample.b * sample.a;
                    accum.a += sample.a;
                }
            }
            const float coverage =
                static_cast<float>(covered) / static_cast<float>(kSamples * kSamples);
            const std::size_t offset = (static_cast<std::size_t>(py) * width + px) * 4;
            if (covered > 0) {
                // Premultiplied average of covered samples; coverage becomes alpha.
                const float inv = 1.0f / static_cast<float>(covered);
                pixels[offset + 0] = static_cast<std::uint8_t>(
                    std::clamp(accum.r * inv, 0.0f, 1.0f) * 255.0f);
                pixels[offset + 1] = static_cast<std::uint8_t>(
                    std::clamp(accum.g * inv, 0.0f, 1.0f) * 255.0f);
                pixels[offset + 2] = static_cast<std::uint8_t>(
                    std::clamp(accum.b * inv, 0.0f, 1.0f) * 255.0f);
                pixels[offset + 3] = static_cast<std::uint8_t>(
                    std::clamp(coverage, 0.0f, 1.0f) * 255.0f);
            }
        }
    }
    return pixels;
}

std::vector<std::uint8_t> makeGlowTexture(int size) {
    std::vector<std::uint8_t> pixels(static_cast<std::size_t>(size) * size * 4, 0);
    const float half = static_cast<float>(size) * 0.5f;
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            const float dx = (static_cast<float>(x) + 0.5f - half) / half;
            const float dy = (static_cast<float>(y) + 0.5f - half) / half;
            const float dist = std::sqrt(dx * dx + dy * dy);
            const float falloff = std::pow(std::clamp(1.0f - dist, 0.0f, 1.0f), 2.2f);
            const std::size_t offset = (static_cast<std::size_t>(y) * size + x) * 4;
            const auto value =
                static_cast<std::uint8_t>(std::clamp(falloff, 0.0f, 1.0f) * 255.0f);
            pixels[offset + 0] = value;
            pixels[offset + 1] = value;
            pixels[offset + 2] = value;
            pixels[offset + 3] = value;
        }
    }
    return pixels;
}

}  // namespace cw::app
