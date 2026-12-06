#include "product/application/controller_map.hpp"
#include "product/application/settings_model.hpp"
#include <cstdio>
#include <cstring>

using namespace postlain::product;
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "FAIL %s line %d\n", #x, __LINE__); return 1; } } while (false)

int main() {
    // Controller: shoulders page, triggers jump, B backs out, Y searches; unknown keys are ignored.
    CHECK(map_controller_key(102) == ControllerAction::ShoulderLeft);
    CHECK(map_controller_key(103) == ControllerAction::ShoulderRight);
    CHECK(map_controller_key(104) == ControllerAction::TriggerLeft);
    CHECK(map_controller_key(105) == ControllerAction::TriggerRight);
    CHECK(map_controller_key(97) == ControllerAction::Back);
    CHECK(map_controller_key(100) == ControllerAction::Search);
    CHECK(map_controller_key(99) == ControllerAction::Menu);
    CHECK(map_controller_key(96) == ControllerAction::None); // A is the Experience activation, not a product intent
    CHECK(map_controller_key(0) == ControllerAction::None);
    CHECK(map_controller_key(-1) == ControllerAction::None);

    // Settings layouts: Console uses categories, Personal is a flat list; both expose the same four settings.
    SettingsEntry console[4]{};
    SettingsEntry personal[4]{};
    CHECK(settings_entries(Mode::Console, console) == 4);
    CHECK(settings_entries(Mode::Personal, personal) == 4);
    CHECK(std::strcmp(console[0].category, "Display") == 0);
    CHECK(std::strcmp(console[3].category, "Accessibility") == 0);
    CHECK(std::strcmp(personal[0].category, "") == 0);
    for (int i = 0; i < 4; ++i) {
        CHECK(console[i].id == personal[i].id);
        for (int j = i + 1; j < 4; ++j) CHECK(console[i].id != console[j].id);
    }

    // Settings state changes persist through the same values the UI displays.
    SettingsState state;
    CHECK(state.mode == ModePreference::Personal && std::strcmp(setting_value_text(SettingId::Mode, state), "Personal") == 0);
    apply_setting(SettingId::Mode, state);
    CHECK(state.mode == ModePreference::Console && std::strcmp(setting_value_text(SettingId::Mode, state), "Console") == 0);
    apply_setting(SettingId::HighContrast, state);
    CHECK(state.prefs.high_contrast && std::strcmp(setting_value_text(SettingId::HighContrast, state), "On") == 0);
    apply_setting(SettingId::ReducedMotion, state);
    CHECK(state.prefs.reduced_motion && motion_scale(state.prefs) == 0.0f);
    CHECK(std::strcmp(setting_value_text(SettingId::UiScale, state), "100%") == 0);
    apply_setting(SettingId::UiScale, state);
    CHECK(std::strcmp(setting_value_text(SettingId::UiScale, state), "115%") == 0);
    apply_setting(SettingId::UiScale, state);
    CHECK(std::strcmp(setting_value_text(SettingId::UiScale, state), "130%") == 0);
    apply_setting(SettingId::UiScale, state);
    CHECK(std::strcmp(setting_value_text(SettingId::UiScale, state), "100%") == 0);
    SettingsUndo undo{};
    apply_setting_with_undo(SettingId::HighContrast,state,undo);
    CHECK(!state.prefs.high_contrast&&undo.valid);
    CHECK(undo_setting(state,undo));
    CHECK(state.prefs.high_contrast&&!undo.valid);
    CHECK(!undo_setting(state,undo));
    std::puts("experience settings and controller tests passed");
    return 0;
}
