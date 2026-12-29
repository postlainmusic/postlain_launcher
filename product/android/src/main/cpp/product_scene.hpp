#pragma once
#include <memory>
// Shared by the JNI presenter and the host scene integration test.
struct ANativeWindow;
#include <cstdio>
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <cstddef>
#include <new>
#include <exception>
#include <vector>
#include "platform/adapters/android/postlain_android_adapter.h"
#include "product/application/native_application_host.hpp"
#include "product/application/content_library.hpp"
#include "product/application/layout.hpp"
#include "product/application/experience_contract.hpp"
#include "product/application/input_mode.hpp"
#include "product/application/design_tokens.hpp"
#include "product/application/experience_flow.hpp"
#include "product/application/experience_state_machine.hpp"
#include "product/application/presentation_manifest.hpp"
#include "product/application/resource_resolver.hpp"
#include "product/application/texture_cache.hpp"
#include "product/application/sonic.hpp"
#include "product/application/accessibility.hpp"
#include "product/application/controller_map.hpp"
#include "product/application/settings_model.hpp"
#include "product/application/universal_search.hpp"
#include "product/application/gaming.hpp"
#include "product/application/installed_library.hpp"
#include "product/application/technology_center.hpp"
#include "product/application/technology_bridge.hpp"
#include "product/application/universal_hub.hpp"
#include "product/application/notification_center.hpp"
#include "product/application/session_state.hpp"
#include "product/application/spaces.hpp"
#include "product/application/module_manager.hpp"
#include "product/application/module_runtime.hpp"
#include "product/application/distribution_runtime.hpp"
#include "product/application/distribution_transaction.hpp"
#include "product/application/readiness.hpp"
#include "product/application/recovery.hpp"
#include "product/application/action_registry.hpp"
#include "product/application/host_capabilities.hpp"
#include "product/application/event_bus.hpp"
#include <string>
#include "framework/ui/abi/postlain_ui.h"
#include "framework/navigation/abi/postlain_navigation.h"
#include "framework/settings/abi/postlain_settings.h"
namespace {
struct R {
    plp_android_state as{};
    plp_adapter_v1 adapter{};
    postlain::product::NativeApplicationHost host{};
    pxc_runtime* comp = nullptr;
    pfu_session* ui = nullptr;
    const pfu_api_v1* uapi = nullptr;
    uint32_t w = 0, h = 0;
    bool first = false, scene = false;
    ANativeWindow* window = nullptr;
    pfn_navigation* nav = nullptr;
    const pfn_api_v1* napi = nullptr;
    pfs_settings* settings = nullptr;
    const pfs_api_v1* sapi = nullptr;
    int command = 0;
    bool high_contrast = false;
    postlain::product::ContentLibrary lib{};
    unsigned game_source=0;
    std::string game_query;
    size_t page = 0, game_page = 0, workspace_page = 0;
    int library_kind = -1;
    int library_sort = 0;
    bool recent_file = false;
    unsigned palette=0;
    size_t hero_slot=0;
    // Immutable text and pixel bounds for Android's hardware-accelerated presentation.
    std::string display_nodes;
    std::vector<std::pair<uint64_t,std::string>> full_labels;
    uint64_t display_revision=0;
    std::array<std::string,4> shelf_icons{};
    bool entry_down = false;
    std::string open_uri{};
    bool lib_dirty = false;
    bool lib_rejected = false;
    postlain::product::ReadinessGate gate{};
    postlain::product::ModePreference mode = postlain::product::ModePreference::Personal;
    postlain::product::ControllerFamily family = postlain::product::ControllerFamily::Generic;
    postlain::product::InputModeTracker input{};
    postlain::product::RuntimeIdentityProvider identity_provider{};
    postlain::product::IdentityGate identity{identity_provider};
    bool identity_attempted = false;
    bool haptic_pending = false;
    bool startup_module_valid = false;
    std::string startup_module{};
    postlain::product::AccessibilityPrefs a11y{};
    postlain::product::ExperienceStateMachine startup_machine{};
    std::vector<postlain::product::PresentationState> startup_states{};
    postlain::product::ResourceResolver resources{16u * 1024u * 1024u};
    postlain::product::TextureCache textures{64};
    bool startup_machine_ready = false;
    bool startup_started = false, identity_presented = false;
    postlain::product::WaveAppearance wave{};
    postlain::product::StartupSonic sonic{};
    std::array<uint8_t, postlain::product::kWaveBytes> wave_pixels{};
    uint64_t wave_start_ns = 0, wave_tick_ns = 0, last_frame_ns = 0;
    bool home_backdrop=false, wave_uploaded = false, posted_frame = false;
    uint64_t last_post_revision = 0;
    uint32_t last_post_quality = UINT32_MAX;
    std::string fade_state{};
    std::array<uint64_t, 64> fading_nodes{};
    size_t fading_count = 0;
    uint64_t fade_window_ns = 0;
    std::string profile_name{}, profile_id{};
    uint32_t tip_seen = 0;
    postlain::product::Tip shown_tip = postlain::product::Tip::None;
    std::string search_query{};
    postlain::product::UniversalSearch search{};
    postlain::product::SettingsUndo settings_undo{};
    size_t settings_focus = SIZE_MAX;
    postlain::product::GameHub games{};
    postlain::product::InstalledLibrary installed{};
    std::string launch_package{};
    postlain::product::TechnologyCenter technology{};
    postlain::product::NotificationCenter notices{};
    postlain::product::SessionResume resume{};
    postlain::product::ProductivityWorkspace workspace{};
    uint64_t session_seq = 0;
    postlain::product::ModuleManager modules{};
    postlain::product::ModuleRuntime module_runtime{};
    postlain::product::DistributionTransaction distribution{&module_runtime};
    bool module_runtime_ready = false;
    bool distribution_pending = false;
    bool overlay_capability = false;
    bool notification_capability = false;
    postlain::product::ActionRegistry actions{
        postlain::product::HostCapabilityManifest::kCapabilities};
    postlain::product::EventBus events{};
    postlain::product::HostAction pending_host_action =
        static_cast<postlain::product::HostAction>(0);
    std::string pending_host_payload{};
    std::vector<uint8_t> startup_icon_rgba{};
    uint32_t startup_icon_w = 0, startup_icon_h = 0;
};
// Owner-thread only (Activity main thread); survives session recreation so retry streaks are
// bounded.
postlain::product::RecoveryManager g_recovery;
plf_string_view sv(const char* s) {
    return {s, std::strlen(s)};
}
pfu_element el(uint64_t k, uint64_t p, uint32_t kind, uint32_t flags, float x, float y, float w,
               float h, const char* l) {
    pfu_element e{};
    e.struct_size = sizeof(e);
    e.key = k;
    e.parent_key = p;
    e.kind = kind;
    e.flags = flags;
    e.x = x;
    e.y = y;
    e.width = w;
    e.height = h;
    e.label = sv(l);
    e.style_id = 1;
    return e;
}

// Preserve valid UTF-8 at the Product boundary. Composition ABI 1.2 provides
// sparse Unicode glyph atlases; missing glyph fallback is a renderer concern,
// never destructive ASCII replacement in the host.
std::string ascii_label(const std::string& in, size_t max_chars) {
    std::string out;
    out.reserve(std::min<size_t>(in.size(), 95));
    size_t cp = 0;
    for (size_t i = 0; i < in.size() && cp < max_chars && out.size() < 95;) {
        const unsigned char c = static_cast<unsigned char>(in[i]);
        size_t n = c < 0x80 ? 1 : ((c & 0xe0) == 0xc0 ? 2 : ((c & 0xf0) == 0xe0 ? 3 : 4));
        if (i + n > in.size() || out.size() + n > 95)
            break;
        bool valid = n > 0;
        for (size_t j = 1; j < n && valid; ++j)
            valid = (static_cast<unsigned char>(in[i + j]) & 0xc0) == 0x80;
        if (!valid) {
            ++i;
            continue;
        }
        out.append(in, i, n);
        i += n;
        ++cp;
    }
    if (in.size() > out.size() && out.size() + 3 <= 95)
        out += "...";
    return out;
}
size_t label_chars(float width) {
    return width > 64.f ? std::min<size_t>(80, size_t(width / 11.f)) : 5;
}
pfu_element el_s(uint64_t k, uint64_t p, uint32_t kind, uint32_t flags, float x, float y, float w,
                 float h, const std::string& l) {
    auto e = el(k, p, kind, flags, x, y, w, h, "");
    e.label = {l.data(), l.size()};
    return e;
}
pfu_element startup_el(uint64_t k, uint64_t p, uint32_t kind, uint32_t flags, float x, float y,
                       float w, float h, const std::string& l, uint32_t style) {
    auto e = el_s(k, p, kind, flags, x, y, w, h, l);
    e.style_id = style;
    return e;
}
// Labels are copied by reconcile, but the views must stay valid until then: callers reserve
// capacity first.

const std::string& keep(std::vector<std::string>& t, std::string s) {
    t.push_back(std::move(s));
    return t.back();
}

std::vector<std::string> startup_lines(const std::string& text, size_t max_codepoints,
                                       size_t max_lines) {
    std::vector<std::string> lines;
    std::string line;
    size_t cp = 0, last_space = std::string::npos;
    auto flush = [&]() {
        if (!line.empty()) {
            lines.push_back(line);
            line.clear();
            cp = 0;
            last_space = std::string::npos;
        }
    };
    for (size_t i = 0; i < text.size() && lines.size() < max_lines;) {
        const size_t start = i;
        unsigned char c = static_cast<unsigned char>(text[i]);
        size_t n = (c < 0x80) ? 1 : ((c & 0xE0) == 0xC0 ? 2 : ((c & 0xF0) == 0xE0 ? 3 : 4));
        if (i + n > text.size())
            n = 1;
        if (c == '\n') {
            flush();
            ++i;
            continue;
        }
        if (cp >= max_codepoints && last_space != std::string::npos) {
            std::string tail = line.substr(last_space + 1);
            line.resize(last_space);
            flush();
            line = std::move(tail);
            cp = 0;
            for (size_t j = 0; j < line.size(); ++j)
                if ((static_cast<unsigned char>(line[j]) & 0xC0) != 0x80)
                    ++cp;
            last_space = std::string::npos;
        }
        line.append(text, start, n);
        if (c == ' ')
            last_space = line.size() - 1;
        ++cp;
        i += n;
    }
    if (lines.size() < max_lines)
        flush();
    return lines;
}
uint64_t startup_key(const R& r, const postlain::product::PresentationState& state, uint64_t key,
                     size_t line = 0) {
    const auto it = std::find_if(state.elements.begin(), state.elements.end(),
                                 [key](const auto& e) { return e.key == key; });
    return 0x100000000ull + uint64_t(&state - r.startup_states.data()) * 1024 +
           uint64_t(it - state.elements.begin()) * 8 + line;
}
constexpr uint64_t kWaveTexture = 0x504c57415645ull;
plf_status wave_upload(R& r, uint64_t now) {
    if (!r.wave.enabled)
        return PLF_OK;
    if (now && !r.wave_start_ns)
        r.wave_start_ns = now;
    if (r.wave_uploaded && r.home_backdrop==!r.first && (r.a11y.reduced_motion || !now ||
                            (now >= r.wave_tick_ns && now - r.wave_tick_ns < 15000000ull)))
        return PLF_OK;
    const double phase = now >= r.wave_start_ns ? double(now - r.wave_start_ns) * 1e-9 : 0.;
    r.home_backdrop=!r.first;
    postlain::product::render_wave(r.wave, phase, r.wave_pixels.data());

    pxc_texture t{};
    t.struct_size = sizeof(t);
    t.id = kWaveTexture;
    t.width = postlain::product::kWaveWidth;
    t.height = postlain::product::kWaveHeight;
    t.stride_bytes = t.width * 4;
    t.rgba8 = r.wave_pixels.data();
    std::unique_ptr<uint8_t[]> still;
    if(!r.first){
        const float ratio=std::min(1.f,1440.f/float(std::max(r.w,r.h)));
        t.width=std::max(1u,uint32_t(float(r.w)*ratio));
        t.height=std::max(1u,uint32_t(float(r.h)*ratio));
        t.stride_bytes=t.width*4;
        still.reset(new(std::nothrow) uint8_t[size_t(t.height)*t.stride_bytes]);
        if(!still)return PLF_OUT_OF_MEMORY;
        postlain::product::render_home(still.get(),t.width,t.height,r.palette);
        t.rgba8=still.get();
    }
    const auto st = r.uapi->texture(r.ui, &t);
    if (st == PLF_OK) {
        r.wave_uploaded = true;
        r.wave_tick_ns = now;
    }
    return st;
}
void startup_elements(R& r, std::vector<pfu_element>& e, std::vector<std::string>& text, float W,
                      float H) {
    using namespace postlain::product;
    if (!r.startup_module_valid)
        return;
    const auto* state = find_presentation_state(r.startup_states, r.startup_machine.state());
    if (!state)
        return;
    const float content = std::min(W * .72f, 920.f), left = (W - content) * .5f;
    for (const auto& d : state->elements) {
        float w = d.w <= 1.f ? content * d.w : d.w, h = d.h,
              x = d.x <= 1.f ? left + content * d.x : d.x, y = d.y <= 1.f ? H * d.y : d.y;
        if (d.centered)
            x -= w * .5f;
        if (r.wave.enabled) {
            const auto b = startup_bounds(W, H, d.x, d.y, d.w, d.h, d.centered);
            x = b.x;
            y = b.y;
            w = b.w;
            h = b.h;
        }
        const auto key = startup_key(r, *state, d.key);
        if (r.wave.enabled && d.kind == PresentationElementKind::Image) {
            const float size = std::min(w, h);
            x += (w - size) * .5f;
            y += (h - size) * .5f;
            w = h = size;
        }
        if(state->id=="identity"&&W>H&&d.centered){
            const float limit=H*(d.key==32?.82f:1.26f);
            if(w>limit){x+=(w-limit)*.5f;w=limit;}
        }
        if (d.kind == PresentationElementKind::Image) {
            const auto* image = r.resources.resolve_image(d.resource);
            if (!image)
                continue;
            auto item = el(key, 1, PXC_COMPONENT_IMAGE, PXC_VISIBLE | PXC_ACCESSIBLE, x, y, w, h,
                           d.accessibility_label.c_str());
            item.style_id = 0;
            e.push_back(item);
            continue;
        }
        std::string label =
            !d.text.empty()
                ? d.text
                : (r.input.mode() == InputMode::Gamepad ? d.text_controller : d.text_touch);
        if (label == "entry.prompt.touch")
            label = "Chạm để vào";
        else if (label == "entry.prompt.controller")
            label = "Nhấn xác nhận để vào";
        else if (label == "entry.prompt.keyboard")
            label = "Nhấn Enter để vào";
        if (state->id == "entry" && d.kind == PresentationElementKind::Button) {
            if (r.input.mode() == InputMode::Keyboard)
                label = "Nhấn Enter để vào";
            else if (r.input.mode() == InputMode::Gamepad)
                label = "Nhấn xác nhận để vào";
        }
        if (label == "{profile.username}")
            label = ascii_label(r.profile_name, 40);
        if (label == "{profile.id}")
            label = ascii_label(r.profile_id, 48);
        const bool is_entry_enter = (state->id == "entry" && d.action == "host.navigation.enter");
        const bool button = d.kind == PresentationElementKind::Button && !is_entry_enter;
        const uint32_t kind = button ? PXC_COMPONENT_BUTTON : PXC_COMPONENT_LABEL;
        const uint32_t flags =
            button ? (PXC_VISIBLE | PXC_FOCUSABLE | PXC_ACCESSIBLE) : PXC_VISIBLE;
        uint32_t style = 2;
        if (button)
            style = d.material == PresentationMaterial::Primary ? 3 : 4;
        if (d.wrap) {
            auto lines = startup_lines(label, std::max<size_t>(24, size_t(w / 13.f)), 4);
            const float line_h = std::clamp(h / std::max<size_t>(1, lines.size()), std::min(W,H)*.052f, std::min(W,H)*.083f);
            const float block_h = line_h * float(lines.size()), start_y = y + (h - block_h) * .5f;
            for (size_t i = 0; i < lines.size(); ++i)
                e.push_back(startup_el(key + i, 1, kind, flags, x, start_y + float(i) * line_h, w,
                                       line_h, keep(text, ascii_label(lines[i], 95)), style));
        } else
            e.push_back(startup_el(key, 1, kind, flags, x, y, w, h,
                                   keep(text, ascii_label(label, 95)), style));
    }
}
constexpr uint64_t kRecentApp = 7104, kPrev = 7100, kNext = 7101, kAddApp = 7102,
                   kHomeSearch = 7103, kApps = 7105;
constexpr uint64_t kKeyNoticeBase = 7000, kKeyHubBase = 6000, kKeyOverlay = 36,
                   kKeyNotifications = 35, kKeyGameHub = 31, kKeyWorkspace = 34,
                   kKeySpaceBase = 5000, kKeyQuickPlay = 32, kKeyGameBase = 4000, kKeyUndo = 89,
                   kKeyIdentityRefresh = 94, kKeyIdentityTransfer = 95, kKeyIdentityReceive = 96,
                   kKeyIdentitySignOut = 97, kKeySearchResultBase = 3000, kKeySettingsList = 53,
                   kKeySettings = 73, kKeySettingBase = 80, kKeyMode = 70, kKeyContinue = 30,
                   kKeyAdd = 63, kKeyMore = 64, kKeyOpen = 1000, kKeyRemove = 2000;
constexpr uint32_t kFocusable = PXC_VISIBLE | PXC_FOCUSABLE | PXC_ACCESSIBLE;
postlain::product::Layout current_layout(const R& r) {
    return postlain::product::compute_layout(r.mode == postlain::product::ModePreference::Console
                                                 ? postlain::product::Mode::Console
                                                 : postlain::product::Mode::Personal,
                                             r.w, r.h, r.a11y.ui_scale);
}
void pager(std::vector<pfu_element>& e, const postlain::product::Page& pg, float W, float H) {
    if (pg.page)
        e.push_back(el(kPrev, 1, PXC_COMPONENT_BUTTON, kFocusable, .08f * W, .89f * H, .40f * W,
                       .085f * H, "Previous"));
    if (pg.page + 1 < pg.pages)
        e.push_back(el(kNext, 1, PXC_COMPONENT_BUTTON, kFocusable, .52f * W, .89f * H, .40f * W,
                       .085f * H, "Next"));
}
constexpr uint64_t kShelf = 7300, kSort = 7320, kFilter = 7321,
                   kAccount = 7322, kUpdate = 7323;
std::vector<size_t> library_order(const R& r) {
    auto ids = r.library_kind < 0 ? r.lib.search("") :
        r.lib.filter(static_cast<postlain::product::ContentKind>(r.library_kind));
    const auto& files = r.lib.entries();
    if (r.library_sort == 1)
        std::stable_sort(ids.begin(), ids.end(), [&](size_t a, size_t b) {
            return files[a].title < files[b].title;
        });
    if (r.library_sort == 2)
        std::stable_sort(ids.begin(), ids.end(), [&](size_t a, size_t b) {
            return files[a].opened_seq > files[b].opened_seq;
        });
    return ids;
}
constexpr uint32_t homeTitle=57,homeCaption=58,homeLink=59,homeTile=60,homePlay=61,homeArt=62;
void library_elements(R& r, std::vector<pfu_element>& e, std::vector<std::string>& text) {
    using namespace postlain::product;
    const Layout l = current_layout(r);
    const float W = float(r.w), H = float(r.h);
    const auto& all = r.lib.entries();
    const auto order = library_order(r);
    const auto unified = r.search.query(
        r.search_query, r.lib, r.mode == ModePreference::Console ? Mode::Console : Mode::Personal);
    const bool searching = !r.search_query.empty();
    const Page pg = paginate(searching ? unified.size() : order.size(), l.per_page(), r.page);
    r.page = pg.page;
    pager(e, pg, W, H);
    text.clear();
    text.reserve(l.per_page() + 6);
    const float usable = W - 2 * l.margin;
    e.push_back(el(60, 1, PXC_COMPONENT_LABEL, PXC_VISIBLE, l.margin, .025f * H, usable, .07f * H,
                   "Universal Library"));
    e.back().style_id=homeTitle;
    const std::string status =
        searching
            ? (unified.empty()
                   ? "No results for " + r.search_query
                   : std::to_string(unified.size()) + " result(s) for " + r.search_query)
            : (all.empty() ? "No content yet. Add a file; nothing is scanned automatically."
                           : std::to_string(order.size()) + " / " + std::to_string(all.size()) + " items, page " +
                                 std::to_string(pg.page + 1) + "/" + std::to_string(pg.pages));
    r.full_labels.emplace_back(61,status);
    e.push_back(el_s(61, 1, PXC_COMPONENT_LABEL, PXC_VISIBLE, l.margin, .103f * H, usable, .065f * H,
                     keep(text, ascii_label(status, label_chars(usable)))));
    e.back().style_id=homeCaption;
    const float step = usable / (searching ? 3.f : 5.f);
    const float gap = std::max(8.f, .012f * std::min(W, H));
    const float bw = std::max(1.f, step - gap), by = .18f * H, bh = .085f * H;
    if (!searching) {
        constexpr const char* kinds[] = {"All", "Other", "Video", "Music", "Images", "Games", "Docs"};
        constexpr const char* sorts[] = {"Newest", "A-Z", "Recent"};
        e.push_back(el(kFilter, 1, PXC_COMPONENT_BUTTON, kFocusable, l.margin + 2*step, by, bw, bh, kinds[r.library_kind+1]));
        e.push_back(el(kSort, 1, PXC_COMPONENT_BUTTON, kFocusable, l.margin + 3*step, by, bw, bh, sorts[r.library_sort]));
    }
    e.push_back(el(kKeyAdd, 1, PXC_COMPONENT_BUTTON, kFocusable, l.margin, by, bw, bh, "Add"));
    e.push_back(el(kKeyMore, 1, PXC_COMPONENT_BUTTON, kFocusable, l.margin + step, by, bw,
                   bh, r.search_query.empty() ? "Search" : "Clear search"));
    e.push_back(el(62, 1, PXC_COMPONENT_BUTTON, kFocusable, l.margin + usable - step, by, bw, bh,
                   "Back"));
    const float cell = usable / float(l.columns);
    for (size_t i = 0; i < pg.count; ++i) {
        const float x = l.margin + float(i % l.columns) * cell,
                    y = l.top + float(i / l.columns) * l.row_height;
        if (searching) {
            const auto& result = unified[pg.first + i];
            const char* prefix = result.kind == SearchKind::Content   ? "Content: "
                                 : result.kind == SearchKind::Setting ? "Setting: "
                                                                      : "Go: ";
            r.full_labels.emplace_back(kKeySearchResultBase+i,std::string(prefix)+result.label);
            e.push_back(el_s(kKeySearchResultBase + i, 1, PXC_COMPONENT_BUTTON, kFocusable, x, y,
                             std::max(1.f, cell - gap), std::max(1.f, l.row_height - gap * .75f),
                             keep(text, ascii_label(std::string(prefix) + result.label,
                                                    label_chars(cell - gap)))));
        } else {
            const auto& entry = all[order[pg.first + i]];
            r.full_labels.emplace_back(kKeyOpen+i,entry.title);
            const float ow = std::max(1.f, cell * .78f - gap), rw = std::max(1.f, cell * .22f - gap);
            const float rh = std::max(1.f, l.row_height - gap * .75f);
            e.push_back(el_s(kKeyOpen + i, 1, PXC_COMPONENT_BUTTON, kFocusable, x, y, ow, rh,
                             keep(text, ascii_label(entry.title, label_chars(ow)))));
            e.push_back(el(kKeyRemove + i, 1, PXC_COMPONENT_BUTTON, kFocusable, x + cell * .78f, y,
                           rw, rh, "Remove"));
        }
    }
}
plf_status contrast_setting(R& r, bool enabled) {
    pfi_value value{};
    value.struct_size = sizeof(value);
    value.kind = PFI_BOOL;
    value.data.boolean = enabled ? 1u : 0u;
    auto st =
        r.sapi->set(r.settings, PFS_GLOBAL, {}, sv("display.high_contrast"), &value, UINT64_MAX);
    if (st != PLF_OK)
        return st;
    pfs_profile profile{};
    profile.struct_size = sizeof(profile);
    pfs_resolution resolved{};
    resolved.struct_size = sizeof(resolved);
    st = r.sapi->resolve_checked(r.settings, &profile, sv("display.high_contrast"), &resolved);
    if (st == PLF_OK)
        r.high_contrast = resolved.value.data.boolean != 0;
    return st;
}
plf_status initialize_settings(R& r, bool contrast) {
    r.sapi = pfs_get_api(PFS_ABI_MAJOR, PFS_ABI_MINOR);
    if (!r.sapi || r.sapi->struct_size < sizeof(pfs_api_v1))
        return PLF_INCOMPATIBLE_SERVICE;
    auto st = r.sapi->create(&r.settings);
    if (st != PLF_OK)
        return st;
    pfs_definition def{};
    def.struct_size = sizeof(def);
    def.name = sv("display.high_contrast");
    def.default_value.struct_size = sizeof(pfi_value);
    def.default_value.kind = PFI_BOOL;
    def.minimum = def.default_value;
    def.maximum = def.default_value;
    def.maximum.data.boolean = 1;
    st = r.sapi->define(r.settings, &def);
    if (st != PLF_OK)
        return st;
    return contrast_setting(r, contrast);
}
plf_status initialize_navigation(R& r) {
    r.napi = pfn_get_api(PFN_ABI_MAJOR, PFN_ABI_MINOR);
    if (!r.napi || r.napi->struct_size < sizeof(pfn_api_v1))
        return PLF_INCOMPATIBLE_SERVICE;
    auto st = r.napi->create(8, 8, &r.nav);
    if (st != PLF_OK)
        return st;
    const char* paths[] = {"home",     "library", "technology", "hub",
                           "settings", "gaming",  "workspace",  "notifications"};
    static_assert(sizeof(paths) / sizeof(paths[0]) ==
                  postlain::product::UniversalSearch::destination_count);
    for (uint64_t i = 0; i < 8; ++i) {
        pfn_route route{};
        route.struct_size = sizeof(route);
        route.id = i + 1;
        route.parent = i ? 1 : 0;
        route.link = sv(paths[i]);
        st = r.napi->define(r.nav, &route);
        if (st != PLF_OK)
            return st;
    }
    return r.napi->enter_root(r.nav, 1);
}
plf_status scene(R& r);
constexpr uint64_t kGameSource=7550,kGameSearch=7551,kClearGames=7552;
struct GameRow { bool installed; size_t index; };
std::vector<GameRow> visible_games(const R& r) {
    std::vector<GameRow> rows;
    auto matches=[&](const std::string& title){
        auto lower=[](unsigned char c){return c>='A'&&c<='Z'?c+32:int(c);};
        return r.game_query.empty()||std::search(title.begin(),title.end(),r.game_query.begin(),r.game_query.end(),
            [&](unsigned char a,unsigned char b){return lower(a)==lower(b);})!=title.end();
    };
    const auto& apps=r.installed.entries();
    if(r.game_source<2){
        for(size_t i=0;i<apps.size();++i){
            if(matches(apps[i].label)||matches(apps[i].package_name))rows.push_back({true,i});
        }
    }
    if(r.game_source!=1){
        for(auto i:r.games.games(r.lib)){
            const auto& file=r.lib.entries()[i];
            if(matches(file.title)||matches(file.platform)||matches(file.collection))rows.push_back({false,i});
        }
    }
    return rows;
}
void game_elements(R& r, std::vector<pfu_element>& e, std::vector<std::string>& text) {
    const float W=float(r.w),H=float(r.h);
    const auto rows=visible_games(r);
    const auto& apps=r.installed.entries();
    const auto pg=postlain::product::paginate(rows.size(),5,r.game_page);
    r.game_page=pg.page;
    pager(e,pg,W,H);
    e.push_back(el_s(160,1,PXC_COMPONENT_LABEL,PXC_VISIBLE,.05f*W,.035f*H,.34f*W,.08f*H,
                     keep(text,"Library  /  "+std::to_string(rows.size()))));
    e.push_back(el(20,1,PXC_COMPONENT_BUTTON,kFocusable,.43f*W,.035f*H,.16f*W,.08f*H,"Files"));
    e.push_back(el(kAddApp,1,PXC_COMPONENT_BUTTON,kFocusable,.62f*W,.035f*H,.32f*W,.08f*H,"Manage games"));
    const char* sources[]={"All games","Android","Game files"};
    e.push_back(el(kGameSource,1,PXC_COMPONENT_BUTTON,kFocusable,.06f*W,.135f*H,.30f*W,.08f*H,sources[r.game_source]));
    if(!r.game_query.empty())r.full_labels.emplace_back(kGameSearch,r.game_query);
    e.push_back(el_s(kGameSearch,1,PXC_COMPONENT_BUTTON,kFocusable,.38f*W,.135f*H,.36f*W,.08f*H,
                     keep(text,r.game_query.empty()?"Search":ascii_label(r.game_query,24))));
    e.push_back(el(kClearGames,1,PXC_COMPONENT_BUTTON,kFocusable,.76f*W,.135f*H,.18f*W,.08f*H,"Reset"));
    if(rows.empty()){
        e.push_back(el(161,1,PXC_COMPONENT_LABEL,PXC_VISIBLE,.07f*W,.41f*H,.86f*W,.08f*H,
                       r.game_query.empty()?"Choose Manage games or Files to add games":"No matching games"));
    }else{
        auto title=[&](GameRow v)->const std::string& {
            return v.installed?apps[v.index].label:r.lib.entries()[v.index].title;
        };
        r.full_labels.emplace_back(kKeyQuickPlay,"Play  /  "+title(rows.front()));
        e.push_back(el_s(kKeyQuickPlay,1,PXC_COMPONENT_BUTTON,kFocusable,.06f*W,.235f*H,.88f*W,.09f*H,
            keep(text,ascii_label("Play  /  "+title(rows.front()),label_chars(.88f*W)))));
        for(size_t i=0;i<pg.count;++i){
            auto v=rows[pg.first+i];
            auto system=v.installed?std::string("Android"):r.lib.entries()[v.index].platform;
            if(system.empty())system="File";
            auto label=system+"   /   "+title(v);
            r.full_labels.emplace_back(kKeyGameBase+i,label);
            e.push_back(el_s(kKeyGameBase+i,1,PXC_COMPONENT_BUTTON,kFocusable,.06f*W,
                .35f*H+float(i)*.08f*H,.88f*W,.072f*H,keep(text,ascii_label(label,label_chars(.88f*W)))));
        }
    }
    e.push_back(el(kKeyOverlay, 1, PXC_COMPONENT_BUTTON, kFocusable, .06f * W, .78f * H, .42f * W,
                   .08f * H, "Gaming Overlay"));
    e.push_back(el(62, 1, PXC_COMPONENT_BUTTON, kFocusable, .52f * W, .78f * H, .42f * W, .08f * H,
                   "Back"));
}
void technology_elements(R& r, std::vector<pfu_element>& e, std::vector<std::string>& text) {
    const float W = float(r.w), H = float(r.h);
    plp_device_info d{};
    d.struct_size = sizeof(d);
    postlain::product::TechnologySnapshot snap{};
    if (r.host.context().device_info(d) == PLF_OK)
        snap = postlain::product::technology_from(d, nullptr, false);
    e.push_back(el(200, 1, PXC_COMPONENT_LABEL, PXC_VISIBLE, .06f * W, .06f * H, .88f * W, .094f * H,
                   "Technology Center"));
    const auto avail = [](postlain::product::MetricAvailability a) {
        return a == postlain::product::MetricAvailability::Available ? "Available" : "Unknown";
    };
    e.push_back(el_s(201, 1, PXC_COMPONENT_LABEL, PXC_VISIBLE, .06f * W, .20f * H, .88f * W, .074f * H,
                     keep(text, std::string("CPU: ") + avail(snap.cpu))));
    e.push_back(el_s(202, 1, PXC_COMPONENT_LABEL, PXC_VISIBLE, .06f * W, .30f * H, .88f * W, .074f * H,
                     keep(text, std::string("Memory: ") + avail(snap.memory))));
    e.push_back(el_s(203, 1, PXC_COMPONENT_LABEL, PXC_VISIBLE, .06f * W, .40f * H, .88f * W, .074f * H,
                     keep(text, std::string("GPU API: ") + avail(snap.gpu))));
    e.push_back(el(204, 1, PXC_COMPONENT_LABEL, PXC_VISIBLE, .06f * W, .50f * H, .88f * W, .074f * H,
                   "GPU utilization: Unknown"));
    e.push_back(el(62, 1, PXC_COMPONENT_BUTTON, kFocusable, .06f * W, .82f * H, .88f * W, .08f * H,
                   "Back"));
}
void notification_elements(R& r, std::vector<pfu_element>& e, std::vector<std::string>& text) {
    const float W = float(r.w), H = float(r.h);
    const auto& items = r.notices.items();
    e.push_back(el(190, 1, PXC_COMPONENT_LABEL, PXC_VISIBLE, .06f * W, .06f * H, .88f * W, .094f * H,
                   "Notifications"));
    const size_t count = std::min<size_t>(items.size(), 6);
    if (!count)
        e.push_back(el(191, 1, PXC_COMPONENT_LABEL, PXC_VISIBLE, .06f * W, .20f * H, .88f * W, .074f * H,
                       "No notifications"));
    for (size_t i = 0; i < count; ++i) {
        const auto& n = items[items.size() - 1 - i];
        const std::string notice_title =
            n.title == "notice.identity.connected"
                ? std::string("Đã kết nối tài khoản POSTLAIN")
                : n.title;
        e.push_back(el_s(
            kKeyNoticeBase + i, 1, PXC_COMPONENT_BUTTON, kFocusable, .06f * W,
            .18f * H + float(i) * .10f * H, .88f * W, .075f * H,
            keep(text, ascii_label((n.read ? "" : "Mới: ") + notice_title, label_chars(.88f * W)))));
    }
    e.push_back(el(62, 1, PXC_COMPONENT_BUTTON, kFocusable, .06f * W, .86f * H, .88f * W, .08f * H,
                   "Back"));
}
void hub_elements(R& r, std::vector<pfu_element>& e, std::vector<std::string>&) {
    using namespace postlain::product;
    const float W = float(r.w), H = float(r.h);
    HubContext ctx{};
    ctx.console = r.mode == ModePreference::Console;
    ctx.notifications = r.notification_capability;
    ctx.library_writable = true;
    ctx.technology = true;
    const auto actions = hub_actions(ctx);
    const char* names[] = {"Settings",   "Search",      "Notifications",
                           "Technology", "Switch mode", "Add to Library"};
    e.push_back(el(180, 1, PXC_COMPONENT_LABEL, PXC_VISIBLE, .06f * W, .06f * H, .88f * W, .094f * H,
                   "Universal Hub"));
    for (size_t i = 0; i < actions.size(); ++i)
        e.push_back(el(kKeyHubBase + i, 1, PXC_COMPONENT_BUTTON, kFocusable, .06f * W,
                       .18f * H + float(i) * .10f * H, .88f * W, .075f * H,
                       names[static_cast<unsigned>(actions[i])]));
    e.push_back(el(62, 1, PXC_COMPONENT_BUTTON, kFocusable, .06f * W, .86f * H, .88f * W, .08f * H,
                   "Back"));
}
void settings_elements(R& r, std::vector<pfu_element>& e, std::vector<std::string>& text) {
    using namespace postlain::product;
    const bool console = r.mode == ModePreference::Console;
    const float W = float(r.w), H = float(r.h);
    SettingsState state{r.mode,r.a11y};
    state.prefs.high_contrast=r.high_contrast;
    SettingsEntry entries[4]{};
    if(settings_entries(console?Mode::Console:Mode::Personal,entries)!=4u)return;
    auto item=[&](uint64_t key,float x,float y,float w,float h,const char* label,bool active=true){
        e.push_back(el(key,1,active?PXC_COMPONENT_BUTTON:PXC_COMPONENT_LABEL,
            active?kFocusable:uint32_t(PXC_VISIBLE),W*x,H*y,W*w,H*h,label));
    };
    item(90,.06f,.035f,.54f,.092f,"Settings",false);
    if(r.settings_undo.valid)item(kKeyUndo,.68f,.042f,.26f,.075f,"Undo last change");
    const float x=console?.06f:.055f,w=console?.48f:.89f;
    item(100,x,.155f,w,.053f,"Display",false);
    item(101,x,console?.536f:.391f,w,.052f,"Accessibility",false);
    const char* names[]={"Mode","UI scale","High contrast","Reduced motion"};
    for(unsigned i=0;i<4;i++){
        const float y=console?(.218f+(i/2)*.38f+(i%2)*.135f):(.21f+(i/2)*.24f+(i%2)*.085f);
        keep(text,std::string(names[i])+": "+setting_value_text(entries[i].id,state));
        item(kKeySettingBase+i,x,y,w,console?.121f:.078f,text.back().c_str());
    }
    const float right=console?.582f:x,span=console?.358f:w;
    item(102,right,console?.155f:.634f,span,.052f,"Account & system",false);
    const uint64_t keys[]={kAccount,kUpdate,kKeyIdentityRefresh,kKeyIdentityTransfer,kKeyIdentityReceive,kKeyIdentitySignOut};
    const char* labels[]={"POSTLAIN ID","Updates","Refresh ID","Move device","Receive ID","Sign out"};
    for(unsigned i=0;i<6;i++){
        const float cx=right+(i%2)*span*.513f;
        item(keys[i],cx,console?.218f+.219f*(i/2):.69f+.069f*(i/2),
            span*.487f,console?.201f:.062f,labels[i]);
    }
    item(62,.35f,.903f,.30f,.073f,"Back");
}

// Applies one Settings item to the native state. Mode persists via the Java orientation path;
// high contrast goes through the Framework settings registry (contrast_setting).
plf_status apply_settings_item(R& r, size_t index) {
    using namespace postlain::product;
    SettingsEntry entries[4]{};
    if (settings_entries(r.mode == ModePreference::Console ? Mode::Console : Mode::Personal,
                         entries) != 4u)
        return PLF_INTERNAL_ERROR;
    if (index >= 4)
        return PLF_NOT_FOUND;
    SettingsState state{r.mode, r.a11y};
    state.prefs.high_contrast = r.high_contrast;
    apply_setting_with_undo(entries[index].id, state, r.settings_undo);
    r.mode = state.mode;
    r.a11y = state.prefs;
    r.a11y.high_contrast = false;
    if (entries[index].id == SettingId::HighContrast) {
        const auto st = contrast_setting(r, state.prefs.high_contrast);
        if (st != PLF_OK)
            return st;
    }
    r.haptic_pending = true;
    return scene(r);
}

postlain::product::ControllerAction st_intent(int32_t key) {
    return postlain::product::map_controller_key(int32_t(key));
}
// Shoulder and trigger intents for controller buttons. Returns PLF_NOT_FOUND when the key is not
// handled here so the Experience input path keeps it.
plf_status controller_intent(R& r, postlain::product::ControllerAction action) {
    using namespace postlain::product;
    if (action == ControllerAction::None)
        return PLF_NOT_FOUND;
    if (action == ControllerAction::Menu) {
        pfn_snapshot current{};
        current.struct_size = sizeof(current);
        auto status = r.napi->snapshot(r.nav, &current);
        if (status != PLF_OK)
            return status;
        if(current.current_route==1&&r.mode==ModePreference::Console){
            if(r.installed.entries().empty())r.command=13;
            else {r.command=18;r.launch_package=r.installed.entries()[r.hero_slot].package_name;}
            return PLF_OK;
        }
        if (current.current_route == 4)
            status = r.napi->back(r.nav);
        else {
            status = r.napi->enter_root(r.nav, 1);
            if (status == PLF_OK)
                status = r.napi->push(r.nav, 4);
        }
        return status == PLF_OK ? scene(r) : status;
    }
    if (action == ControllerAction::Search) {
        r.command = r.mode==ModePreference::Console?20:4;
        return PLF_OK;
    }
    pfn_snapshot route{};
    route.struct_size = sizeof(route);
    auto st = r.napi->snapshot(r.nav, &route);
    if (st != PLF_OK)
        return st;
    if (action == ControllerAction::Back) {
        if (route.current_route == 2 && !r.search_query.empty()) {
            r.search_query.clear();
            r.page = 0;
            return scene(r);
        }
        if (route.current_route == 1)
            return PLF_NOT_FOUND;
        st = r.napi->back(r.nav);
    } else {
        if (route.current_route == 6 || route.current_route == 7) {
            const bool gaming = route.current_route == 6;
            size_t& page = gaming ? r.game_page : r.workspace_page;
            const auto pg = paginate(gaming ? visible_games(r).size()
                                            : r.workspace.documents(r.lib).size(),
                                     gaming ? 5 : 6, page);
            if (action == ControllerAction::ShoulderLeft)
                page = pg.page ? pg.page - 1 : 0;
            else if (action == ControllerAction::ShoulderRight)
                page = std::min(pg.page + 1, pg.pages - 1);
            else
                page = action == ControllerAction::TriggerLeft ? 0 : pg.pages - 1;
            return scene(r);
        }
        if (route.current_route != 2)
            return PLF_NOT_FOUND;
        const Layout l = current_layout(r);
        const auto count =
            r.search_query.empty()
                ? library_order(r).size()
                : r.search
                      .query(r.search_query, r.lib,
                             r.mode == ModePreference::Console ? Mode::Console : Mode::Personal)
                      .size();
        const Page pg = paginate(count, l.per_page(), r.page);
        if (action == ControllerAction::ShoulderLeft)
            r.page = pg.page > 0 ? pg.page - 1 : 0;
        else if (action == ControllerAction::ShoulderRight)
            r.page = std::min(pg.page + 1, pg.pages - 1);
        else if (action == ControllerAction::TriggerLeft)
            r.page = 0;
        else
            r.page = pg.pages - 1;
    }
    if (st != PLF_OK)
        return st;
    return scene(r);
}

void space_elements(R& r, std::vector<pfu_element>& e, std::vector<std::string>& text, bool) {
    const auto ids = r.workspace.documents(r.lib);
    text.reserve(text.size() + ids.size() + 1);
    e.push_back(el(200, 1, PXC_COMPONENT_LABEL, PXC_VISIBLE, .08f * float(r.w), .10f * float(r.h),
                   .84f * float(r.w), std::min(52.f, .1f * r.h), "Workspace"));
    const auto pg = postlain::product::paginate(ids.size(), 6, r.workspace_page);
    r.workspace_page = pg.page;
    pager(e, pg, float(r.w), float(r.h));
    e.push_back(el(62, 1, PXC_COMPONENT_BUTTON, kFocusable, .08f * r.w, .81f * r.h, .84f * r.w,
                   .07f * r.h, "Back"));
    if (ids.empty())
        e.push_back(el(201, 1, PXC_COMPONENT_LABEL, PXC_VISIBLE, .08f * r.w, .35f * r.h, .84f * r.w,
                       .10f * r.h, "Add documents in Library"));
    const size_t count = pg.count;
    for (size_t i = 0; i < count; ++i) {
        const auto& item = r.lib.entries()[ids[pg.first + i]];
        e.push_back(el_s(kKeySpaceBase + i, 1, PXC_COMPONENT_BUTTON, kFocusable, .08f * float(r.w),
                         (.22f + .10f * float(i)) * float(r.h), .84f * float(r.w),
                         .075f * float(r.h),
                         keep(text, ascii_label(item.title, label_chars(.84f * float(r.w))))));
    }
}
constexpr uint64_t kPlay=7400, kOptions=7401, kHero=7402, kOrganize=7403, kStudio=7404;

bool home_active(R& r) {
    pfn_snapshot p{};p.struct_size=sizeof(p);
    return !r.first&&r.nav&&r.napi->snapshot(r.nav,&p)==PLF_OK&&p.current_route==1;
}
void home_elements(R& r, std::vector<pfu_element>& e, std::vector<std::string>& text,
                   bool console) {
    using namespace postlain::product;
    const float W=float(r.w), H=float(r.h);
    auto put=[&](uint64_t key, float x,float y,float w,float h,const char* label,
                 uint32_t style=homeLink,bool interactive=true){
        auto item=el(key,1,interactive?PXC_COMPONENT_BUTTON:PXC_COMPONENT_LABEL,
                     interactive?kFocusable:uint32_t(PXC_VISIBLE),x*W,y*H,w*W,h*H,label);
        item.style_id=style;e.push_back(item);
    };
    for(const auto& t:home_tiles(console?Mode::Console:Mode::Personal)){
        const auto i=static_cast<size_t>(t.action);
        constexpr uint64_t keys[]={20,kKeyGameHub,22,kKeyWorkspace,21,kKeySettings,kHomeSearch,kKeyMode,kApps,kOrganize,kKeyNotifications};
        const char* names[]={"Files",console?"Library":"Games","System","Workspace","Device","Settings","Search",console?"Personal":"Console","Apps","Edit","Inbox"};
        put(keys[i],t.x,t.y,t.w,t.h,names[i],t.action==HomeAction::SwitchMode?(console?homeTile:homePlay):
            (!console&&t.action==HomeAction::Search?homeTile:homeLink));
    }
    if(console)put(kStudio,.403f,.026f,.132f,.108f,"Studio",homeLink);
    else put(kStudio,.33f,.026f,.34f,.048f,"Studio",homeLink);
    if(!console)return; // Personal workspace is occupied by the Android widget host.
    const auto& entries=r.installed.entries();
    const size_t count=std::min<size_t>(4,entries.size());
    if(r.hero_slot>=count)r.hero_slot=0;
    const auto index=r.hero_slot;
    const bool canPlay=count!=0;
    put(10,.052f,.026f,.19f,.108f,"P O S T L A I N",homeTitle,false);
    put(7410,.056f,.217f,.43f,.052f,canPlay?(entries[index].opened_seq?"RECENTLY PLAYED":"PINNED GAME"):"POSTLAIN  /  ANDROID",homeCaption,false);
    const std::string title=canPlay?entries[index].label:"Your game library";
    r.full_labels.emplace_back(7411,title);
    put(7411,.053f,.277f,.518f,.166f,keep(text,ascii_label(title,38)).c_str(),homeTitle,false);
    put(kPlay,.056f,.474f,.181f,.112f,canPlay?"Play":"Add games",homePlay);
    put(kOptions,.249f,.474f,.144f,.112f,canPlay?"Options":"Browse",homeTile);
    const float side=std::min(.295f*H,.224f*W);
    if((canPlay&&r.shelf_icons[index]==entries[index].package_name)||r.resources.resolve_image("system://app-icon")){
        auto art=el(kHero,1,PXC_COMPONENT_IMAGE,PXC_VISIBLE,.77f*W-side*.5f,.395f*H-side*.5f,side,side,"");
        art.style_id=homeArt;e.push_back(art);
    }
    put(7413,.056f,.639f,.55f,.048f,canPlay?"QUICK LAUNCH":"GET STARTED",homeCaption,false);
    const float size=std::min(.145f*H,.101f*W);
    const float step=size*1.28f;
    float cursor=.056f*W;
    for(size_t i=0;i<count;++i){
        const bool icon=r.shelf_icons[i]==entries[i].package_name;
        const float dim=size*(index==i?1.14f:1.f);
        auto item=el(kShelf+i,1,PXC_COMPONENT_BUTTON,kFocusable,cursor,.793f*H-dim*.5f,dim,dim,
            icon?"":keep(text,ascii_label(entries[i].label,10)).c_str());
        item.style_id=icon?homeArt:homeTile;e.push_back(item);
        cursor+=step;
    }
    if(!count){
        put(20,.056f,.741f,.16f,.10f,"Files",homeTile);
        cursor=.236f*W;
    }
    put(kKeyGameHub,cursor/W,.793f-.5f*size/H,.148f,size/H,"Library",homeTile);
    put(7412,.056f,.91f,.60f,.055f,r.input.mode()==InputMode::Gamepad?
        "X  Play       Square  Options       Triangle  Search":
        (canPlay?"Tap a game to play":"Add installed games or open a game file"),homeCaption,false);
}
plf_status build_elements(R& r, std::vector<pfu_element>& e, std::vector<std::string>& text) {
    const bool console = r.mode == postlain::product::ModePreference::Console;
    const float W = float(r.w), H = float(r.h);
    e.push_back(el(1, 0, PXC_COMPONENT_CARD, PXC_VISIBLE, 0, 0, W, H, ""));
    if (r.first)
        startup_elements(r, e, text, W, H);
    else {
        pfn_snapshot route{};
        route.struct_size = sizeof(route);
        auto s = r.napi->snapshot(r.nav, &route);
        if (s != PLF_OK)
            return s;
        r.shown_tip = postlain::product::Tip::None;
        switch (route.current_route) {
        case 1:
            home_elements(r, e, text, console);
            break;
        case 2:
            library_elements(r, e, text);
            break;
        case 3:
            technology_elements(r, e, text);
            break;
        case 4:
            hub_elements(r, e, text);
            break;
        case 5:
            settings_elements(r, e, text);
            break;
        case 6:
            game_elements(r, e, text);
            break;
        case 7:
            space_elements(r, e, text, false);
            break;
        case 8:
            notification_elements(r, e, text);
            break;
        default:
            return PLF_INVALID_STATE;
        }
        for (auto& item : e) {
            if(route.current_route==6){
                if(item.key==160)item.style_id=homeTitle;
                if(item.key==kKeyQuickPlay||item.key==kAddApp)item.style_id=homePlay;
                if(item.key==kClearGames||item.key==20)item.style_id=homeLink;
            }
            if (item.kind == PXC_COMPONENT_LABEL && item.style_id == 1)
                item.style_id = 2;
            if (item.kind == PXC_COMPONENT_BUTTON && item.style_id == 1)
                item.style_id = 4;
        }
    }
    return PLF_OK;
}
plf_status scene(R& r) {
    if (!r.comp)
        return PLF_INVALID_STATE;
    if (!r.ui) {
        r.uapi = pfu_get_api(PFU_ABI_MAJOR, PFU_ABI_MINOR);
        if (!r.uapi)
            return PLF_INCOMPATIBLE_SERVICE;
        auto s = r.uapi->create(r.comp, 64, &r.ui);
        if (s != PLF_OK)
            return s;
    }
    pxc_visual_profile v{};
    v.struct_size = sizeof(v);
    v.background_rgba = postlain::product::kDeepBlack;
    v.contrast = r.high_contrast ? 1.28f : (r.wave.enabled ? 1.f : 1.04f);
    v.saturation = 1.0f;
    auto s = r.uapi->visual(r.ui, &v);
    if (s != PLF_OK)
        return s;
    pxc_style st{};
    st.struct_size = sizeof(st);
    st.token_id = 1;
    const auto grad = postlain::product::cinematic_gradient(0);
    st.color_start = grad.start;
    st.color_end = grad.end;
    st.gradient_angle = .38f;
    st.highlight = .18f;
    st.shadow = .30f;
    st.corner_radius = 22;
    s = r.uapi->style(r.ui, &st);
    if (s != PLF_OK)
        return s;
    pxc_style startupText{};
    startupText.struct_size = sizeof(startupText);
    startupText.token_id = 2;
    startupText.color_start = 0xFFFFFFFFu;
    startupText.color_end = 0xDDE7FFFFu;
    startupText.gradient_angle = 0.f;
    startupText.highlight = .08f;
    startupText.shadow = .08f;
    startupText.corner_radius = 0.f;
    pxc_style startupPrimary{};
    startupPrimary.struct_size = sizeof(startupPrimary);
    startupPrimary.token_id = 3;
    startupPrimary.color_start = 0xFFFFFFFFu;
    startupPrimary.color_end = 0xE8EEFFFFu;
    startupPrimary.gradient_angle = .2f;
    startupPrimary.highlight = .20f;
    startupPrimary.shadow = .18f;
    startupPrimary.corner_radius = r.first ? 999.f : 18.f;
    pxc_style startupQuiet{};
    startupQuiet.struct_size = sizeof(startupQuiet);
    startupQuiet.token_id = 4;
    startupQuiet.color_start = r.first ? 0xFFFFFF22u : (r.high_contrast ? 0x03050DFFu : 0x24304CCCu);
    startupQuiet.color_end = r.first ? 0xFFFFFF08u : (r.high_contrast ? 0x03050DFFu : 0x10162EDBu);
    startupQuiet.gradient_angle = .2f;
    startupQuiet.highlight = .026f;
    startupQuiet.shadow = .025f;
    startupQuiet.corner_radius = r.first ? 999.f : std::min(r.w,r.h)*.022f;
    {
        if ((s = r.uapi->style(r.ui, &startupText)) != PLF_OK)
            return s;
        if ((s = r.uapi->style(r.ui, &startupPrimary)) != PLF_OK)
            return s;
        if ((s = r.uapi->style(r.ui, &startupQuiet)) != PLF_OK)
            return s;
        v.background_rgba = 0x080A1BFFu;
        v.contrast = r.high_contrast ? 1.28f : 1.f;
        v.saturation = 1.f;
        if ((s = r.uapi->visual(r.ui, &v)) != PLF_OK)
            return s;
    }
    if(!r.first){
        for(uint32_t token=homeTitle;token<=homeArt;++token){
            pxc_style t{};t.struct_size=sizeof(t);t.token_id=token;
            t.color_start=t.color_end=0x00000000u;
            if(token==homeTile||token==homeArt){
                t.color_start=r.high_contrast?0x101623FFu:0x2D385ADB;
                t.color_end=0x141D35EDu;
                t.corner_radius=std::min(r.w,r.h)*(token==homeArt?.018f:.048f);
            }else if(token==homePlay){
                t.color_start=0xFFFFFFFFu;t.color_end=r.palette==1?0x8CFFDBFFu:r.palette==2?0xFFC595FFu:r.palette==3?0xDDDDEAFFu:0xB3E5FFFFu;t.corner_radius=999.f;
            }
            if((s=r.uapi->style(r.ui,&t))!=PLF_OK)return s;
        }
    }
    std::vector<pfu_element> e;
    std::vector<std::string> text;
    text.reserve(192);
    r.full_labels.clear();
    if ((s = build_elements(r, e, text)) != PLF_OK)
        return s;
    const auto* startup_state = r.first ? postlain::product::find_presentation_state(
                                              r.startup_states, r.startup_machine.state())
                                        : nullptr;
    if (startup_state) {
        for (const auto& d : startup_state->elements) {
            if (d.kind != postlain::product::PresentationElementKind::Image)
                continue;
            const auto* image = r.resources.resolve_image(d.resource);
            if (!image)
                continue;
            uint64_t texture_id = 0;
            bool upload = false;
            s = r.textures.bind(d.resource, image->revision, texture_id, upload);
            if (s != PLF_OK)
                return s;
            if (upload) {
                pxc_texture tex{};
                tex.struct_size = sizeof(tex);
                tex.id = texture_id;
                tex.width = image->width;
                tex.height = image->height;
                tex.stride_bytes = image->width * 4u;
                tex.rgba8 = image->rgba8.data();
                s = r.uapi->texture(r.ui, &tex);
                if (s != PLF_OK)
                    return s;
            }
        }
    }
    if ((s = wave_upload(r, r.last_frame_ns)) != PLF_OK)
        return s;
    s = r.uapi->reconcile(r.ui, e.data(), uint32_t(e.size()));
    if (s == PLF_OK && r.wave.enabled) {
        pfu_material m{};
        m.struct_size = sizeof(m);
        m.key = 1;
        m.texture_id = kWaveTexture;
        m.rgba = 0xffffffffu;
        m.opacity = 1.f;
        s = r.uapi->material(r.ui, &m);
    }
    if (s == PLF_OK && !r.first) {
        for(const auto& item:e) {
            const bool hero=item.key==kHero;
            if(!hero&&(item.key<kShelf||item.key>=kShelf+4))continue;
            const size_t slot=hero?r.hero_slot:item.key-kShelf;
            const auto& pins=r.installed.entries();
            uint64_t texture=0x504c49434f4e00ull+slot;
            if(slot>=pins.size()||r.shelf_icons[slot]!=pins[slot].package_name){
                if(!hero)continue;
                const auto* image=r.resources.resolve_image("system://app-icon");
                if(!image)continue;
                bool upload=false;
                s=r.textures.bind("system://app-icon",image->revision,texture,upload);
                if(s!=PLF_OK)return s;
                if(upload){
                    pxc_texture tex{};tex.struct_size=sizeof(tex);tex.id=texture;
                    tex.width=image->width;tex.height=image->height;tex.stride_bytes=image->width*4u;
                    tex.rgba8=image->rgba8.data();
                    if((s=r.uapi->texture(r.ui,&tex))!=PLF_OK)return s;
                }
            }
            pfu_material icon{};
            icon.struct_size=sizeof(icon);
            icon.key=item.key;
            icon.texture_id=texture;
            icon.rgba=0xffffffffu;
            icon.opacity=1.f;
            icon.corner_radius=item.height*.22f;
            s=r.uapi->material(r.ui,&icon);
            if(s!=PLF_OK)return s;
        }
    }
    if (s == PLF_OK && startup_state) {
        for (const auto& d : startup_state->elements) {
            if (d.kind != postlain::product::PresentationElementKind::Image)
                continue;
            const auto* image = r.resources.resolve_image(d.resource);
            if (!image)
                continue;
            uint64_t texture_id = 0;
            bool upload = false;
            s = r.textures.bind(d.resource, image->revision, texture_id, upload);
            if (s != PLF_OK)
                break;
            pfu_material m{};
            m.struct_size = sizeof(m);
            m.key = startup_key(r, *startup_state, d.key);
            m.texture_id = texture_id;
            m.rgba = 0xffffffffu;
            m.opacity = 1.f;
            m.corner_radius = 0.f;
            s = r.uapi->material(r.ui, &m);
            if (s != PLF_OK)
                break;
        }
    }
    if (s == PLF_OK && startup_state && r.fade_state != startup_state->id) {
        r.fade_state = startup_state->id;
        r.fading_count = 0;
        r.fade_window_ns =
            startup_state->transition_out == "fade"
                ? std::min<uint64_t>(startup_state->duration_ns / 2,
                                     uint64_t(startup_state->transition_ms) * 1000000ull)
                : 0;
        const auto* api = pxc_get_api(PXC_ABI_MAJOR, PXC_ABI_MINOR);
        if (!r.a11y.reduced_motion && startup_state->transition_ms &&
            startup_state->transition_in == "fade") {
            for (const auto& element : e) {
                if (element.key == 1)
                    continue;
                uint64_t id = 0;
                if (r.uapi->node_for_key(r.ui, element.key, &id) != PLF_OK)
                    continue;
                pxc_node node{};
                node.struct_size = sizeof(node);
                if (api->node_get(r.comp, id, &node) != PLF_OK)
                    continue;
                if (r.fade_window_ns && r.fading_count < r.fading_nodes.size())
                    r.fading_nodes[r.fading_count++] = id;
                node.opacity = .08f;
                if (api->node_upsert(r.comp, &node) != PLF_OK)
                    continue;
                pxc_motion m{};
                m.struct_size = sizeof(m);
                m.node = id;
                m.property = PXC_PROPERTY_OPACITY;
                m.easing = PXC_EASE_CUBIC;
                m.duration_ns = uint64_t(startup_state->transition_ms) * 1000000ull;
                m.destination = 1.f;
                (void)api->motion_start(r.comp, &m);
            }
        }
    }
    if(s==PLF_OK){
        r.display_nodes.clear();
        if(!r.first){
            for(const auto& item:e){
                if(item.key==1||item.key==kHero)continue;
                auto& packet=r.display_nodes;
                packet+=std::to_string(item.key)+" "+std::to_string(int(item.x))+" "+
                    std::to_string(int(item.y))+" "+std::to_string(int(item.width))+" "+
                    std::to_string(int(item.height))+" "+((item.flags&PXC_FOCUSABLE)?"1 ":"0 ");
                std::string label(item.label.data?item.label.data:"",item.label.size);
                if(item.key>=kShelf&&item.key<kShelf+4&&item.key-kShelf<r.installed.entries().size())
                    label=r.installed.entries()[item.key-kShelf].label;
                for(const auto& full:r.full_labels)if(full.first==item.key)label=full.second;
                for(char c:label)packet+=static_cast<unsigned char>(c)<32?' ':c;
                packet+='\n';
            }
        }
        ++r.display_revision;
    }
    r.scene = s == PLF_OK;
    if (s == PLF_OK) {
        uint64_t n = 0;
        pfn_snapshot route{};
        route.struct_size = sizeof(route);
        (void)r.napi->snapshot(r.nav, &route);
        uint64_t k = 0;
        if (r.first && startup_state) {
            for (const auto& d : startup_state->elements)
                if (d.kind == postlain::product::PresentationElementKind::Button) {
                    k = startup_key(r, *startup_state, d.key);
                    break;
                }
        } else
            k = route.current_route == 2 ? kKeyAdd
                : route.current_route == 5
                    ? kKeySettingBase + (r.settings_focus < 4 ? r.settings_focus : 0)
                : route.current_route == 6 ? kAddApp
                : route.current_route == 4 ? kKeyHubBase
                : route.current_route != 1 ? 62
                                           : r.mode!=postlain::product::ModePreference::Console?kApps:
                                             r.installed.entries().empty()?kPlay:kShelf+r.hero_slot;
        if (k != 0 && r.uapi->node_for_key(r.ui, k, &n) == PLF_OK) {
            const auto* api = pxc_get_api(PXC_ABI_MAJOR, PXC_ABI_MINOR);
            (void)api->focus_set(r.comp, n);
            if (r.first)
                return s;
            const uint32_t duration =
                postlain::product::motion_duration_ms(postlain::product::MotionKind::Focus, r.a11y);
            pxc_node node{};
            node.struct_size = sizeof(node);
            if (api->node_get(r.comp, n, &node) == PLF_OK) {
                if (duration == 0) {
                    if (node.opacity != 1.f) {
                        node.opacity = 1.f;
                        (void)api->node_upsert(r.comp, &node);
                    }
                } else {
                    node.opacity = .72f;
                    if (api->node_upsert(r.comp, &node) == PLF_OK) {
                        pxc_motion motion{};
                        motion.struct_size = sizeof(motion);
                        motion.node = n;
                        motion.property = PXC_PROPERTY_OPACITY;
                        motion.easing = PXC_EASE_CUBIC;
                        motion.duration_ns = uint64_t(duration) * 1000000ull;
                        motion.destination = 1.f;
                        (void)api->motion_start(r.comp, &motion);
                    }
                }
            }
        }
    }
    return s;
}

// Reverse only foreground opacity. Keep the wave clock and background uninterrupted.
plf_status fade_timed_state(R& r, uint64_t now) {
    if (!r.first || !r.fading_count || r.a11y.reduced_motion)
        return PLF_OK;
    const auto left = r.startup_machine.remaining_ns(now);
    if (!left || left > r.fade_window_ns)
        return PLF_OK;
    const auto* api = pxc_get_api(PXC_ABI_MAJOR, PXC_ABI_MINOR);
    for (size_t i = 0; i < r.fading_count; ++i) {
        pxc_motion m{};
        m.struct_size = sizeof(m);
        m.node = r.fading_nodes[i];
        m.property = PXC_PROPERTY_OPACITY;
        m.easing = PXC_EASE_CUBIC;
        m.duration_ns = left;
        m.destination = 0.f;
        const auto status = api->motion_start(r.comp, &m);
        if (status != PLF_OK)
            return status;
    }
    r.fading_count = 0;
    return PLF_OK;
}
} // namespace

// Composition actions shared by JNI and the host input suite.
namespace {
bool is_node(R& r,uint64_t key,uint64_t node){uint64_t n=0;return r.uapi->node_for_key(r.ui,key,&n)==PLF_OK&&n==node;}
bool open_entry(R& r,const postlain::product::LibraryEntry& entry){
    r.open_uri=entry.uri;r.command=3;
    // Record Continue only after Android accepts the content intent.
    return true;
}
// Returns PLF_NOT_FOUND when the node does not belong to the Library/Continue controls.
plf_status handle_library_action(R& r,uint64_t node){
    using namespace postlain::product;
    pfn_snapshot route{};route.struct_size=sizeof(route);
    auto st=r.napi->snapshot(r.nav,&route);if(st!=PLF_OK)return st;
    if(route.current_route==1&&is_node(r,kKeyContinue,node)){
        const auto* cont=r.lib.continue_entry();
        if(!cont)return PLF_NOT_FOUND;
        open_entry(r,*cont);return scene(r);
    }
    if(route.current_route!=2)return PLF_NOT_FOUND;
    const Layout l=current_layout(r);
    const auto order=library_order(r);
    const Page pg=paginate(order.size(),l.per_page(),r.page);
    for(size_t i=0;i<pg.count;++i){
        const bool open=is_node(r,kKeyOpen+i,node);
        if(!open&&!is_node(r,kKeyRemove+i,node))continue;
        const LibraryEntry entry=r.lib.entries()[order[pg.first+i]];
        if(open){open_entry(r,entry);return scene(r);}
        st=r.lib.remove(entry.uri);if(st!=PLF_OK)return st;
        r.lib_dirty=true;return scene(r);
    }
    return PLF_NOT_FOUND;
}
plf_status activate_search_result(R& r,uint64_t node){
    using namespace postlain::product;
    if(r.search_query.empty())return PLF_NOT_FOUND;
    const Layout l=current_layout(r);
    const auto results=r.search.query(r.search_query,r.lib,r.mode==ModePreference::Console?Mode::Console:Mode::Personal);
    const Page pg=paginate(results.size(),l.per_page(),r.page);
    for(size_t i=0;i<pg.count;++i){
        if(!is_node(r,kKeySearchResultBase+i,node))continue;
        const auto& result=results[pg.first+i];
        if(result.kind==SearchKind::Content){
            if(result.index>=r.lib.entries().size())return PLF_NOT_FOUND;
            open_entry(r,r.lib.entries()[result.index]);return scene(r);
        }
        r.search_query.clear();r.page=0;
        if(result.kind==SearchKind::Setting){
            r.settings_focus=result.index;auto st=r.napi->push(r.nav,5);if(st!=PLF_OK)return st;return scene(r);
        }
        const auto destination=UniversalSearch::route(result.index);
        if(!destination)return PLF_NOT_FOUND;
        auto st=r.napi->enter_root(r.nav,1);if(st!=PLF_OK)return st;
        if(destination!=1){st=r.napi->push(r.nav,destination);if(st!=PLF_OK)return st;}
        return scene(r);
    }
    return PLF_NOT_FOUND;
}
plf_status drain_activation(R* r){
    if(!r||!r->comp)return PLF_INVALID_STATE;
    const auto* api=pxc_get_api(PXC_ABI_MAJOR,PXC_ABI_MINOR);
    pxc_action event{};
    event.struct_size=sizeof(event);
    for(unsigned i=0;i<64;++i){
        const auto result=api->action_poll(r->comp,&event);
        if(result==PLF_NOT_FOUND)return PLF_OK;
        if(result!=PLF_OK)return result;
        if(event.kind==PXC_ACTION_FOCUS && home_active(*r) &&
           r->mode==postlain::product::ModePreference::Console &&
           r->input.mode()!=postlain::product::InputMode::Touch){
            for(size_t i=0;i<std::min<size_t>(4,r->installed.entries().size());i++)
                if(i!=r->hero_slot&&is_node(*r,kShelf+i,event.node)){r->hero_slot=i;return scene(*r);}
        }
        if(!r->first&&event.kind==PXC_ACTION_ACTIVATE){
            r->haptic_pending=true;
            if(r->shown_tip!=postlain::product::Tip::None)r->tip_seen=postlain::product::mark_seen(r->tip_seen,r->shown_tip);
            if(is_node(*r,kFilter,event.node)){
                r->library_kind=r->library_kind==5?-1:r->library_kind+1;
                r->page=0;return scene(*r);
            }
            if(is_node(*r,kSort,event.node)){
                r->library_sort=(r->library_sort+1)%3;
                r->page=0;return scene(*r);
            }
            if(is_node(*r,kAccount,event.node)){r->command=16;return PLF_OK;}
            if(is_node(*r,kUpdate,event.node)){r->command=17;return PLF_OK;}
            if(is_node(*r,kStudio,event.node)){r->command=21;return PLF_OK;}
            if(is_node(*r,kOrganize,event.node)){r->command=19;return PLF_OK;}
            if(is_node(*r,kPlay,event.node)||is_node(*r,kOptions,event.node)){
                const bool play=is_node(*r,kPlay,event.node);
                if(r->installed.entries().empty()){r->command=play?13:15;return PLF_OK;}
                r->launch_package=r->installed.entries()[r->hero_slot].package_name;
                r->command=play?7:18;return PLF_OK;
            }
            for(size_t i=0;i<std::min<size_t>(4,r->installed.entries().size());++i){
                if(is_node(*r,kShelf+i,event.node)){
                    r->hero_slot=i;
                    r->launch_package=r->installed.entries()[i].package_name;
                    r->command=7;return PLF_OK;
                }
            }
            if(is_node(*r,kRecentApp,event.node)){
                const auto* app=r->installed.continue_game();
                if(app){r->launch_package=app->package_name;r->command=7;}
                return PLF_OK;
            }
            if(is_node(*r,kApps,event.node)){r->command=15;return PLF_OK;}
            if(is_node(*r,kAddApp,event.node)){r->command=13;return PLF_OK;}
            if(is_node(*r,kHomeSearch,event.node)){r->command=r->mode==postlain::product::ModePreference::Console?20:4;return PLF_OK;}
            if(is_node(*r,kPrev,event.node))return controller_intent(*r,postlain::product::ControllerAction::ShoulderLeft);
            if(is_node(*r,kNext,event.node))return controller_intent(*r,postlain::product::ControllerAction::ShoulderRight);
            uint64_t undo_node=0;
            if(r->settings_undo.valid&&r->uapi->node_for_key(r->ui,kKeyUndo,&undo_node)==PLF_OK&&undo_node==event.node){
                postlain::product::SettingsState state{r->mode,r->a11y};state.prefs.high_contrast=r->high_contrast;
                if(!postlain::product::undo_setting(state,r->settings_undo))return PLF_NOT_FOUND;
                const bool contrast_changed=state.prefs.high_contrast!=r->high_contrast;
                r->mode=state.mode;r->a11y=state.prefs;r->a11y.high_contrast=false;
                if(contrast_changed){const auto st=contrast_setting(*r,state.prefs.high_contrast);if(st!=PLF_OK)return st;}
                r->haptic_pending=true;return scene(*r);
            }
            for(uint64_t i=0;i<4;++i){
                uint64_t item_node=0;
                if(r->uapi->node_for_key(r->ui,kKeySettingBase+i,&item_node)==PLF_OK&&item_node==event.node)
                    return apply_settings_item(*r,size_t(i));
            }
            for(uint64_t key:{kKeySettings,kKeySettingsList}){
                uint64_t open_node=0;
                if(r->uapi->node_for_key(r->ui,key,&open_node)==PLF_OK&&open_node==event.node){
                    const auto st=r->napi->push(r->nav,5);
                    if(st!=PLF_OK)return st;
                    return scene(*r);
                }
            }
            for(const auto& pair:{std::pair<uint64_t,uint64_t>{kKeyWorkspace,7}}){
                uint64_t node=0;if(r->uapi->node_for_key(r->ui,pair.first,&node)==PLF_OK&&node==event.node){
                    const auto st=r->napi->push(r->nav,pair.second);return st==PLF_OK?scene(*r):st;
                }
            }
            pfn_snapshot active_route{};active_route.struct_size=sizeof(active_route);
            if(r->napi->snapshot(r->nav,&active_route)==PLF_OK&&active_route.current_route==7){
                std::vector<size_t> ids;
                ids=r->workspace.documents(r->lib);
                const auto pg=postlain::product::paginate(ids.size(),6,r->workspace_page);
                for(size_t si=0;si<pg.count;++si){uint64_t node=0;if(r->uapi->node_for_key(r->ui,kKeySpaceBase+si,&node)==PLF_OK&&node==event.node){open_entry(*r,r->lib.entries()[ids[pg.first+si]]);return scene(*r);}}
            }
            uint64_t overlay_node=0;
            if(r->uapi->node_for_key(r->ui,kKeyOverlay,&overlay_node)==PLF_OK&&overlay_node==event.node){
                postlain::product::GamingOverlayPolicy policy{};policy.os_overlay_capability=r->overlay_capability;policy.protected_content=false;
                if(!r->overlay_capability){r->command=14;return PLF_OK;}
                if(policy.availability()!=postlain::product::OverlayAvailability::Available)return PLF_OK;
                r->command=6;return PLF_OK;
            }
            pfn_snapshot hub_route{};hub_route.struct_size=sizeof(hub_route);
            if(r->napi->snapshot(r->nav,&hub_route)==PLF_OK&&hub_route.current_route==4){
                postlain::product::HubContext hc{};hc.console=r->mode==postlain::product::ModePreference::Console;hc.notifications=r->notification_capability;hc.library_writable=true;hc.technology=true;
                const auto actions=postlain::product::hub_actions(hc);
                for(size_t hi=0;hi<actions.size();++hi){uint64_t n=0;if(r->uapi->node_for_key(r->ui,kKeyHubBase+hi,&n)!=PLF_OK||n!=event.node)continue;
                    switch(actions[hi]){
                    case postlain::product::HubAction::Settings:{auto st=r->napi->push(r->nav,5);return st==PLF_OK?scene(*r):st;}
                    case postlain::product::HubAction::Search:r->command=4;return PLF_OK;
                    case postlain::product::HubAction::Notifications:{auto st=r->napi->push(r->nav,8);return st==PLF_OK?scene(*r):st;}
                    case postlain::product::HubAction::Technology:{auto st=r->napi->push(r->nav,3);return st==PLF_OK?scene(*r):st;}
                    case postlain::product::HubAction::ModeSwitch:r->mode=r->mode==postlain::product::ModePreference::Console?postlain::product::ModePreference::Personal:postlain::product::ModePreference::Console;return scene(*r);
                    case postlain::product::HubAction::AddLibrary:r->command=1;return PLF_OK;
                    }
                }
            }
            uint64_t notifications_node=0;
            if(r->uapi->node_for_key(r->ui,kKeyNotifications,&notifications_node)==PLF_OK&&notifications_node==event.node){auto st=r->napi->push(r->nav,8);return st==PLF_OK?scene(*r):st;}
            pfn_snapshot notice_route{};notice_route.struct_size=sizeof(notice_route);
            if(r->napi->snapshot(r->nav,&notice_route)==PLF_OK&&notice_route.current_route==8){
                const auto&items=r->notices.items();const size_t nc=std::min<size_t>(items.size(),6);
                for(size_t ni=0;ni<nc;++ni){uint64_t n=0;if(r->uapi->node_for_key(r->ui,kKeyNoticeBase+ni,&n)==PLF_OK&&n==event.node){r->notices.mark_read(items[items.size()-1-ni].id);return scene(*r);}}
            }
            uint64_t game_hub_node=0;
            if(r->uapi->node_for_key(r->ui,kKeyGameHub,&game_hub_node)==PLF_OK&&game_hub_node==event.node){
                const auto st=r->napi->push(r->nav,6);return st==PLF_OK?scene(*r):st;
            }
            if(active_route.current_route==6){
                if(is_node(*r,kGameSearch,event.node)){r->command=20;return PLF_OK;}
                if(is_node(*r,kGameSource,event.node)){
                    r->game_source=(r->game_source+1)%3;r->game_page=0;return scene(*r);
                }
                if(is_node(*r,kClearGames,event.node)){
                    r->game_source=0;r->game_query.clear();r->game_page=0;return scene(*r);
                }
                const auto rows=visible_games(*r);
                const auto pg=postlain::product::paginate(rows.size(),5,r->game_page);
                size_t selected=rows.size();
                if(is_node(*r,kKeyQuickPlay,event.node))selected=0;
                for(size_t row=0;row<pg.count;++row){
                    if(is_node(*r,kKeyGameBase+row,event.node))selected=pg.first+row;
                }
                if(selected<rows.size()){
                    const auto choice=rows[selected];
                    if(choice.installed){
                        r->launch_package=r->installed.entries()[choice.index].package_name;
                        r->command=7;
                        return PLF_OK;
                    }
                    open_entry(*r,r->lib.entries()[choice.index]);return scene(*r);
                }
            }
            uint64_t mode_node=0;
            if(r->uapi->node_for_key(r->ui,kKeyMode,&mode_node)==PLF_OK&&mode_node==event.node){
                r->mode=r->mode==postlain::product::ModePreference::Console?postlain::product::ModePreference::Personal:postlain::product::ModePreference::Console;
                return scene(*r);
            }
            uint64_t more_node=0;
            if(r->uapi->node_for_key(r->ui,kKeyMore,&more_node)==PLF_OK&&more_node==event.node){
                if(r->search_query.empty()){r->command=4;return PLF_OK;}
                r->search_query.clear();r->page=0;return scene(*r);
            }
            pfn_snapshot identity_route{};identity_route.struct_size=sizeof(identity_route);
            if(r->napi->snapshot(r->nav,&identity_route)==PLF_OK&&identity_route.current_route==5){
                uint64_t n=0;
                if(r->uapi->node_for_key(r->ui,kKeyIdentityRefresh,&n)==PLF_OK&&n==event.node){r->command=9;return PLF_OK;}
                if(r->uapi->node_for_key(r->ui,kKeyIdentityTransfer,&n)==PLF_OK&&n==event.node){r->command=10;return PLF_OK;}
                if(r->uapi->node_for_key(r->ui,kKeyIdentityReceive,&n)==PLF_OK&&n==event.node){r->command=11;return PLF_OK;}
                if(r->uapi->node_for_key(r->ui,kKeyIdentitySignOut,&n)==PLF_OK&&n==event.node){r->command=12;return PLF_OK;}
            }
            const auto search_status=activate_search_result(*r,event.node);
            if(search_status!=PLF_NOT_FOUND)return search_status;
            const auto lib_status=handle_library_action(*r,event.node);
            if(lib_status!=PLF_NOT_FOUND)return lib_status;
            uint64_t action_node=0;
            if(r->uapi->node_for_key(r->ui,kKeyAdd,&action_node)==PLF_OK&&action_node==event.node){
                pfn_snapshot route{};route.struct_size=sizeof(route);
                auto st=r->napi->snapshot(r->nav,&route);if(st!=PLF_OK)return st;
                if(route.current_route==2){
                    if(action_node==event.node){r->command=1;return PLF_OK;}
                }
                if(route.current_route==4){r->command=2;return PLF_OK;}
                if(route.current_route==3){st=contrast_setting(*r,!r->high_contrast);return st==PLF_OK?scene(*r):st;}
            }
            const uint64_t keys[]={20,21,22,62};
            for(unsigned k=0;k<4;++k){uint64_t node=0;if(r->uapi->node_for_key(r->ui,keys[k],&node)!=PLF_OK||node!=event.node)continue;
                if(k==3)return controller_intent(*r,postlain::product::ControllerAction::Back);
                auto st=r->napi->push(r->nav,2+k);
                if(st!=PLF_OK)return st;
                return scene(*r);
            }
        }
        if(r->first&&event.kind==PXC_ACTION_ACTIVATE){
            const auto* state=postlain::product::find_presentation_state(r->startup_states,r->startup_machine.state());
            if(state)for(const auto& d:state->elements){
                if(d.kind!=postlain::product::PresentationElementKind::Button||d.action.empty())continue;
                uint64_t node=0;if(!r->uapi||!r->ui||r->uapi->node_for_key(r->ui,startup_key(*r,*state,d.key),&node)!=PLF_OK||event.node!=node)continue;
                r->haptic_pending=true;
                const auto action=postlain::product::host_action_from_name(d.action);if(static_cast<uint16_t>(action)==0)return PLF_NOT_FOUND;
                const auto capability=postlain::product::host_action_capability(action);if(!postlain::product::HostCapabilityManifest::supports(capability))return PLF_INCOMPATIBLE_SERVICE;
                if(action==postlain::product::HostAction::NavigationEnter){if(!r->gate.ready())return PLF_INVALID_STATE;r->startup_machine.request_enter();return PLF_OK;}
                r->pending_host_action=action;r->pending_host_payload=d.payload;
                if(action==postlain::product::HostAction::IdentityGoogleSignIn)r->identity_attempted=true;
                return PLF_OK;
            }
        }
    }
    return PLF_QUEUE_FULL;
}
}
