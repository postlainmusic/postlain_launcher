#include "product/application/readiness.hpp"
#include "product/application/recovery.hpp"
#include <cstdio>
#include <string>

using namespace postlain::product;
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"FAIL %s line %d\n",#x,__LINE__); return 1; } } while(false)

int main() {
    RecoveryManager r;
    CHECK(!r.safe_mode());
    for (uint32_t i = 0; i < RecoveryManager::kMaxRetries; ++i)
        CHECK(r.report(Component::Frame, PLF_INVALID_STATE) == RecoveryAction::Retry);
    CHECK(r.report(Component::Frame, PLF_INVALID_STATE) == RecoveryAction::SafeMode && r.safe_mode());
    r.leave_safe_mode();
    CHECK(!r.safe_mode() && r.streak(Component::Frame) == 0);

    CHECK(r.report(Component::Surface, PLF_INVALID_STATE) == RecoveryAction::Retry);
    r.succeeded(Component::Surface);
    CHECK(r.streak(Component::Surface) == 0);
    CHECK(r.report(Component::Library, PLF_INVALID_ARGUMENT) == RecoveryAction::Degrade);
    CHECK(r.report(Component::Settings, PLF_INVALID_ARGUMENT) == RecoveryAction::Degrade);
    CHECK(r.report(Component::Bootstrap, PLF_OUT_OF_MEMORY) == RecoveryAction::Stop);
    CHECK(r.module_failure(false,false)==RecoveryAction::Retry);
    CHECK(r.module_failure(true,true)==RecoveryAction::Degrade);
    CHECK(r.module_failure(true,false)==RecoveryAction::SafeMode && r.safe_mode());
    r.leave_safe_mode();

    // Ledger is bounded and keeps the newest records.
    RecoveryManager many;
    for (int i = 0; i < 100; ++i) (void)many.report(Component::Input, PLF_INTERNAL_ERROR);
    const std::string d = many.diagnostics();
    CHECK(many.total_faults() == 100 && d.find("#99 input") != std::string::npos && d.find("#83 ") == std::string::npos);
    CHECK(d.find("#84 ") != std::string::npos);
    for (auto c : {Component::Frame, Component::Library, Component::Bootstrap})
        for (auto a : {RecoveryAction::Retry, RecoveryAction::Degrade, RecoveryAction::SafeMode, RecoveryAction::Stop}) {
            const std::string m = RecoveryManager::user_message(c, a);
            CHECK(!m.empty() && m.find("status") == std::string::npos);
        }

    ReadinessGate gate(1000);
    CHECK(gate.check(5) == Readiness::Pending && gate.missing() == kAllCritical);
    gate.begin(100);
    CHECK(gate.check(1099) == Readiness::Pending && gate.check(1100) == Readiness::TimedOut);
    for (auto c : {Critical::Bootstrap, Critical::Experience, Critical::Navigation, Critical::Settings, Critical::Font, Critical::Scene})
        gate.mark(c);
    CHECK(!gate.ready() && gate.missing() == static_cast<uint32_t>(Critical::Surface));
    gate.mark(Critical::Surface);
    CHECK(gate.ready() && gate.check(99999) == Readiness::Ready);
    gate.clear(Critical::Surface);
    CHECK(!gate.ready());
    std::puts("product recovery tests passed");
    return 0;
}
