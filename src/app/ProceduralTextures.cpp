#include "app/ProceduralTextures.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

#include <glm/glm.hpp>

namespace cw::app {
namespace {

struct ColorRgba {
    float r;
    float g;
    float b;
    float a;
};

template <std::size_t N>
bool pointInPolygon(float x, float y, const std::array<glm::vec2, N>& poly) {
    bool inside = false;
    for (std::size_t i = 0, j = N - 1; i < N; j = i++) {
        const glm::vec2& a = poly[i];
        const glm::vec2& b = poly[j];
        const bool crosses = ((a.y > y) != (b.y > y)) &&
                             (x < (b.x - a.x) * (y - a.y) / (b.y - a.y) + a.x);
        if (crosses) {
            inside = !inside;
        }
    }
    return inside;
}

template <std::size_t N>
bool pointInMirroredPolygon(float x, float y, const std::array<glm::vec2, N>& poly) {
    return pointInPolygon(std::fabs(x), y, poly);
}

bool inCircle(float x, float y, float cx, float cy, float radius) {
    const float dx = x - cx;
    const float dy = y - cy;
    return dx * dx + dy * dy <= radius * radius;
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

    if (pointInPolygon(x, y, kBody)) {
        const float ex = (x / 0.14f);
        const float ey = ((y - 0.18f) / 0.26f);
        if (ex * ex + ey * ey <= 1.0f) {
            return 3;
        }
        return 1;
    }
    if (pointInMirroredPolygon(x, y, kWing)) {
        return 2;
    }
    return 0;
}

ColorRgba shipColor(int region, float x, float y) {
    if (region == 3) {
        // Canopy: bright glass with top-left highlight.
        const float glow = std::clamp(1.0f - (x * 0.4f + (y - 0.2f) * 0.5f), 0.0f, 1.0f);
        return {0.55f + 0.35f * glow, 0.9f + 0.1f * glow, 1.0f, 1.0f};
    }
    if (region == 2) {
        // Wing: darker with a bright leading edge.
        const float shade = 0.52f + 0.18f * (y + 0.5f);
        return {shade, shade * 1.06f, shade * 1.22f, 1.0f};
    }
    // Fuselage: vertical panel gradient plus nose highlight.
    const float shade = std::clamp(0.72f + 0.26f * y, 0.0f, 1.0f);
    const float side = std::clamp(1.0f - std::fabs(x) * 1.4f, 0.0f, 1.0f);
    return {shade * (0.88f + 0.12f * side), shade * (0.94f + 0.08f * side), shade, 1.0f};
}

/// Enemy silhouettes in normalised [-1, 1] space (y up, ships face down).
/// Returns 0 outside, 1 hull, 2 wing/pod, 3 core.
int enemyRegion(EnemyShape shape, float x, float y) {
    switch (shape) {
        case EnemyShape::Drone: {
            // Inverted dart with a notched tail and a single bright sensor.
            static const std::array<glm::vec2, 8> kHull = {
                glm::vec2(0.0f, -0.92f),  glm::vec2(0.34f, -0.22f), glm::vec2(0.64f, 0.36f),
                glm::vec2(0.56f, 0.74f),  glm::vec2(0.0f, 0.40f),   glm::vec2(-0.56f, 0.74f),
                glm::vec2(-0.64f, 0.36f), glm::vec2(-0.34f, -0.22f)};
            if (pointInPolygon(x, y, kHull)) {
                if (inCircle(x, y, 0.0f, -0.12f, 0.20f)) {
                    return 3;
                }
                return 1;
            }
            return 0;
        }
        case EnemyShape::Weaver: {
            // Narrow fuselage with wide swept wings.
            static const std::array<glm::vec2, 5> kBody = {
                glm::vec2(0.0f, -0.86f), glm::vec2(0.20f, -0.08f), glm::vec2(0.18f, 0.72f),
                glm::vec2(-0.18f, 0.72f), glm::vec2(-0.20f, -0.08f)};
            static const std::array<glm::vec2, 4> kWing = {
                glm::vec2(0.18f, 0.12f), glm::vec2(0.96f, 0.62f), glm::vec2(0.88f, 0.30f),
                glm::vec2(0.18f, -0.30f)};
            if (inCircle(x, y, 0.0f, -0.06f, 0.15f)) {
                return 3;
            }
            if (pointInPolygon(x, y, kBody)) {
                return 1;
            }
            if (pointInMirroredPolygon(x, y, kWing)) {
                return 2;
            }
            return 0;
        }
        case EnemyShape::Lancer: {
            // Heavy hexagonal hull with side pods and a glowing core.
            static const std::array<glm::vec2, 7> kHull = {
                glm::vec2(0.0f, -0.84f), glm::vec2(0.50f, -0.30f), glm::vec2(0.66f, 0.40f),
                glm::vec2(0.30f, 0.82f), glm::vec2(-0.30f, 0.82f), glm::vec2(-0.66f, 0.40f),
                glm::vec2(-0.50f, -0.30f)};
            if (inCircle(x, y, 0.0f, 0.06f, 0.28f)) {
                return 3;
            }
            if (pointInPolygon(x, y, kHull)) {
                return 1;
            }
            if (inCircle(std::fabs(x), y, 0.66f, 0.02f, 0.17f)) {
                return 2;
            }
            return 0;
        }
    }
    return 0;
}

ColorRgba enemyColor(EnemyShape shape, int region, float x, float y) {
    switch (shape) {
        case EnemyShape::Drone: {
            if (region == 3) {
                return {1.0f, 0.86f, 0.45f, 1.0f};
            }
            const float shade = std::clamp(0.72f + 0.30f * (0.5f - y * 0.5f), 0.0f, 1.0f);
            const float edge = std::clamp(1.0f - std::fabs(x) * 0.8f, 0.0f, 1.0f);
            return {0.92f * shade, (0.34f + 0.18f * edge) * shade, 0.24f * shade, 1.0f};
        }
        case EnemyShape::Weaver: {
            if (region == 3) {
                return {0.82f, 1.0f, 0.78f, 1.0f};
            }
            if (region == 2) {
                const float shade = 0.52f + 0.28f * (y + 0.4f);
                return {0.14f * shade, 0.62f * shade, 0.48f * shade, 1.0f};
            }
            const float shade = std::clamp(0.75f + 0.25f * (-y), 0.0f, 1.0f);
            return {0.22f * shade, 0.86f * shade, 0.64f * shade, 1.0f};
        }
        case EnemyShape::Lancer: {
            if (region == 3) {
                return {1.0f, 0.76f, 0.36f, 1.0f};
            }
            if (region == 2) {
                return {0.44f, 0.26f, 0.66f, 1.0f};
            }
            const float shade = std::clamp(0.72f + 0.26f * (0.5f - y * 0.5f), 0.0f, 1.0f);
            return {0.68f * shade, 0.40f * shade, 0.94f * shade, 1.0f};
        }
    }
    return {1.0f, 1.0f, 1.0f, 1.0f};
}

/// Supersampled silhouette baker: `regionFn(x, y)` returns 0 outside or a
/// region id, `colorFn(region, x, y)` returns the region colour.
template <typename RegionFn, typename ColorFn>
std::vector<std::uint8_t> bakeTexture(int width, int height, RegionFn regionFn, ColorFn colorFn) {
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
                    const int region = regionFn(nx, ny);
                    if (region == 0) {
                        continue;
                    }
                    ++covered;
                    const ColorRgba sample = colorFn(region, nx, ny);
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

/// Pickup silhouettes in normalised [-1, 1] space (y up).
/// Returns 0 outside, 1 primary shape, 2 secondary detail.
int pickupRegion(PickupShape shape, float x, float y) {
    const float ax = std::fabs(x);
    const float ay = std::fabs(y);
    const float radius = std::sqrt(x * x + y * y);
    switch (shape) {
        case PickupShape::StarCore:
            if (radius <= 0.44f) {
                return 1;  // core orb
            }
            if (radius >= 0.60f && radius <= 0.68f) {
                return 2;  // containment ring
            }
            return 0;
        case PickupShape::BeaconBox:
            // Chamfered square crate.
            if (ax <= 0.74f && ay <= 0.74f && ax + ay <= 1.30f) {
                return 1;
            }
            return 0;
        case PickupShape::BeaconRibbon:
            if (radius <= 0.24f) {
                return 2;  // central knot
            }
            if (ax <= 0.14f && ay <= 0.80f) {
                return 1;
            }
            if (ay <= 0.14f && ax <= 0.80f) {
                return 1;
            }
            return 0;
    }
    return 0;
}

ColorRgba pickupColor(int region, float x, float y) {
    if (region == 2) {
        return {0.86f, 0.86f, 0.86f, 1.0f};
    }
    // Gentle top-left highlight so the tinted shape keeps some volume.
    const float shade = std::clamp(0.86f - (x * 0.10f + y * 0.12f), 0.55f, 1.0f);
    return {shade, shade, shade, 1.0f};
}

}  // namespace

std::vector<std::uint8_t> makeShipTexture(int width, int height) {
    return bakeTexture(width, height,
                       [](float x, float y) { return shipRegion(x, y); },
                       [](int region, float x, float y) { return shipColor(region, x, y); });
}

std::vector<std::uint8_t> makeEnemyTexture(EnemyShape shape, int width, int height) {
    return bakeTexture(
        width, height,
        [shape](float x, float y) { return enemyRegion(shape, x, y); },
        [shape](int region, float x, float y) { return enemyColor(shape, region, x, y); });
}

std::vector<std::uint8_t> makePickupTexture(PickupShape shape, int size) {
    return bakeTexture(
        size, size,
        [shape](float x, float y) { return pickupRegion(shape, x, y); },
        [](int region, float x, float y) { return pickupColor(region, x, y); });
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
