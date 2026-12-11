#include "product/application/module_manifest_v2.hpp"
#include "product/application/host_capabilities.hpp"
namespace postlain::product {
bool validate_manifest_v2(const ModuleManifestV2&m)noexcept{if(m.id.empty()||!m.version||!m.host_abi_major||m.host_abi_major!=HostCapabilityManifest::kMajor||m.min_host_abi_minor>HostCapabilityManifest::kMinor)return false;if((m.required_capabilities&~HostCapabilityManifest::kCapabilities)!=0||m.minimum_state_schema>m.state_schema)return false;if(m.budget.cpu_permille>1000||m.budget.gpu_permille>1000||m.budget.background_permille>1000)return false;for(const auto&s:m.services)if(s.id.empty()||!s.abi_major)return false;return true;}
}
