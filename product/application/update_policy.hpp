#pragma once
#include <cstdint>
#include "framework/ecosystem/abi/postlain_ecosystem_distribution.h"
namespace postlain::product {
enum class UpdateChannel : uint32_t { Stable=PFED_CHANNEL_STABLE,Beta=PFED_CHANNEL_BETA,Experimental=PFED_CHANNEL_EXPERIMENTAL };
class UpdatePolicy final {
 UpdateChannel channel_=UpdateChannel::Stable;
public:
 [[nodiscard]] UpdateChannel channel() const noexcept{return channel_;}
 void set(UpdateChannel c) noexcept{channel_=c;}
 [[nodiscard]] bool accepts(const pfed_package& p) const noexcept{
   return p.channel==static_cast<uint32_t>(channel_);
 }
 [[nodiscard]] plf_status plan(pfed_catalog* catalog,const pfed_trust& trust,plf_string_view id,uint64_t current,uint64_t abi,pfed_install_plan& out) const noexcept;
};
} // namespace postlain::product
