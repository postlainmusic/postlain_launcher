#pragma once
#include <cstddef>
#include <array>
#include <span>
#include <cstdint>

namespace postlain::product {
enum class Mode : uint8_t { Personal, Console };

enum class HomeAction : uint8_t { Library, Gaming, Hub, Workspace, Technology, Settings, Search, SwitchMode, Apps, Organize, Inbox };
struct HomeTile { HomeAction action; float x,y,w,h; };
using HomeTiles=std::span<const HomeTile>;
[[nodiscard]] HomeTiles home_tiles(Mode mode) noexcept;

struct Layout {
    Mode mode = Mode::Personal;
    uint32_t columns = 1;       // item columns in list pages
    uint32_t rows = 1;          // item rows per page
    float margin = 0;           // horizontal margin in render pixels
    float top = 0;              // first content y
    float row_height = 0;
    [[nodiscard]] uint32_t per_page() const noexcept { return columns * rows; }
};

struct Page {
    size_t first = 0;
    size_t count = 0;
    size_t page = 0;
    size_t pages = 1;
};

// Mode is the user's manual choice; surface shape only sizes the layout. Pure and allocation-free.
// `ui_scale` (accessibility) enlarges rows; above 1.3 lists collapse to one column.
[[nodiscard]] Layout compute_layout(Mode mode, uint32_t width, uint32_t height, float ui_scale = 1.0f) noexcept;
// Clamps the requested page into range.
[[nodiscard]] Page paginate(size_t total, uint32_t per_page, size_t page) noexcept;
} // namespace postlain::product
