#pragma once
#include <cstdint>
#include <string>
#include "foundation/abi/postlain_foundation.h"

namespace postlain::product {
// Local accessibility preferences. Never used as identity or entitlement.
struct AccessibilityPrefs {
    static constexpr float kMinScale = 0.85f;
    static constexpr float kMaxScale = 1.60f;
    float ui_scale = 1.0f;
    bool reduced_motion = false;
    bool high_contrast = false;
};

[[nodiscard]] float clamp_ui_scale(float scale) noexcept;
// Versioned text form "PACC1\n<scale>\t<motion>\t<contrast>\n".
[[nodiscard]] std::string serialize(const AccessibilityPrefs& prefs);
// Atomic: `out` is modified only when PLF_OK is returned.
[[nodiscard]] plf_status deserialize(const std::string& text, AccessibilityPrefs& out);
// Duration multiplier for motion: 0 when reduced motion is requested.
[[nodiscard]] float motion_scale(const AccessibilityPrefs& prefs) noexcept;
} // namespace postlain::product
