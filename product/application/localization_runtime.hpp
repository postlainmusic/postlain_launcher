#pragma once
#include <string>
#include <string_view>
#include <vector>
#include "foundation/abi/postlain_foundation.h"
namespace postlain::product {
struct LocalizedMessage{std::string locale,key,value;};
class LocalizationRuntime final{std::string locale_="en";std::vector<LocalizedMessage> messages_;public:[[nodiscard]] plf_status add(LocalizedMessage);[[nodiscard]] plf_status set_locale(std::string);[[nodiscard]] std::string_view lookup(std::string_view key,std::string_view fallback={})const noexcept;[[nodiscard]] std::string_view locale()const noexcept{return locale_;}};
}
