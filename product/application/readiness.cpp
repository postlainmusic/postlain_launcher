#include "product/application/readiness.hpp"

namespace postlain::product {
Readiness ReadinessGate::check(uint64_t now_ns) const noexcept {
    if (ready()) return Readiness::Ready;
    if (began_ && now_ns >= started_ns_ && now_ns - started_ns_ >= timeout_ns_) return Readiness::TimedOut;
    return Readiness::Pending;
}
} // namespace postlain::product
