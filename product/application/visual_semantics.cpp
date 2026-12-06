#include "product/application/visual_semantics.hpp"
#include <algorithm>

namespace postlain::product {
TypographyToken typography(TextRole role, float scale) noexcept {
    scale = std::clamp(scale, AccessibilityPrefs::kMinScale, AccessibilityPrefs::kMaxScale);
    TypographyToken token;
    switch (role) {
    case TextRole::Display: token = {32,700,1.10f}; break;
    case TextRole::Title: token = {24,650,1.15f}; break;
    case TextRole::Body: token = {16,400,1.35f}; break;
    case TextRole::Label: token = {14,600,1.20f}; break;
    case TextRole::Caption: token = {12,450,1.25f}; break;
    }
    token.size_sp *= scale;
    return token;
}
const char* icon_semantic_name(IconRole role) noexcept {
    switch (role) {
    case IconRole::Home: return "home";
    case IconRole::Library: return "library";
    case IconRole::Search: return "search";
    case IconRole::Settings: return "settings";
    case IconRole::Back: return "back";
    case IconRole::Confirm: return "confirm";
    case IconRole::Game: return "game";
    case IconRole::Media: return "media";
    case IconRole::Workspace: return "workspace";
    case IconRole::Technology: return "technology";
    case IconRole::Notifications: return "notifications";
    case IconRole::Modules: return "modules";
    }
    return "unknown";
}
} // namespace postlain::product
