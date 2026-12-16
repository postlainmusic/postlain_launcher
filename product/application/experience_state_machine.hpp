#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
#include "foundation/abi/postlain_foundation.h"
namespace postlain::product {
enum class StateGate:uint8_t{None,IdentityVerified,EnterAndReady};
struct ExperienceState{std::string id;uint64_t duration_ns=0;StateGate gate=StateGate::None;bool first_run_only=false;};
class ExperienceStateMachine final{
 std::vector<ExperienceState> states_{};size_t index_=0;uint64_t entered_ns_=0;bool started_=false,identity_=false,returning_=false,enter_=false,complete_=false;
public:
 [[nodiscard]] plf_status configure(std::vector<ExperienceState>)noexcept;
 void begin(uint64_t now,bool identity_verified=false)noexcept;
 void identity_verified(uint64_t now)noexcept;void request_enter()noexcept;
 [[nodiscard]] bool update(uint64_t now,bool ready)noexcept;
 [[nodiscard]] std::string_view state()const noexcept;
 [[nodiscard]] uint64_t remaining_ns(uint64_t now)const noexcept{
     if(!started_||complete_||index_>=states_.size()||states_[index_].gate!=StateGate::None)return 0;
     const auto duration=states_[index_].duration_ns;
     const auto elapsed=now>=entered_ns_?now-entered_ns_:0;
     return elapsed>=duration?0:duration-elapsed;
 }
 [[nodiscard]] bool complete()const noexcept{return complete_;}
 [[nodiscard]] bool accepts_enter()const noexcept;
};
}
