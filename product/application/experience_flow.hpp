#pragma once
#include <cstdint>
#include "product/application/accessibility.hpp"
#include "product/application/experience_contract.hpp"

namespace postlain::product {
// Startup sequencing is data-driven by ExperienceStateMachine. This file retains only
// reusable discovery and motion behavior; no Product startup states live in the APK.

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
