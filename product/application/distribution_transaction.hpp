#pragma once
#include "product/application/distribution_runtime.hpp"
#include "product/application/module_runtime.hpp"
namespace postlain::product {
class DistributionTransaction final {
 DistributionRuntime distribution_{};
 ModuleRuntime* modules_=nullptr;
 ArtifactSpec artifact_{};
public:
 explicit DistributionTransaction(ModuleRuntime* modules=nullptr)noexcept:modules_(modules){}
 [[nodiscard]] plf_status begin(const ArtifactSpec&,uint64_t,const std::string&)noexcept;
 [[nodiscard]] plf_status commit_verified_sha256(uint64_t,const std::string&,bool,bool)noexcept;
 [[nodiscard]] plf_status activate()noexcept;
 [[nodiscard]] plf_status confirm_healthy()noexcept;
 [[nodiscard]] plf_status rollback(bool)noexcept;
 void reset()noexcept;
 [[nodiscard]] const InstallRecord& record()const noexcept{return distribution_.record();}
 [[nodiscard]] uint64_t expected_size()const noexcept{return artifact_.byte_size;}
 [[nodiscard]] ArtifactKind artifact_kind()const noexcept{return artifact_.kind;}
};
}
