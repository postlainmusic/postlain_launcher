#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
#include "foundation/abi/postlain_foundation.h"
#include "product/application/module_manager.hpp"
#include "product/application/resource_resolver.hpp"
namespace postlain::product {
struct ModuleImageAsset{std::string module_id,path,sha256;uint64_t revision=0;uint32_t width=0,height=0;std::vector<uint8_t> rgba8;};
class ModuleAssetProvider final{
 struct Usage{std::string module_id,path;uint64_t bytes=0;};std::vector<Usage> usage_{};
 ResourceResolver* resolver_=nullptr;const ModuleManager* modules_=nullptr;
 [[nodiscard]] const ManagedModule* module(std::string_view id)const noexcept;
public:
 ModuleAssetProvider(ResourceResolver& r,const ModuleManager& m)noexcept:resolver_(&r),modules_(&m){}
 [[nodiscard]] plf_status publish(ModuleImageAsset asset,std::string_view verified_sha256)noexcept;
 void invalidate_module(std::string_view module_id)noexcept;
 [[nodiscard]] static std::string uri(std::string_view module_id,std::string_view path);
};
}
