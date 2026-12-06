#pragma once
#include <cstdint>

namespace postlain::product {
// Android keycodes (AKEYCODE_*) and keyboard equivalents mapped to product intents.
// Confirm (A/Cross) is delivered as an Experience activation and is not listed here.
enum class ControllerAction : uint8_t { None, Back, Menu, Search, ShoulderLeft, ShoulderRight, TriggerLeft, TriggerRight };

// Xbox layout names; PlayStation and Nintendo controllers map by Android position.
// L1/R1 = shoulders (previous/next page), L2/R2 = triggers (first/last page).
[[nodiscard]] ControllerAction map_controller_key(int32_t keycode) noexcept;
} // namespace postlain::product
