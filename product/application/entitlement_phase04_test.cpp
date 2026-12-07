#include "product/application/entitlement.hpp"
#include <array>
#include <cstring>

namespace {
struct ProviderState {
    uint32_t kind = PFET_KIND_SESSION;
    uint32_t tier = PFET_TIER_FREE;
    uint64_t issued = 100;
    uint64_t expires = 1000;
    uint64_t revision = 1;
    uint32_t server_verified = 1;
};
plf_status verify(void* user, const uint8_t*, size_t, uint32_t kind, pfet_verified* out) {
    auto& state = *static_cast<ProviderState*>(user);
    if (!out || kind != state.kind) return PLF_INVALID_ARGUMENT;
    static constexpr char subject[] = "postlain.user.1";
    out->struct_size = sizeof(*out);
    out->kind = kind;
    out->server_verified = state.server_verified;
    out->issued_ns = state.issued;
    out->expires_ns = state.expires;
    out->revision = state.revision;
    out->device_id = 1;
    out->subject = {subject, sizeof(subject) - 1};
    out->tier = state.tier;
    return PLF_OK;
}
plf_status copy_blob(void*, const uint8_t* src, size_t size, uint8_t* out, size_t capacity, size_t* written) {
    if (!out || !written || capacity < size) return PLF_INVALID_ARGUMENT;
    if (size != 0) std::memcpy(out, src, size);
    *written = size;
    return PLF_OK;
}
} // namespace

int main() {
    using namespace postlain::product;
    if (offline_lease_days(PFET_TIER_FREE) != 7) return 1;
    if (offline_lease_days(PFET_TIER_PLUS) != 15) return 2;
    if (offline_lease_days(PFET_TIER_PRO) != 30) return 3;
    if (offline_lease_days(PFET_TIER_ELITE) != 60) return 4;
    if (offline_lease_days(PFET_TIER_LIFETIME) != 365) return 5;
    if (offline_lease_days(99) != 0) return 6;

    ProviderState state;
    pfet_provider provider{};
    provider.struct_size = sizeof(provider);
    provider.user = &state;
    provider.verify = verify;
    provider.seal = copy_blob;
    provider.open = copy_blob;

    OfflineEntitlement entitlement;
    if (entitlement.initialize(provider) != PLF_OK) return 7;
    const uint8_t blob = 1;

    state.kind = PFET_KIND_ENTITLEMENT;
    if (entitlement.accept_lease(&blob, 1, 200) == PLF_OK) return 8;

    state.kind = PFET_KIND_SESSION;
    if (entitlement.accept_session(&blob, 1, 200) != PLF_OK) return 9;
    state.kind = PFET_KIND_ENTITLEMENT;
    state.tier = PFET_TIER_PRO;
    state.revision = 2;
    if (entitlement.accept_lease(&blob, 1, 201) != PLF_OK) return 10;
    state.revision = 1;
    if (entitlement.accept_lease(&blob, 1, 202) == PLF_OK) return 20;
    state.revision = 3; state.server_verified = 0;
    if (entitlement.accept_lease(&blob, 1, 202) == PLF_OK) return 21;
    state.server_verified = 1; state.revision = 2;

    pfet_identity identity{};
    if (entitlement.identity(300, identity) != PLF_OK) return 11;
    if (!identity.authenticated || identity.tier != PFET_TIER_PRO || identity.revision != 2) return 12;
    bool available = false;
    if (entitlement.available(300, available) != PLF_OK || !available) return 13;
    if (entitlement.available(199, available) == PLF_OK) return 14;

    std::array<uint8_t, 8> sealed{};
    size_t written = 0;
    if (entitlement.seal(&blob, 1, sealed.data(), sealed.size(), written) != PLF_OK || written != 1) return 15;
    std::array<uint8_t, 8> opened{};
    if (entitlement.open(sealed.data(), written, opened.data(), opened.size(), written) != PLF_OK || opened[0] != blob) return 16;

    if (entitlement.revoke(3) != PLF_OK) return 17;
    if (entitlement.available(301, available) != PLF_OK || available) return 18;
    if (entitlement.identity(301, identity) != PLF_OK || identity.authenticated || identity.tier != PFET_TIER_FREE) return 19;
    return 0;
}
