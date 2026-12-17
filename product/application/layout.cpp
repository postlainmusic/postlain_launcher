#include "product/application/layout.hpp"
#include <algorithm>

namespace postlain::product {
HomeTiles home_tiles(Mode mode) noexcept {
    using A=HomeAction;
    static constexpr HomeTile console[]={
        {A::Hub,.288f,.045f,.104f,.061f},{A::Search,.660f,.045f,.090f,.061f},
        {A::Apps,.766f,.045f,.072f,.061f},{A::Settings,.85f,.045f,.102f,.061f},
        {A::SwitchMode,.795f,.845f,.15f,.092f}};
    static constexpr HomeTile personal[]={
        {A::Inbox,.065f,.026f,.195f,.048f},{A::Organize,.74f,.026f,.195f,.048f},
        {A::Search,.065f,.705f,.87f,.067f},{A::Library,.052f,.802f,.205f,.059f},
        {A::Apps,.277f,.802f,.205f,.059f},{A::Gaming,.502f,.802f,.205f,.059f},
        {A::Settings,.727f,.802f,.216f,.059f},{A::SwitchMode,.28f,.893f,.44f,.076f}};
    return mode==Mode::Console?HomeTiles(console):HomeTiles(personal);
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
