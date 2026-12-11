#pragma once
#include <array>
#include <cstdint>
#include <cstddef>
#include <string_view>
#include "foundation/abi/postlain_foundation.h"
namespace postlain::product {
enum class HostAction:uint16_t{IdentityGoogleSignIn=1,OpenUrl=2,RequestPermission=3,OpenSettings=4,InstallUpdate=5,NavigationEnter=6,NavigationHome=7,FilePicker=8,PackageLaunch=9,NotificationPost=10,AudioFocus=11,Haptic=12,SecureStore=13};
[[nodiscard]] HostAction host_action_from_name(std::string_view name)noexcept;
[[nodiscard]] uint64_t host_action_capability(HostAction action)noexcept;
enum class AsyncState:uint8_t{Pending,Running,Succeeded,Failed,Cancelled,TimedOut};
struct ActionRequest{uint64_t handle=0;HostAction action=HostAction::NavigationHome;uint64_t required_capability=0;uint64_t deadline_ns=0;};
struct ActionResult{uint64_t handle=0;AsyncState state=AsyncState::Pending;plf_status status=PLF_OK;};
class ActionRegistry final{
 static constexpr size_t kMax=32;std::array<ActionRequest,kMax> requests_{};std::array<ActionResult,kMax> results_{};size_t count_=0;uint64_t next_=1;uint64_t capabilities_=0;
public:
 explicit ActionRegistry(uint64_t caps=0)noexcept:capabilities_(caps){}
 void set_capabilities(uint64_t v)noexcept{capabilities_=v;}
 [[nodiscard]] plf_status request(HostAction,uint64_t required,uint64_t deadline_ns,uint64_t& handle)noexcept;
 [[nodiscard]] plf_status start(uint64_t)noexcept;[[nodiscard]] plf_status complete(uint64_t,plf_status)noexcept;
 [[nodiscard]] plf_status cancel(uint64_t)noexcept;void expire(uint64_t now_ns)noexcept;
 [[nodiscard]] const ActionResult* result(uint64_t)const noexcept;
};
}
