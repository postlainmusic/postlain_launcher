#include "product/application/settings_model.hpp"

namespace postlain::product {
size_t settings_entries(Mode layout, SettingsEntry out[4]) noexcept {
    if (layout == Mode::Console) {
        out[0] = {SettingId::Mode, "Display"};
        out[1] = {SettingId::UiScale, "Display"};
        out[2] = {SettingId::HighContrast, "Accessibility"};
        out[3] = {SettingId::ReducedMotion, "Accessibility"};
    } else {
        out[0] = {SettingId::Mode, ""};
        out[1] = {SettingId::UiScale, ""};
        out[2] = {SettingId::HighContrast, ""};
        out[3] = {SettingId::ReducedMotion, ""};
    }
    return 4;
}

void apply_setting(SettingId id, SettingsState& state) noexcept {
    switch (id) {
    case SettingId::Mode:
        state.mode = state.mode == ModePreference::Console ? ModePreference::Personal : ModePreference::Console;
        break;
    case SettingId::HighContrast: state.prefs.high_contrast = !state.prefs.high_contrast; break;
    case SettingId::ReducedMotion: state.prefs.reduced_motion = !state.prefs.reduced_motion; break;
    case SettingId::UiScale: {
        const float next = state.prefs.ui_scale < 1.10f ? 1.15f : state.prefs.ui_scale < 1.25f ? 1.30f : 1.00f;
        state.prefs.ui_scale = clamp_ui_scale(next);
        break;
    }
    }
}

void apply_setting_with_undo(SettingId id, SettingsState& state, SettingsUndo& undo) noexcept {
    undo.previous=state;undo.valid=true;apply_setting(id,state);
}
bool undo_setting(SettingsState& state, SettingsUndo& undo) noexcept {
    if(!undo.valid)return false;
    state=undo.previous;
    undo.valid=false;
    return true;
}
const char* setting_value_text(SettingId id, const SettingsState& state) noexcept {
    switch (id) {
    case SettingId::Mode: return state.mode == ModePreference::Console ? "Console" : "Personal";
    case SettingId::HighContrast: return state.prefs.high_contrast ? "On" : "Off";
    case SettingId::ReducedMotion: return state.prefs.reduced_motion ? "On" : "Off";
    case SettingId::UiScale:
        if (state.prefs.ui_scale < 1.10f) return "100%";
        return state.prefs.ui_scale < 1.25f ? "115%" : "130%";
    }
    return "";
}
} // namespace postlain::product
