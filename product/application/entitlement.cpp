#include "product/application/entitlement.hpp"

namespace postlain::product {
plf_status OfflineEntitlement::initialize(const pfet_provider& provider) noexcept {
    reset();
    api_ = pfet_get_api(PFET_ABI_MAJOR, PFET_ABI_MINOR);
    if (!api_ || api_->struct_size < sizeof(pfet_api_v1)) {
        api_ = nullptr;
        return PLF_INCOMPATIBLE_SERVICE;
    }
    const auto status = api_->create(&provider, &trust_);
    if (status != PLF_OK) api_ = nullptr;
    return status;
}
void OfflineEntitlement::reset() noexcept {
    if (trust_ && api_) (void)api_->destroy_checked(&trust_);
    trust_ = nullptr;
    api_ = nullptr;
}
plf_status OfflineEntitlement::accept_session(const uint8_t* blob, size_t size, uint64_t now) noexcept {
    if (!trust_ || !api_) return PLF_INVALID_STATE;
    return api_->accept(trust_, blob, size, PFET_KIND_SESSION, now);
}
plf_status OfflineEntitlement::accept_lease(const uint8_t* blob, size_t size, uint64_t now) noexcept {
    if (!trust_ || !api_) return PLF_INVALID_STATE;
    return api_->accept(trust_, blob, size, PFET_KIND_ENTITLEMENT, now);
}
plf_status OfflineEntitlement::revoke(uint64_t server_revision) noexcept {
    if (!trust_ || !api_) return PLF_INVALID_STATE;
    return api_->revoke(trust_, server_revision);
}
plf_status OfflineEntitlement::identity(uint64_t now, pfet_identity& out) noexcept {
    if (!trust_ || !api_) return PLF_INVALID_STATE;
    pfet_identity value{};
    value.struct_size = sizeof(value);
    const auto status = api_->identity(trust_, now, &value);
    if (status == PLF_OK) out = value;
    return status;
}
plf_status OfflineEntitlement::available(uint64_t now, bool& out) noexcept {
    if (!trust_ || !api_) return PLF_INVALID_STATE;
    uint32_t value = 0;
    const auto status = api_->offline_available(trust_, now, &value);
    if (status == PLF_OK) out = value != 0;
    return status;
}
plf_status OfflineEntitlement::seal(const uint8_t* source, size_t size, uint8_t* out, size_t capacity, size_t& written) noexcept {
    if (!trust_ || !api_) return PLF_INVALID_STATE;
    size_t value = 0;
    const auto status = api_->secure_seal(trust_, source, size, out, capacity, &value);
    if (status == PLF_OK) written = value;
    return status;
}
plf_status OfflineEntitlement::open(const uint8_t* source, size_t size, uint8_t* out, size_t capacity, size_t& written) noexcept {
    if (!trust_ || !api_) return PLF_INVALID_STATE;
    size_t value = 0;
    const auto status = api_->secure_open(trust_, source, size, out, capacity, &value);
    if (status == PLF_OK) written = value;
    return status;
}
} // namespace postlain::product
