#include "product/application/experience_flow.hpp"
#include "product/application/design_tokens.hpp"
#include "product/application/sonic.hpp"
#include <cstdio>
#include <algorithm>
#include <cstdlib>
#include <string>
#include <vector>

using namespace postlain::product;
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "FAIL %s line %d\n", #x, __LINE__); return 1; } } while (false)

namespace {
struct FakeProvider final : IdentityProvider {
    plf_status verify() noexcept override { return PLF_OK; }
};
constexpr uint64_t kMs = 1000000ull;
uint32_t channel(uint32_t c, int shift) { return (c >> shift) & 0xFFu; }
} // namespace

int main() {
    // Design tokens: approved palette, adaptive cinematic gradient stays inside it.
    CHECK(mix(kDeepBlack, kElectricBlue, 0.0f) == kDeepBlack);
    CHECK(mix(kDeepBlack, kElectricBlue, 1.0f) == kElectricBlue);
    CHECK(mix(kDeepBlack, kElectricBlue, 7.0f) == kElectricBlue);
    const CinematicGradient def = cinematic_gradient(0);
    CHECK(def.end == kDeepBlack && (def.start & 0xFFu) == 0xFFu);
    CHECK(channel(def.start, 8) >= channel(kDeepBlack, 8) && channel(def.start, 24) > channel(kDeepBlack, 24));
    const uint32_t artwork = 0xE03A3AFFu;
    const CinematicGradient art = cinematic_gradient(artwork);
    CHECK(art.end == kDeepBlack && art.start != art.end);
    CHECK(channel(art.start, 24) < channel(artwork, 24)); // darker than the artwork accent
    CHECK(channel(art.start, 8) > 0);

    // Sonic: deterministic synthesized chime, bounded, fades in and out.
    const size_t frames = startup_chime_frames(kChimeSampleRate);
    CHECK(frames == 76800 && startup_chime_frames(0) == 0);
    std::vector<int16_t> a(frames), b(frames);
    CHECK(render_startup_chime(a.data(), a.size(), kChimeSampleRate) == frames);
    CHECK(render_startup_chime(b.data(), b.size(), kChimeSampleRate) == frames && a == b);
    int peak = 0;
    for (int16_t v : a) peak = std::max(peak, std::abs(static_cast<int>(v)));
    CHECK(peak > 3000 && peak <= 0.36 * 32767);
    CHECK(std::abs(a.front()) <= 1 && std::abs(a.back()) <= 1);
    std::vector<int16_t> small(100);
    CHECK(render_startup_chime(small.data(), small.size(), kChimeSampleRate) == 100);
    CHECK(render_startup_chime(nullptr, 100, kChimeSampleRate) == 0);
    CHECK(render_startup_chime(small.data(), small.size(), 0) == 0);

    // Startup sequencing is qualified separately by experience_state_machine_test.
    // This suite intentionally contains no named Product startup states.

    // Discovery tips: each tip shown once per context, in table order.
    CHECK(next_tip(TipContext::Identity, 0) == Tip::ConsoleFocus);
    CHECK(next_tip(TipContext::Home, 0) == Tip::PersonalSwitch);
    uint32_t seen = mark_seen(0, Tip::PersonalSwitch);
    CHECK(next_tip(TipContext::Home, seen) == Tip::LibraryAdd);
    seen = mark_seen(seen, Tip::LibraryAdd);
    CHECK(next_tip(TipContext::Home, seen) == Tip::None);
    CHECK(mark_seen(seen, Tip::None) == seen);
    CHECK(std::string(tip_text(Tip::LibraryAdd)).find("POSTLAIN never scans") != std::string::npos);

    // Adaptive motion: reduced motion removes durations; motion never blocks input.
    AccessibilityPrefs normal;
    AccessibilityPrefs reduced;
    reduced.reduced_motion = true;
    CHECK(motion_duration_ms(MotionKind::Focus, normal) == 120);
    CHECK(motion_duration_ms(MotionKind::Transition, normal) == 280);
    CHECK(motion_duration_ms(MotionKind::Ambient, normal) == 2400);
    CHECK(motion_duration_ms(MotionKind::Transition, reduced) == 0);
    CHECK(motion_duration_ms(MotionKind::Ambient, reduced) == 0);
    CHECK(!motion_blocks_input(MotionKind::Transition));

    std::puts("experience flow tests passed");
    return 0;
}
