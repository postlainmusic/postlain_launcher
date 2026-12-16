#pragma once
#include <cstddef>
#include <cstdint>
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
 static constexpr const char* destinations[]={"Home","Universal Library","Technology Center","Universal Hub","Settings","Game Hub","Workspace","Notifications"};
 static constexpr size_t destination_count=sizeof(destinations)/sizeof(destinations[0]);
 static constexpr uint64_t route(size_t index) noexcept {return index<destination_count?index+1:0;}
 [[nodiscard]] std::vector<SearchResult> query(std::string_view text,const ContentLibrary& library,Mode layout) const noexcept;
};
}
