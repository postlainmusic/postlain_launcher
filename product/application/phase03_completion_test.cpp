#include "product/application/visual_semantics.hpp"
#include "product/application/experience_flow.hpp"
#include "product/application/sonic.hpp"
#include <array>

int main() {
    using namespace postlain::product;
    AccessibilityPrefs prefs;
    if (typography(TextRole::Display).size_sp <= typography(TextRole::Body).size_sp) return 1;
    if (std::string_view(icon_semantic_name(IconRole::Modules)) != "modules") return 2;

    const auto sample = motion_sample(MotionKind::Transition, 140, prefs);
    if (sample.progress <= 0.0f || sample.progress >= 1.0f) return 3;
    prefs.reduced_motion = true;
    if (motion_sample(MotionKind::Transition, 0, prefs).progress != 1.0f) return 4;

    std::array<int16_t, 12000> pcm{};
    if (render_sonic_cue(SonicCue::Confirm, pcm.data(), pcm.size(), 48000, false) == 0) return 5;
    if (render_sonic_cue(SonicCue::Warning, pcm.data(), pcm.size(), 48000, true) != 0) return 6;
    return 0;
}
