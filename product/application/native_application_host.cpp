#include "product/application/native_application_host.hpp"

namespace postlain::product {
NativeApplicationHost::~NativeApplicationHost() noexcept {
    (void)shutdown(100);
}
plf_status NativeApplicationHost::bootstrap(const plp_adapter_v1& adapter) noexcept {
    if (ready_ || context_.borrowed_application()) return PLF_INVALID_STATE;
    auto status = context_.bootstrap(adapter);
    if (status != PLF_OK) return status;
    status = services_.create(context_.borrowed_application());
    if (status != PLF_OK) {
        const auto cleanup = services_.shutdown();
        if (cleanup != PLF_OK) return cleanup;
        const auto rollback = context_.shutdown(0);
        return rollback == PLF_OK ? status : rollback;
    }
    status = services_.initialize_essential_modules();
    if (status != PLF_OK) {
        const auto cleanup = services_.shutdown();
        if (cleanup != PLF_OK) return cleanup;
        const auto rollback = context_.shutdown(0);
        return rollback == PLF_OK ? status : rollback;
    }
    ready_ = true;
    return PLF_OK;
}
plf_status NativeApplicationHost::create_experience(const pfa_experience_config& config) noexcept {
    if (!ready_) return PLF_INVALID_STATE;
    return experience_.create(context_.borrowed_application(), config);
}
plf_status NativeApplicationHost::surface_created(const ple_surface& surface) noexcept {
    if (!ready_) return PLF_INVALID_STATE;
    return experience_.attach(surface);
}
plf_status NativeApplicationHost::surface_destroyed() noexcept {
    if (!ready_) return PLF_INVALID_STATE;
    return experience_.attached() ? experience_.detach() : static_cast<plf_status>(PLF_OK);
}
plf_status NativeApplicationHost::enter_foreground() noexcept {
    if (!ready_) return PLF_INVALID_STATE;
    auto status = context_.enter_foreground();
    if (status != PLF_OK) return status;
    if (services_.activities()) {
        pft_snapshot activity{};
        activity.struct_size = sizeof(activity);
        status = pft_get_api(PFT_ABI_MAJOR, PFT_ABI_MINOR)->snapshot(services_.activities(), &activity);
        if (status != PLF_OK) return status;
        if (activity.current_id && activity.current_state == PFT_PAUSED) {
            status = services_.foreground();
            if (status != PLF_OK) return status;
        }
    }
    return PLF_OK;
}
plf_status NativeApplicationHost::enter_background() noexcept {
    if (!ready_) return PLF_INVALID_STATE;
    plf_status status = PLF_OK;
    if (services_.activities()) {
        pft_snapshot activity{};
        activity.struct_size = sizeof(activity);
        status = pft_get_api(PFT_ABI_MAJOR, PFT_ABI_MINOR)->snapshot(services_.activities(), &activity);
        if (status != PLF_OK) return status;
        if (activity.current_id && activity.current_state == PFT_ACTIVE) {
            status = services_.background();
            if (status != PLF_OK) return status;
        }
    }
    return context_.enter_standby();
}
plf_status NativeApplicationHost::suspend() noexcept {
    if (!ready_) return PLF_INVALID_STATE;
    plf_status status = PLF_OK;
    if (services_.activities()) {
        pft_snapshot activity{};
        activity.struct_size = sizeof(activity);
        status = pft_get_api(PFT_ABI_MAJOR, PFT_ABI_MINOR)->snapshot(services_.activities(), &activity);
        if (status != PLF_OK) return status;
        if (activity.current_id && activity.current_state == PFT_ACTIVE) {
            status = services_.background();
            if (status != PLF_OK) return status;
        }
    }
    return context_.suspend();
}
plf_status NativeApplicationHost::resume() noexcept {
    if (!ready_) return PLF_INVALID_STATE;
    auto status = context_.resume();
    if (status != PLF_OK) return status;
    if (services_.activities()) {
        pft_snapshot activity{};
        activity.struct_size = sizeof(activity);
        status = pft_get_api(PFT_ABI_MAJOR, PFT_ABI_MINOR)->snapshot(services_.activities(), &activity);
        if (status != PLF_OK) return status;
        if (activity.current_id && activity.current_state == PFT_PAUSED)
            return services_.foreground();
    }
    return PLF_OK;
}
plf_status NativeApplicationHost::shutdown(uint32_t timeout_ms) noexcept {
    if (experience_.valid()) {
        auto status = experience_.destroy();
        if (status != PLF_OK) return status;
    }
    // A failed bootstrap can leave partially owned services even without a ready context.
    // Always attempt their checked teardown before returning success.
    auto status = services_.shutdown();
    if (status != PLF_OK) return status;
    status = context_.shutdown(timeout_ms);
    if (status == PLF_OK) ready_ = false;
    return status;
}
} // namespace postlain::product
