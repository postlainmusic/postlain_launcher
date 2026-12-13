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

size_t startup_chime_frames(uint32_t sample_rate) noexcept {
    return sample_rate == 0 ? 0 : static_cast<size_t>(kDurationSec * sample_rate);
}

size_t render_startup_chime(int16_t* out, size_t capacity, uint32_t sample_rate) noexcept {
    if (out == nullptr) return 0;
    const size_t count = std::min(capacity, startup_chime_frames(sample_rate));
    for (size_t i = 0; i < count; ++i) {
        const double t = static_cast<double>(i) / static_cast<double>(sample_rate);
        out[i] = static_cast<int16_t>(std::lround(std::clamp(sample_at(t), -1.0, 1.0) * 32767.0));
    }
    return count;
}
size_t startup_chime_frames(uint32_t rate,const StartupSonic& a) noexcept {
    return a.enabled&&rate&&std::isfinite(a.duration)&&a.duration>=.4f&&a.duration<=2.f
        ?static_cast<size_t>(a.duration*rate):0;
}
size_t render_startup_chime(int16_t* out,size_t capacity,uint32_t rate,const StartupSonic& a) noexcept {
    if(!out||!std::isfinite(a.first_hz)||!std::isfinite(a.second_hz)||!std::isfinite(a.second_start)||!std::isfinite(a.volume))return 0;
    const auto count=std::min(capacity,startup_chime_frames(rate,a));
    const double vol=std::clamp(double(a.volume),0.,.5);
    for(size_t i=0;i<count;++i){
        const double t=double(i)/rate,dt=t-a.second_start;
        const double env=std::clamp(std::min(t/.025,(a.duration-t)/.12),0.,1.);
        double sample=std::sin(2*kPi*a.first_hz*t)*std::exp(-3*t);
        if(dt>=0)sample+=std::sin(2*kPi*a.second_hz*dt)*std::exp(-3*dt)*std::clamp(dt/.025,0.,1.);
        out[i]=static_cast<int16_t>(std::lround(std::clamp(sample*env*vol*.5,-1.,1.)*32767));
    }
    return count;
}
size_t render_sonic_cue(SonicCue cue, int16_t* out, size_t capacity, uint32_t sample_rate, bool quiet) noexcept {
    if (out == nullptr || sample_rate == 0 || quiet) return 0;
    if (cue == SonicCue::Startup) return render_startup_chime(out, capacity, sample_rate);
    const double duration = cue == SonicCue::Warning ? 0.22 : 0.12;
    const double frequency = cue == SonicCue::Confirm ? 880.0 : (cue == SonicCue::Back ? 440.0 : 330.0);
    const size_t count = std::min(capacity, static_cast<size_t>(duration * sample_rate));
    for (size_t i = 0; i < count; ++i) {
        const double time = static_cast<double>(i) / static_cast<double>(sample_rate);
        const double envelope = std::max(0.0, 1.0 - time / duration);
        out[i] = static_cast<int16_t>(std::lround(std::sin(2.0 * kPi * frequency * time) * envelope * 0.20 * 32767.0));
    }
    return count;
}
} // namespace postlain::product
