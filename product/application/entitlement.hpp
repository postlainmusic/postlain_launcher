#pragma once
#include <cstdint>
#include "framework/ecosystem/abi/postlain_ecosystem_trust.h"

namespace postlain::product {
[[nodiscard]] constexpr uint32_t offline_lease_days(uint32_t tier) noexcept {
    switch (tier) {
    case PFET_TIER_FREE: return 7;
    case PFET_TIER_PLUS: return 15;
    case PFET_TIER_PRO: return 30;
    case PFET_TIER_ELITE: return 60;
    case PFET_TIER_LIFETIME: return 365;
    default: return 0;
    }
}

class OfflineEntitlement final {
public:
    OfflineEntitlement() noexcept = default;
    ~OfflineEntitlement() { reset(); }
    OfflineEntitlement(const OfflineEntitlement&) = delete;
    OfflineEntitlement& operator=(const OfflineEntitlement&) = delete;

    [[nodiscard]] plf_status initialize(const pfet_provider&) noexcept;
    void reset() noexcept;
    [[nodiscard]] plf_status accept_session(const uint8_t*, size_t, uint64_t) noexcept;
    [[nodiscard]] plf_status accept_lease(const uint8_t*, size_t, uint64_t) noexcept;
    [[nodiscard]] plf_status revoke(uint64_t server_revision) noexcept;
    [[nodiscard]] plf_status identity(uint64_t now, pfet_identity& out) noexcept;
    [[nodiscard]] plf_status available(uint64_t now, bool& out) noexcept;
    [[nodiscard]] plf_status seal(const uint8_t*, size_t, uint8_t*, size_t, size_t&) noexcept;
    [[nodiscard]] plf_status open(const uint8_t*, size_t, uint8_t*, size_t, size_t&) noexcept;

private:
    pfet_trust* trust_ = nullptr;
    const pfet_api_v1* api_ = nullptr;
};
} // namespace postlain::product
