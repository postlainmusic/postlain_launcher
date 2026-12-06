#include "product/application/content_library.hpp"
#include "product/application/native_application_host.hpp"
#include "product/application/recovery.hpp"
#include "platform/adapters/android/postlain_android_adapter.h"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <string>
#include <thread>
#include <vector>

using namespace postlain::product;
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"FAIL %s line %d\n",#x,__LINE__); return 1; } } while(false)
using clock_type = std::chrono::steady_clock;
static double us_since(clock_type::time_point t) {
    return std::chrono::duration<double, std::micro>(clock_type::now() - t).count();
}

static pfa_experience_config make_config() {
    pfa_experience_config c{};
    c.struct_size = sizeof(c);
    c.event_capacity = 16; c.width = 320; c.height = 180;
    c.max_nodes = 8; c.max_motions = 4; c.max_voices = 1;
    c.sample_rate = 48000; c.frame_budget_ns = 16666667;
    c.memory_budget_bytes = 2 * 1024 * 1024;
    return c;
}

// Each thread owns a whole host, honouring the owner-thread rule; TSan proves no shared state.
static int host_worker(unsigned rounds) {
    plp_android_state state{};
    if (plp_android_state_initialize(&state) != PLF_OK) return 1;
    plp_adapter_v1 adapter{};
    adapter.struct_size = sizeof(adapter);
    if (plp_android_adapter_make(&state, &adapter) != PLF_OK) return 1;
    const auto config = make_config();
    NativeApplicationHost host;
    for (unsigned i = 0; i < rounds; ++i) {
        if (host.bootstrap(adapter) != PLF_OK || host.create_experience(config) != PLF_OK) return 1;
        ple_surface s{};
        s.struct_size = sizeof(s); s.width = 320; s.height = 180;
        s.generation = i + 1; s.native_surface = &state;
        if (host.surface_created(s) != PLF_OK) return 1;
        pxc_frame f{};
        if (host.experience().render(16666667ull, f) != PLF_OK) return 1;
        if (host.shutdown(50) != PLF_OK) return 1;
    }
    return 0;
}

int main() {
    // Fault injection: invalid adapter / experience config roll back with no residue.
    plp_android_state state{};
    CHECK(plp_android_state_initialize(&state) == PLF_OK);
    plp_adapter_v1 adapter{};
    adapter.struct_size = sizeof(adapter);
    CHECK(plp_android_adapter_make(&state, &adapter) == PLF_OK);
    {
        NativeApplicationHost host;
        plp_adapter_v1 bad{};
        for (int i = 0; i < 16; ++i) {
            CHECK(host.bootstrap(bad) != PLF_OK);
            CHECK(!host.ready() && host.context().borrowed_application() == nullptr);
        }
        CHECK(host.create_experience(make_config()) != PLF_OK);
        CHECK(host.bootstrap(adapter) == PLF_OK);
        pfa_experience_config bad_cfg = make_config();
        bad_cfg.width = 0;
        CHECK(host.create_experience(bad_cfg) != PLF_OK && !host.experience().valid());
        CHECK(host.create_experience(make_config()) == PLF_OK);
        ple_surface none{};
        CHECK(host.surface_created(none) != PLF_OK && !host.experience().attached());
        CHECK(host.shutdown(50) == PLF_OK);
    }

    // Persistence: every truncation and byte corruption either loads valid data or
    // fails atomically, leaving the previous library intact.
    ContentLibrary lib;
    CHECK(lib.add("content://a/1", "Alpha", "video/mp4") == PLF_OK);
    CHECK(lib.add("content://a/2", "Beta line", "audio/mpeg") == PLF_OK);
    CHECK(lib.mark_opened("content://a/2") == PLF_OK);
    const std::string good = lib.serialize();
    ContentLibrary round;
    CHECK(round.deserialize(good) == PLF_OK && round.serialize() == good);
    CHECK(lib.add("file:///etc/passwd", "x", "text/plain") != PLF_OK);
    CHECK(lib.size() == 2);
    unsigned rejected = 0;
    for (size_t cut = 0; cut < good.size(); ++cut) {
        ContentLibrary t;
        CHECK(t.add("content://keep", "Keep", "image/png") == PLF_OK);
        const std::string before = t.serialize();
        if (t.deserialize(std::string_view(good).substr(0, cut)) != PLF_OK) {
            ++rejected;
            CHECK(t.serialize() == before);
        }
    }
    for (size_t i = 0; i < good.size(); ++i) {
        std::string m = good;
        m[i] = static_cast<char>(m[i] ^ 0x5A);
        ContentLibrary t;
        CHECK(t.add("content://keep", "Keep", "image/png") == PLF_OK);
        const std::string before = t.serialize();
        if (t.deserialize(m) != PLF_OK) { ++rejected; CHECK(t.serialize() == before); }
    }
    CHECK(rejected > 0);
    ContentLibrary full;
    for (size_t i = 0; i < ContentLibrary::kMaxEntries; ++i)
        CHECK(full.add("content://f/" + std::to_string(i), "t", "audio/x") == PLF_OK);
    CHECK(full.add("content://f/over", "t", "audio/x") != PLF_OK);
    CHECK(full.size() == ContentLibrary::kMaxEntries);

    // Thread safety: independent owner threads in parallel.
    std::atomic<int> failures{0};
    std::vector<std::thread> threads;
    for (int t = 0; t < 4; ++t) threads.emplace_back([&] { failures += host_worker(50); });
    for (auto& t : threads) t.join();
    CHECK(failures == 0);

    // Recovery under repeated injected faults stays bounded.
    RecoveryManager r;
    for (int i = 0; i < 10000; ++i) (void)r.report(Component::Frame, PLF_INTERNAL_ERROR);
    CHECK(r.safe_mode() && r.total_faults() == 10000 && r.diagnostics().size() < 4096);

    // Benchmarks (numbers printed; generous regression bounds).
    constexpr unsigned kBoot = 200;
    NativeApplicationHost host;
    const auto cfg = make_config();
    auto t0 = clock_type::now();
    for (unsigned i = 0; i < kBoot; ++i) {
        CHECK(host.bootstrap(adapter) == PLF_OK && host.create_experience(cfg) == PLF_OK);
        CHECK(host.shutdown(50) == PLF_OK);
    }
    const double boot_us = us_since(t0) / kBoot;
    CHECK(host.bootstrap(adapter) == PLF_OK && host.create_experience(cfg) == PLF_OK);
    ple_surface s{};
    s.struct_size = sizeof(s); s.width = 320; s.height = 180; s.generation = 1; s.native_surface = &state;
    CHECK(host.surface_created(s) == PLF_OK);
    constexpr unsigned kFrames = 300;
    t0 = clock_type::now();
    for (unsigned i = 0; i < kFrames; ++i) {
        pxc_frame f{};
        CHECK(host.experience().render(16666667ull * (i + 1), f) == PLF_OK);
    }
    const double frame_us = us_since(t0) / kFrames;
    CHECK(host.shutdown(50) == PLF_OK);
    t0 = clock_type::now();
    for (int i = 0; i < 1000; ++i) { ContentLibrary l; CHECK(l.deserialize(good) == PLF_OK); }
    const double load_us = us_since(t0) / 1000;
    std::printf("BENCH boot+experience+shutdown=%.1f us, frame=%.1f us (budget 16667), library_load=%.2f us\n",
                boot_us, frame_us, load_us);
    CHECK(boot_us < 50000 && frame_us < 16667 && load_us < 1000);
    std::puts("POSTLAIN foundation qualification PASS");
    return 0;
}
