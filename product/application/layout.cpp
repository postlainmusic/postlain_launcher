#include "product/application/layout.hpp"
#include <algorithm>

namespace postlain::product {
HomeTiles home_tiles(Mode mode) noexcept {
    using A=HomeAction;
    if(mode==Mode::Console){
        return {{{A::Library,.06f,.36f,.28f,.16f}, {A::Gaming,.36f,.36f,.28f,.16f},
                 {A::Hub,.66f,.36f,.28f,.16f}, {A::Workspace,.06f,.56f,.28f,.11f},
                 {A::Technology,.36f,.56f,.28f,.11f}, {A::Settings,.66f,.56f,.28f,.11f},
                 {A::Apps,.49f,.047f,.21f,.083f}, {A::Search,.73f,.047f,.21f,.083f}, {A::SwitchMode,.71f,.79f,.23f,.105f}}};
    }
    return {{{A::Library,.07f,.24f,.415f,.095f}, {A::Gaming,.515f,.24f,.415f,.095f},
             {A::Hub,.07f,.36f,.415f,.095f}, {A::Workspace,.515f,.36f,.415f,.095f},
             {A::Technology,.07f,.48f,.415f,.095f}, {A::Settings,.515f,.48f,.415f,.095f},
             {A::Apps,.07f,.61f,.415f,.075f}, {A::Search,.515f,.61f,.415f,.075f}, {A::SwitchMode,.07f,.82f,.86f,.075f}}};
}

Layout compute_layout(Mode mode, uint32_t width, uint32_t height, float ui_scale) noexcept {
    Layout l;
    const float scale = std::clamp(ui_scale == ui_scale ? ui_scale : 1.0f, 0.85f, 1.60f);
    const float w = static_cast<float>(std::max(width, 1u));
    const float h = static_cast<float>(std::max(height, 1u));
    l.mode = mode;
    l.margin = (l.mode == Mode::Console ? 0.08f : 0.06f) * w;
    l.top = 0.28f * h;
    // Rows stay tall enough for the 20px glyph plus touch padding.
    l.row_height = std::max(34.0f * scale, 0.11f * h * scale);
    const float usable = std::max(0.0f, 0.60f * h);
    l.rows = std::clamp(static_cast<uint32_t>(usable / l.row_height), 1u, 8u);
    l.columns = l.mode == Mode::Console && w >= 480.0f && scale <= 1.3f ? 2u : 1u;
    return l;
}

Page paginate(size_t total, uint32_t per_page, size_t page) noexcept {
    Page p;
    const size_t size = std::max<size_t>(per_page, 1);
    p.pages = std::max<size_t>(1, (total + size - 1) / size);
    p.page = std::min(page, p.pages - 1);
    p.first = std::min(total, p.page * size);
    p.count = std::min(size, total - p.first);
    return p;
}
} // namespace postlain::product
