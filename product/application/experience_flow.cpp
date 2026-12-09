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

void BootPresentation::begin(uint64_t now_ns, bool identity_verified) noexcept {
    phase_ = BootPhase::Warning;
    begin_ns_ = now_ns;
    identity_ns_ = 0;
    identity_verified_ = identity_verified;
    enter_requested_ = false;
}

void BootPresentation::identity_verified(uint64_t now_ns) noexcept {
    identity_verified_ = true;
    identity_ns_ = now_ns;
    if (phase_ == BootPhase::Identity) phase_ = BootPhase::Entry;
}

void BootPresentation::request_enter(uint64_t) noexcept {
    if (phase_ == BootPhase::Entry) enter_requested_ = true;
}

BootPhase BootPresentation::update(uint64_t now_ns, bool ready, bool timed_out) noexcept {
    if (phase_ == BootPhase::Ready || phase_ == BootPhase::Recovery) return phase_;
    if (timed_out) { phase_ = BootPhase::Recovery; return phase_; }
    if (phase_ == BootPhase::Warning && now_ns - begin_ns_ >= kWarningNs)
        phase_ = identity_verified_ ? BootPhase::Entry : BootPhase::Identity;
    if (phase_ == BootPhase::Identity && identity_verified_) {
        identity_ns_ = now_ns;
        phase_ = BootPhase::Entry;
    }
    if (phase_ == BootPhase::Entry && enter_requested_ && ready)
        phase_ = BootPhase::Ready;
    return phase_;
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
