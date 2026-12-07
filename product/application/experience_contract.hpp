#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include "foundation/abi/postlain_foundation.h"

namespace postlain::product {
// Manual Personal/Console choice. Surface shape never changes the stored mode.
enum class ModePreference : uint8_t { Personal = 0, Console = 1 };
enum class Orientation : uint8_t { Portrait, Landscape };
[[nodiscard]] Orientation required_orientation(ModePreference mode) noexcept;
// Versioned text "PMODE1\n<0|1>\n". deserialize is atomic: `out` changes only on PLF_OK.
[[nodiscard]] std::string serialize(ModePreference mode);
[[nodiscard]] plf_status deserialize(std::string_view text, ModePreference& out) noexcept;
// First-setup suggestion only: a landscape surface with a controller suggests Console.
[[nodiscard]] ModePreference recommend_mode(uint32_t width, uint32_t height, bool controller_connected) noexcept;

enum class ControllerFamily : uint8_t { Touch, PlayStation, Xbox, Nintendo, Keyboard, Generic };
// Matches the Android InputDevice name case-insensitively. Unknown names are Generic.
[[nodiscard]] ControllerFamily identify_controller(std::string_view device_name) noexcept;
// Glyph/label of the confirm button for the family, e.g. "A" (Xbox), "✕" (PlayStation).
[[nodiscard]] const char* confirm_label(ControllerFamily family) noexcept;
// Entry prompt for the first screen, e.g. "Press A or touch anywhere to enter".
[[nodiscard]] std::string enter_prompt(ControllerFamily family);

// Source of a verified POSTLAIN ID session. Production wiring starts locked and may only
// be marked verified after the Android host has cryptographically verified a server lease.
class IdentityProvider {
public:
    virtual ~IdentityProvider() = default;
    [[nodiscard]] virtual plf_status verify() noexcept = 0;
};

class RuntimeIdentityProvider final : public IdentityProvider {
public:
    [[nodiscard]] plf_status verify() noexcept override { return verified_ ? PLF_OK : PLF_INCOMPATIBLE_SERVICE; }
    void set_verified(bool verified) noexcept { verified_ = verified; }
private:
    bool verified_ = false;
};

// Mandatory gate: access is granted only after the provider returns PLF_OK.
class IdentityGate final {
public:
    explicit IdentityGate(IdentityProvider& provider) noexcept : provider_(&provider) {}
    [[nodiscard]] plf_status authenticate() noexcept;
    [[nodiscard]] bool authenticated() const noexcept { return authenticated_; }
    [[nodiscard]] plf_status last_status() const noexcept { return last_; }
    void lock() noexcept { authenticated_ = false; last_ = PLF_INCOMPATIBLE_SERVICE; }

private:
    IdentityProvider* provider_;
    bool authenticated_ = false;
    plf_status last_ = PLF_OK;
};
} // namespace postlain::product
