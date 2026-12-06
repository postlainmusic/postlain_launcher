#pragma once
#include <cstddef>
#include <vector>
#include "product/application/content_library.hpp"
namespace postlain::product {
struct GameHub final {
    static constexpr size_t kMaxGames=ContentLibrary::kMaxEntries;
    [[nodiscard]] std::vector<size_t> games(const ContentLibrary&) const noexcept;
    [[nodiscard]] const LibraryEntry* quick_play(const ContentLibrary&) const noexcept;
    [[nodiscard]] const LibraryEntry* at(const ContentLibrary&,size_t ordinal) const noexcept;
};
enum class OverlayAvailability : unsigned char { Available, Unsupported };
struct GamingOverlayPolicy final {
    bool os_overlay_capability=false;
    bool protected_content=false;
    [[nodiscard]] OverlayAvailability availability() const noexcept {
        return os_overlay_capability&&!protected_content?OverlayAvailability::Available:OverlayAvailability::Unsupported;
    }
};
} // namespace postlain::product
