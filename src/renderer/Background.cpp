#include "renderer/Background.h"

#include "core/Log.h"

#include <bgfx/bgfx.h>

namespace cw::renderer {
namespace {

struct BackgroundVertex {
    float x;
    float y;
    float z;
    float u;
    float v;
};

void setError(std::string* errorOut, const std::string& message) {
    if (errorOut != nullptr) {
        *errorOut = message;
    }
}

}  // namespace

Background::~Background() {
    shutdown();
}

bool Background::initialize(std::string* errorOut) {
    if (initialized_) {
        return true;
    }

    // Clip-space fullscreen quad; (0,0) UV is the top-left of the screen.
    static const BackgroundVertex kVertices[4] = {
        {-1.0f, 1.0f, 0.0f, 0.0f, 0.0f},
        {1.0f, 1.0f, 0.0f, 1.0f, 0.0f},
        {1.0f, -1.0f, 0.0f, 1.0f, 1.0f},
        {-1.0f, -1.0f, 0.0f, 0.0f, 1.0f},
    };
    static const std::uint16_t kIndices[6] = {0, 1, 2, 0, 2, 3};

    bgfx::VertexLayout layout;
    layout.begin()
        .add(bgfx::Attrib::Position, 3, bgfx::AttribType::Float)
        .add(bgfx::Attrib::TexCoord0, 2, bgfx::AttribType::Float)
        .end();

    vertexBuffer_ = bgfx::createVertexBuffer(
                        bgfx::copy(kVertices, sizeof(kVertices)), layout)
                        .idx;
    if (vertexBuffer_ == 0xFFFF) {
        setError(errorOut, "failed to create background vertex buffer");
        return false;
    }

    indexBuffer_ = bgfx::createIndexBuffer(
                       bgfx::copy(kIndices, sizeof(kIndices)), BGFX_BUFFER_NONE)
                       .idx;
    if (indexBuffer_ == 0xFFFF) {
        bgfx::destroy(bgfx::VertexBufferHandle{vertexBuffer_});
        vertexBuffer_ = 0xFFFF;
        setError(errorOut, "failed to create background index buffer");
        return false;
    }

    initialized_ = true;
    return true;
}

void Background::shutdown() noexcept {
    if (vertexBuffer_ != 0xFFFF) {
        bgfx::destroy(bgfx::VertexBufferHandle{vertexBuffer_});
        vertexBuffer_ = 0xFFFF;
    }
    if (indexBuffer_ != 0xFFFF) {
        bgfx::destroy(bgfx::IndexBufferHandle{indexBuffer_});
        indexBuffer_ = 0xFFFF;
    }
    for (Texture& layer : layers_) {
        layer.destroy();
    }
    parallaxReady_ = false;
    initialized_ = false;
}

bool Background::loadParallaxLayers(const std::array<std::filesystem::path, 3>& layerPaths,
                                    std::string* errorOut) {
    static const char* kNames[3] = {"far", "mid", "near"};
    for (Texture& layer : layers_) {
        layer.destroy();
    }
    parallaxReady_ = false;
    for (std::size_t i = 0; i < layers_.size(); ++i) {
        std::string layerError;
        if (!layers_[i].loadFromFile(layerPaths[i], &layerError)) {
            for (Texture& layer : layers_) {
                layer.destroy();
            }
            setError(errorOut, std::string("parallax layer ") + kNames[i] + " failed: " +
                                   layerError);
            return false;
        }
        core::Log::info("renderer",
                        std::string("parallax layer ") + kNames[i] + ": " +
                            layerPaths[i].generic_string() + " (" +
                            std::to_string(layers_[i].width()) + "x" +
                            std::to_string(layers_[i].height()) + ", " +
                            std::to_string(layers_[i].mipLevels()) + " mips)");
    }
    parallaxReady_ = true;
    return true;
}

void Background::render(std::uint8_t viewId, const ShaderHandles& shaders, float timeSeconds,
                        float aspect, float starSpeed, float nebulaIntensity) {
    if (!initialized_) {
        return;
    }
    bgfx::setVertexBuffer(0, bgfx::VertexBufferHandle{vertexBuffer_});
    bgfx::setIndexBuffer(bgfx::IndexBufferHandle{indexBuffer_});
    bgfx::setState(BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A);
    if (parallaxReady_ && shaders.parallaxProgram != 0xFFFF) {
        const float params[4] = {timeSeconds, aspect, starSpeed, 0.0f};
        bgfx::setUniform(bgfx::UniformHandle{shaders.parallaxParamsUniform}, params);
        bgfx::setTexture(0, bgfx::UniformHandle{shaders.farLayerUniform},
                         bgfx::TextureHandle{layers_[0].id()});
        bgfx::setTexture(1, bgfx::UniformHandle{shaders.midLayerUniform},
                         bgfx::TextureHandle{layers_[1].id()});
        bgfx::setTexture(2, bgfx::UniformHandle{shaders.nearLayerUniform},
                         bgfx::TextureHandle{layers_[2].id()});
        bgfx::submit(viewId, bgfx::ProgramHandle{shaders.parallaxProgram});
        return;
    }
    const float params[4] = {timeSeconds, aspect, starSpeed, nebulaIntensity};
    bgfx::setUniform(bgfx::UniformHandle{shaders.bgParamsUniform}, params);
    bgfx::submit(viewId, bgfx::ProgramHandle{shaders.backgroundProgram});
}

}  // namespace cw::renderer
