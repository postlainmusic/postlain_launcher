#include "product/application/host_services.hpp"

namespace postlain::product {
HostServices::~HostServices() noexcept { (void)shutdown(); }
plf_status HostServices::create(pfa_application* app) noexcept {
    if (!app) return PLF_INVALID_ARGUMENT;
    if (modules_ || activities_) return PLF_INVALID_STATE;
    module_api_ = pfm_get_api(PFM_ABI_MAJOR, PFM_ABI_MINOR);
    activity_api_ = pft_get_api(PFT_ABI_MAJOR, PFT_ABI_MINOR);
    if (!module_api_ || !activity_api_) return PLF_INCOMPATIBLE_SERVICE;
    auto status = module_api_->create(app, &modules_);
    if (status != PLF_OK) return status;
    status = activity_api_->create(app, &activities_);
    if (status != PLF_OK) {
        const auto cleanup = module_api_->destroy_checked(&modules_);
        if (cleanup != PLF_OK) return cleanup;
        module_api_ = nullptr;
        activity_api_ = nullptr;
        return status;
    }
    return PLF_OK;
}
plf_status HostServices::register_module(const pfm_manifest& manifest) noexcept { return module_api_ && modules_ ? module_api_->register_module(modules_, &manifest) : static_cast<plf_status>(PLF_INVALID_STATE); }
plf_status HostServices::initialize_essential_modules() noexcept { return module_api_ && modules_ ? module_api_->activate_essential(modules_) : static_cast<plf_status>(PLF_INVALID_STATE); }
plf_status HostServices::register_activity(const pft_activity& activity) noexcept { return activity_api_ && activities_ ? activity_api_->register_activity(activities_, &activity) : static_cast<plf_status>(PLF_INVALID_STATE); }
plf_status HostServices::enter_activity(uint64_t id) noexcept { return activity_api_ && activities_ ? activity_api_->enter(activities_, id) : static_cast<plf_status>(PLF_INVALID_STATE); }
plf_status HostServices::foreground() noexcept { return activity_api_ && activities_ ? activity_api_->resume(activities_) : static_cast<plf_status>(PLF_INVALID_STATE); }
plf_status HostServices::background() noexcept { return activity_api_ && activities_ ? activity_api_->pause(activities_) : static_cast<plf_status>(PLF_INVALID_STATE); }
plf_status HostServices::checkpoint() noexcept { return activity_api_ && activities_ ? activity_api_->checkpoint(activities_) : static_cast<plf_status>(PLF_INVALID_STATE); }
plf_status HostServices::restore() noexcept { return activity_api_ && activities_ ? activity_api_->restore(activities_) : static_cast<plf_status>(PLF_INVALID_STATE); }
plf_status HostServices::shutdown() noexcept {
    if (activities_ && activity_api_) { const auto status = activity_api_->destroy_checked(&activities_); if (status != PLF_OK) return status; }
    if (modules_ && module_api_) { const auto status = module_api_->destroy_checked(&modules_); if (status != PLF_OK) return status; }
    activity_api_ = nullptr; module_api_ = nullptr; return PLF_OK;
}
} // namespace postlain::product
