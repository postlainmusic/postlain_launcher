#pragma once
#include <cstdint>

namespace postlain::product {
enum class InputMode : uint8_t { Touch, Gamepad, Keyboard };
enum class InputSource : uint8_t { Touch, Gamepad, Keyboard, System };
enum class HintStyle : uint8_t { None, Focus, Gamepad, Keyboard };

// Tracks the last meaningful input device. Owner-thread only; no allocation.
class InputModeTracker final {
public:
    // Returns true when the active mode changed. System input (e.g. volume keys) never switches.
    bool observe(InputSource source) noexcept;
    [[nodiscard]] InputMode mode() const noexcept { return mode_; }
    // Touch shows no focus ring; Gamepad and Keyboard need visible focus and controller hints.
    [[nodiscard]] bool focus_visible() const noexcept { return mode_ != InputMode::Touch; }
    [[nodiscard]] HintStyle hint_style() const noexcept;

private:
    InputMode mode_ = InputMode::Touch;
};
} // namespace postlain::product
