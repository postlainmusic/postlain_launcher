#pragma once
#include <cstdint>
#include "product/application/accessibility.hpp"
namespace postlain::product {
enum class TextRole:uint8_t{Display,Title,Body,Label,Caption};
enum class IconRole:uint8_t{Home,Library,Search,Settings,Back,Confirm,Game,Media,Workspace,Technology,Notifications,Modules};
struct TypographyToken{float size_sp=16.0f;uint16_t weight=400;float line_height=1.25f;};
[[nodiscard]] TypographyToken typography(TextRole,float ui_scale=1.0f)noexcept;
[[nodiscard]] const char* icon_semantic_name(IconRole)noexcept;
}
