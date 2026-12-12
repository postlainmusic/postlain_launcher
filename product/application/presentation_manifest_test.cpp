#include "product/application/presentation_manifest.hpp"

#define C(x) do { if (!(x)) return __LINE__; } while (false)

int main() {
    using namespace postlain::product;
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
