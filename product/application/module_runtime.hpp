#pragma once
#include <string>
#include "framework/module/abi/postlain_module_framework.h"
#include "product/application/application_context.hpp"
#include "product/application/module_manager.hpp"

namespace postlain::product {
struct ArtifactSpec;
class ModuleRuntime final{
 const pfm_api_v1* api_=nullptr;pfm_registry* registry_=nullptr;ModuleManager* manager_=nullptr;bool owns_registry_=false;uint64_t host_capabilities_=~uint64_t{0};
public:
 ~ModuleRuntime()noexcept;
 [[nodiscard]] plf_status initialize(ApplicationContext&,ModuleManager&,pfm_registry* existing=nullptr)noexcept;
 void set_host_capabilities(uint64_t v)noexcept{host_capabilities_=v;}
 [[nodiscard]] plf_status register_downloaded(const ArtifactSpec&)noexcept;
 [[nodiscard]] plf_status unregister_downloaded(const std::string&)noexcept;
 [[nodiscard]] plf_status activate(const std::string&)noexcept;
 [[nodiscard]] plf_status suspend(const std::string&)noexcept;
 [[nodiscard]] plf_status resume(const std::string&)noexcept;
 [[nodiscard]] plf_status stop(const std::string&,uint32_t timeout_ms)noexcept;
 [[nodiscard]] plf_status confirm_healthy(const std::string&)noexcept;
 [[nodiscard]] plf_status mark_rollback_available(const std::string&,bool)noexcept;
 [[nodiscard]] plf_status record_boot_failure(const std::string&)noexcept;
 [[nodiscard]] plf_status restore_last_known_good(const std::string&)noexcept;
 [[nodiscard]] plf_status shutdown()noexcept;
 [[nodiscard]] pfm_registry* borrowed_registry()const noexcept{return registry_;}
};
}
