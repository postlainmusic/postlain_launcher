#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
#include "foundation/abi/postlain_foundation.h"
namespace postlain::product {
enum class ResourceScheme:uint8_t{System,Module,Theme,Shared,Cache,User};
struct ScopedPath{std::string module,path;ResourceScheme scheme=ResourceScheme::Module;uint64_t quota_bytes=0;};
class ScopedStorage final{std::string root_;public:explicit ScopedStorage(std::string root):root_(std::move(root)){}[[nodiscard]] plf_status resolve(const ScopedPath&,std::string&)const noexcept;};
struct NetworkRequest{std::string module,url,method="GET";uint32_t timeout_ms=15000;uint64_t max_bytes=0;};
struct NetworkTicket{uint64_t id=0;bool cancelled=false;};
class NetworkBroker final{uint64_t next_=1;public:[[nodiscard]] plf_status admit(const NetworkRequest&,NetworkTicket&)noexcept;[[nodiscard]] plf_status cancel(NetworkTicket&)noexcept;};
enum class SystemEvent:uint16_t{Foreground=1,Background,Network,Controller,Theme,Locale,MemoryPressure,Thermal,Battery,Display,Account,Module};
struct PlatformEvent{uint64_t sequence=0;SystemEvent type=SystemEvent::Foreground;int64_t value=0;};
class PlatformEventBus final{static constexpr size_t kMax=128;std::vector<PlatformEvent> q_;uint64_t seq_=0;public:[[nodiscard]] plf_status publish(SystemEvent,int64_t=0);[[nodiscard]] bool poll(PlatformEvent&)noexcept;};
struct RuntimeBudget{uint64_t ram_bytes=0,vram_bytes=0,storage_bytes=0;uint32_t cpu_permille=0,gpu_permille=0,background_permille=0,frame_budget_us=0;};
class BudgetTree final{struct Entry{std::string module,parent;RuntimeBudget budget;};std::vector<Entry> entries_;public:[[nodiscard]] plf_status assign(std::string module,std::string parent,RuntimeBudget);[[nodiscard]] const RuntimeBudget* get(std::string_view)const noexcept;};
}
