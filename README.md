# POSTLAIN | Core + Platform + Experience + Framework + Product

Current scope: Core static libraries (`Foundation`, `Controller`, `Platform Runtime`), Experience Engine (`Kernel`, `Technology Bridge`, `Composition Runtime`), 33 Framework domains, **Android Product (`product/android/`, 1.0.154)**, **Windows dev target (`product/windows/`)**, and **Windows Creator diagnostic (`tools/windows_creator/`)**. Canonical UX/UI source of truth: [POSTLAIN_UX_UI_FOUNDATION.md](docs/ux/POSTLAIN_UX_UI_FOUNDATION.md). See [IMPLEMENTATION_TRACKER.md](product/IMPLEMENTATION_TRACKER.md) for current verification status.

## Platform Runtime 1.0 (Android-first)

The opt-in `postlain_platform_runtime` static library provides a C99 ABI Host over Controller 1.6, generation-tagged capability/permission observations, direct synchronous event dispatch, checked lifecycle, resource advisory and explicit Foundation-budget bridge, small on-demand metrics counters, a borrowed C++ facade, and an NDK Android adapter for read-only OS/CPU/RAM information. GPU/driver/permission/thermal capabilities must be supplied through a real authorized host; nothing is guessed. No threads or monitoring loop are created by Platform itself.

See [Platform architecture and limits](platform/docs/PLATFORM_RUNTIME_ARCHITECTURE.md). Build the full CMake project and CTest suite; the Platform-specific tests are part of BUILD_TESTING.

**Platform v1 source qualification:** [GitHub Actions #47288547084](https://github.com/postlainmusic/postlain_launcher/actions/runs/47288547084) on `88d09c1`, **9/9 jobs PASS**, native **22/22 CTests** on Linux plus Windows/macOS tests, ASan/UBSan, TSan, Android/iOS ARM64 static cross-builds and repository governance. Android device execution, production host adapters, 72-hour soak and p99 performance targets are **NOT VERIFIED**. The original 20-phase plan is not claimed complete. Platform Runtime is a new independent target, not a replacement for the two existing cores. Other OS adapters and Android application/JNI integration are not yet implemented. Physical device qualification is separate.


## Foundation ABI

- ABI 1.0: frozen C99 function table, legacy synchronous events, config strings, borrowed services and task FIFO.
- ABI 1.1: tracked task IDs/status/result, pending cancellation, typed-event schema validation and config erase.
- ABI 1.2: typed bool/int64/float64 config values, versioned service registration and outstanding-loan protection, cooperative task-cancellation requests, quiescent unsubscribe and logger clear.
- ABI 1.3: opt-in bounded 1–16-worker execution with default one-worker FIFO preserved, stable queued priority 0–3, non-cancelling timed waits and runtime snapshots. No hidden adaptive threads or telemetry.
- ABI table is append-only. `plf_get_api(1,0)`, `plf_get_api(1,1)` and `plf_get_api(1,2)` advertise exact prior sizes. New consumers check both minor and `struct_size`.
- Foundation owns generic portable mechanisms; Controller decisions live in `postlain_controller`. SDK is header-only and only calls the public C ABI.

## Build / qualification

```sh
cmake -S . -B out/core -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build out/core --parallel
ctest --test-dir out/core --output-on-failure
python3 -m unittest discover -s tests/engineering_quality -v
python3 tools/automation/dependency_guard.py --repo . --json
python3 tools/automation/repository_intelligence.py --repo . --all --json
```

Callback user data, service objects and buffer pointers are explicitly owned by the caller; callbacks can reenter nonblocking APIs. A task must cooperate with cancellation. Borrowed service tokens prevent versioned unregister but do not own underlying memory. Context destruction and in-flight operations still require externally serialized shutdown. Do not destroy from callbacks. No storage persistence, telemetry, hidden network, OS privilege or device-specific code is included.

**Foundation ABI 1.3: engineering upgrade qualified 100% for the accepted scope.** [GitHub Actions #47193071112](https://github.com/postlainmusic/postlain_launcher/actions/runs/47193071112) tested commit `9a4c80e1c8f8f204127aaf85d8689460dca92ac0` (implementation commit `b9f20f11b69efa45d6bcd9389aec06037f626e4f`). **9/9 jobs PASS**: GCC and Clang on Linux, Windows MSVC, macOS AppleClang, Android ARM64 NDK and iOS ARM64 static cross-compilation, ASan/UBSan, TSan and offline repository/dependency checks. GCC/Clang each passed 7/7 CTests and the 15-repeat concurrency regression gate. ABI 1.0–1.2 table views retain their frozen sizes, while ABI 1.3 adds the opt-in scheduling and observability interface. No-op rebuild samples on CI runners: **GCC 0.004539 seconds**, **Clang 0.007999 seconds**; single samples, not a speed-up claim. More workers do not necessarily improve all workloads: benchmark against real workloads before selecting a configured worker count.

**DEVICE NOT TESTED:** physical Android/iOS devices and runtime deployment are separate validation stages, excluded from engineering 100% per project rules. Cross-compilation is not device execution. Source-level ABI/CI validation does not establish binary parity across all platforms or claim zero bugs. The qualification workflow was intentionally temporary and removed after this successful run. See ADRs and PLOG; consult `docs/rules/AGENT_RULES.md`, `docs/rules/PROJECT_RULES.md` and component rules.

### Runtime resource policy

Foundation contexts do not start worker threads until tasks arrive. A burst can grow the pool up to its configured cap; idle threads retire after a 750ms grace period, and later tasks restart them. Live-worker counts are available through the existing `runtime_stats` ABI 1.3 field. Workers block on a condition variable instead of spinning. There is no dynamic platform-level CPU affinity or system temperature control: Controllers select capacity/policy, Foundation only executes bounded work. The direct C ABI and existing bounded deque/allocator remain in place; dedicated memory pools require measured benefit before inclusion.

### On-demand runtime qualification (2026-12-04)

[GitHub Actions #47196005787](https://github.com/postlainmusic/postlain_launcher/actions/runs/47196005787), tested source commit `c08c1075b4b1d74b13109a01abb1bd319c92d61d`: **10/10 jobs PASS**. GCC/Clang each 7/7 native CTests plus 15-repeat regressions; MSVC, AppleClang, ASan/UBSan, TSan, Android/iOS ARM64 cross-build, offline intelligence and same-runner frozen ABI 1.3 differential measurement also passed. No-op build: GCC 0.004351s, Clang 0.006222s (runner samples).

| Same Ubuntu runner; single sample | Eager ABI 1.3 baseline | Lazy adaptive build |
|---|---:|---:|
| 1,200 empty contexts create/destroy | 256.535ms | 0.215ms |
| Process threads at idle (including main) | 5 | 1 |
| Resident memory after cold test | 3,996 KiB | 3,640 KiB |
| 16,384 warm no-op tasks | 9.130ms | 11.157ms |
| Process CPU consumed while idle 1,200ms | 0.033ms | 0.031ms |

**Tradeoff, not a universal speed win:** cold context cost and idle thread count improve, while this tiny-task throughput microbenchmark is about 22% slower. Values are one run, not robust universal device figures. CPU-idle benefit was not established, since both implementations already park workers. Do not claim a throughput uplift, battery gain or optimal task scheduling without workload-specific profiling. Dedicated memory pools were not added, because no allocation/reuse benchmark justified them.

## Invisible Core ABI 1.4–1.6 qualification (2026-12-04)

The portable Foundation retains the two independent build libraries (Foundation + Controllers), append-only ABI 1.0–1.6 views and legacy one-worker FIFO by default. These new capabilities are **optional**:

- **Ultra-light:** Context worker slots and threads allocate lazily. Live workers retire after idle. Controllers may explicitly release all retired worker slots and the empty queue via ABI 1.5 `runtime_trim`, without discarding config, services, or unreleased task results. This is not an automatic process-wide RAM vacuum.
- **Ultra-fast:** C++20 transparent hash maps avoid temporary `std::string` allocations on long-key config/service lookups, and synchronous events use four inline callback snapshot entries before allocating overflow storage. ABI 1.6 provides a separately owned, fixed-capacity scratch arena for caller-selected temporary allocations and fast reset; the legacy malloc/free API is unchanged.
- **Adaptive:** ABI 1.4 permits controllers to opt into worker ceilings (up to the context's original limit), bounded pending/tracked task budgets, idle delay range, priority fairness and low-overhead metrics when explicitly enabled. Runtime stays portable and does **not** govern OS CPU scheduling, battery or thermals.
- **Lifecycle & reliability:** Optional on-demand state snapshot, runtime statistics, nonpreemptive cancellation, worker retirement safe-join handoff, 20-cycle worker retirement regression, 30-cycle explicit trim regression, six-producer contention, event spill with throwing callbacks, randomized long-key configuration model tests, and independent aligned arena tests. No background observability thread or network call.

**Qualification:** [GitHub Actions run #47201581281](https://github.com/postlainmusic/postlain_launcher/actions/runs/47201581281), source commit `82e4668138f1f19851e046d1f9829d2cfd9a9ad4`, **10/10 jobs PASS**. Linux GCC/Clang each passed **11/11 CTests** and repeated the suite 15 times; Windows MSVC and macOS AppleClang native CTests passed, Android and iOS ARM64 static cross-builds succeeded, and ASan/UBSan, TSan, dependency/repository checks and differential benchmark passed. Linux no-op rebuild samples: GCC 0.006877s, Clang 0.006125s.

**Single-sample differential benchmark on the same Ubuntu runner** (frozen lazy ABI 1.3 `b30afa4` vs ABI 1.6, not generalizable to devices):

| Workload | Frozen ABI 1.3 | Invisible Core ABI 1.6 |
|---|---:|---:|
| Create/destroy 1,200 empty contexts | 0.148ms | 0.142ms |
| Idle process threads, including main | 1 | 1 |
| Resident process memory after cold test | 3,772 KiB | 3,744 KiB |
| 50,000 long-key config/service lookup pairs | 2.612ms | 2.139ms |
| 10,000 one-listener event publishes | 0.497ms | 0.494ms |
| 16,384 warmed no-op tasks | 6.035ms | 6.317ms |
| 262,144 allocations of 80 bytes | `malloc/free` in ABI 1.6: 2.519ms | Explicit reusable arena: 0.700ms |

The arena and `malloc/free` timings compare **different ownership/lifetime semantics**, not drop-in interchangeable operations. The microtask sample is **about 4.7% slower**, so the master-plan requirement of a **verified steady-state scheduler throughput improvement is not met**. One-sample improvements are not proof of universal benefit. Automatic memory compaction, topology-aware scheduling, measured contention optimization, production workload profiling, coverage-guided fuzzing and deterministic thread/allocation fault injection have **not** been fully demonstrated. Cross-compilation does not prove real-device behavior. **DEVICE NOT TESTED**, which is excluded from the engineering acceptance computation by project rules.

The 15-phase master plan is **not certified as 100% absolute**. See ADR 0009 for phase-by-phase evidence and deliberate exclusions. Only implemented and tested features are accepted; no universal “zero overhead” or “fastest possible” claim.

### Invisible scheduler fast-path tune (2026-12-04)

[GitHub Actions #47203814120](https://github.com/postlainmusic/postlain_launcher/actions/runs/47203814120) qualified source commit `40920d5687a8c5a3581dab594e9943fd82514bdf`, **10/10 jobs PASS**. All previously supported C ABIs remain unchanged (1.0–1.6). No Controller or product code changed. Default strict-priority queue now bypasses inactive fairness checks, the four submission entry points only track queue peak when adaptive idle policy is enabled, and the default fixed idle delay avoids unnecessary recalculation. No notification semantics were changed, preserving correctness for independent task waiters.

On the **same Ubuntu CI runner**, with identical code-based harness and warmed context, the *median of nine 4,096-task samples* improved from **2.963ms** (accepted ABI 1.6 baseline `82e4668138f1f19851e046d1f9829d2cfd9a9ad4`) to **2.803ms** (tuned build), about **5.4% less time** for this no-op task workload. One 16,384-task sample also improved 13.473ms to 12.668ms. Results can vary by runner, workload and repetition; they are not a universal throughput or battery claim. Idling uses zero threads after retirement, and does not spin.

The broader master plan is still **not proven 100% absolute**: realistic Controller workloads, multi-producer lock-contention profiling, automatic memory compaction, coverage-guided fuzzing and deterministic thread/allocation fault injection remain unverified. Those are separate engineering proof gates, not device-validation requirements. Physical devices **NOT TESTED**, explicitly excluded by project rules.

## Autonomous Controller ABI 1.1 (engineering implementation; verification pending)

The Controller remains one C++20 static library with five specialists and no dedicated worker, polling loop, platform access or telemetry. Its C99 API retains the 1.0 prefix, appends selected dependency-closure activation, dependent-aware stop, supplied capability updates, on-demand Foundation snapshot, bounded-wait stop/checked destruction and Resource policy application. The Master creates a Foundation context with a lazy upper bound of 16 workers, initially limited to one. The selected budget can change the worker/queue ceilings inside this owned context; it never tunes an unrelated OS process.

New pure C99 interfaces:
- Capability assessments distinguish known unsupported/missing requirements from unknown bits, using externally observed hardware, OS, permission, runtime and generation fields.
- Policy offers fixed-point EWMA trend, hysteresis, cooldown, safety veto and explicit user precedence.
- Resource evaluates bounded CPU/memory/thermal/queue pressure into eligibility, priority, worker and pending-task budgets.
- Lifecycle offers an iterative full/selected dependency planner and event-driven retry/backoff/circuit-breaker decisions.
- Master `reconcile` deduplicates event generations, maintains only tiny adaptive state, optionally applies eligible changes through Foundation ABI 1.4 and otherwise remains dormant.

These interfaces **do not** discover hardware, grant permissions, implement process isolation, create a background monitor, interrupt a stuck callback or automatically retry without an external event. Module callbacks and userdata are borrowed; Controller mutations and destruction remain externally serialized. Checked shutdown bounds Foundation idle waits, not arbitrary callback duration. Resource inputs are advisory and must come from truthful adapters.

CMake now includes Controller C/C++ tests for ABI, selected ordering, adaptive decisions, runtime snapshots, deep graph traversal and a 100,000-iteration reproducible property smoke test. Set `-DPOSTLAIN_CONTROLLER_BENCHMARK=ON` to build the measurement-only benchmark; it is not part of a normal production build. **This change has no recorded build/CTest/sanitizer/CI/cross-toolchain or measured idle-latency evidence yet**; do not promote this source implementation to a 100% qualification claim until those gates actually run. The repository deliberately has no GitHub Actions workflow. DEVICE NOT TESTED.

**Deferred cleanup safety:** A failed shutdown or non-quiescent rollback keeps the Controller and borrowed callback userdata alive for a later cleanup attempt. `destroy_checked` preserves the pointer when cleanup is unresolved. Legacy void `destroy` cannot communicate the error and conservatively refuses unsafe destruction; consumers requiring explicit recovery must use the checked API. No claim is made that arbitrary user callbacks can be forcibly interrupted.

## Controller ABI 1.2 lifecycle hardening (qualification pending)

The existing Controller ABI 1.0/1.1 prefix is unchanged. ABI 1.2 appends explicit `suspend_one`, `resume_one`, and externally triggered `recover_one` entrypoints. Module descriptor contract 1.1 appends optional suspend/resume callbacks; descriptors with the original v1.0 prefix size remain accepted, with no reading beyond their advertised size. Unlike stop/shutdown, suspend retains initialization; resume calls only the resume callback in dependency order. No implicit timers or worker threads are introduced.

Master preserves active module ownership when stop, quiescence or shutdown fails and never duplicates a previously successful stop. Live capability revocation publishes the effective mask first, then stops affected providers and required dependents, leaving optional consumers untouched. If stop fails, the accurate reduced mask remains visible and the same update can be replayed to retry containment; uncooperative work cannot be forcibly preempted. Resource decisions denied by policy or capability downgrade the Controller-owned Foundation concurrency to a conservative single-worker/single-pending budget rather than keeping a stale larger budget. No claim is made for control over unrelated OS processes, privileged GPU/thermal policy, or arbitrary callback preemption. The Controller is externally serialized by its caller.

**Evidence remains qualification-specific**. Passing a finite CTest suite does not demonstrate every possible concurrency/fault interleaving, 24-hour endurance, platform runtime, or an absolute 10/10 maturity rating. Physical-device test status must be reported separately.

## Controller ABI 1.3: observed capabilities and selective graph cache (qualification pending)

The append-only Master API now accepts an **externally supplied generation-tagged capability snapshot** and supports on-demand readback. Effective capabilities are the intersection of known bits, hardware, OS support, granted permissions and runtime availability. Unknown permissions never imply access. Stale generations and contradictory snapshots for the same generation are rejected, while replaying an identical observation can retry an incomplete safe shutdown. Legacy raw-mask updates clear the observed-provenance record. No OS probe, notification thread or polling loop is added.

A required-only reverse dependency index is allocated lazily on selective stop/suspend and reused until registry mutation. Optional consumers are not forcibly stopped when optional providers disappear. Index caching avoids reconstructing the full graph for every lifecycle transition; time/memory tradeoffs should be measured separately, not assumed. No user callback is interrupted or executed while holding an index lock.

All qualifications must be attached to the exact resulting source commit; passing an earlier commit does not certify later ABI 1.3 changes. DEVICE NOT TESTED.

## Optional extended Resource Controller hints (qualification pending)

The legacy Controller budget ABI remains unchanged. A separate C99 pure function accepts caller-provided GPU, I/O, energy and latency pressure values (0..1000) in addition to CPU/RAM/thermal/queue. Its decisions are **advisory**: limit only Controller-owned Foundation workers and queue admission, prioritize latency when thermal/energy policy allows, and report reason flags. No GPU scheduling, disk shaping, battery sensor reads, Android root, or real energy savings are implied without platform adapters and measurements. The extension adds no dedicated threads, polling or required dependencies.

## Autonomous Controller qualification, 2026-12-04

Final source commit [`337711e8`](https://github.com/postlainmusic/postlain_launcher/commit/337711e8dbe8d34224cf0bfbea3c8e52e9cf1d00) passed [GitHub Actions run #47272837719](https://github.com/postlainmusic/postlain_launcher/actions/runs/47272837719): **9/9 jobs PASS**. Ubuntu GCC and Clang compiled Release and passed all **16/16 CTests**, each repeated three times; macOS AppleClang and Windows MSVC native builds/tests, ASan/UBSan and TSan instrumentation, Android ARM64 NDK and iOS ARM64 static cross-builds, and offline repository intelligence (11 tests, dependency guard and changed-file checks) passed. The added Controller CTest includes 10,000 activate/suspend/resume/stop cycles and 100,000 event-driven reconciliation operations. GitHub Actions workflows were temporary and subsequently removed. Cache was configured; GCC ccache reported 56/93 hits (60.22%) on this source commit.

CI microbenchmark on the GCC runner, median of nine batches, ns/decision: capability 1.9; policy 3.0; budget 10.9; indexed lookup 9.8; snapshot 9.4; cached reconcile 9.5; fresh reconcile 45.9. These are loop-average batch measurements, **not p99 latency**, actual device results or a proved improvement compared with a matching baseline. Do not extrapolate to battery, real workload or platform FPS.

**Engineering status:** The implemented features above are qualified by the reported CI gates, but the prior 10/10 architecture goal is **not certified in full**. Controller still requires caller-side synchronization; independent module activation is not parallelized; platform adapters supply capability/resource observations; arbitrary blocking/throwing callbacks cannot be preempted; exhaustive fault injection, representative producer contention, p99 proof and 24h soak are not complete. Source cross-compilation is not device execution. **DEVICE NOT TESTED**. The original broad 10/10 aspiration cannot truthfully be reduced to a 16-test success count.

## Controller ABI 1.4: bounded selective teardown

Master adds append-only `stop_one_for(id, timeout_ms)` alongside the unchanged legacy blocking `stop_one`. The selective dependency-ordered stop honors one monotonic deadline across Foundation quiescence waits. A timeout leaves module state and borrowed userdata intact so the caller may retry; an arbitrary user callback remains non-preemptible. New native fault injection tests cover throwing initialize/start, failed stop/shutdown/suspend/resume, reentrancy denial, and a Foundation worker intentionally held busy across a zero-deadline stop. The source-specific CI qualification is required before claiming acceptance.

## Controller operation admission hardening

The existing 1.4 ABI layout is unchanged. Public Controller C entrypoints now share a per-instance atomic, nonblocking admission gate. Racing mutation or snapshot/state query returns `PLF_INVALID_STATE` rather than reading mutable vectors or registry maps without synchronization. `registered_count` uses an atomic snapshot. The gate never sleeps, spins, starts a worker, or holds a mutex during module callbacks; internal composed operations reuse their outer admission. Checked destruction retains its retryable handle on failure; consumers **must still coordinate pointer and borrowed callback userdata lifetime**, especially when freeing a controller. This adds fail-fast arbitration, not concurrent parallel callback execution or cross-process isolation. A real two-thread callback-blocking regression runs under the native and sanitizer test suites.

### Advisory p99 measurement

The opt-in Controller benchmark now samples 50,000 individual calls for policy, indexed lookup, snapshot and fresh reconcile, reports p50/p99/max nanoseconds, and explicitly includes measurement-clock overhead. Shared CI runner tails are **not guaranteed real-time bounds**, mobile performance, or proofs of the fastest possible implementation. This is measurement evidence, not a strict threshold gate.

## Controller ABI 1.5: opt-in dependency-aware parallel activation

The existing ABI 1.0–1.4 prefix and default sequential `activate_all` remain unchanged. The append-only `activate_all_parallel(max_parallelism)` operation groups independent registered modules by validated topological dependency depth, dispatches same-level initialization/start to **Foundation's already-existing tracked task workers**, waits for all callbacks to finish before publishing module state, then advances to the next level. Concurrency is capped by the caller-supplied maximum AND the **already-applied** Foundation worker and queue budget. With the default one-worker budget, parallel API deliberately falls back to serial activation. It never creates a separate permanent Controller thread and is never enabled implicitly. Caller explicitly opts in and guarantees independent callbacks and borrowed userdata are safe to execute concurrently.

If any start/initialization fails, all submitted jobs are awaited and partially initialized failures are shutdown after quiescence; newly activated siblings are rolled back without stopping modules that were active before the transaction. As with serial lifecycle, arbitrary uncooperative user callbacks and their own Foundation tasks cannot be preempted. The new native test checks actual overlapping callbacks, strict prerequisite-first ordering, idempotence and safe rollback. Qualification needs a source-specific multi-platform CI run; this is not proof of performance improvements for every workload.

The parallel fault regression also injects a failed shutdown after a failed startup. Checked destruction retries the failed module's shutdown while retaining previously successful callback userdata until they are safely stopped; initial cleanup failure never frees the Controller early.

## Latest Controller ABI 1.5 qualification and remaining acceptance gates (2026-12-04)

Source commit [`64c97504`](https://github.com/postlainmusic/postlain_launcher/commit/64c97504a00f0c103c1b4a2b6275db82256d0012) qualified by [temporary GitHub Actions #47276235274](https://github.com/postlainmusic/postlain_launcher/actions/runs/47276235274): **9/9 jobs PASS**. Linux GCC/Clang Release **18/18 CTests**, repeated 3 times, native Windows MSVC/macOS AppleClang tests, ASan/UBSan, TSan, Android/iOS ARM64 static cross-build and offline architecture/dependency checks all PASS. Deterministic fault injection includes six lifecycle phases, parallel start-failure + shutdown-failure retry, and blocked worker timeout with safe ownership retention. GCC sampled 50k single-call p99: policy 30ns, registry 31ns, snapshot 31ns, fresh reconciliation 80ns; measurement-clock overhead and CI scheduling included, **not hard realtime guarantees**. GCC ccache 142/195 hits (72.82%); hit rate alone does not prove reduced build time. **DEVICE NOT TESTED.** No claim of 24-hour soak, device adapters, fully automated recovery or universal 10/10: these remain qualification/architecture gaps. The workflow was temporary and is removed after qualification.

Portability boundary: platform-specific capabilities/permissions/thermal information must be supplied truthfully by a host adapter. Parallel activation is an explicit choice and requires callback thread safety; resource decisions cannot govern unrelated OS workloads. Further acceptance requires representative workload and long-duration testing, allocation/concurrency failure campaigns, and native integration adapters where shipping products need them. Do not infer all-world 10/10 from the finite CI test set.

## Controller ABI 1.6: safe hot module registration/unregistration (qualification pending)

Controller now permits registering new modules while unrelated modules remain active. The append-only `unregister_module(id)` C API refuses to unload providers with still-registered required consumers, but permits optional consumers to stay active. Removal first builds a replacement registry, quiesces the Controller-owned Foundation runtime, stops the target module and only then swaps metadata and remaps stable surviving indices. Failed shutdown preserves ownership for an explicit retry; the original module remains discoverable. No unrelated module restarts, new permanent workers, platform privileges or ABI changes to Foundation. Tests cover active hot registration, dependency safety, optional retention, ID reuse and cleanup failure recovery. Source-specific CI is required before engineering acceptance; device NOT TESTED.

## Controller ABI 1.6 source qualification (2026-12-04)

Source commit `8b1007b67bb6bd0da5b26eb0aea4c135de4fe095` verified by [GitHub Actions #47276921915](https://github.com/postlainmusic/postlain_launcher/actions/runs/47276921915): **9/9 jobs PASS**. Ubuntu GCC and Clang Release **19/19 CTests PASS**, each repeated 3 times; native Windows MSVC/macOS AppleClang CTests, ASan/UBSan, TSan, Android/iOS ARM64 static cross-compilation, repository intelligence and dependency guard passed. Hot-module native C test passed with required/optional dependencies, live registration, removal, failed cleanup retry, safe ownership and re-registration checks. GCC p99 sampled per-call latency with clock overhead: policy 31ns, registry lookup 58ns, snapshot 40ns, fresh reconcile 138ns; these are runner measurements, not guarantees. GCC ccache 136/196 hits (69.39%). Physical devices NOT TESTED; prolonged 24-hour soak, complete platform adapters and representative load profiling remain unverified. Passing finite checks does not certify an absolute 10/10 architecture.

Temporary CI workflow definition was removed after source qualification; the run log remains linked above. No production workflow added.

## Android Intelligence v1 (on-demand KL7 diagnostics)

The standalone Android intelligence adapter adds public NDK Vulkan physical-device inspection and native process CPU/system memory sampling plus an Android SDK observation translator. The diagnostic KL7 v2 fixture uses a separate application ID, without reinstating Launcher or a permanent workflow. See platform/docs/PLATFORM_RUNTIME_ARCHITECTURE.md for measured-vs-policy-proxy distinctions. Android Intelligence source and KL7 v2 APK passed [10/10 qualification jobs](https://github.com/postlainmusic/postlain_launcher/actions/runs/47291364567), including 23/23 native CTests. [Download the verified GitHub Actions APK artifact](https://github.com/postlainmusic/postlain_launcher/actions/runs/47291364567/artifacts/15818899521). Physical KL7 v2 execution remains NOT TESTED, and real GPU load/energy efficiency are not established.

### Android Intelligence 1.1 feedback correction
KL7 v2 exposed a critical proxy-quality issue: synthetic benchmark CPU time was mistaken for an adaptive pressure sample and memory occupancy was treated as low-memory. The Android v3 diagnostic now measures CPU separately from the benchmark, uses explicit Android MemoryInfo.lowMemory/threshold to define a risk tier, normalizes process CPU time by the logical CPU count, and prints Controller policy flags. Platform ABI remains 1.0; [Native qualification 10/10 PASS](https://github.com/postlainmusic/postlain_launcher/actions/runs/47294308698), with [KL7 Adaptive v3 APK artifact](https://github.com/postlainmusic/postlain_launcher/actions/runs/47294308698/artifacts/15821906715) verified; physical device v3 test pending.

### Active Intelligence v1 (pending qualification)
`platform/active/` adds an independently versioned C99 one-shot workload observation interface for process CPU/RSS/optional procfs I/O deltas, strict provenance and fail-closed inputs; KL7 diagnostic v4 includes a bounded real CPU workload and optional Controller policy projection. No platform-wide GPU knobs, periodic agent, root or permanent build workflow. [CI 10/10 PASS](https://github.com/postlainmusic/postlain_launcher/actions/runs/47295906355). [Download Active KL7 v4 APK artifact](https://github.com/postlainmusic/postlain_launcher/actions/runs/47295906355/artifacts/15821063639). KL7 v4 physical device test pending.

### Active Intelligence v1.1 thermal safety
Added opt-in, caller-triggered admission for optional / interactive / critical workloads using fresh Android thermal status, low-memory and power saver. At Android thermal severity 3+, optional CPU diagnostics are deferred instead of exercised during severe heat; Core lifecycle remains permitted. This is an app-owned work gate, not OS governor, GPU boost, or global scheduler. [CI 10/10 PASS](https://github.com/postlainmusic/postlain_launcher/actions/runs/47297468969). [KL7 Thermal v5 APK artifact](https://github.com/postlainmusic/postlain_launcher/actions/runs/47297468969/artifacts/15821524594). Physical KL7 v5 test pending.

### KL7 performance diagnostic v6 (CI PASS)
The one-shot diagnostic now measures three paired warm-up/control-vs-Controller runs, reports per-run p50/p95/p99 with clock overhead baseline, uses process and current-thread CPU separately, and checks a fresh Android thermal/memory/power snapshot BEFORE every optional benchmark. Unknown/stale SDK state blocks optional workload. This is evidence collection, not a claim of increased FPS or fixed CPU governor. Existing Foundation/Controller unchanged. [CI run](https://github.com/postlainmusic/postlain_launcher/actions/runs/47299741510) 10/10 PASS; [v6 Android APK artifact](https://github.com/postlainmusic/postlain_launcher/actions/runs/47299741510/artifacts/15823557199). Physical KL7 v6 test pending.

### Deep Resource Intelligence v1.3 (pending qualification)
One-shot public Vulkan 1.0 4KiB copy/fence/timestamp diagnostic, explicit POSTLAIN-owned allocation accounting and process I/O throughput provenance; workload is subject to fresh Android thermal admission. This is neither global GPU load nor a production allocator instrumentation layer. [CI 10/10 PASS](https://github.com/postlainmusic/postlain_launcher/actions/runs/47301904382). [KL7 Deep v7 APK artifact](https://github.com/postlainmusic/postlain_launcher/actions/runs/47301904382/artifacts/15825145453). KL7 hardware execution pending.

### Platform Runtime Ultimate, caller-driven integration qualification
Implemented a separately versioned C99 **Ultimate orchestration** ABI with fresh thermal and memory admission, cooldown, owner-owned memory/epoch budget, lifecycle and callback exception accounting, plus actual heap payload tracking and bounded private cache I/O. [Ultimate CI #47307165974](https://github.com/postlainmusic/postlain_launcher/actions/runs/47307165974): 10/10 jobs and 27/27 CTests PASS, including 100,000-event synthetic host soak and Android ARM64 diagnostic APK. [v8 diagnostic artifact](https://github.com/postlainmusic/postlain_launcher/actions/runs/47307165974/artifacts/15826373364). **Not an Ultimate production release:** GPU rendering/compute, actual power, Android automatic event subscription, production non-Android adapters and long device endurance are missing. Review [explicit acceptance ledger](platform/docs/ULTIMATE_ACCEPTANCE.md).


### Ultimate native runtime integration, verified 2026-12-04
[Final source qualification run #47315363709](https://github.com/postlainmusic/postlain_launcher/actions/runs/47315363709): **10/10 jobs and 34/34 CTests PASS twice on GCC**, plus Clang, Windows/macOS, sanitizers, Android/iOS ARM64 static cross-build and Android ARM64 foreground diagnostic APK. [Ultimate Integration APK artifact](https://github.com/postlainmusic/postlain_launcher/actions/runs/47315363709/artifacts/15830746632) is for explicit, one-shot hardware diagnostics. Current implementation includes validated Vulkan 1.0 compute SPIR-V and actual GPU compute dispatch, 64x64 offscreen Vulkan render/draw/readback, public Android thermal/lifecycle event gateway, caller-supplied battery terminal electrical estimate, bounded managed heap work, per-callback wall/thread CPU timing, a 200k-event real-allocation/failure soak, conservative public Windows/Linux/macOS/Android/iOS host CPU/RAM metadata and C++20 SDK.

**This is not full production Ultimate acceptance:** actual compute/raster on KL7 requires real hardware execution; 72-hour device endurance, complete cross-OS capability adapters, on-screen swapchain FPS, verified per-module energy and security sandbox audits remain unproven. The old v8 physical-device report covers CPU, memory, I/O and Vulkan transfer only. See [precise acceptance ledger](platform/docs/ULTIMATE_ACCEPTANCE.md).
