#pragma once
#include <cstddef>
#include <cstdint>

namespace postlain::product {
// Locally synthesized POSTLAIN signature chime (two tones, 16-bit mono PCM).
// Generated from sine waves in code; no external sound asset is copied.
inline constexpr uint32_t kChimeSampleRate = 48000;
[[nodiscard]] size_t startup_chime_frames(uint32_t sample_rate) noexcept;
// Writes min(capacity, startup_chime_frames(sample_rate)) samples. Returns the count written.
[[nodiscard]] size_t render_startup_chime(int16_t* out, size_t capacity, uint32_t sample_rate) noexcept;
struct StartupSonic {
    bool enabled=true;
    float duration=1.6f,first_hz=523.25f,second_hz=783.99f,second_start=.25f,volume=.35f;
};
[[nodiscard]] size_t startup_chime_frames(uint32_t sample_rate,const StartupSonic&) noexcept;
[[nodiscard]] size_t render_startup_chime(int16_t*,size_t,uint32_t,const StartupSonic&) noexcept;
enum class SonicCue:uint8_t{Startup,Confirm,Back,Warning};
[[nodiscard]] size_t render_sonic_cue(SonicCue,int16_t*,size_t,uint32_t,bool quiet=false)noexcept;
} // namespace postlain::product
