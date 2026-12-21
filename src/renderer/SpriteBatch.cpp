#include "renderer/SpriteBatch.h"

#include "core/Log.h"

#include <bgfx/bgfx.h>

#include <algorithm>
#include <cmath>
#include <cstring>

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
        .add(bgfx::Attrib::TexCoord1, 4, bgfx::AttribType::Float)
        .add(bgfx::Attrib::TexCoord2, 4, bgfx::AttribType::Float)
        .add(bgfx::Attrib::Color1, 4, bgfx::AttribType::Uint8, true)
        .add(bgfx::Attrib::TexCoord3, 4, bgfx::AttribType::Float)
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
        setError(errorOut, "failed to create sprite index buffer");
        return false;
    }

    vertices_.resize(static_cast<std::size_t>(maxQuads) * 4);
    maxQuads_ = maxQuads;
    quadCount_ = 0;
    submittedQuads_ = 0;
    // 1x1 white texel bound to the lamp sampler whenever a batch has no lamp
    // map; the shader ignores it because the lamp-map flag stays 0.
    const std::uint8_t white[4] = {255, 255, 255, 255};
    defaultLampTexture_ = bgfx::createTexture2D(
                              1, 1, false, 1, bgfx::TextureFormat::RGBA8,
                              BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP,
                              bgfx::copy(white, sizeof(white)))
                              .idx;
    if (defaultLampTexture_ == 0xFFFF) {
        setError(errorOut, "failed to create default lamp texture");
        shutdown();
        return false;
    }
    initialized_ = true;
    return true;
}

void SpriteBatch::shutdown() noexcept {
    if (indexBuffer_ != 0xFFFF) {
        bgfx::destroy(bgfx::IndexBufferHandle{indexBuffer_});
        indexBuffer_ = 0xFFFF;
    }
    if (defaultLampTexture_ != 0xFFFF) {
        bgfx::destroy(bgfx::TextureHandle{defaultLampTexture_});
        defaultLampTexture_ = 0xFFFF;
    }
    vertices_.clear();
    indices_.clear();
    maxQuads_ = 0;
    quadCount_ = 0;
    drawing_ = false;
    initialized_ = false;
}

void SpriteBatch::begin(std::uint8_t viewId, const ShaderHandles& shaders, const Texture& texture,
                        BlendMode blend, const Texture* lampMask) {
    if (!initialized_) {
        return;
    }
    if (drawing_) {
        end();
    }
    viewId_ = viewId;
    shaders_ = shaders;
    textureId_ = texture.isValid() ? texture.id() : Texture::kInvalidId;
    lampMaskActive_ = lampMask != nullptr && lampMask->isValid();
    lampTextureId_ = lampMaskActive_ ? lampMask->id() : Texture::kInvalidId;
    textureWidth_ = texture.isValid() ? texture.width() : 1;
    textureHeight_ = texture.isValid() ? texture.height() : 1;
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
    // uvMin is the image's top-left and uvMax its bottom-right (PNG and atlas
    // rows are stored top-down). The quad's top edge (localY = +hy) samples
    // uvMin.y and its bottom edge (localY = -hy) samples uvMax.y, so sprites
    // render upright; vs_sprite's V flip handles bottom-left-origin backends.
    const float v[4] = {sprite.uvMax.y, sprite.uvMax.y, sprite.uvMin.y, sprite.uvMin.y};

    // Pseudo-3D orientation (bank/pitch/perspective) with per-vertex lighting;
    // flat sprites take the fast path and reproduce the plain 2D quad exactly.
    const bool threeD = sprite.bank != 0.0f || sprite.pitch != 0.0f;
    const glm::vec2 halfSize{std::fabs(hx), std::fabs(hy)};
    const float pivotX = sprite.position.x + sprite.pivotOffset.x;
    const float pivotY = sprite.position.y + sprite.pivotOffset.y;

    Vertex* out = &vertices_[static_cast<std::size_t>(quadCount_) * 4];
    for (int i = 0; i < 4; ++i) {
        const float rx = localX[i] * c - localY[i] * s;
        const float ry = localX[i] * s + localY[i] * c;
        float worldX = sprite.position.x + rx;
        float worldY = sprite.position.y + ry;
        float shade = 1.0f;
        float specular = 0.0f;
        if (threeD) {
            const glm::vec2 corner{worldX - pivotX, worldY - pivotY};
            const SpriteVertex3D projected =
                transformSpriteCorner3D(corner, halfSize, sprite.bank, sprite.pitch,
                                        sprite.perspective);
            worldX = pivotX + projected.offset.x;
            worldY = pivotY + projected.offset.y;
            shade = projected.shade;
            specular = projected.specular;
        }
        out[i].x = worldX;
        out[i].y = worldY;
        out[i].z = sprite.depth;
        out[i].u = u[i];
        out[i].v = v[i];
        out[i].color = sprite.color;
        out[i].fx0[0] = sprite.fx.posterize;
        out[i].fx0[1] = sprite.fx.saturation;
        out[i].fx0[2] = sprite.fx.emissive;
        out[i].fx0[3] = sprite.fx.rimStrength;
        out[i].fx1[0] = sprite.fx.scrollU;
        out[i].fx1[1] = sprite.fx.scrollV;
        out[i].fx1[2] = sprite.fx.dissolve;
        out[i].fx1[3] = sprite.fx.pulse;
        out[i].fxColor = sprite.fx.rimColor;
        out[i].fx2[0] = shade;
        out[i].fx2[1] = specular;
        out[i].fx2[2] = sprite.fx.blink;
        out[i].fx2[3] = sprite.fx.blinkSpeed;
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

    const bgfx::VertexLayout layout = spriteVertexLayout();
    const std::uint32_t vertexCount = quadCount_ * 4u;
    if (bgfx::getAvailTransientVertexBuffer(vertexCount, layout) < vertexCount) {
        core::Log::warn("sprite", "transient vertex buffer exhausted; dropping batch");
        quadCount_ = 0;
        return;
    }

    bgfx::TransientVertexBuffer transient;
    bgfx::allocTransientVertexBuffer(&transient, vertexCount, layout);
    std::memcpy(transient.data, vertices_.data(),
                static_cast<std::size_t>(vertexCount) * sizeof(Vertex));

    bgfx::setVertexBuffer(0, &transient);
    bgfx::setIndexBuffer(bgfx::IndexBufferHandle{indexBuffer_}, 0, quadCount_ * 6u);

    const float flipV = bgfx::getCaps()->originBottomLeft ? 1.0f : 0.0f;
    const float spriteParams[4] = {flipV, timeSeconds_, lampMaskActive_ ? 1.0f : 0.0f, 0.0f};
    bgfx::setUniform(bgfx::UniformHandle{shaders_.spriteParamsUniform}, spriteParams);
    const float texel[4] = {1.0f / static_cast<float>(std::max(1, textureWidth_)),
                            1.0f / static_cast<float>(std::max(1, textureHeight_)),
                            static_cast<float>(textureWidth_),
                            static_cast<float>(textureHeight_)};
    bgfx::setUniform(bgfx::UniformHandle{shaders_.spriteTexelUniform}, texel);

    bgfx::setTexture(0, bgfx::UniformHandle{shaders_.samplerUniform},
                     bgfx::TextureHandle{textureId_});
    bgfx::setTexture(1, bgfx::UniformHandle{shaders_.lampSamplerUniform},
                     bgfx::TextureHandle{lampMaskActive_ ? lampTextureId_ : defaultLampTexture_});
    bgfx::setState(blendState(blend_));
    bgfx::submit(viewId_, bgfx::ProgramHandle{shaders_.spriteProgram});

    submittedQuads_ += quadCount_;
    quadCount_ = 0;
}

}  // namespace cw::renderer
