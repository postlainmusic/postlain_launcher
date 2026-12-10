#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include "foundation/abi/postlain_foundation.h"

namespace postlain::product {
enum class Component : uint8_t { Bootstrap, Experience, Surface, Frame, Input, Library, Settings, Module, Count };
enum class RecoveryAction : uint8_t {
    Retry,    // restart the failed component (bounded)
    Degrade,  // continue without the component's persisted state, data preserved
    SafeMode, // retries exhausted: minimal Home-only experience, visible message
    Stop,     // unrecoverable here: show visible error, do not loop
};

// Bounded fault ledger and recovery policy. Owner-thread only; no allocation on report().
class RecoveryManager final {
public:
    static constexpr uint32_t kMaxRetries = 3;
    static constexpr size_t kLedger = 16;

    [[nodiscard]] RecoveryAction report(Component c, plf_status status) noexcept;
    [[nodiscard]] RecoveryAction module_failure(bool quarantined,bool lkg_available) noexcept;
    void succeeded(Component c) noexcept; // resets the consecutive-failure streak
    [[nodiscard]] bool safe_mode() const noexcept { return safe_mode_; }
    void leave_safe_mode() noexcept;
    [[nodiscard]] uint32_t streak(Component c) const noexcept;
    [[nodiscard]] uint64_t total_faults() const noexcept { return total_; }
    // Plain-language text for users; never contains status codes.
    [[nodiscard]] static const char* user_message(Component c, RecoveryAction a) noexcept;
    // Developer-only detail of the most recent faults, newest last.
    [[nodiscard]] std::string diagnostics() const noexcept;

private:
    struct Record { Component component; plf_status status; uint64_t seq; };
    Record ledger_[kLedger]{};
    uint32_t streak_[static_cast<size_t>(Component::Count)]{};
    uint64_t total_ = 0;
    bool safe_mode_ = false;
};
} // namespace postlain::product
