#pragma once
#include <cstdint>
#include <vector>
namespace postlain::product {
enum class HubAction:uint8_t{Settings,Search,Notifications,Technology,ModeSwitch,AddLibrary};
struct HubContext{bool console=false;bool notifications=false;bool library_writable=true;bool technology=true;};
[[nodiscard]] std::vector<HubAction> hub_actions(const HubContext&);
}
