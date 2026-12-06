#include "product/application/experience_flow.hpp"
#include <algorithm>
#include <cmath>
#include <iterator>

namespace postlain::product {
namespace {
constexpr Tip kIdentityTips[] = {Tip::ConsoleFocus};
constexpr Tip kHomeTips[] = {Tip::PersonalSwitch, Tip::LibraryAdd};

uint32_t bit(Tip tip) noexcept { return 1u << static_cast<uint32_t>(tip); }
} // namespace

void BootPresentation::begin(uint64_t now_ns) noexcept {
    phase_ = BootPhase::Splash;
    begin_ns_ = now_ns;
    preparing_ns_ = 0;
    skipped_ = false;
}

void BootPresentation::skip(uint64_t) noexcept {
    if (phase_ == BootPhase::Splash) skipped_ = true;
}

BootPhase BootPresentation::update(uint64_t now_ns, bool ready, bool timed_out) noexcept {
    if (phase_ == BootPhase::Splash && (skipped_ || now_ns - begin_ns_ >= kSplashNs)) {
        phase_ = BootPhase::Preparing;
        preparing_ns_ = now_ns;
    }
    if (phase_ == BootPhase::Preparing) {
        if (ready) phase_ = BootPhase::Ready;
        else if (timed_out) phase_ = BootPhase::Recovery;
    }
    return phase_;
}

uint8_t BootPresentation::preparing_alpha(uint64_t now_ns) const noexcept {
    if (phase_ != BootPhase::Preparing) return 255;
    const uint64_t elapsed = now_ns > preparing_ns_ ? now_ns - preparing_ns_ : 0;
    const double phase = static_cast<double>(elapsed % kBlinkPeriodNs) /
                         static_cast<double>(kBlinkPeriodNs);
    const double wave = phase < 0.5 ? 2.0 * phase : 2.0 * (1.0 - phase);
    return static_cast<uint8_t>(120 + std::lround(135.0 * wave));
}

bool home_reachable(BootPhase boot, const IdentityGate& gate) noexcept {
    return boot == BootPhase::Ready && gate.authenticated();
}

Tip next_tip(TipContext context, uint32_t seen) noexcept {
    const Tip* begin = context == TipContext::Identity ? kIdentityTips : kHomeTips;
    const size_t count = context == TipContext::Identity ? std::size(kIdentityTips) : std::size(kHomeTips);
    for (size_t i = 0; i < count; ++i)
        if ((seen & bit(begin[i])) == 0) return begin[i];
    return Tip::None;
}

uint32_t mark_seen(uint32_t seen, Tip tip) noexcept {
    return tip == Tip::None ? seen : seen | bit(tip);
}

const char* tip_text(Tip tip) noexcept {
    switch (tip) {
    case Tip::ConsoleFocus: return "Focus is always visible. Move with the stick, D-pad or keyboard.";
    case Tip::PersonalSwitch: return "Switch between Personal and Console at any time.";
    case Tip::LibraryAdd: return "Add files or folders you own. POSTLAIN never scans storage.";
    case Tip::None: break;
    }
    return "";
}

uint32_t motion_duration_ms(MotionKind kind, const AccessibilityPrefs& prefs) noexcept {
    uint32_t base = 120;
    if (kind == MotionKind::Transition) base = 280;
    if (kind == MotionKind::Ambient) base = 2400;
    return static_cast<uint32_t>(std::lround(static_cast<float>(base) * motion_scale(prefs)));
}
MotionSample motion_sample(MotionKind kind,uint64_t elapsed,const AccessibilityPrefs& prefs)noexcept{
 const auto duration=motion_duration_ms(kind,prefs);if(duration==0)return {};
 const float p=std::clamp(static_cast<float>(elapsed)/static_cast<float>(duration),0.0f,1.0f);
 const float eased=1.0f-(1.0f-p)*(1.0f-p);
 MotionSample s;s.progress=eased;s.opacity=kind==MotionKind::Ambient?1.0f:0.55f+0.45f*eased;s.offset=kind==MotionKind::Focus?4.0f*(1.0f-eased):12.0f*(1.0f-eased);return s;
}
} // namespace postlain::product
