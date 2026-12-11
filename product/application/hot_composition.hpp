#pragma once
#include <cstdint>
#include <string>
#include "foundation/abi/postlain_foundation.h"
namespace postlain::product {
enum class SwapPhase:uint8_t{Idle=0,Suspended,Staged,Mounted,Committed,Failed};
struct SwapState{std::string module;uint64_t from_generation=0,to_generation=0;SwapPhase phase=SwapPhase::Idle;};
class HotComposition final{SwapState s_{};public:[[nodiscard]] plf_status begin(std::string,uint64_t,uint64_t,bool hot_safe)noexcept;[[nodiscard]] plf_status staged()noexcept;[[nodiscard]] plf_status mounted()noexcept;[[nodiscard]] plf_status commit()noexcept;void rollback()noexcept;[[nodiscard]] const SwapState& state()const noexcept{return s_;}};
}
