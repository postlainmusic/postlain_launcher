#include "product/application/presentation_manifest.hpp"
#include <fstream>
#include <iterator>

#define C(x) do { if (!(x)) return __LINE__; } while (false)

int main(int argc, char** argv) {
    using namespace postlain::product;
    if (argc == 2) {
        std::ifstream input(argv[1], std::ios::binary);
        const std::string source((std::istreambuf_iterator<char>(input)),
                                 std::istreambuf_iterator<char>());
        PresentationManifest candidate;
        if (!input.is_open()) return 90;
        const auto parse_status = parse_presentation_manifest(source, candidate);
        if (parse_status != PLF_OK) return 100 + static_cast<int>(parse_status);
        if (candidate.minimum_foundation_release != 142) return 92;
        if (candidate.background.palette.size() != 5 ||
            candidate.background.motion_intensity != 0.42f ||
            candidate.background.motion_speed_hz != 0.035f ||
            candidate.background.wave_cycles_x != 1.35f ||
            candidate.background.wave_cycles_y != 0.65f) return 98;
        if (candidate.states.size() != 4) return 93;
        if (candidate.states[0].id != "boot_logo") return 94;
        if (!candidate.states[1].first_run_only) return 95;
        if (!candidate.states[2].first_run_only) return 96;
        if (candidate.states[3].gate != "host.navigation.enter_and_ready") return 97;
        return 0;
    }
    std::vector<PresentationState> states;
    const std::string valid = R"({"sequence":[{"state":"entry","duration_ms":0,"gate":"host.navigation.enter_and_ready","condition":"first_run","transition_in":"fade","transition_out":"fade","transition_ms":520,"elements":[{"key":1,"type":"image","resource":"system://app-icon","x":0.5,"y":0.3,"w":160,"h":160,"align":"center"},{"key":2,"type":"button","text":"Press \"A\"","action":"host.navigation.enter","x":0.5,"y":0.6,"w":456,"h":54,"material":"quiet","wrap":true}]}]})";
    C(parse_presentation_states(valid, states) == PLF_OK);
    C(states.size() == 1 && states[0].id == "entry");
    C(states[0].gate == "host.navigation.enter_and_ready" &&
      states[0].first_run_only && states[0].transition_ms == 520);
    C(states[0].elements.size() == 2);
    C(states[0].elements[0].resource == "system://app-icon");
    C(states[0].elements[1].text == "Press \"A\"" &&
      states[0].elements[1].action == "host.navigation.enter" &&
      states[0].elements[1].wrap);
    C(find_presentation_state(states, "entry") == &states[0]);

    const std::string contract = R"({"schema":"postlain.startup.v1","id":"postlain.startup","contract_version":1,"version":17,"activation":"next_launch","capabilities":["identity.google","navigation","resource.system_app_icon"],"host_abi":{"major":1,"minimum_minor":0},"actions":{"google_sign_in":"host.identity.google_sign_in","enter":"host.navigation.enter","home":"host.navigation.home"},"resources":{"app_icon":"system://app-icon"},"sequence":[{"state":"entry","gate":"host.navigation.enter_and_ready","elements":[{"key":1,"type":"button","action":"host.navigation.enter","text":"Enter"}]}]})";
    PresentationManifest manifest;
    C(parse_presentation_manifest(contract, manifest) == PLF_OK);
    C(manifest.id == "postlain.startup" && manifest.host_abi_major == 1 &&
      manifest.minimum_host_abi_minor == 0 && manifest.states.size() == 1);
    auto candidate = contract;
    candidate.insert(candidate.find("\"activation\""), "\"minimum_foundation_release\":142,");
    C(parse_presentation_manifest(candidate, manifest) == PLF_OK);
    C(manifest.minimum_foundation_release == 142);
    auto background_contract = contract;
    background_contract.insert(background_contract.find("\"activation\""),
        "\"background\":{\"palette\":[\"#050509\",\"#102B72\"],"
        "\"motion\":\"continuous_surreal_flow\","
        "\"continuity\":\"persistent_across_sequence\","
        "\"depth\":\"layered_ambient\",\"motion_intensity\":0.42,"
        "\"motion_speed_hz\":0.035,\"wave_cycles_x\":1.35,"
        "\"wave_cycles_y\":0.65},");
    C(parse_presentation_manifest(background_contract, manifest) == PLF_OK);
    C(manifest.background.palette.size() == 2 &&
      manifest.background.motion_speed_hz == 0.035f &&
      manifest.background.wave_cycles_x == 1.35f &&
      manifest.background.wave_cycles_y == 0.65f);
    auto invalid_wave = background_contract;
    const auto speed = invalid_wave.find("\"motion_speed_hz\":0.035");
    C(speed != std::string::npos);
    invalid_wave.replace(speed, std::string("\"motion_speed_hz\":0.035").size(),
                         "\"motion_speed_hz\":2");
    C(parse_presentation_manifest(invalid_wave, manifest) == PLF_INVALID_ARGUMENT);
    auto future_only = contract;
    future_only.insert(future_only.find("\"activation\""), "\"minimum_foundation_release\":143,");
    C(parse_presentation_manifest(future_only, manifest) == PLF_INCOMPATIBLE_SERVICE);
    const std::string unsupported = R"({"schema":"postlain.startup.v1","id":"postlain.startup","contract_version":1,"activation":"next_launch","capabilities":["identity.unavailable"],"host_abi":{"major":1,"minimum_minor":0},"actions":{"google_sign_in":"host.identity.google_sign_in","enter":"host.navigation.enter","home":"host.navigation.home"},"resources":{"app_icon":"system://app-icon"},"sequence":[{"state":"entry","elements":[]}]})";
    C(parse_presentation_manifest(unsupported, manifest) == PLF_INCOMPATIBLE_SERVICE);
    C(manifest.id == "postlain.startup");
    const std::string unapproved_action = R"({"schema":"postlain.startup.v1","id":"postlain.startup","contract_version":1,"activation":"next_launch","capabilities":[],"host_abi":{"major":1,"minimum_minor":0},"actions":{"google_sign_in":"host.identity.google_sign_in","enter":"host.navigation.enter","home":"host.navigation.home"},"resources":{"app_icon":"system://app-icon"},"sequence":[{"state":"entry","elements":[{"key":1,"type":"button","action":"host.shell"}]}]})";
    C(parse_presentation_manifest(unapproved_action, manifest) == PLF_INCOMPATIBLE_SERVICE);

    const std::string malformed[] = {
        R"({"sequence":[{"state":"entry","elements":[{"key":1,"type":"text","text":"broken"}]})",
        R"({"sequence":[{"state":"a","elements":[]},{"state":"a","elements":[]} ]})",
        R"({"sequence":[{"state":"a","elements":[{"key":1,"type":"text","opacity":2}]}]})",
        R"({"sequence":[{"state":"a","elements":[{"key":1,"type":"text","wrap":"true"}]}]})",
        R"({"sequence":[{"state":"a","elements":[{"key":1,"key":2,"type":"text"}]}]})",
        R"({"sequence":[{"state":"a","elements":[]}]} trailing)",
        R"({"sequence":[{"state":"a","elements":[{"key":1,"type":"text","text":"\uD800"}]}]})",
        R"({"sequence":[{"state":"a","gate":"unknown","elements":[]}]})",
        R"({"sequence":[{"state":"a","transition_ms":10001,"elements":[]}]})"
    };
    for (const auto& input : malformed) {
        const auto before = states.size();
        C(parse_presentation_states(input, states) == PLF_INVALID_ARGUMENT);
        C(states.size() == before && states[0].id == "entry");
    }
    C(parse_presentation_states(std::string(65537, ' '), states) == PLF_INVALID_ARGUMENT);
    return 0;
}
