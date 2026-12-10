#pragma once
#include <cstdint>
#include <string>
#include "foundation/abi/postlain_foundation.h"
namespace postlain::product {
enum class SessionKind:uint8_t{Content=0,Game=1,ReservedMedia=2,Workspace=3};
struct ResumeState{SessionKind kind=SessionKind::Content;std::string target;uint64_t position_ms=0;uint64_t updated_seq=0;};
[[nodiscard]] std::string serialize_resume(const ResumeState&);
[[nodiscard]] plf_status deserialize_resume(const std::string&,ResumeState&) noexcept;
class SessionResume final{ResumeState state_{};bool valid_=false;public:void record(SessionKind,std::string,uint64_t,uint64_t);void clear() noexcept{state_={};valid_=false;}[[nodiscard]] bool valid()const noexcept{return valid_;}[[nodiscard]] const ResumeState& state()const noexcept{return state_;}};
}
