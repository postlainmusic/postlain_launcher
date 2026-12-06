#pragma once
#include <cstddef>
#include <cstdint>

namespace postlain::product {
// Locally synthesized POSTLAIN signature chime (two tones, 16-bit mono PCM).
// Generated from sine waves in code; no external sound asset is copied.
inline constexpr uint32_t kChimeSampleRate = 48000;
[[nodiscard]] size_t boot_chime_frames(uint32_t sample_rate) noexcept;
// Writes min(capacity, boot_chime_frames(sample_rate)) samples. Returns the count written.
[[nodiscard]] size_t render_boot_chime(int16_t* out, size_t capacity, uint32_t sample_rate) noexcept;
} // namespace postlain::product
