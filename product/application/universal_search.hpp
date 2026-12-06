#pragma once
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>
#include "product/application/content_library.hpp"
#include "product/application/settings_model.hpp"
namespace postlain::product {
enum class SearchKind : unsigned char { Content, Setting, Action };
struct SearchResult { SearchKind kind=SearchKind::Content; size_t index=0; std::string label; };
class UniversalSearch final {
public:
 static constexpr size_t kMaxResults=32;
 [[nodiscard]] std::vector<SearchResult> query(std::string_view text,const ContentLibrary& library,Mode layout) const noexcept;
};
}
