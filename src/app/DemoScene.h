#pragma once

#include "assets/GltfAsset.h"
#include "localization/Localization.h"
#include "renderer/Background.h"
#include "renderer/Camera2D.h"
#include "renderer/MeshRenderer.h"
#include "renderer/ParticleSystem.h"
#include "renderer/ShaderLibrary.h"
#include "renderer/SpriteBatch.h"
#include "renderer/TextRenderer.h"
#include "renderer/Texture.h"

#include <cstdint>
#include <string>

namespace cw::app {

/// Showcase scene: procedural space background, textured 2.5D ship sprites,
/// engine particle trails, an animated glTF 2.0 demo model and (Phase 4) a
/// localized menu/sample text block. Owns only renderer-level resources;
/// Application drives update/render.
class DemoScene final {
public:
    DemoScene() = default;
    ~DemoScene();

    DemoScene(const DemoScene&) = delete;
    DemoScene& operator=(const DemoScene&) = delete;

    /// `localization` is borrowed and must outlive the scene (may be null to
    /// disable the text block). Text rendering failure is non-fatal.
    bool initialize(const renderer::ShaderHandles& shaders,
                    localization::Localization* localization, std::string* errorOut = nullptr);
    void shutdown() noexcept;
    bool isReady() const noexcept { return ready_; }

    /// Advances particles/animation state. `dt` is the frame delta in seconds.
    void update(float dt, float timeSeconds);

    /// Submits the background (view 0) and world content (view 1). Renderer
    /// must already have called beginFrame(camera) for this frame.
    void render(const renderer::ShaderHandles& shaders, const renderer::Camera2D& camera,
                float timeSeconds);

private:
    bool createProceduralTextures(std::string* errorOut);
    bool loadDemoModel(std::string* errorOut);
    void emitEngineTrails(float dt, float timeSeconds);
    void drawLocalizationSample(const renderer::ShaderHandles& shaders,
                                const renderer::Camera2D& camera);

    renderer::Background background_;
    renderer::SpriteBatch batch_;
    renderer::ParticleSystem particles_;
    renderer::Texture glowTexture_;
    renderer::Texture shipTexture_;
    renderer::Texture whiteTexture_;
    renderer::TextRenderer menuText_;

    localization::Localization* localization_ = nullptr;
    assets::GltfAsset demoModel_;
    renderer::MeshRenderer modelRenderer_;
    bool modelReady_ = false;

    float emitAccumulator_ = 0.0f;
    bool seeded_ = false;
    bool ready_ = false;
};

}  // namespace cw::app
