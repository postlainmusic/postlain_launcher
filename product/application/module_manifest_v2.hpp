#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "product/application/module_composition.hpp"
#include "product/application/module_manager.hpp"
namespace postlain::product {
struct ModuleServiceRequirement{std::string id;uint32_t abi_major=1,min_minor=0;bool optional=false;};
struct ModuleManifestV2{
 std::string id,parent;uint64_t version=0,generation=0,required_capabilities=0,optional_capabilities=0;
 uint32_t host_abi_major=2,min_host_abi_minor=0,state_schema=0,minimum_state_schema=0;bool hot_swap=false;
 ModuleBudget budget{};std::vector<ExtensionPoint> extension_points;std::vector<ExtensionMount> mounts;std::vector<ModuleServiceRequirement> services;
};
[[nodiscard]] bool validate_manifest_v2(const ModuleManifestV2&)noexcept;
}
