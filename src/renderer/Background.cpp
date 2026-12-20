#include "renderer/Background.h"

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
    initialized_ = false;
}

void Background::render(std::uint8_t viewId, const ShaderHandles& shaders, float timeSeconds,
                        float aspect, float starSpeed, float nebulaIntensity) {
    if (!initialized_) {
        return;
    }
    const float params[4] = {timeSeconds, aspect, starSpeed, nebulaIntensity};
    bgfx::setUniform(bgfx::UniformHandle{shaders.bgParamsUniform}, params);
    bgfx::setVertexBuffer(0, bgfx::VertexBufferHandle{vertexBuffer_});
    bgfx::setIndexBuffer(bgfx::IndexBufferHandle{indexBuffer_});
    bgfx::setState(BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A);
    bgfx::submit(viewId, bgfx::ProgramHandle{shaders.backgroundProgram});
}

}  // namespace cw::renderer
