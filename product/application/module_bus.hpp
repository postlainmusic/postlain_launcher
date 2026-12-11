#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
#include "foundation/abi/postlain_foundation.h"
namespace postlain::product {
enum class ModuleMessageKind:uint8_t{Event=1,Command=2,Result=3};
struct ModuleMessage{uint64_t id=0,correlation=0;ModuleMessageKind kind=ModuleMessageKind::Event;std::string source,target,topic,payload;};
class ModuleBus final{static constexpr size_t kMax=256;std::vector<ModuleMessage> q_;uint64_t next_=1;public:[[nodiscard]] plf_status send(ModuleMessage);[[nodiscard]] bool receive(std::string_view target,ModuleMessage&)noexcept;};
struct Route{std::string owner,pattern;uint32_t abi_major=1,abi_minor=0;};
class RouteRegistry final{std::vector<Route> routes_;public:[[nodiscard]] plf_status publish(Route);[[nodiscard]] plf_status unpublish(std::string_view owner)noexcept;[[nodiscard]] const Route* resolve(std::string_view uri)const noexcept;};
}
