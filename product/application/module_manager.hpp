#pragma once
#include <cstdint>
#include <string>
#include <vector>
namespace postlain::product {
enum class ModuleState:uint8_t{Available,Installed,Active,Suspended,Failed,Quarantined};
struct ModuleBudget{uint64_t ram_bytes=0,vram_bytes=0,storage_bytes=0;uint32_t cpu_permille=0,gpu_permille=0,background_permille=0;};
struct ManagedModule{
 std::string id;uint64_t version=0;ModuleState state=ModuleState::Available;bool rollback_available=false;
 uint64_t required_capabilities=0,optional_capabilities=0;ModuleBudget budget{};uint32_t crash_count=0;uint64_t generation=0,last_known_good_generation=0,previous_generation=0;uint32_t state_schema=0,minimum_state_schema=0;
};
class ModuleManager final{
 static constexpr size_t kMax=64;static constexpr uint32_t kCrashLoopThreshold=3;std::vector<ManagedModule> modules_;
public:
 [[nodiscard]] bool upsert(ManagedModule);
 [[nodiscard]] bool erase(const std::string&) noexcept;
 [[nodiscard]] bool transition(const std::string&,ModuleState) noexcept;
 [[nodiscard]] bool mark_rollback(const std::string&,bool) noexcept;
 [[nodiscard]] bool compatible(const std::string&,uint64_t host_capabilities)const noexcept;
 [[nodiscard]] bool record_boot_failure(const std::string&)noexcept;
 [[nodiscard]] bool mark_healthy(const std::string&)noexcept;
 [[nodiscard]] bool commit_generation(const std::string&)noexcept;
 [[nodiscard]] bool restore_last_known_good(const std::string&)noexcept;
 [[nodiscard]] const std::vector<ManagedModule>& modules()const noexcept{return modules_;}
};
}
