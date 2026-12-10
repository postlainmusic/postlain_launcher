#pragma once
#include <cstdint>
#include "product/application/accessibility.hpp"
#include "product/application/experience_contract.hpp"

namespace postlain::product {
enum class StartupPhase : uint8_t { Warning, Identity, Entry, Ready };
enum class StartupVisualSource : uint8_t { Fallback, Module };

struct StartupModuleContract {
    static constexpr const char* kId = "postlain.startup";
    static constexpr uint64_t kContractVersion = 1;
    static constexpr uint64_t kRequiredCapabilities = 0; // presentation never owns Android permissions
};

// Startup host owns sequence/readiness only. Visuals, motion, shaders and audio may be supplied
// by postlain.startup. A missing/broken module falls back to this contract without blocking launch.
class StartupPresentation final {
public:
    static constexpr uint64_t kWarningNs = 1800ull * 1000000ull;
    static constexpr uint64_t kIdentityTransitionNs = 250ull * 1000000ull;

    void begin(uint64_t now_ns, bool identity_verified=false) noexcept;
    void set_module_available(bool available) noexcept { module_available_ = available; }
    void identity_verified(uint64_t now_ns) noexcept;
    void request_enter(uint64_t now_ns) noexcept;
    StartupPhase update(uint64_t now_ns, bool ready) noexcept;
    [[nodiscard]] StartupPhase phase() const noexcept { return phase_; }
    [[nodiscard]] StartupVisualSource visual_source() const noexcept {
        return module_available_ ? StartupVisualSource::Module : StartupVisualSource::Fallback;
    }
    [[nodiscard]] bool accepts_enter() const noexcept { return phase_ == StartupPhase::Entry; }
    [[nodiscard]] bool complete() const noexcept { return phase_ == StartupPhase::Ready; }

private:
    StartupPhase phase_ = StartupPhase::Warning;
    uint64_t begin_ns_ = 0;
    uint64_t identity_ns_ = 0;
    bool module_available_ = false;
    bool identity_verified_ = false;
    bool enter_requested_ = false;
};

// Home is reachable only after Startup host is Ready and the mandatory POSTLAIN ID gate authenticated.
[[nodiscard]] bool home_reachable(StartupPhase startup, const IdentityGate& gate) noexcept;

enum class TipContext : uint8_t { Identity, Home };
enum class Tip : uint8_t { ConsoleFocus, PersonalSwitch, LibraryAdd, None };
// Returns the first tip for `context` not yet in `seen`; Tip::None when all were seen.
// Tips are shown once each; the caller records them with mark_seen.
[[nodiscard]] Tip next_tip(TipContext context, uint32_t seen) noexcept;
[[nodiscard]] uint32_t mark_seen(uint32_t seen, Tip tip) noexcept;
[[nodiscard]] const char* tip_text(Tip tip) noexcept;

enum class MotionKind : uint8_t { Focus, Transition, Ambient };
// Adaptive Motion: reduced motion sets durations to 0. Motion never blocks input.
[[nodiscard]] uint32_t motion_duration_ms(MotionKind kind, const AccessibilityPrefs& prefs) noexcept;
[[nodiscard]] constexpr bool motion_blocks_input(MotionKind) noexcept { return false; }
struct MotionSample{float progress=1.0f;float opacity=1.0f;float offset=0.0f;};
[[nodiscard]] MotionSample motion_sample(MotionKind,uint64_t elapsed_ms,const AccessibilityPrefs&)noexcept;
} // namespace postlain::product
