#pragma once
#include <cstdint>

namespace postlain::product {
enum class Critical : uint32_t {
    Bootstrap = 1u << 0,
    Experience = 1u << 1,
    Navigation = 1u << 2,
    Settings = 1u << 3,
    Font = 1u << 4,
    Scene = 1u << 5,
    Surface = 1u << 6,
};
inline constexpr uint32_t kAllCritical = 0x7Fu;

enum class Readiness : uint8_t { Pending, Ready, TimedOut };

// Boot readiness gate: Home is presented only when every critical component is ready.
// Never waits artificially; an unmet gate past its deadline is reported, not spun on.
class ReadinessGate final {
public:
    explicit ReadinessGate(uint64_t timeout_ns = 10'000'000'000ull) noexcept : timeout_ns_(timeout_ns) {}
    void begin(uint64_t now_ns) noexcept { started_ns_ = now_ns; began_ = true; }
    void mark(Critical c) noexcept { ready_ |= static_cast<uint32_t>(c); }
    void clear(Critical c) noexcept { ready_ &= ~static_cast<uint32_t>(c); }
    [[nodiscard]] bool ready() const noexcept { return (ready_ & kAllCritical) == kAllCritical; }
    [[nodiscard]] uint32_t missing() const noexcept { return kAllCritical & ~ready_; }
    [[nodiscard]] Readiness check(uint64_t now_ns) const noexcept;

private:
    uint32_t ready_ = 0;
    uint64_t timeout_ns_;
    uint64_t started_ns_ = 0;
    bool began_ = false;
};
} // namespace postlain::product
