#include "product/application/sonic.hpp"
#include <algorithm>
#include <cmath>

namespace postlain::product {
namespace {
constexpr double kPi = 3.14159265358979323846;
constexpr double kDurationSec = 1.6;
constexpr double kFirstToneHz = 523.25; // C5
constexpr double kSecondToneHz = 783.99; // G5
constexpr double kSecondToneStartSec = 0.25;
constexpr double kAmplitude = 0.35;
constexpr double kAttackSec = 0.01;
constexpr double kFadeSec = 0.05;

// Sample value at time t (seconds): tones are gated by an attack and a final fade-out.
double sample_at(double t) noexcept {
    double value = 0.0;
    if (t < kDurationSec / 2.0) value += std::sin(2.0 * kPi * kFirstToneHz * t) * std::exp(-3.0 * t);
    if (t >= kSecondToneStartSec)
        value += std::sin(2.0 * kPi * kSecondToneHz * (t - kSecondToneStartSec)) *
                 std::exp(-2.5 * (t - kSecondToneStartSec));
    const double attack = std::min(1.0, t / kAttackSec);
    const double fade = std::min(1.0, (kDurationSec - t) / kFadeSec);
    return value * 0.5 * kAmplitude * std::max(0.0, std::min(attack, fade));
}
} // namespace

size_t boot_chime_frames(uint32_t sample_rate) noexcept {
    return sample_rate == 0 ? 0 : static_cast<size_t>(kDurationSec * sample_rate);
}

size_t render_boot_chime(int16_t* out, size_t capacity, uint32_t sample_rate) noexcept {
    if (out == nullptr) return 0;
    const size_t count = std::min(capacity, boot_chime_frames(sample_rate));
    for (size_t i = 0; i < count; ++i) {
        const double t = static_cast<double>(i) / static_cast<double>(sample_rate);
        out[i] = static_cast<int16_t>(std::lround(std::clamp(sample_at(t), -1.0, 1.0) * 32767.0));
    }
    return count;
}
} // namespace postlain::product
