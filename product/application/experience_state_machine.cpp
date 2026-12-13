#include "product/application/experience_state_machine.hpp"
#include <new>
#include <algorithm>
#include <utility>
namespace postlain::product {
plf_status ExperienceStateMachine::configure(std::vector<ExperienceState> s)noexcept{if(s.empty()||s.size()>32)return PLF_INVALID_ARGUMENT;for(size_t i=0;i<s.size();++i){const auto&x=s[i];if(x.id.empty()||x.id.size()>64)return PLF_INVALID_ARGUMENT;for(size_t j=0;j<i;++j)if(s[j].id==x.id)return PLF_INVALID_ARGUMENT;}try{states_=std::move(s);}catch(const std::bad_alloc&){return PLF_OUT_OF_MEMORY;}index_=0;started_=false;complete_=false;enter_=false;return PLF_OK;}
void ExperienceStateMachine::begin(uint64_t now,bool identity)noexcept{index_=0;entered_ns_=now;started_=true;identity_=identity;returning_=identity;enter_=false;complete_=states_.empty();while(returning_&&index_<states_.size()&&states_[index_].first_run_only)++index_;if(index_>=states_.size())complete_=true;}
void ExperienceStateMachine::identity_verified(uint64_t now)noexcept{identity_=true;if(started_&&index_<states_.size()&&states_[index_].gate==StateGate::IdentityVerified){++index_;entered_ns_=std::max(entered_ns_,now);if(index_>=states_.size())complete_=true;}}
void ExperienceStateMachine::request_enter()noexcept{if(accepts_enter())enter_=true;}
bool ExperienceStateMachine::update(uint64_t now,bool ready)noexcept{if(!started_||complete_)return false;bool changed=false;while(index_<states_.size()){const auto&s=states_[index_];bool advance=false;if(returning_&&s.first_run_only)advance=true;else if(s.gate==StateGate::IdentityVerified)advance=identity_;else if(s.gate==StateGate::EnterAndReady)advance=enter_&&ready;else advance=s.duration_ns>0&&now>=entered_ns_&&now-entered_ns_>=s.duration_ns;if(!advance)break;++index_;entered_ns_=std::max(entered_ns_,now);enter_=false;changed=true;if(index_>=states_.size()){complete_=true;break;}}return changed;}
std::string_view ExperienceStateMachine::state()const noexcept{return index_<states_.size()?std::string_view(states_[index_].id):std::string_view{};}
bool ExperienceStateMachine::accepts_enter()const noexcept{return started_&&!complete_&&index_<states_.size()&&states_[index_].gate==StateGate::EnterAndReady;}
}
