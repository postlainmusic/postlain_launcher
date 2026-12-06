#pragma once
#include <cstdint>
#include "framework/ecosystem/abi/postlain_ecosystem_trust.h"
namespace postlain::product {
class OfflineEntitlement final {
 pfet_trust* trust_=nullptr;
 const pfet_api_v1* api_=nullptr;
public:
 OfflineEntitlement() noexcept=default;
 ~OfflineEntitlement(){reset();}
 OfflineEntitlement(const OfflineEntitlement&)=delete;OfflineEntitlement& operator=(const OfflineEntitlement&)=delete;
 [[nodiscard]] plf_status initialize(const pfet_provider&) noexcept;
 void reset() noexcept;
 [[nodiscard]] plf_status accept_session(const uint8_t*,size_t,uint64_t) noexcept;
 [[nodiscard]] plf_status accept_lease(const uint8_t*,size_t,uint64_t) noexcept;
 [[nodiscard]] plf_status available(uint64_t,bool&) noexcept;
};
} // namespace postlain::product
