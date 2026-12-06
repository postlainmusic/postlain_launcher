#pragma once
#include <cstddef>
#include <vector>
#include "product/application/content_library.hpp"
namespace postlain::product {
enum class MediaSpace : unsigned char { Cinema, Music };
class MediaCatalog final {
public:
 [[nodiscard]] std::vector<size_t> entries(const ContentLibrary&,MediaSpace) const noexcept;
 [[nodiscard]] const LibraryEntry* resume(const ContentLibrary&,MediaSpace) const noexcept;
};
class ProductivityWorkspace final {
public:
 [[nodiscard]] std::vector<size_t> documents(const ContentLibrary&) const noexcept;
 [[nodiscard]] const LibraryEntry* recent(const ContentLibrary&) const noexcept;
};
} // namespace postlain::product
