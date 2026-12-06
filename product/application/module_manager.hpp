#pragma once
#include <cstdint>
#include <string>
#include <vector>
namespace postlain::product {
enum class ModuleState:uint8_t{Available,Installed,Active,Suspended,Failed};
struct ManagedModule{std::string id;uint64_t version=0;ModuleState state=ModuleState::Available;bool rollback_available=false;};
class ModuleManager final{static constexpr size_t kMax=64;std::vector<ManagedModule> modules_;public:[[nodiscard]] bool upsert(ManagedModule);[[nodiscard]] bool erase(const std::string&) noexcept;[[nodiscard]] bool transition(const std::string&,ModuleState) noexcept;[[nodiscard]] bool mark_rollback(const std::string&,bool) noexcept;[[nodiscard]] const std::vector<ManagedModule>& modules()const noexcept{return modules_;}};
}
