#include "renderer/SpriteBatch.h"

#include <bgfx/bgfx.h>

#include <cmath>

namespace cw::renderer {
namespace {

void setError(std::string* errorOut, const std::string& message) {
    if (errorOut != nullptr) {
        *errorOut = message;
    }
}

bgfx::VertexLayout spriteVertexLayout() {
    bgfx::VertexLayout layout;
    layout.begin()
        .add(bgfx::Attrib::Position, 3, bgfx::AttribType::Float)
        .add(bgfx::Attrib::TexCoord0, 2, bgfx::AttribType::Float)
        .add(bgfx::Attrib::Color0, 4, bgfx::AttribType::Uint8, true)
        .end();
    return layout;
}

std::uint64_t blendState(BlendMode blend) {
    // Shader output is premultiplied alpha.
    const std::uint64_t base = BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A;
    if (blend == BlendMode::Additive) {
        return base | BGFX_STATE_BLEND_FUNC(BGFX_STATE_BLEND_ONE, BGFX_STATE_BLEND_ONE);
    }
    return base | BGFX_STATE_BLEND_FUNC(BGFX_STATE_BLEND_ONE, BGFX_STATE_BLEND_INV_SRC_ALPHA);
}

}  // namespace

SpriteBatch::~SpriteBatch() {
    shutdown();
}

bool SpriteBatch::initialize(std::uint32_t maxQuads, std::string* errorOut) {
    if (initialized_) {
        return true;
    }
    if (maxQuads == 0 || maxQuads > kMaxQuadsLimit) {
        setError(errorOut, "SpriteBatch maxQuads out of range (1..16384)");
        return false;
    }

    const bgfx::VertexLayout layout = spriteVertexLayout();
    vertexBuffer_ =
        bgfx::createDynamicVertexBuffer(maxQuads * 4, layout, BGFX_BUFFER_NONE).idx;
    if (vertexBuffer_ == 0xFFFF) {
        setError(errorOut, "failed to create sprite dynamic vertex buffer");
        return false;
    }

    indices_.resize(static_cast<std::size_t>(maxQuads) * 6);
    for (std::uint32_t quad = 0; quad < maxQuads; ++quad) {
        const std::uint16_t base = static_cast<std::uint16_t>(quad * 4);
        const std::size_t offset = static_cast<std::size_t>(quad) * 6;
        indices_[offset + 0] = static_cast<std::uint16_t>(base + 0);
        indices_[offset + 1] = static_cast<std::uint16_t>(base + 1);
        indices_[offset + 2] = static_cast<std::uint16_t>(base + 2);
        indices_[offset + 3] = static_cast<std::uint16_t>(base + 0);
        indices_[offset + 4] = static_cast<std::uint16_t>(base + 2);
        indices_[offset + 5] = static_cast<std::uint16_t>(base + 3);
    }

    const bgfx::Memory* indexMemory =
        bgfx::copy(indices_.data(), static_cast<std::uint32_t>(indices_.size() * sizeof(std::uint16_t)));
    indexBuffer_ = bgfx::createIndexBuffer(indexMemory, BGFX_BUFFER_NONE).idx;
    if (indexBuffer_ == 0xFFFF) {
        bgfx::destroy(bgfx::DynamicVertexBufferHandle{vertexBuffer_});
        vertexBuffer_ = 0xFFFF;
        setError(errorOut, "failed to create sprite index buffer");
        return false;
    }

    vertices_.resize(static_cast<std::size_t>(maxQuads) * 4);
    maxQuads_ = maxQuads;
    quadCount_ = 0;
    submittedQuads_ = 0;
    initialized_ = true;
    return true;
}

void SpriteBatch::shutdown() noexcept {
    if (vertexBuffer_ != 0xFFFF) {
        bgfx::destroy(bgfx::DynamicVertexBufferHandle{vertexBuffer_});
        vertexBuffer_ = 0xFFFF;
    }
    if (indexBuffer_ != 0xFFFF) {
        bgfx::destroy(bgfx::IndexBufferHandle{indexBuffer_});
        indexBuffer_ = 0xFFFF;
    }
    vertices_.clear();
    indices_.clear();
    maxQuads_ = 0;
    quadCount_ = 0;
    drawing_ = false;
    initialized_ = false;
}

void SpriteBatch::begin(std::uint8_t viewId, const ShaderHandles& shaders, const Texture& texture,
                        BlendMode blend) {
    if (!initialized_) {
        return;
    }
    if (drawing_) {
        end();
    }
    viewId_ = viewId;
    shaders_ = shaders;
    textureId_ = texture.isValid() ? texture.id() : Texture::kInvalidId;
    blend_ = blend;
    quadCount_ = 0;
    drawing_ = true;
}

void SpriteBatch::draw(const SpriteDraw& sprite) {
    if (!drawing_ || textureId_ == Texture::kInvalidId) {
        return;
    }
    if (quadCount_ >= maxQuads_) {
        flush();
    }

    const float c = std::cos(sprite.rotation);
    const float s = std::sin(sprite.rotation);
    const float hx = sprite.size.x * 0.5f;
    const float hy = sprite.size.y * 0.5f;

    const float localX[4] = {-hx, hx, hx, -hx};
    const float localY[4] = {-hy, -hy, hy, hy};
    const float u[4] = {sprite.uvMin.x, sprite.uvMax.x, sprite.uvMax.x, sprite.uvMin.x};
    const float v[4] = {sprite.uvMin.y, sprite.uvMin.y, sprite.uvMax.y, sprite.uvMax.y};

    Vertex* out = &vertices_[static_cast<std::size_t>(quadCount_) * 4];
    for (int i = 0; i < 4; ++i) {
        const float rx = localX[i] * c - localY[i] * s;
        const float ry = localX[i] * s + localY[i] * c;
        out[i].x = sprite.position.x + rx;
        out[i].y = sprite.position.y + ry;
        out[i].z = sprite.depth;
        out[i].u = u[i];
        out[i].v = v[i];
        out[i].color = sprite.color;
    }
    ++quadCount_;
}

void SpriteBatch::end() {
    if (!drawing_) {
        return;
    }
    flush();
    drawing_ = false;
    quadCount_ = 0;
}

void SpriteBatch::flush() {
    if (!initialized_ || quadCount_ == 0 || textureId_ == Texture::kInvalidId) {
        quadCount_ = 0;
        return;
    }

    const std::uint32_t vertexBytes =
        quadCount_ * 4u * static_cast<std::uint32_t>(sizeof(Vertex));
    bgfx::update(bgfx::DynamicVertexBufferHandle{vertexBuffer_}, 0,
                 bgfx::copy(vertices_.data(), vertexBytes));

    bgfx::setVertexBuffer(0, bgfx::DynamicVertexBufferHandle{vertexBuffer_});
    bgfx::setIndexBuffer(bgfx::IndexBufferHandle{indexBuffer_}, 0, quadCount_ * 6u);

    const float flipV = bgfx::getCaps()->originBottomLeft ? 1.0f : 0.0f;
    const float spriteParams[4] = {flipV, 0.0f, 0.0f, 0.0f};
    bgfx::setUniform(bgfx::UniformHandle{shaders_.spriteParamsUniform}, spriteParams);

    bgfx::setTexture(0, bgfx::UniformHandle{shaders_.samplerUniform},
                     bgfx::TextureHandle{textureId_});
    bgfx::setState(blendState(blend_));
    bgfx::submit(viewId_, bgfx::ProgramHandle{shaders_.spriteProgram});

    submittedQuads_ += quadCount_;
    quadCount_ = 0;
}

}  // namespace cw::renderer
