#pragma once
#include "product/application/application_context.hpp"
#include "product/application/host_services.hpp"
#include "product/application/experience_session.hpp"
#include "product/application/application_platform.hpp"

namespace postlain::product {
// Owner-thread Product Host. Consumers must destroy Experience and registered
// modules before releasing the underlying Application Framework context.
class NativeApplicationHost final {
public:
    NativeApplicationHost() noexcept = default;
    ~NativeApplicationHost() noexcept;
    NativeApplicationHost(const NativeApplicationHost&) = delete;
    NativeApplicationHost& operator=(const NativeApplicationHost&) = delete;

    [[nodiscard]] plf_status bootstrap(const plp_adapter_v1& adapter) noexcept;
    [[nodiscard]] plf_status create_experience(const pfa_experience_config& config) noexcept;
    [[nodiscard]] plf_status surface_created(const ple_surface& surface) noexcept;
    [[nodiscard]] plf_status surface_destroyed() noexcept;
    [[nodiscard]] plf_status enter_foreground() noexcept;
    [[nodiscard]] plf_status enter_background() noexcept;
    [[nodiscard]] plf_status suspend() noexcept;
    [[nodiscard]] plf_status resume() noexcept;
    [[nodiscard]] plf_status shutdown(uint32_t timeout_ms) noexcept;
    [[nodiscard]] bool ready() const noexcept { return ready_; }

    [[nodiscard]] ApplicationContext& context() noexcept { return context_; }
    [[nodiscard]] HostServices& services() noexcept { return services_; }
    [[nodiscard]] ExperienceSession& experience() noexcept { return experience_; }
    [[nodiscard]] ApplicationPlatform& platform() noexcept { return platform_; }

private:
    ApplicationContext context_{};
    HostServices services_{};
    ExperienceSession experience_{};
    ApplicationPlatform platform_{};
    bool ready_ = false;
};
} // namespace postlain::product
