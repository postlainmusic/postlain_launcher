#pragma once
#include <cstdint>
#include <string>
#include <vector>
namespace postlain::product {
struct DiscoveredApp{std::string package_name,label;};
enum class DiscoveryDecision:uint8_t{Proposed,Accepted,Rejected};
struct DiscoveryCandidate{DiscoveredApp app;DiscoveryDecision decision=DiscoveryDecision::Proposed;};
class AppDiscovery final{static constexpr size_t kMax=256;std::vector<DiscoveryCandidate> items_;public:[[nodiscard]] bool propose(DiscoveredApp);[[nodiscard]] bool decide(const std::string&,bool)noexcept;[[nodiscard]] const std::vector<DiscoveryCandidate>& items()const noexcept{return items_;}};
}
