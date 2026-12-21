#include "renderer/MipChain.h"

#include <algorithm>

namespace cw::renderer {

int mipLevelCount(int width, int height) noexcept {
    if (width <= 0 || height <= 0) {
        return 0;
    }
    int levels = 1;
    int w = width;
    int h = height;
    while (w > 1 || h > 1) {
        w = std::max(1, w / 2);
        h = std::max(1, h / 2);
        ++levels;
    }
    return levels;
}

std::size_t mipChainBytes(int width, int height) noexcept {
    if (width <= 0 || height <= 0) {
        return 0;
    }
    std::size_t total = 0;
    int w = width;
    int h = height;
    for (;;) {
        total += static_cast<std::size_t>(w) * static_cast<std::size_t>(h) * 4u;
        if (w == 1 && h == 1) {
            break;
        }
        w = std::max(1, w / 2);
        h = std::max(1, h / 2);
    }
    return total;
}

namespace {

// Box-filters `src` (sw x sh) down to `dst` (dw x dh). Every destination texel
// averages the source rectangle [x*sw/dw, (x+1)*sw/dw) x [y*sh/dh, (y+1)*sh/dh);
// colours are weighted by alpha so fully transparent texels contribute no
// colour, and the averaged alpha is written back as straight alpha.
void downsampleLevel(const std::uint8_t* src, int sw, int sh, std::uint8_t* dst, int dw, int dh) {
    for (int y = 0; y < dh; ++y) {
        const int y0 = (y * sh) / dh;
        const int y1 = std::max(y0 + 1, ((y + 1) * sh) / dh);
        for (int x = 0; x < dw; ++x) {
            const int x0 = (x * sw) / dw;
            const int x1 = std::max(x0 + 1, ((x + 1) * sw) / dw);

            std::uint64_t sumR = 0;
            std::uint64_t sumG = 0;
            std::uint64_t sumB = 0;
            std::uint64_t sumA = 0;
            std::uint32_t count = 0;
            for (int sy = y0; sy < y1 && sy < sh; ++sy) {
                const std::uint8_t* row = src + (static_cast<std::size_t>(sy) * sw) * 4u;
                for (int sx = x0; sx < x1 && sx < sw; ++sx) {
                    const std::uint8_t* texel = row + static_cast<std::size_t>(sx) * 4u;
                    const std::uint32_t a = texel[3];
                    sumR += static_cast<std::uint64_t>(texel[0]) * a;
                    sumG += static_cast<std::uint64_t>(texel[1]) * a;
                    sumB += static_cast<std::uint64_t>(texel[2]) * a;
                    sumA += a;
                    ++count;
                }
            }

            std::uint8_t* out = dst + (static_cast<std::size_t>(y) * dw + static_cast<std::size_t>(x)) * 4u;
            if (count == 0 || sumA == 0) {
                out[0] = out[1] = out[2] = out[3] = 0;
                continue;
            }
            out[0] = static_cast<std::uint8_t>((sumR + sumA / 2) / sumA);
            out[1] = static_cast<std::uint8_t>((sumG + sumA / 2) / sumA);
            out[2] = static_cast<std::uint8_t>((sumB + sumA / 2) / sumA);
            out[3] = static_cast<std::uint8_t>((sumA + count / 2) / count);
        }
    }
}

}  // namespace

bool buildMipChainRGBA8(int width, int height, const std::uint8_t* pixels,
                        std::vector<std::uint8_t>& out) {
    out.clear();
    if (width <= 0 || height <= 0 || pixels == nullptr) {
        return false;
    }
    const std::size_t total = mipChainBytes(width, height);
    out.reserve(total);

    const std::size_t baseBytes = static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 4u;
    out.insert(out.end(), pixels, pixels + baseBytes);

    int w = width;
    int h = height;
    while (w > 1 || h > 1) {
        const int nw = std::max(1, w / 2);
        const int nh = std::max(1, h / 2);
        const std::size_t prevOffset = out.size() - static_cast<std::size_t>(w) * static_cast<std::size_t>(h) * 4u;
        const std::size_t nextOffset = out.size();
        out.resize(nextOffset + static_cast<std::size_t>(nw) * static_cast<std::size_t>(nh) * 4u);
        // The vector may reallocate on resize, so re-derive both pointers after it.
        downsampleLevel(out.data() + prevOffset, w, h, out.data() + nextOffset, nw, nh);
        w = nw;
        h = nh;
    }
    return out.size() == total;
}

}  // namespace cw::renderer
