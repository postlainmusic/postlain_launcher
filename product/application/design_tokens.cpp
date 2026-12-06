#include "product/application/design_tokens.hpp"
#include <algorithm>

namespace postlain::product {
namespace {
uint32_t channel(uint32_t c, int shift) noexcept { return (c >> shift) & 0xFFu; }
} // namespace

uint32_t mix(uint32_t a, uint32_t b, float t) noexcept {
    const float k = std::clamp(t, 0.0f, 1.0f);
    uint32_t out = 0xFFu;
    for (int shift = 24; shift >= 8; shift -= 8) {
        const float v = static_cast<float>(channel(a, shift)) * (1.0f - k) +
                        static_cast<float>(channel(b, shift)) * k;
        out |= static_cast<uint32_t>(v + 0.5f) << shift;
    }
    return out;
}

CinematicGradient cinematic_gradient(uint32_t artwork_rgba) noexcept {
    if (artwork_rgba == 0) {
        return {mix(kCosmicPurple, kElectricBlue, 0.5f), kDeepBlack};
    }
    const uint32_t accent = mix(artwork_rgba, kElectricBlue, 0.4f);
    return {mix(accent, kDeepBlack, 0.45f), kDeepBlack};
}
} // namespace postlain::product
