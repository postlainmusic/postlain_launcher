#include "product/application/controller_map.hpp"

namespace postlain::product {
namespace {
constexpr int32_t kButtonB = 97;
constexpr int32_t kButtonX = 99;
constexpr int32_t kButtonY = 100;
constexpr int32_t kButtonL1 = 102;
constexpr int32_t kButtonR1 = 103;
constexpr int32_t kButtonL2 = 104;
constexpr int32_t kButtonR2 = 105;
constexpr int32_t kKeycodeSearch = 84;
constexpr int32_t kKeycodeEscape = 111;
} // namespace

ControllerAction map_controller_key(int32_t keycode) noexcept {
    switch (keycode) {
    case kButtonB: return ControllerAction::Back;
    case kKeycodeEscape: return ControllerAction::Back;
    case kButtonX: return ControllerAction::Menu;
    case kButtonY: return ControllerAction::Search;
    case kKeycodeSearch: return ControllerAction::Search;
    case kButtonL1: return ControllerAction::ShoulderLeft;
    case kButtonR1: return ControllerAction::ShoulderRight;
    case kButtonL2: return ControllerAction::TriggerLeft;
    case kButtonR2: return ControllerAction::TriggerRight;
    default: return ControllerAction::None;
    }
}
} // namespace postlain::product
