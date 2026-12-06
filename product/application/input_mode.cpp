#include "product/application/input_mode.hpp"

namespace postlain::product {
bool InputModeTracker::observe(InputSource source) noexcept {
    InputMode next = mode_;
    switch (source) {
    case InputSource::Touch: next = InputMode::Touch; break;
    case InputSource::Gamepad: next = InputMode::Gamepad; break;
    case InputSource::Keyboard: next = InputMode::Keyboard; break;
    case InputSource::System: return false;
    }
    const bool changed = next != mode_;
    mode_ = next;
    return changed;
}

HintStyle InputModeTracker::hint_style() const noexcept {
    switch (mode_) {
    case InputMode::Gamepad: return HintStyle::Gamepad;
    case InputMode::Keyboard: return HintStyle::Keyboard;
    case InputMode::Touch: break;
    }
    return HintStyle::None;
}
} // namespace postlain::product
