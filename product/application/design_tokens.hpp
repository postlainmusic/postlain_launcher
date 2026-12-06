#pragma once
#include <cstdint>

namespace postlain::product {
// Palette approved by the owner. Packed RGBA8 as 0xRRGGBBAA.
inline constexpr uint32_t kDeepBlack = 0x050509FFu;
inline constexpr uint32_t kElectricBlue = 0x2358E8FFu;
inline constexpr uint32_t kCosmicPurple = 0x6938EFFFu;

struct CinematicGradient {
    uint32_t start;
    uint32_t end;
};

// Per-channel linear mix, alpha forced opaque. t is clamped to [0, 1].
[[nodiscard]] uint32_t mix(uint32_t a, uint32_t b, float t) noexcept;
// Adaptive Cinematic Color: `artwork_rgba` is the dominant color of the focused content (0 = none).
// Output always stays between the artwork accent and Deep Black.
[[nodiscard]] CinematicGradient cinematic_gradient(uint32_t artwork_rgba) noexcept;
} // namespace postlain::product
