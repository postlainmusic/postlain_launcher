#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
#include "foundation/abi/postlain_foundation.h"
namespace postlain::product {
struct TextureBinding{std::string uri;uint64_t revision=0,texture_id=0;};
class TextureCache final{
 std::vector<TextureBinding> entries_{};uint64_t next_id_=1;size_t max_entries_=64;
public:
 explicit TextureCache(size_t max_entries=64)noexcept:max_entries_(max_entries){}
 [[nodiscard]] plf_status bind(std::string_view uri,uint64_t revision,uint64_t& texture_id,bool& upload_required)noexcept;
 void invalidate(std::string_view uri)noexcept;
 void clear()noexcept{entries_.clear();next_id_=1;}
 [[nodiscard]] size_t size()const noexcept{return entries_.size();}
};
}
