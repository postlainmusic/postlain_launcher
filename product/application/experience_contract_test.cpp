#include "product/application/experience_contract.hpp"
#include <cstdio>
#include <string>

using namespace postlain::product;
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "FAIL %s line %d\n", #x, __LINE__); return 1; } } while (false)

namespace {
struct FakeProvider final : IdentityProvider {
    plf_status next = PLF_OK;
    unsigned calls = 0;
    plf_status verify() noexcept override { ++calls; return next; }
};
} // namespace

int main() {
    // Manual mode: the stored value round-trips and corrupt input never changes it.
    ModePreference mode = ModePreference::Personal;
    CHECK(deserialize(serialize(ModePreference::Console), mode) == PLF_OK && mode == ModePreference::Console);
    CHECK(deserialize(serialize(ModePreference::Personal), mode) == PLF_OK && mode == ModePreference::Personal);
    mode = ModePreference::Console;
    const std::string good = serialize(ModePreference::Personal);
    for (size_t cut = 0; cut < good.size(); ++cut)
        CHECK(deserialize(std::string_view(good).substr(0, cut), mode) != PLF_OK && mode == ModePreference::Console);
    CHECK(deserialize("PMODE1\n2\n", mode) != PLF_OK && mode == ModePreference::Console);
    CHECK(deserialize("PMODE9\n0\n", mode) != PLF_OK && mode == ModePreference::Console);
    CHECK(deserialize("PMODE1\n0\n\n", mode) != PLF_OK && mode == ModePreference::Console);
    CHECK(required_orientation(ModePreference::Console) == Orientation::Landscape);
    CHECK(required_orientation(ModePreference::Personal) == Orientation::Portrait);

    // Suggestion only: shape alone never selects Console; a controller on a landscape surface does.
    CHECK(recommend_mode(1920, 1080, true) == ModePreference::Console);
    CHECK(recommend_mode(1920, 1080, false) == ModePreference::Personal);
    CHECK(recommend_mode(1080, 1920, true) == ModePreference::Personal);

    // Controller identity from Android InputDevice names.
    CHECK(identify_controller("Sony Interactive Entertainment Wireless Controller") == ControllerFamily::PlayStation);
    CHECK(identify_controller("DualSense Wireless Controller") == ControllerFamily::PlayStation);
    CHECK(identify_controller("Xbox Wireless Controller") == ControllerFamily::Xbox);
    CHECK(identify_controller("Nintendo Switch Pro Controller") == ControllerFamily::Nintendo);
    CHECK(identify_controller("Microsoft Keyboard") == ControllerFamily::Keyboard);
    CHECK(identify_controller("touchscreen") == ControllerFamily::Touch);
    CHECK(identify_controller("Acme Gamepad 3000") == ControllerFamily::Generic);
    CHECK(identify_controller("") == ControllerFamily::Generic);

    // Prompts follow the detected family (decision 11).
    CHECK(enter_prompt(ControllerFamily::Xbox) == "Press A or touch anywhere to enter");
    CHECK(enter_prompt(ControllerFamily::PlayStation) == "Press \xE2\x9C\x95 or touch anywhere to enter");
    CHECK(enter_prompt(ControllerFamily::Nintendo) == "Press B or touch anywhere to enter");
    CHECK(enter_prompt(ControllerFamily::Keyboard) == "Press Enter to continue");
    CHECK(enter_prompt(ControllerFamily::Touch) == "Touch anywhere to enter");

    // Identity gate: production default never grants access; only a verified provider does.
    UnconfiguredIdentityProvider unconfigured;
    IdentityGate closed(unconfigured);
    CHECK(closed.authenticate() == PLF_INCOMPATIBLE_SERVICE && !closed.authenticated());

    FakeProvider provider;
    IdentityGate gate(provider);
    CHECK(!gate.authenticated());
    CHECK(gate.authenticate() == PLF_OK && gate.authenticated() && provider.calls == 1);
    provider.next = PLF_NOT_FOUND;
    CHECK(gate.authenticate() != PLF_OK && !gate.authenticated());
    std::puts("experience contract tests passed");
    return 0;
}
