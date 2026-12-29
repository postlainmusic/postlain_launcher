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
static int check_bounds(R& r) {
    std::vector<pfu_element> elements;
    std::vector<std::string> labels;
    labels.reserve(192);
    OK(build_elements(r, elements, labels));
    for (const auto& a : elements) {
        if (a.key == 1) continue; // full-screen background
        if (a.x < 0 || a.y < 0 || a.x + a.width > r.w + .1f || a.y + a.height > r.h + .1f ||
            a.width <= 0 || a.height <= 0) return 55;
        for (const auto& b : elements) {
            if (a.key >= b.key) continue;
            float dx = std::min(a.x + a.width, b.x + b.width) - std::max(a.x, b.x);
            float dy = std::min(a.y + a.height, b.y + b.height) - std::max(a.y, b.y);
            if (dx > 1 && dy > 1) {
                std::cerr << "Overlapping keys " << a.key << " and " << b.key << " on "
                          << r.w << "x" << r.h << std::endl;
                return 56;
            }
        }
    }
    return 0;
}

static int exercise(unsigned width, unsigned height) {
    using namespace postlain::product;
    for (bool console : {true, false}) {
        R r;
        r.w = console ? width : height;
        r.h = console ? height : width;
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
        auto tap = [&](uint64_t key) -> int {
            const auto* api = pxc_get_api(PXC_ABI_MAJOR, PXC_ABI_MINOR);
            uint64_t id = 0;
            OK(r.uapi->node_for_key(r.ui, key, &id));
            pxc_node n{};
            n.struct_size = sizeof(n);
            OK(api->node_get(r.comp, id, &n));
            for (auto action : {PXC_INPUT_DOWN, PXC_INPUT_UP}) {
                pxc_input in{};
                in.struct_size = sizeof(in);
                in.kind = PLE_EVENT_POINTER;
                in.action = action;
                in.x = n.x + n.width * .5f;
                in.y = n.y + n.height * .5f;
                now += 17000000;
                in.timestamp_ns = now;
                OK(api->input(r.comp, &in));
                OK(drain_activation(&r));
            }
            return 0;
        };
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
            OK(check_bounds(r));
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
                    const bool is_entry_enter = (state.id == "entry" && el.action == "host.navigation.enter");
                    if ((!is_entry_enter && !(props.flags & PXC_FOCUSABLE)) || props.x < 0 || props.y < 0 ||
                        props.x + props.width > r.w || props.y + props.height > r.h)
                        return 6;
                }
            if (state.id == "identity") {
                for (const auto& d : state.elements) {
                    if (d.kind != PresentationElementKind::Button) continue;
                    OK(tap(startup_key(r, state, d.key)));
                    if (r.pending_host_action != host_action_from_name(d.action) ||
                        r.pending_host_payload != d.payload) return 51;
                    r.pending_host_action = static_cast<HostAction>(0);
                    r.pending_host_payload.clear();
                }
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
        if(console){
            auto saved=r.installed;
            r.installed={};
            OK(r.napi->enter_root(r.nav,1));
            OK(scene(r));
            OK(check_bounds(r));
            OK(tap(kPlay));
            if(r.command!=13)return 66;
            r.command=0;
            r.installed=saved;
        }
        OK(r.napi->enter_root(r.nav,1));
        OK(scene(r));
        OK(tap(kStudio));
        if(r.command!=21)return 78;
        r.command=0;
        for (auto [key, target] : std::vector<std::pair<unsigned, unsigned>>{
                 {35, 8}, {20, 2}, {21, 3}, {22, 4}, {31, 6}, {34, 7}, {73, 5}, {7103, 1}, {7105, 1}, {70, 1}}) {
            if(key==21||key==34||(console&&(key==35||key==20))||(!console&&key==22))continue;
            OK(r.napi->enter_root(r.nav, 1));
            OK(scene(r));
            auto mode = r.mode;
            OK(tap(key));
            pfn_snapshot route{};
            route.struct_size = sizeof(route);
            OK(r.napi->snapshot(r.nav, &route));
            if (route.current_route != target || (key == 70 && r.mode == mode) ||
                (key == 7105 && r.command != 15) || (key == 7103 && r.command != (console?20:4))) return 42;
            r.mode = mode;
            r.command = 0;
        }

        // Uploaded icons, label actions and the app each point to the same package.
        OK(r.napi->enter_root(r.nav, 1));
        std::array<uint8_t,16> icon{};
        icon.fill(255);
        for(size_t slot=0;slot<4;++slot){
            pxc_texture t{};t.struct_size=sizeof(t);t.id=0x504c49434f4e00ull+slot;
            t.width=2;t.height=2;t.stride_bytes=8;t.rgba8=icon.data();
            OK(r.uapi->texture(r.ui,&t));
            r.shelf_icons[slot]=r.installed.entries()[slot].package_name;
        }
        OK(scene(r));
        OK(check_bounds(r));
        for(size_t slot=0;slot<4;++slot){
            if(console){
                auto key=kShelf+slot;
                OK(tap(key));
                if(r.command!=7||r.launch_package!=r.shelf_icons[slot])return 57;
                r.command=0;
            }
        }
        if(console){
            OK(tap(kPlay));
            if(r.command!=7||r.launch_package!=r.shelf_icons[r.hero_slot])return 63;
            OK(tap(kOptions));
            if(r.command!=18)return 64;
        }else{
            OK(tap(kOrganize));
            if(r.command!=19)return 65;
        }
        r.command=0;
        OK(r.napi->push(r.nav,2));
        OK(scene(r));
        OK(tap(kSort));
        if(r.library_sort!=1)return 58;
        OK(tap(kKeyOpen));
        if(r.command!=3||r.open_uri!="content://doc/0"||r.lib.continue_entry())return 59;
        r.command=0;
        OK(tap(kFilter));
        if(!library_order(r).empty())return 60;
        for(int i=0;i<5;++i)OK(tap(kFilter));
        if(library_order(r).size()!=15)return 61;
        OK(tap(kFilter));
        OK(tap(kSort));
        OK(tap(kSort));
        if(r.library_kind!=-1||r.library_sort!=0)return 62;

        for (unsigned route : {1, 2, 3, 4, 5, 6, 7, 8, 1, 6, 7, 2, 1}) {
            std::cout << (console ? "Console " : "Personal ") << route << std::endl;
            OK(r.napi->enter_root(r.nav, 1));
            if (route != 1)
                OK(r.napi->push(r.nav, route));
            OK(scene(r));
            OK(check_bounds(r));
            pxc_frame f{};
            OK(r.host.experience().render(now += 17000000, f));
            if (route == 1)
                for (unsigned key : {31, 70, 73, 7103, 7105}) {
                    uint64_t id = 0;
                    OK(r.uapi->node_for_key(r.ui, key, &id));
                    pxc_node node{};
                    node.struct_size = sizeof(node);
                    OK(pxc_get_api(PXC_ABI_MAJOR, PXC_ABI_MINOR)->node_get(r.comp, id, &node));
                    if (node.kind != PXC_NODE_BUTTON || !(node.flags & PXC_FOCUSABLE))
                        return 3;
                }
            if (route == 6) {
                OK(tap(kAddApp));
                if (r.command != 13) return 52;
                r.command = 0;
                for (size_t page = 0; page < 3; ++page) {
                    if (page) OK(tap(kNext));
                    for (size_t i = 0; i < 5; ++i) {
                        OK(tap(kKeyGameBase + i));
                        if (r.command != 7 ||
                            r.launch_package != r.installed.entries()[page * 5 + i].package_name)
                            return 53;
                        r.command = 0;
                    }
                }
                OK(tap(kPrev));
                OK(tap(kPrev));
                if (r.game_page != 0) return 54;
                OK(tap(kGameSource));
                if(r.game_source!=1||visible_games(r).size()!=r.installed.entries().size())return 67;
                r.game_query=r.installed.entries()[7].package_name;
                OK(scene(r));
                OK(tap(kKeyQuickPlay));
                if(r.launch_package!=r.installed.entries()[7].package_name)return 68;
                r.command=0;
                OK(tap(kGameSource));
                if(!visible_games(r).empty())return 69;
                OK(tap(kClearGames));
                if(r.game_source!=0||!r.game_query.empty())return 70;
                OK(tap(kGameSearch));
                if(r.command!=20)return 71;
                r.command=0;
            }
            if (route == 5) {
                OK(tap(kAccount)); if(r.command!=16)return 63;
                OK(tap(kUpdate)); if(r.command!=17)return 64;
                r.command=0;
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
    return 0;
}

int main() {
    OK(exercise(2436, 1080));
    OK(exercise(1280, 568));
    OK(exercise(1280, 720));
    OK(exercise(1024, 768));
    OK(exercise(640, 360));
    OK(exercise(960, 432));
    return 0;
}
