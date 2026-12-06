#include "product/application/visual_semantics.hpp"
#include <algorithm>
namespace postlain::product {
TypographyToken typography(TextRole r,float scale)noexcept{scale=std::clamp(scale,AccessibilityPrefs::kMinScale,AccessibilityPrefs::kMaxScale);TypographyToken t;switch(r){case TextRole::Display:t={32,700,1.10f};break;case TextRole::Title:t={24,650,1.15f};break;case TextRole::Body:t={16,400,1.35f};break;case TextRole::Label:t={14,600,1.20f};break;case TextRole::Caption:t={12,450,1.25f};break;}t.size_sp*=scale;return t;}
const char* icon_semantic_name(IconRole r)noexcept{switch(r){case IconRole::Home:return "home";case IconRole::Library:return "library";case IconRole::Search:return "search";case IconRole::Settings:return "settings";case IconRole::Back:return "back";case IconRole::Confirm:return "confirm";case IconRole::Game:return "game";case IconRole::Media:return "media";case IconRole::Workspace:return "workspace";case IconRole::Technology:return "technology";case IconRole::Notifications:return "notifications";case IconRole::Modules:return "modules";}return "unknown";}
}
