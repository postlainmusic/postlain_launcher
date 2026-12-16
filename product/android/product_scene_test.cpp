#include "product/android/src/main/cpp/product_scene.hpp"
#include <iostream>
#include <fstream>
#define OK(call)                                                                                   \
    do {                                                                                           \
        auto rc = (call);                                                                          \
        if (rc != PLF_OK) {                                                                        \
            std::cerr << #call << " result " << rc << " line " << __LINE__ << std::endl;           \
            return 1;                                                                              \
        }                                                                                          \
    } while (false)
int main() {
    using namespace postlain::product;
    for (bool console : {true, false}) {
        R r;
        r.w = console ? 1280 : 568;
        r.h = console ? 568 : 1280;
        r.mode = console ? ModePreference::Console : ModePreference::Personal;
        r.adapter.struct_size = sizeof(r.adapter);
        OK(plp_android_state_initialize(&r.as));
        OK(plp_android_adapter_make(&r.as, &r.adapter));
        OK(r.host.bootstrap(r.adapter));
        pfa_experience_config c{};
        c.struct_size = sizeof(c);
        c.event_capacity = 128;
        c.width = r.w;
        c.height = r.h;
        c.max_nodes = 128;
        c.max_motions = 64;
        c.max_voices = 8;
        c.sample_rate = 48000;
        c.frame_budget_ns = 16666667ull;
        c.memory_budget_bytes = 64ull * 1024 * 1024;
        OK(r.host.create_experience(c));
        OK(r.host.experience().borrow_composition(r.comp));
        OK(initialize_navigation(r));
        OK(initialize_settings(r, false));
        ple_surface surf{};
        surf.struct_size = sizeof(surf);
        surf.generation = 1;
        surf.native_surface = &r.as;
        surf.width = r.w;
        surf.height = r.h;
        OK(r.host.surface_created(surf));
        std::ifstream file("product/android/src/main/assets/postlain_startup.json");
        std::string data((std::istreambuf_iterator<char>(file)), {});
        PresentationManifest m;
        OK(parse_presentation_manifest(data, m));
        r.wave = m.wave;
        r.startup_states = m.states;
        for (int k = 0; k < 15; k++) {
            OK(r.installed.add("pkg." + std::to_string(k), "Game " + std::to_string(k)));
            OK(r.lib.add("content://doc/" + std::to_string(k), "Item " + std::to_string(k),
                         "text/plain"));
        }
        uint64_t now = 1;
        r.first = true;
        r.startup_module_valid = true;
        std::vector<ExperienceState> states;
        for (const auto& st : m.states)
            states.push_back({st.id, st.duration_ns,
                              st.gate == "timer"                    ? StateGate::None
                              : st.gate == "host.identity.verified" ? StateGate::IdentityVerified
                                                                    : StateGate::EnterAndReady,
                              st.first_run_only});
        OK(r.startup_machine.configure(states));
        r.startup_machine.begin(now, false);
        for (const auto& state : r.startup_states) {
            if (r.startup_machine.state() != state.id)
                return 4;
            OK(scene(r));
            pxc_frame startup{};
            OK(r.host.experience().render(now, startup));
            if (!startup.rgba8 || startup.width != r.w || startup.height != r.h)
                return 5;
            for (const auto& el : state.elements)
                if (el.kind == PresentationElementKind::Button) {
                    uint64_t node = 0;
                    OK(r.uapi->node_for_key(r.ui, startup_key(r, state, el.key), &node));
                    pxc_node props{};
                    props.struct_size = sizeof(props);
                    OK(pxc_get_api(PXC_ABI_MAJOR, PXC_ABI_MINOR)->node_get(r.comp, node, &props));
                    if (!(props.flags & PXC_FOCUSABLE) || props.x < 0 || props.y < 0 ||
                        props.x + props.width > r.w || props.y + props.height > r.h)
                        return 6;
                }
            if (state.duration_ns) {
                if (!r.fading_count || !r.fade_window_ns)
                    return 11;
                const uint64_t edge = now + state.duration_ns - r.fade_window_ns;
                OK(fade_timed_state(r, edge - 1));
                if (!r.fading_count)
                    return 12;
                OK(fade_timed_state(r, edge));
                if (r.fading_count)
                    return 13;
                OK(r.host.experience().render(edge, startup));
                OK(r.host.experience().render(now + state.duration_ns - 1, startup));
            }
            now += state.duration_ns + 17000000;
            if (state.gate == "host.identity.verified")
                r.startup_machine.identity_verified(now);
            else {
                r.startup_machine.request_enter();
                if (!r.startup_machine.update(now, true))
                    return 7;
            }
        }
        if (!r.startup_machine.complete())
            return 8;
        r.first = false;

        for (unsigned route : {1, 2, 3, 4, 5, 6, 7, 8, 1, 6, 7, 2, 1}) {
            std::cout << (console ? "Console " : "Personal ") << route << std::endl;
            OK(r.napi->enter_root(r.nav, 1));
            if (route != 1)
                OK(r.napi->push(r.nav, route));
            OK(scene(r));
            pxc_frame f{};
            OK(r.host.experience().render(now += 17000000, f));
            if (route == 1)
                for (unsigned key : {20, 21, 22, 31, 34, 70, 73, 7103}) {
                    uint64_t id = 0;
                    OK(r.uapi->node_for_key(r.ui, key, &id));
                    pxc_node node{};
                    node.struct_size = sizeof(node);
                    OK(pxc_get_api(PXC_ABI_MAJOR, PXC_ABI_MINOR)->node_get(r.comp, id, &node));
                    if (node.kind != PXC_NODE_BUTTON || !(node.flags & PXC_FOCUSABLE))
                        return 3;
                }
            if (route == 5) {
                OK(apply_settings_item(r, 3));
                if (!r.a11y.reduced_motion)
                    return 10;
                OK(apply_settings_item(r, 3));
            }
            if (route == 2 || route == 6 || route == 7) {
                OK(controller_intent(r, st_intent(103)));
                OK(r.host.experience().render(now += 17000000, f));
                uint64_t prev = 0;
                OK(r.uapi->node_for_key(r.ui, kPrev, &prev));
                OK(controller_intent(r, ControllerAction::TriggerLeft));
                if (r.uapi->node_for_key(r.ui, kPrev, &prev) == PLF_OK)
                    return 9;
            }
            if (route != 1)
                OK(controller_intent(r, ControllerAction::Back));
        }
        OK(r.uapi->destroy_checked(&r.ui));
        OK(r.sapi->destroy_checked(&r.settings));
        OK(r.napi->destroy_checked(&r.nav));
        OK(r.host.shutdown(50));
    }
}
