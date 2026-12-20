#pragma once

#include "assets/GltfAsset.h"
#include "renderer/Background.h"
#include "renderer/MeshRenderer.h"
#include "renderer/ParticleSystem.h"
#include "renderer/ShaderLibrary.h"
#include "renderer/SpriteBatch.h"
#include "renderer/Texture.h"

#include <cstdint>
#include <string>

namespace cw::app {

/// Phase 2 showcase scene: procedural space background, textured 2.5D ship
/// sprites, engine particle trails and an animated glTF 2.0 demo model.
/// Owns only renderer-level resources; Application drives update/render.
class DemoScene final {
public:
    DemoScene() = default;
    ~DemoScene();

    DemoScene(const DemoScene&) = delete;
    DemoScene& operator=(const DemoScene&) = delete;

    bool initialize(const renderer::ShaderHandles& shaders, std::string* errorOut = nullptr);
    void shutdown() noexcept;
    bool isReady() const noexcept { return ready_; }

    /// Advances particles/animation state. `dt` is the frame delta in seconds.
    void update(float dt, float timeSeconds);

    /// Submits the background (view 0) and world content (view 1). Renderer
    /// must already have called beginFrame(camera) for this frame.
    void render(const renderer::ShaderHandles& shaders, float timeSeconds, float aspect);

private:
    bool createProceduralTextures(std::string* errorOut);
    bool loadDemoModel(std::string* errorOut);
    void emitEngineTrails(float dt, float timeSeconds);

    renderer::Background background_;
    renderer::SpriteBatch batch_;
    renderer::ParticleSystem particles_;
    renderer::Texture glowTexture_;
    renderer::Texture shipTexture_;
    renderer::Texture whiteTexture_;

    assets::GltfAsset demoModel_;
    renderer::MeshRenderer modelRenderer_;
    bool modelReady_ = false;

    float emitAccumulator_ = 0.0f;
    bool seeded_ = false;
    bool ready_ = false;
};

}  // namespace cw::app
