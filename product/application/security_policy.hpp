#pragma once
#include <string>
#include <string_view>
#include "foundation/abi/postlain_foundation.h"
namespace postlain::product {
class ModuleSecurityPolicy final{public:[[nodiscard]] static plf_status validate_id(std::string_view)noexcept;[[nodiscard]] static plf_status validate_uri(std::string_view module,std::string_view uri)noexcept;[[nodiscard]] static plf_status authorize(uint64_t granted,uint64_t requested)noexcept;};
}
