#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
#include "foundation/abi/postlain_foundation.h"
namespace postlain::product {
enum class ThemeValueKind:uint8_t{Color=1,Scalar=2,String=3};
struct ThemeToken{std::string id;ThemeValueKind kind=ThemeValueKind::String;uint32_t color=0;float scalar=0;std::string text;};
class ThemeRuntime final{std::string provider_;uint64_t generation_=0;std::vector<ThemeToken> tokens_;public:[[nodiscard]] plf_status activate(std::string provider,uint64_t generation,std::vector<ThemeToken>);[[nodiscard]] const ThemeToken* token(std::string_view)const noexcept;[[nodiscard]] uint64_t generation()const noexcept{return generation_;}};
}
