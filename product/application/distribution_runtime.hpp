#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "foundation/abi/postlain_foundation.h"
#include "product/application/module_manager.hpp"
namespace postlain::product {
enum class ArtifactKind:uint8_t{Data,Executable,Apk};
enum class InstallPhase:uint8_t{Idle,Staging,Verified,Activated,AwaitingOsInstall,Failed};
struct ModuleDependencySpec{std::string id;uint64_t minimum_version=0;bool optional=false;};
struct ArtifactSpec{std::string id,object_key,target_directory;uint64_t version=0,byte_size=0,digest=0,minimum_abi=0;ArtifactKind kind=ArtifactKind::Data;uint64_t capabilities=0,optional_capabilities=0,generation=0;uint32_t state_schema=0,minimum_state_schema=0;ModuleBudget budget{};std::string sha256;std::vector<ModuleDependencySpec> dependencies{};};
struct InstallRecord{std::string id,staging_path,active_path,previous_path;uint64_t version=0;InstallPhase phase=InstallPhase::Idle;bool rollback_available=false;};
class DistributionRuntime final{InstallRecord record_{};uint64_t expected_size_=0;ArtifactKind kind_=ArtifactKind::Data;std::string expected_sha256_{};public:
 [[nodiscard]] plf_status begin(const ArtifactSpec&,uint64_t platform_abi,const std::string& root) noexcept;
 [[nodiscard]] plf_status verified_sha256(uint64_t actual_size,const std::string& actual_sha256,bool signature_valid) noexcept;
 [[nodiscard]] plf_status activated(bool atomic_swap_ok) noexcept;
 [[nodiscard]] plf_status rollback(bool swap_ok) noexcept;
 [[nodiscard]] const InstallRecord& record()const noexcept{return record_;}
};
}
