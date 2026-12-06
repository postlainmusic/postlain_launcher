#include "product/application/accessibility.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace postlain::product {
float clamp_ui_scale(float scale) noexcept {
    if (!std::isfinite(scale)) return 1.0f;
    return std::clamp(scale, AccessibilityPrefs::kMinScale, AccessibilityPrefs::kMaxScale);
}

std::string serialize(const AccessibilityPrefs& p) {
    return "PACC1\n" + std::to_string(clamp_ui_scale(p.ui_scale)) + '\t' +
           (p.reduced_motion ? '1' : '0') + '\t' + (p.high_contrast ? '1' : '0') + '\n';
}

plf_status deserialize(const std::string& text, AccessibilityPrefs& out) {
    static const std::string kHeader = "PACC1\n";
    if (text.size() > 64 || text.compare(0, kHeader.size(), kHeader) != 0)
        return PLF_INVALID_ARGUMENT;
    const size_t t1 = text.find('\t', kHeader.size());
    if (t1 == std::string::npos || t1 + 4 != text.size() - 1 || text.back() != '\n' ||
        text[t1 + 2] != '\t')
        return PLF_INVALID_ARGUMENT;
    const char motion = text[t1 + 1], contrast = text[t1 + 3];
    if ((motion != '0' && motion != '1') || (contrast != '0' && contrast != '1'))
        return PLF_INVALID_ARGUMENT;
    const std::string num = text.substr(kHeader.size(), t1 - kHeader.size());
    char* end = nullptr;
    const float scale = std::strtof(num.c_str(), &end);
    if (num.empty() || end != num.c_str() + num.size() || !std::isfinite(scale))
        return PLF_INVALID_ARGUMENT;
    out.ui_scale = clamp_ui_scale(scale);
    out.reduced_motion = motion == '1';
    out.high_contrast = contrast == '1';
    return PLF_OK;
}

float motion_scale(const AccessibilityPrefs& p) noexcept { return p.reduced_motion ? 0.0f : 1.0f; }
} // namespace postlain::product
