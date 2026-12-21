#include <gtest/gtest.h>

#include "core/Config.h"
#include "renderer/Camera2D.h"
#include "renderer/MeshRenderer.h"
#include "renderer/MipChain.h"
#include "renderer/ParticleSystem.h"
#include "renderer/Renderer.h"
#include "renderer/SpriteBatch.h"
#include "renderer/TextRenderer.h"

#include <cmath>
#include <limits>
#include <vector>

using namespace cw::renderer;

namespace {
constexpr float kTolerance = 1.0e-4f;
}

TEST(Camera2D, SixteenByNineMatchesPlayfieldExactly) {
    Camera2D camera;
    camera.setViewport(1280, 720);
    EXPECT_NEAR(camera.aspect(), 16.0f / 9.0f, kTolerance);

    const glm::vec2 min = camera.visibleMin();
    const glm::vec2 max = camera.visibleMax();
    EXPECT_NEAR(min.x, -16.0f, kTolerance);
    EXPECT_NEAR(min.y, -9.0f, kTolerance);
    EXPECT_NEAR(max.x, 16.0f, kTolerance);
    EXPECT_NEAR(max.y, 9.0f, kTolerance);
}

TEST(Camera2D, ExpandsToFillOnOtherAspects) {
    Camera2D camera;

    // Taller than 16:9 (4:3): the full playfield width stays visible and the
    // view extends vertically instead of cropping the sides.
    camera.setViewport(1024, 768);
    EXPECT_NEAR(camera.visibleMin().x, -16.0f, kTolerance);
    EXPECT_NEAR(camera.visibleMax().x, 16.0f, kTolerance);
    EXPECT_NEAR(camera.visibleMin().y, -12.0f, kTolerance);
    EXPECT_NEAR(camera.visibleMax().y, 12.0f, kTolerance);

    // Wider than 16:9 (ultrawide): the full playfield height stays visible and
    // the view extends horizontally.
    camera.setViewport(2560, 1080);
    EXPECT_NEAR(camera.visibleMin().y, -9.0f, kTolerance);
    EXPECT_NEAR(camera.visibleMax().y, 9.0f, kTolerance);
    const float expectedHalfWidth = 9.0f * camera.aspect();
    EXPECT_NEAR(camera.visibleMax().x, expectedHalfWidth, kTolerance);
}

TEST(Camera2D, ClampsInvalidViewportAndTracksPosition) {
    Camera2D camera;
    camera.setViewport(0, -5);
    EXPECT_EQ(camera.pixelWidth(), 1);
    EXPECT_EQ(camera.pixelHeight(), 1);

    camera.setViewport(1280, 720);
    camera.setPosition({2.0f, 3.0f});
    EXPECT_NEAR(camera.visibleMin().x, -14.0f, kTolerance);
    EXPECT_NEAR(camera.visibleMin().y, -6.0f, kTolerance);
    EXPECT_NEAR(camera.visibleMax().x, 18.0f, kTolerance);
    EXPECT_NEAR(camera.visibleMax().y, 12.0f, kTolerance);
}

TEST(Camera2D, WorldPixelRoundTripAndCorners) {
    Camera2D camera;
    camera.setViewport(1280, 720);
    for (bool homogeneous : {false, true}) {
        const glm::vec2 topLeft = camera.worldToPixel({-16.0f, 9.0f}, homogeneous);
        EXPECT_NEAR(topLeft.x, 0.0f, kTolerance);
        EXPECT_NEAR(topLeft.y, 0.0f, kTolerance);

        const glm::vec2 bottomRight = camera.worldToPixel({16.0f, -9.0f}, homogeneous);
        EXPECT_NEAR(bottomRight.x, 1280.0f, kTolerance);
        EXPECT_NEAR(bottomRight.y, 720.0f, kTolerance);

        const glm::vec2 center = camera.worldToPixel({0.0f, 0.0f}, homogeneous);
        EXPECT_NEAR(center.x, 640.0f, kTolerance);
        EXPECT_NEAR(center.y, 360.0f, kTolerance);

        const glm::vec2 world = camera.pixelToWorld({320.0f, 540.0f}, homogeneous);
        const glm::vec2 pixel = camera.worldToPixel(world, homogeneous);
        EXPECT_NEAR(pixel.x, 320.0f, kTolerance);
        EXPECT_NEAR(pixel.y, 540.0f, kTolerance);
    }
}

TEST(Camera2D, ProjectionCoversPlayfieldInBothDepthConventions) {
    Camera2D camera;
    camera.setViewport(1280, 720);

    for (bool homogeneous : {false, true}) {
        const glm::vec2 ndcCorner = camera.worldToNdc({-16.0f, 9.0f}, homogeneous);
        EXPECT_NEAR(ndcCorner.x, -1.0f, kTolerance);
        EXPECT_NEAR(ndcCorner.y, 1.0f, kTolerance);

        const glm::vec2 ndcCenter = camera.worldToNdc({0.0f, 0.0f}, homogeneous);
        EXPECT_NEAR(ndcCenter.x, 0.0f, kTolerance);
        EXPECT_NEAR(ndcCenter.y, 0.0f, kTolerance);

        const glm::vec4 clip =
            camera.viewProjection(homogeneous) * glm::vec4(16.0f, -9.0f, 0.0f, 1.0f);
        EXPECT_NEAR(clip.x / clip.w, 1.0f, kTolerance);
        EXPECT_NEAR(clip.y / clip.w, -1.0f, kTolerance);
        // Near plane maps to 0 (D3D) or -1 (GL); far plane to 1 in both.
        const glm::vec4 nearClip =
            camera.viewProjection(homogeneous) *
            glm::vec4(0.0f, 0.0f, Camera2D::kCameraDistance - Camera2D::kNearPlane, 1.0f);
        const float expectedNearZ = homogeneous ? -1.0f : 0.0f;
        EXPECT_NEAR(nearClip.z / nearClip.w, expectedNearZ, kTolerance);
    }
}

TEST(ParticleSystem, EmitsUpdatesAndExpiresParticles) {
    ParticleSystem particles;
    std::string error;
    ASSERT_TRUE(particles.initialize(64, 1234u, &error)) << error;
    EXPECT_EQ(particles.capacity(), 64u);

    ParticleSpawnParams params;
    params.position = {1.0f, -2.0f};
    params.lifetimeMin = 0.5f;
    params.lifetimeMax = 0.5f;
    params.speedMin = 2.0f;
    params.speedMax = 2.0f;
    params.sizeStart = 1.0f;
    params.sizeEnd = 0.0f;

    EXPECT_EQ(particles.emit(params, 10), 10u);
    EXPECT_EQ(particles.aliveCount(), 10u);

    // update() clamps a single delta to 0.1 s to avoid huge jumps after a
    // breakpoint; advance 0.25 s in two clamped steps plus a remainder.
    particles.update(0.1f);
    particles.update(0.1f);
    particles.update(0.05f);
    EXPECT_EQ(particles.aliveCount(), 10u);
    for (const Particle& particle : particles.particles()) {
        if (particle.alive) {
            EXPECT_NEAR(particle.age, 0.25f, kTolerance);
            EXPECT_NEAR(std::hypot(particle.position.x - 1.0f, particle.position.y + 2.0f),
                        0.5f, kTolerance);
        }
    }

    // Total age 0.75 s > 0.5 s lifetime: all particles expire.
    particles.update(0.1f);
    particles.update(0.1f);
    particles.update(0.1f);
    particles.update(0.1f);
    particles.update(0.1f);
    EXPECT_EQ(particles.aliveCount(), 0u);
}

TEST(ParticleSystem, RespectsPoolCapacityAndDeterminism) {
    ParticleSystem a;
    ParticleSystem b;
    ASSERT_TRUE(a.initialize(4, 99u));
    ASSERT_TRUE(b.initialize(4, 99u));

    ParticleSpawnParams params;
    params.lifetimeMin = 1.0f;
    params.lifetimeMax = 1.0f;
    EXPECT_EQ(a.emit(params, 10), 4u);
    EXPECT_EQ(a.aliveCount(), 4u);
    EXPECT_EQ(b.emit(params, 10), 4u);

    a.update(0.1f);
    b.update(0.1f);
    for (std::size_t i = 0; i < a.particles().size(); ++i) {
        EXPECT_FLOAT_EQ(a.particles()[i].velocity.x, b.particles()[i].velocity.x);
        EXPECT_FLOAT_EQ(a.particles()[i].velocity.y, b.particles()[i].velocity.y);
        EXPECT_FLOAT_EQ(a.particles()[i].position.x, b.particles()[i].position.x);
    }

    // Emitting when the pool is full spawns nothing.
    EXPECT_EQ(a.emit(params, 1), 0u);
    a.clear();
    EXPECT_EQ(a.aliveCount(), 0u);
    EXPECT_EQ(a.emit(params, 2), 2u);
}

TEST(SpriteBatch, PacksRgbaInLittleEndianByteOrder) {
    EXPECT_EQ(packRgba(0x11, 0x22, 0x33, 0x44), 0x44332211u);
    EXPECT_EQ(packRgba(255, 0, 0), 0xFF0000FFu);
}

TEST(MipChain, LevelCountsAndByteSizesMatchTheChain) {
    EXPECT_EQ(mipLevelCount(0, 0), 0);
    EXPECT_EQ(mipLevelCount(1, 1), 1);
    EXPECT_EQ(mipLevelCount(256, 256), 9);    // 256,128,64,32,16,8,4,2,1
    EXPECT_EQ(mipLevelCount(1024, 1024), 11);
    EXPECT_EQ(mipLevelCount(256, 128), 9);    // driven by the larger side
    EXPECT_EQ(mipLevelCount(2048, 1152), 12); // non-power-of-two height
    EXPECT_EQ(mipChainBytes(256, 256), (256u * 256u + 128u * 128u + 64u * 64u + 32u * 32u +
                                         16u * 16u + 8u * 8u + 4u * 4u + 2u * 2u + 1u) *
                                            4u);
    EXPECT_EQ(mipChainBytes(0, 10), 0u);
}

TEST(MipChain, BoxFiltersWithAlphaWeighting) {
    // 2x2 source: two opaque red texels and two fully transparent black texels.
    // A naive average would darken the result; alpha weighting must keep it red.
    const std::vector<std::uint8_t> src = {
        255, 0, 0, 255,   0, 0, 0, 0,
        255, 0, 0, 255,   0, 0, 0, 0,
    };
    std::vector<std::uint8_t> chain;
    ASSERT_TRUE(buildMipChainRGBA8(2, 2, src.data(), chain));
    ASSERT_EQ(chain.size(), mipChainBytes(2, 2));
    ASSERT_EQ(chain.size(), 4u * 4u + 4u);
    // Level 0 is a verbatim copy.
    for (std::size_t i = 0; i < 16; ++i) {
        EXPECT_EQ(chain[i], src[i]);
    }
    // Level 1 (1x1): colour stays pure red, alpha averages to 128 (half covered).
    EXPECT_EQ(chain[16], 255);
    EXPECT_EQ(chain[17], 0);
    EXPECT_EQ(chain[18], 0);
    EXPECT_EQ(chain[19], 128);
}

TEST(MipChain, HandlesNonPowerOfTwoAndDegenerateSizes) {
    // 3x1 strip: level 1 is 1x1 (floor halving), level 0 keeps 3 texels.
    const std::vector<std::uint8_t> strip = {
        10, 20, 30, 255,   40, 50, 60, 255,   70, 80, 90, 255,
    };
    std::vector<std::uint8_t> chain;
    ASSERT_TRUE(buildMipChainRGBA8(3, 1, strip.data(), chain));
    EXPECT_EQ(chain.size(), 3u * 4u + 4u);
    // Level 1 averages all three texels: (10+40+70)/3 = 40, (20+50+80)/3 = 50, ...
    EXPECT_EQ(chain[12], 40);
    EXPECT_EQ(chain[13], 50);
    EXPECT_EQ(chain[14], 60);
    EXPECT_EQ(chain[15], 255);

    // Fully transparent input stays fully transparent at every level.
    const std::vector<std::uint8_t> empty(4u * 4u * 4u, 0);
    ASSERT_TRUE(buildMipChainRGBA8(4, 4, empty.data(), chain));
    EXPECT_EQ(chain.size(), mipChainBytes(4, 4));
    for (std::uint8_t byte : chain) {
        EXPECT_EQ(byte, 0);
    }

    // Invalid arguments are rejected.
    EXPECT_FALSE(buildMipChainRGBA8(0, 4, strip.data(), chain));
    EXPECT_FALSE(buildMipChainRGBA8(4, 4, nullptr, chain));
}

TEST(TextRenderer, RasterPixelSizeTracksSceneDensity) {
    // Design sizes are authored for 1080p (60 px per world unit): unchanged there.
    EXPECT_EQ(TextRenderer::rasterPixelSizeFor(26.0f, 60.0f), 26);
    EXPECT_EQ(TextRenderer::rasterPixelSizeFor(54.0f, 60.0f), 54);
    EXPECT_EQ(TextRenderer::rasterPixelSizeFor(30.0f, 60.0f), 30);

    // 2560x1440 -> 80 px per world unit (x4/3): glyphs grow with the target.
    EXPECT_EQ(TextRenderer::rasterPixelSizeFor(26.0f, 80.0f), 35);  // 34.67 rounds up
    EXPECT_EQ(TextRenderer::rasterPixelSizeFor(54.0f, 80.0f), 72);
    EXPECT_EQ(TextRenderer::rasterPixelSizeFor(30.0f, 80.0f), 40);

    // 3840x2160 -> 120 px per world unit (x2): exactly double.
    EXPECT_EQ(TextRenderer::rasterPixelSizeFor(26.0f, 120.0f), 52);
    EXPECT_EQ(TextRenderer::rasterPixelSizeFor(54.0f, 120.0f), 108);
    EXPECT_EQ(TextRenderer::rasterPixelSizeFor(30.0f, 120.0f), 60);

    // Render scale changes the scene target, so the atlas follows it too:
    // 0.75x at 1080p -> 45 px/world, 1.5x supersampling -> 90 px/world.
    EXPECT_EQ(TextRenderer::rasterPixelSizeFor(26.0f, 45.0f), 20);  // 19.5 -> 20
    EXPECT_EQ(TextRenderer::rasterPixelSizeFor(26.0f, 90.0f), 39);
    EXPECT_EQ(TextRenderer::rasterPixelSizeFor(54.0f, 90.0f), 81);
}

TEST(TextRenderer, RasterPixelSizeClampsAndHandlesInvalidDensity) {
    // Very small densities clamp to the minimum legible glyph size.
    EXPECT_EQ(TextRenderer::rasterPixelSizeFor(26.0f, 1.0f), TextRenderer::kMinRasterPixelSize);
    // Very large densities clamp instead of overflowing the atlas.
    EXPECT_EQ(TextRenderer::rasterPixelSizeFor(54.0f, 4000.0f), TextRenderer::kMaxRasterPixelSize);
    // Invalid / non-positive / NaN densities fall back to the 1080p reference.
    EXPECT_EQ(TextRenderer::rasterPixelSizeFor(26.0f, 0.0f), 26);
    EXPECT_EQ(TextRenderer::rasterPixelSizeFor(26.0f, -60.0f), 26);
    EXPECT_EQ(TextRenderer::rasterPixelSizeFor(26.0f, std::numeric_limits<float>::quiet_NaN()), 26);
    // Invalid design sizes clamp to the minimum instead of producing garbage.
    EXPECT_EQ(TextRenderer::rasterPixelSizeFor(0.0f, 60.0f), TextRenderer::kMinRasterPixelSize);
    EXPECT_EQ(TextRenderer::rasterPixelSizeFor(-4.0f, 60.0f), TextRenderer::kMinRasterPixelSize);
}

TEST(PostSettings, DefaultsMatchConfigDefaults) {
    // Config::defaults() and PostSettings{} must stay in sync so a missing or
    // partial user config file produces the same picture as the built-ins.
    const cw::core::Config config = cw::core::Config::defaults();
    const PostSettings post{};
    EXPECT_FLOAT_EQ(static_cast<float>(config.getDouble("renderer.post.bloom", -1.0)),
                    post.bloomStrength);
    EXPECT_FLOAT_EQ(static_cast<float>(config.getDouble("renderer.post.threshold", -1.0)),
                    post.bloomThreshold);
    EXPECT_FLOAT_EQ(static_cast<float>(config.getDouble("renderer.post.knee", -1.0)),
                    post.bloomKnee);
    EXPECT_FLOAT_EQ(static_cast<float>(config.getDouble("renderer.post.exposure", -1.0)),
                    post.exposure);
    EXPECT_FLOAT_EQ(static_cast<float>(config.getDouble("renderer.post.vignette", -1.0)),
                    post.vignette);
    EXPECT_FLOAT_EQ(static_cast<float>(config.getDouble("renderer.post.grain", -1.0)), post.grain);
    EXPECT_FLOAT_EQ(
        static_cast<float>(config.getDouble("renderer.post.chromaticAberration", -1.0)),
        post.chromaticAberration);
    EXPECT_FLOAT_EQ(static_cast<float>(config.getDouble("renderer.post.scanlines", -1.0)),
                    post.scanlines);
    EXPECT_FLOAT_EQ(static_cast<float>(config.getDouble("renderer.post.saturation", -1.0)),
                    post.saturation);
    EXPECT_FLOAT_EQ(static_cast<float>(config.getDouble("renderer.post.vibrance", -1.0)),
                    post.vibrance);
    EXPECT_FLOAT_EQ(static_cast<float>(config.getDouble("renderer.post.contrast", -1.0)),
                    post.contrast);
    EXPECT_FLOAT_EQ(static_cast<float>(config.getDouble("renderer.post.sharpen", -1.0)),
                    post.sharpen);
    EXPECT_EQ(config.getBool("renderer.post.fxaa", false), post.fxaa);
}

TEST(PostSettings, DefaultGradeFavoursCrispVividColour) {
    const PostSettings post{};
    EXPECT_GT(post.saturation, 1.0f);
    EXPECT_GT(post.vibrance, 0.0f);
    EXPECT_GT(post.contrast, 0.0f);
    EXPECT_GT(post.sharpen, 0.0f);
    EXPECT_LT(post.sharpen, 1.0f);
    EXPECT_LT(post.grain, 0.02f);
    EXPECT_LT(post.chromaticAberration, 0.5f);
    EXPECT_GT(post.bloomStrength, 0.0f);
}

TEST(RendererViews, PostViewFollowsBloomChainViews) {
    // Views 0/1 are the scene, 2.. are bloom down/up passes; the composite
    // view must come after all of them and stay inside bgfx's 8-bit range.
    constexpr int lastBloomDown = Renderer::kBloomFirstView + Renderer::kBloomLevels - 1;
    constexpr int lastBloomUp =
        Renderer::kBloomUpsampleFirstView + (Renderer::kBloomLevels - 1) - 1;
    EXPECT_GT(Renderer::kPostView, lastBloomDown);
    EXPECT_GT(Renderer::kPostView, lastBloomUp);
    EXPECT_LT(Renderer::kPostView, 255);
}

TEST(Sprite3D, FlatTransformIsIdentity) {
    // bank == 0 and pitch == 0 must reproduce the plain 2D sprite path exactly.
    const SpriteVertex3D v =
        transformSpriteCorner3D({1.0f, -0.5f}, {1.0f, 1.0f}, 0.0f, 0.0f, 0.2f);
    EXPECT_FLOAT_EQ(v.offset.x, 1.0f);
    EXPECT_FLOAT_EQ(v.offset.y, -0.5f);
    EXPECT_FLOAT_EQ(v.shade, 1.0f);
    EXPECT_FLOAT_EQ(v.specular, 0.0f);
}

TEST(Sprite3D, BankForeshortensAndShadesTheTwoSides) {
    const float bank = 0.46f;
    const SpriteVertex3D right =
        transformSpriteCorner3D({1.0f, 0.0f}, {1.0f, 1.0f}, bank, 0.0f, 0.2f);
    const SpriteVertex3D left =
        transformSpriteCorner3D({-1.0f, 0.0f}, {1.0f, 1.0f}, bank, 0.0f, 0.2f);

    // Banking narrows the hull (cos of the roll angle)...
    EXPECT_LT(std::fabs(right.offset.x), 1.0f);
    EXPECT_GT(std::fabs(right.offset.x), 0.6f);
    // ...and pseudo-perspective makes the rising side larger than the dipping side.
    EXPECT_GT(std::fabs(left.offset.x), std::fabs(right.offset.x));
    EXPECT_GT(left.offset.x, -1.0f);
    // Light comes from the upper left: the rising (left) side is brighter than
    // the dipping (right) side, and the shade stays inside its clamps.
    EXPECT_GT(left.shade, right.shade);
    EXPECT_GT(left.shade, 0.90f);
    EXPECT_LT(left.shade, 1.10f);
    EXPECT_LT(right.shade, 0.90f);
    EXPECT_GE(right.shade, 0.60f);
    // The key light is fixed in world space (upper left), so a left turn
    // (negative bank) faces the hull toward it: both sides are brighter than
    // the right turn, with the outer (right) edge brightest.
    const SpriteVertex3D rightMirror =
        transformSpriteCorner3D({1.0f, 0.0f}, {1.0f, 1.0f}, -bank, 0.0f, 0.2f);
    const SpriteVertex3D leftMirror =
        transformSpriteCorner3D({-1.0f, 0.0f}, {1.0f, 1.0f}, -bank, 0.0f, 0.2f);
    EXPECT_GT(rightMirror.shade, leftMirror.shade);
    EXPECT_GT(leftMirror.shade, left.shade);
    EXPECT_GT(rightMirror.shade, left.shade);
    EXPECT_LE(rightMirror.shade, 1.30f);
}

TEST(Sprite3D, PitchAndExtremeAnglesStayBounded) {
    // Positive pitch tips the nose (top edge) toward the viewer: it grows
    // under pseudo-perspective while the tail shrinks.
    const SpriteVertex3D top =
        transformSpriteCorner3D({0.0f, 1.0f}, {1.0f, 1.0f}, 0.0f, 0.6f, 0.5f);
    const SpriteVertex3D bottom =
        transformSpriteCorner3D({0.0f, -1.0f}, {1.0f, 1.0f}, 0.0f, 0.6f, 0.5f);
    EXPECT_GT(top.offset.y, 1.0f);
    EXPECT_GT(std::fabs(top.offset.y), std::fabs(bottom.offset.y));
    EXPECT_LT(std::fabs(bottom.offset.y), 1.0f);

    // Extreme angles/perspective must never blow up (denominator clamp).
    const SpriteVertex3D extreme =
        transformSpriteCorner3D({1.0f, 1.0f}, {1.0f, 1.0f}, 1.4f, 1.4f, 4.0f);
    EXPECT_TRUE(std::isfinite(extreme.offset.x) && std::isfinite(extreme.offset.y));
    EXPECT_LT(std::fabs(extreme.offset.x), 6.0f);
    EXPECT_LT(std::fabs(extreme.offset.y), 6.0f);
    EXPECT_TRUE(std::isfinite(extreme.shade) && std::isfinite(extreme.specular));
    EXPECT_GE(extreme.shade, 0.60f);
    EXPECT_LE(extreme.shade, 1.30f);
    EXPECT_GE(extreme.specular, 0.0f);
    EXPECT_LE(extreme.specular, 0.45f);
}

TEST(SpriteFx, DefaultsAreNeutralAndLampsSteady) {
    const SpriteFx fx{};
    EXPECT_FLOAT_EQ(fx.blink, 0.0f);
    EXPECT_GT(fx.blinkSpeed, 0.0f);
    EXPECT_FLOAT_EQ(fx.emissive, 0.0f);
    const SpriteDraw draw{};
    EXPECT_FLOAT_EQ(draw.bank, 0.0f);
    EXPECT_FLOAT_EQ(draw.pitch, 0.0f);
    EXPECT_FLOAT_EQ(draw.perspective, 0.0f);
    EXPECT_FLOAT_EQ(draw.pivotOffset.x, 0.0f);
    EXPECT_FLOAT_EQ(draw.pivotOffset.y, 0.0f);
}

TEST(ShipMeshPose, RootTransformPlacesAndRotatesTheHull) {
    // Identity orientation only translates: the model origin lands on the
    // ship position (ship nose +Y, right +X, top +Z towards the camera).
    const glm::mat4 atRest = meshShipRootTransform({3.0f, -2.0f}, 0.0f, 0.0f, 0.0f);
    const glm::vec4 origin = atRest * glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
    EXPECT_NEAR(origin.x, 3.0f, kTolerance);
    EXPECT_NEAR(origin.y, -2.0f, kTolerance);
    EXPECT_NEAR(origin.z, 0.0f, kTolerance);

    // Banking right (positive bank) rolls the right wing away from the camera
    // and brings the left wing forward, exactly like the 2.5D sprite bank.
    const float bank = 0.45f;
    const glm::mat4 banked = meshShipRootTransform({0.0f, 0.0f}, bank, 0.0f, 0.0f);
    const glm::vec4 rightWing = banked * glm::vec4(1.0f, 0.0f, 0.0f, 1.0f);
    const glm::vec4 leftWing = banked * glm::vec4(-1.0f, 0.0f, 0.0f, 1.0f);
    EXPECT_NEAR(rightWing.x, std::cos(bank), kTolerance);
    EXPECT_NEAR(rightWing.z, -std::sin(bank), kTolerance);
    EXPECT_NEAR(leftWing.z, std::sin(bank), kTolerance);
    EXPECT_LT(rightWing.z, 0.0f);
    EXPECT_GT(leftWing.z, 0.0f);

    // Pitching up (positive pitch) tips the nose towards the viewer.
    const float pitch = 0.3f;
    const glm::mat4 pitched = meshShipRootTransform({0.0f, 0.0f}, 0.0f, pitch, 0.0f);
    const glm::vec4 nose = pitched * glm::vec4(0.0f, 1.0f, 0.0f, 1.0f);
    const glm::vec4 tail = pitched * glm::vec4(0.0f, -1.0f, 0.0f, 1.0f);
    EXPECT_NEAR(nose.y, std::cos(pitch), kTolerance);
    EXPECT_NEAR(nose.z, std::sin(pitch), kTolerance);
    EXPECT_GT(nose.z, 0.0f);
    EXPECT_LT(tail.z, 0.0f);

    // Positive yaw turns the nose to the left (counter-clockwise on screen).
    const float yaw = 0.25f;
    const glm::mat4 yawed = meshShipRootTransform({0.0f, 0.0f}, 0.0f, 0.0f, yaw);
    const glm::vec4 turned = yawed * glm::vec4(0.0f, 1.0f, 0.0f, 1.0f);
    EXPECT_NEAR(turned.x, -std::sin(yaw), kTolerance);
    EXPECT_NEAR(turned.y, std::cos(yaw), kTolerance);

    // Orientation is yaw * pitch * bank around the local axes.
    const glm::mat4 expected =
        glm::rotate(glm::mat4(1.0f), 0.2f, glm::vec3(0.0f, 0.0f, 1.0f)) *
        glm::rotate(glm::mat4(1.0f), 0.1f, glm::vec3(1.0f, 0.0f, 0.0f)) *
        glm::rotate(glm::mat4(1.0f), 0.3f, glm::vec3(0.0f, 1.0f, 0.0f));
    const glm::mat4 combined = meshShipRootTransform({1.0f, 2.0f}, 0.3f, 0.1f, 0.2f);
    for (int col = 0; col < 3; ++col) {
        for (int row = 0; row < 3; ++row) {
            EXPECT_NEAR(combined[col][row], expected[col][row], kTolerance);
        }
    }
    EXPECT_NEAR(combined[3][0], 1.0f, kTolerance);
    EXPECT_NEAR(combined[3][1], 2.0f, kTolerance);
}

TEST(MeshRenderParams, DefaultsAreNeutral) {
    const MeshRenderParams params{};
    // No accent tint, no blinking lamps, smooth diffuse, no cel bands.
    EXPECT_FLOAT_EQ(params.accent.w, 0.0f);
    EXPECT_FLOAT_EQ(params.blinkStrength, 0.0f);
    EXPECT_FLOAT_EQ(params.celBands, 0.0f);
    EXPECT_FLOAT_EQ(params.emissiveGain, 1.0f);
    EXPECT_GT(params.specularGain, 0.0f);
    EXPECT_GT(params.rimColor.w, 0.0f);
    EXPECT_LT(params.rimColor.w, 1.0f);
    // Engine plumes show by default; ambient stays below the key light.
    EXPECT_TRUE(params.showFlames);
    EXPECT_GT(params.ambient, 0.0f);
    EXPECT_LT(params.ambient, 1.0f);
}
