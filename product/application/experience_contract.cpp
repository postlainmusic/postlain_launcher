#include "product/application/experience_contract.hpp"
#include <algorithm>
#include <cctype>

namespace postlain::product {
namespace {
constexpr std::string_view kHeader = "PMODE1\n";

bool contains_ci(std::string_view haystack, std::string_view needle) noexcept {
    if (needle.size() > haystack.size()) return false;
    for (size_t i = 0; i + needle.size() <= haystack.size(); ++i) {
        size_t j = 0;
        while (j < needle.size() &&
               std::tolower(static_cast<unsigned char>(haystack[i + j])) ==
                   std::tolower(static_cast<unsigned char>(needle[j])))
            ++j;
        if (j == needle.size()) return true;
    }
    return false;
}
} // namespace

Orientation required_orientation(ModePreference mode) noexcept {
    return mode == ModePreference::Console ? Orientation::Landscape : Orientation::Portrait;
}

std::string serialize(ModePreference mode) {
    std::string out(kHeader);
    out += mode == ModePreference::Console ? "1\n" : "0\n";
    return out;
}

plf_status deserialize(std::string_view text, ModePreference& out) noexcept {
    if (text.size() != kHeader.size() + 2 || text.substr(0, kHeader.size()) != kHeader ||
        text[kHeader.size() + 1] != '\n')
        return PLF_INVALID_ARGUMENT;
    switch (text[kHeader.size()]) {
    case '0': out = ModePreference::Personal; return PLF_OK;
    case '1': out = ModePreference::Console; return PLF_OK;
    default: return PLF_INVALID_ARGUMENT;
    }
}

ModePreference recommend_mode(uint32_t width, uint32_t height, bool controller_connected) noexcept {
    return controller_connected && width > height ? ModePreference::Console : ModePreference::Personal;
}

ControllerFamily identify_controller(std::string_view device_name) noexcept {
    if (device_name.empty()) return ControllerFamily::Generic;
    if (contains_ci(device_name, "dualsense") || contains_ci(device_name, "dualshock") ||
        contains_ci(device_name, "playstation") || contains_ci(device_name, "sony"))
        return ControllerFamily::PlayStation;
    if (contains_ci(device_name, "xbox"))
        return ControllerFamily::Xbox;
    if (contains_ci(device_name, "nintendo") || contains_ci(device_name, "switch") ||
        contains_ci(device_name, "joy-con") || contains_ci(device_name, "pro controller"))
        return ControllerFamily::Nintendo;
    if (contains_ci(device_name, "keyboard")) return ControllerFamily::Keyboard;
    if (contains_ci(device_name, "touch")) return ControllerFamily::Touch;
    return ControllerFamily::Generic;
}

const char* confirm_label(ControllerFamily family) noexcept {
    switch (family) {
    case ControllerFamily::PlayStation: return "\xE2\x9C\x95"; // ✕
    case ControllerFamily::Xbox: return "A";
    case ControllerFamily::Nintendo: return "B";
    case ControllerFamily::Keyboard: return "Enter";
    case ControllerFamily::Touch:
    case ControllerFamily::Generic: break;
    }
    return "confirm";
}

std::string enter_prompt(ControllerFamily family) {
    if (family == ControllerFamily::Keyboard) return "Press Enter to continue";
    if (family == ControllerFamily::Touch) return "Touch anywhere to enter";
    return std::string("Press ") + confirm_label(family) + " or touch anywhere to enter";
}

plf_status IdentityGate::authenticate() noexcept {
    last_ = provider_->verify();
    authenticated_ = last_ == PLF_OK;
    return last_;
}
} // namespace postlain::product
