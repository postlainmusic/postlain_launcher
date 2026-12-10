#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
#include "foundation/abi/postlain_foundation.h"
namespace postlain::product {
struct ResourceImage{uint64_t revision=0;uint32_t width=0,height=0;std::vector<uint8_t> rgba8;};
class ResourceResolver final{
 struct Entry{std::string uri;ResourceImage image;uint64_t last_use=0;};
 std::vector<Entry> entries_{};uint64_t clock_=0;size_t byte_budget_=8u*1024u*1024u;
 [[nodiscard]] size_t bytes()const noexcept;
 void trim()noexcept;
public:
 explicit ResourceResolver(size_t budget=8u*1024u*1024u)noexcept:byte_budget_(budget){}
 [[nodiscard]] plf_status provide_image(std::string uri,uint32_t w,uint32_t h,std::vector<uint8_t> rgba,uint64_t revision)noexcept;
 [[nodiscard]] const ResourceImage* resolve_image(std::string_view uri)noexcept;
 void invalidate(std::string_view uri)noexcept;
 void invalidate_prefix(std::string_view prefix)noexcept;
 [[nodiscard]] size_t cached_bytes()const noexcept{return bytes();}
};
}
