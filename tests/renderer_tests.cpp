#include <gtest/gtest.h>

#include "renderer/Camera2D.h"
#include "renderer/ParticleSystem.h"
#include "renderer/SpriteBatch.h"

#include <cmath>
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
