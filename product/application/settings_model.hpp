#pragma once
#include <cstddef>
#include <cstdint>
#include "product/application/accessibility.hpp"
#include "product/application/experience_contract.hpp"
#include "product/application/layout.hpp"

namespace postlain::product {
enum class SettingId : uint8_t { Mode, HighContrast, ReducedMotion, UiScale };

// Settings state shared by both UIs. Local preferences only; never identity or entitlement.
struct SettingsState {
    ModePreference mode = ModePreference::Personal;
    AccessibilityPrefs prefs{};
};

// Personal Settings: one flat list. Console Settings: category rail plus detail list (PS5-style).
struct SettingsEntry {
    SettingId id;
    const char* category; // Console rail category, unused by Personal
};
[[nodiscard]] size_t settings_entries(Mode layout, SettingsEntry out[4]) noexcept;

// Toggles or cycles one setting. UiScale cycles 1.00 -> 1.15 -> 1.30 -> 1.00.
void apply_setting(SettingId id, SettingsState& state) noexcept;
[[nodiscard]] const char* setting_value_text(SettingId id, const SettingsState& state) noexcept;
struct SettingsUndo { SettingsState previous{}; bool valid=false; };
void apply_setting_with_undo(SettingId id, SettingsState& state, SettingsUndo& undo) noexcept;
[[nodiscard]] bool undo_setting(SettingsState& state, SettingsUndo& undo) noexcept;
} // namespace postlain::product
