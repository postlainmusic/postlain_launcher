#pragma once
#include <cstddef>
#include <vector>
#include "product/application/content_library.hpp"
#include "product/application/installed_library.hpp"
namespace postlain::product {
enum class GameSource:unsigned char{GrantedContent,InstalledPackage};
struct QuickGame{GameSource source=GameSource::GrantedContent;const LibraryEntry* content=nullptr;const InstalledEntry* installed=nullptr;};
struct GameHub final {
    static constexpr size_t kMaxGames=ContentLibrary::kMaxEntries;
    [[nodiscard]] std::vector<size_t> games(const ContentLibrary&) const noexcept;
    [[nodiscard]] const LibraryEntry* quick_play(const ContentLibrary&) const noexcept;
    [[nodiscard]] const LibraryEntry* at(const ContentLibrary&,size_t ordinal) const noexcept;
    [[nodiscard]] size_t total(const ContentLibrary&,const InstalledLibrary&)const noexcept;
    [[nodiscard]] QuickGame quick_play(const ContentLibrary&,const InstalledLibrary&)const noexcept;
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
