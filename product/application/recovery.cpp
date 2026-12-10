#include "product/application/recovery.hpp"
#include <new>

namespace postlain::product {
namespace {
const char* name(Component c) noexcept {
    switch (c) {
    case Component::Bootstrap: return "bootstrap";
    case Component::Experience: return "experience";
    case Component::Surface: return "surface";
    case Component::Frame: return "frame";
    case Component::Input: return "input";
    case Component::Library: return "library";
    case Component::Settings: return "settings";
    case Component::Module: return "module";
    default: return "unknown";
    }
}
} // namespace

RecoveryAction RecoveryManager::report(Component c, plf_status status) noexcept {
    const auto index = static_cast<size_t>(c);
    if (index >= static_cast<size_t>(Component::Count)) return RecoveryAction::Stop;
    ledger_[total_ % kLedger] = {c, status, total_};
    ++total_;
    const uint32_t streak = ++streak_[index];
    if (c == Component::Bootstrap) return RecoveryAction::Stop;
    // Persisted-data faults never block the product; the original data is left untouched.
    if (c == Component::Library || c == Component::Settings) return RecoveryAction::Degrade;
    if (streak > kMaxRetries) {
        safe_mode_ = true;
        return RecoveryAction::SafeMode;
    }
    return RecoveryAction::Retry;
}

RecoveryAction RecoveryManager::module_failure(bool quarantined,bool lkg) noexcept {
    if (!quarantined) return RecoveryAction::Retry;
    if (lkg) return RecoveryAction::Degrade;
    safe_mode_ = true;
    return RecoveryAction::SafeMode;
}

void RecoveryManager::succeeded(Component c) noexcept {
    const auto index = static_cast<size_t>(c);
    if (index < static_cast<size_t>(Component::Count)) streak_[index] = 0;
}

void RecoveryManager::leave_safe_mode() noexcept {
    safe_mode_ = false;
    for (auto& s : streak_) s = 0;
}

uint32_t RecoveryManager::streak(Component c) const noexcept {
    const auto index = static_cast<size_t>(c);
    return index < static_cast<size_t>(Component::Count) ? streak_[index] : 0;
}

const char* RecoveryManager::user_message(Component c, RecoveryAction a) noexcept {
    switch (a) {
    case RecoveryAction::Retry: return "POSTLAIN is restoring the screen. Your data is safe.";
    case RecoveryAction::Degrade:
        return c == Component::Library ? "Your Library could not be read, so it starts empty. The saved copy was not changed."
                                       : "Some saved settings could not be read. Defaults are used for now.";
    case RecoveryAction::SafeMode: return "POSTLAIN keeps running in a minimal mode after repeated problems. Your data is safe.";
    default: return "POSTLAIN could not start. Please restart the app; your data was not changed.";
    }
}

std::string RecoveryManager::diagnostics() const noexcept {
    try {
        std::string out;
        const uint64_t first = total_ > kLedger ? total_ - kLedger : 0;
        for (uint64_t i = first; i < total_; ++i) {
            const Record& r = ledger_[i % kLedger];
            out += "#" + std::to_string(r.seq) + " " + name(r.component) + " status=" +
                   std::to_string(static_cast<unsigned>(r.status)) + "\n";
        }
        return out;
    } catch (const std::bad_alloc&) {
        return {};
    }
}
} // namespace postlain::product
