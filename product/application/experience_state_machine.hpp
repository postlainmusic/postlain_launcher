#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
#include "foundation/abi/postlain_foundation.h"
namespace postlain::product {
enum class StateGate:uint8_t{None,IdentityVerified,EnterAndReady};
struct ExperienceState{std::string id;uint64_t duration_ns=0;StateGate gate=StateGate::None;bool first_run_only=false;uint64_t transition_out_ns=0;};
class ExperienceStateMachine final{
 std::vector<ExperienceState> states_{};size_t index_=0;uint64_t entered_ns_=0,exit_started_ns_=0;bool started_=false,identity_=false,skip_first_run_=false,enter_=false,complete_=false,exiting_=false;
public:
 [[nodiscard]] plf_status configure(std::vector<ExperienceState>)noexcept;
 void begin(uint64_t now,bool identity_verified=false)noexcept;
 void identity_verified(uint64_t now)noexcept;void request_enter()noexcept;
 [[nodiscard]] bool update(uint64_t now,bool ready)noexcept;
 [[nodiscard]] std::string_view state()const noexcept;
 [[nodiscard]] bool complete()const noexcept{return complete_;}
 [[nodiscard]] bool transitioning_out()const noexcept{return exiting_;}
 [[nodiscard]] bool accepts_enter()const noexcept;
};
}
