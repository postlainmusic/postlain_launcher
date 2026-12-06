#pragma once
#include "product/application/technology_center.hpp"
#include "platform/abi/postlain_platform.h"
namespace postlain::product {
[[nodiscard]] TechnologySnapshot technology_from(const plp_device_info&,const plp_resource_signal*,bool power_save)noexcept;
}
