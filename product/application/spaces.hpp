#pragma once
#include <cstddef>
#include <vector>
#include "product/application/content_library.hpp"
#include "product/application/session_state.hpp"
namespace postlain::product {
enum class MediaSpace : unsigned char { Cinema, Music };
class MediaCatalog final {
public:
 [[nodiscard]] std::vector<size_t> entries(const ContentLibrary&,MediaSpace) const noexcept;
 [[nodiscard]] const LibraryEntry* resume(const ContentLibrary&,MediaSpace) const noexcept;
 [[nodiscard]] plf_status record_position(ContentLibrary&,SessionResume&,std::string_view uri,uint64_t position_ms,uint64_t sequence)const noexcept;
};
class ProductivityWorkspace final {
public:
 [[nodiscard]] std::vector<size_t> documents(const ContentLibrary&) const noexcept;
 [[nodiscard]] const LibraryEntry* recent(const ContentLibrary&) const noexcept;
 [[nodiscard]] plf_status record_open(ContentLibrary&,SessionResume&,std::string_view uri,uint64_t sequence)const noexcept;
};
} // namespace postlain::product
