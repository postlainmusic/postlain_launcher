#include "product/application/hot_composition.hpp"
namespace postlain::product {
plf_status HotComposition::begin(std::string m,uint64_t a,uint64_t b,bool safe)noexcept{if(s_.phase!=SwapPhase::Idle||m.empty()||!a||b<=a)return PLF_INVALID_ARGUMENT;if(!safe)return PLF_INCOMPATIBLE_SERVICE;s_={std::move(m),a,b,SwapPhase::Suspended};return PLF_OK;}
plf_status HotComposition::staged()noexcept{if(s_.phase!=SwapPhase::Suspended)return PLF_INVALID_STATE;s_.phase=SwapPhase::Staged;return PLF_OK;}
plf_status HotComposition::mounted()noexcept{if(s_.phase!=SwapPhase::Staged)return PLF_INVALID_STATE;s_.phase=SwapPhase::Mounted;return PLF_OK;}
plf_status HotComposition::commit()noexcept{if(s_.phase!=SwapPhase::Mounted)return PLF_INVALID_STATE;s_.from_generation=s_.to_generation;s_.phase=SwapPhase::Committed;return PLF_OK;}
void HotComposition::rollback()noexcept{s_={};}
}
