# POSTLAIN | Current repository context

## 2026-12-23 | Owner-approved Android V1 direction & reconciliation
Canonical UX/UI source of truth is `docs/ux/POSTLAIN_UX_UI_FOUNDATION.md` and `docs/ux/UI_SEMANTIC_CONTRACT.md` (two persistent modes: **Console** with Recently Played rail + Library at rail end + Personal button; **Personal** daily launcher; Cinema/Music grouped in **Studio**). Historical 4-tab references in `DESIGN_LOCK.md` and `launcher-design.md` remain visual/ownership references only. Android V1 reaches 100% Quality Gate before full Windows V1. UI rendering remains Hybrid Odyssey (EE/Composition owns bounds, focus, state, Startup; Android Views/Canvas renders high-res UI/text/icons). Current Android source head is `1.0.154` (`b3d9703`). Owner authorized local/source implementation for: 1 Default/Free Theme token system, deep legal Android organic ribbon Gaming Overlay (no root/bypass), Media3/MediaCodec local Studio playback, backend D1/Pages extensions in `framework/ecosystem/backend/` (Social/Friends, Revocable Sharing, Continuity signaling), LAN-first PT-17 Continuity, and Android PT-19 Creator Intelligence. `PT-20` Commerce/POSTCOIN remains sandbox/simulation. Live Cloudflare deploy, secrets, and production migrations require separate owner approval.

## 2026-12-05 | Owner Product Layer preparation authorization
Owner explicitly reopened Product Layer development in the Product Layer full implementation directive and authorized phase 00 Preparation. This supersedes retired-shell prohibitions only for the newly approved Product Layer scope; phase 00 itself is preparation, not authorization to claim a finished shell or release. Preserve all protected archives, public ABI boundaries, Android-first order, Experience Engine rendering ownership, offline-first behavior and provider/security/release gates. No live payments, production Cloudflare mutation or new permanent workflow. Historical blueprints at 7b9d831871b740e8ac2c9b20d046837917df9ef4 are design references subordinate to current architecture. Framework source mapping (111+75) is not functional acceptance. Qualification evidence must remain separate from source coverage; unresolved engineering gates remain open.


## 2026-12-05 09:12 | Owner Windows diagnostic exception
Android remains the primary development target. Occasional Windows diagnostic builds and tests may run in parallel on GitHub when the owner has a PC, including existing Framework source despite the source-first schedule. This is diagnostic-only, not a release or source-completion waiver. Preserve all BLOCKED provider/security/release gates, no product shell, no permanent workflow, no production service mutation. Report physical Windows results separately; owner runs the portable executable locally. All engineering changes remain in GitHub.

2026-12-05 owner scope expansion: Groups 1 and 2 POSTLAIN Framework source authorized; build/test/CI temporarily deferred until both are implemented. See `docs/framework/ARCHITECTURE.md` and `docs/framework/MASTER_PROGRESS.md`. Existing 6-core measured qualifications do not extend to new Framework. Historical product blueprint source revision `7b9d831871b740e8ac2c9b20d046837917df9ef4`; new directive supersedes old retired-scope language only for Framework components, not app shell/live services.


Owner-approved scope: three Core infrastructure libraries plus separately compiled Experience Engine Architecture & Contracts, Experience Kernel, Adaptive Technology Bridge and owner-authorized source implementation for EE stages 04–12 (2026-12-05). Historical Launcher/product blueprints remain in Git history, not active instructions.

## Read first
1. `docs/rules/AGENT_RULES.md` and `docs/rules/PROJECT_RULES.md`.
2. Root `PHD.md`, then local `PHD.md` and `*_RULES.md` for the changed component.
3. Actual root/component `CMakeLists.txt`, the public C ABI/contract headers and relevant implementation before editing.
4. `platform/PHD.md`, `foundation/PHD.md`, `controllers/PHD.md`, `experience/PHD.md`, and ADRs 0011–0022 for current maps.

## Source-of-truth and verification
Foundation schedules; Controller decides; Platform Runtime bridges host/OS observations; EE owns a bounded Experience Kernel with shared host-monotonic timeline, revisioned state, deterministic routed input and lifecycle, borrowing Platform. The Technology Bridge above EE owns Vulkan/swapchain/presentation including RGBA8 staging, AAudio output and app-owned NativeActivity input. The Composition Runtime above Bridge implements bounded scene graph, layout/composition, input/focus, timeline animation, visual material tokens, procedural sound, haptic callbacks, adaptive quality, C++ SDK and evidence-based qualification snapshots. Dependencies flow EE -> Platform -> Controller -> Foundation via public interfaces. The module descriptor and header-only C++ SDK support these targets; they are not additional runtime cores.

The native targets and *registered* CTest counts below are derived from CMake, not observed test PASS results. Stages 04–12 have source implementations and integrated host + Android build qualification; full product-grade graphics/text/device-soak coverage remains unverified; Owner-authorized Peak improvement now adds an OPT-IN Vulkan 1.0 instanced graphics scene pipeline for supported flat/gradient rectangles (and real GPU timestamp queries), plus strict fallback to CPU for unsupported material/text content. The instanced Vulkan graphics path was physically measured in v11, with real GPU frame timestamps. Device-wide general compositor coverage is still unproven. Platform tests may be host, mock, cross-compile, or hardware-dependent; consult actual run evidence. Android adapter is first; do not claim unverified platforms, device behavior, GPU control, or CI execution.

Run `python3 tools/automation/repository_intelligence.py --repo . --all --json` after engineering changes. A nonzero exit means a documentation/source governance failure. `--sync-docs` explicitly refreshes generated facts/inventories but never rewrites human-authored descriptions. Check in synchronized documents with code. Also run applicable builds, CTest and ABI consumers, separately.

Protected archives: `assets/`, `feedback/`, `driver_build_only/`, `docs/guides/`, `VISION.md`. Owner explicitly authorized implementation of EE stages 04–12 without additional requested testing in this turn. KL7 v10 had 21.84 FPS active loop, CPU composition P95 59.25ms, 8 audio underruns. KL7 v11 physically established 59.528 FPS, Vulkan GPU P95 4.284307ms, composition P95 0.216846ms, 6 AAudio underflows, and abnormal input P95 1.426s. v12 fixes audio producer input-stage isolation and Visual dirty benchmark, builds all 46/46 CTests and Android arm64 successfully in run 47418445173; Physical report now received; see latest evidence below. No end-user Launcher or production release APK is claimed; qualification API is instrumentation, not a completed physical benchmark.


<!-- POSTLAIN-FACTS:START -->
<!-- Generated from CMake and public ABI headers; not CI results. -->
- Active native libraries: `postlain_foundation`, `postlain_controller`, `postlain_platform_runtime`, `postlain_experience`, `postlain_technology_bridge`, `postlain_composition_runtime`, `postlain_framework_application`, `postlain_framework_information`, `postlain_framework_resource`, `postlain_framework_settings`, `postlain_framework_navigation`, `postlain_framework_ui`, `postlain_framework_reliability`, `postlain_framework_activity`, `postlain_framework_module`, `postlain_framework_data`, `postlain_framework_localization`, `postlain_framework_interaction`, `postlain_framework_sensory`, `postlain_framework_design`, `postlain_framework_adaptive`, `postlain_framework_accessibility`, `postlain_framework_integration`, `postlain_framework_developer`, `postlain_framework_reference`, `postlain_framework_ecosystem`, `postlain_framework_ecosystem_local`, `postlain_framework_ecosystem_trust`, `postlain_framework_ecosystem_distribution`, `postlain_framework_ecosystem_social`, `postlain_framework_ecosystem_governance`, `postlain_framework_ecosystem_orchestration`, `postlain_framework_ecosystem_identity`
- Foundation ABI: 1.6
- Controller ABI: 1.6
- Module contract ABI: 1.1
- Platform ABI: 1.0
- Experience ABI: 1.1
- Technology Bridge ABI: 1.3
- Composition ABI: 1.3
- Application ABI: 1.2
- Information ABI: 1.2
- Resource ABI: 1.2
- Settings ABI: 1.2
- Navigation ABI: 1.1
- UI ABI: 1.1
- Reliability ABI: 1.1
- Activity ABI: 1.0
- Module Framework ABI: 1.1
- Data ABI: 1.1
- Localization ABI: 1.0
- Interaction ABI: 1.2
- Sensory ABI: 1.1
- Design ABI: 1.1
- Adaptive ABI: 1.1
- Accessibility ABI: 1.1
- Integration ABI: 1.1
- Developer ABI: 1.0
- Ecosystem ABI: 1.1
- Ecosystem Local ABI: 1.1
- Ecosystem Trust ABI: 1.0
- Ecosystem Distribution ABI: 2.0
- Ecosystem Social ABI: 1.0
- Ecosystem Governance ABI: 1.0
- Ecosystem Orchestration ABI: 1.0
- Ecosystem Identity ABI: 1.0
- Foundation CTest registrations: 10
- Controllers CTest registrations: 9
- Platform CTest registrations: 19
- Experience CTest registrations: 8
- Framework CTest registrations: 33
- Total CTest registrations: 79
<!-- POSTLAIN-FACTS:END -->

## Latest physical-device evidence

Owner-supplied physical KL7 report received 2026-12-05: Android 34, MT6789, Mali-G57 MC2 Vulkan 1.1.177, EE diagnostic schema v2 (APK version not embedded in report; consistent with v12 fixes). Overall PASS, stages 1–12 PASS, 455 measured gates passed, 0 failed/unmeasured. 640x360 swapchain, 11 images; 180/180 real GPU-instanced presents, 0 failed/software frames, 59.231 app-loop FPS at target 60, GPU P95 4.478154 ms, composition P95 0.775154 ms, workload P95 5.036538 ms. 170 actual Android input events, 0 rejected/dropped, queue P95 0.570231 ms (not touch-to-photon). AAudio 600 ms, 18176 played frames, 0 underruns/producer errors. Dirty visual CPU fallback P95 23.348 ms (8 samples); complex UTF-8 shaping absent. Integrated frame P95 4.793 ms (16 samples), owned CPU bytes 1193928, 0 experience faults; lifecycle recovery 98.493538 ms, not driver loss. Adaptive 16 samples, 0 over budget; thermal severity 0 throughout. Platform native baseline PASS, Controller P95 616–923 ns, idle workers 0, real GPU transfer/compute/raster verified, unified coordinator 3 ticks/10 successes/0 failures/2 deferrals; Android events 27/0 rejected. GPU utilization/frequency/energy unknown; battery terminal estimates not app/GPU watts. No 90/120 FPS, long soak, full compositor, physical haptic motor or product release qualification claimed.

## Framework source-first implementation status
2026-12-05: Application and Information C99 ABI/C++20 sources introduced under `framework/`; new CMake targets (source only), build/test/CI deferred under owner mandate. Tracker `docs/framework/MASTER_PROGRESS.md` distinguishes IMPLEMENTED source from VERIFIED/ACCEPTED. Group 1 and Group 2 not complete; existing 46 prior tests do not cover new source.

2026-12-05 Resource source: `postlain_framework_resource` RAM-only bounded asset cache/leases/pressure trim now registered as an additional independent target; not built or tested; no GPU/disk streaming support claimed.

Settings and Navigation Framework source registered 2026-12-05. Scoped settings use Information backing; route history/focus stays presentation-agnostic. All new sources unbuilt/untested; progress 19/111 Group 1 items IMPLEMENTED, 0/75 Group 2.

UI Framework first source: keyed UI tree reconciliation wraps existing Composition Runtime; does not render independently. Group 1 implemented checklist lines 20/111, Group 2 0/75; no new build/CI/test.

Application Framework ABI 1.1 and Reliability source added 2026-12-05, directly reusing existing Platform capability/Controller recovery decisions; build/test/CI still deferred. Group 1 checklist source IMPLEMENTED 24/111; Group 2 0/75.

Activity/session source 2026-12-05: C99 ABI on app-owned activity stack and Controller-mediated module transitions. Group 1 source tasks 29/111, Group 2 0/75; no build/test/CI.

Source 2026-12-05 Module Framework frontend uses existing Module C contract and delegates Controller decisions. Group 1 source tasks IMPLEMENTED 34/111; Group 2 0/75; no build/test/CI.

2026-12-05 Framework Data/Localization source added: scoped host-callback durability and bounded UTF-8 offline language registry; not qualified, not secure storage/complex shaping. 31/111 source-marked, Group 2 0/75.

2026-12-05 Group 1 source: Interaction, Sensory and Design adapters wrap existing Composition, no new renderer/audio/input queues. Source-only, 41/111 marked IMPLEMENTED, Group 2 0/75, no build/test/CI.

2026-12-05 Adaptive/Accessibility/Integration native source committed, 17 independent Framework targets; 51/111 Group 1 source-marked, Group 2 0/75, no build/test/CI.

UI ABI 1.1 declared/implemented native layout, optional root-list virtualization, scene material/font/texture and semantic delegation. Source-only state 58/111, Group 2 0/75, no build/CTest/CI.

2026-12-05 Information/Settings append-only ABI 1.1: deterministic typed state snapshot import/export, settings guarded writes, revision-checked undo and preview. Source-only 62/111, Group 2 0/75.

Resource ABI 1.1 added caller-approved chunk streaming, Foundation task async loading and byte-identical shared buffers. No new thread. Source 68/111 marked, no build/test.

2026-12-05 Navigation ABI 1.1 source: route state export/import, viewport edge-push and existing Composition focus/motion. CMake links Navigation -> Composition. Source-only 71/111.

Application ABI 1.2 source owns actual Experience Kernel/Composition per app, borrowing Platform host and maintaining safe lifecycle. Source Group1 74/111, no build/tests/CI.

2026-12-05 real Android native Framework Java adapters for scoped file intents/permissions/lifecycle, Android ICU/BiDi/Paint, virtual accessibility node provider and Keystore encrypted data; source-only, not compiled/attached/qualified. Group1 tracker 82/111.

2026-12-05 Reliability and Interaction ABI1.1 source: privacy-tagged diagnostic ring, Controller circuit-backed safe mode, authorized registry fault injection, timestamped input dispatch latency/debounce. Source-only 89/111.

Design/Sensory ABI1.1 and Android AudioManager focus source committed; first-party immutable brand ID and Composition primitives, sound/haptic focus gates. Group1 source 94/111; CI/test not run.

Module Framework ABI1.1 source exposes actual version/kind and Controller-delegated essential/lazy activation, safe stop/unregister; Group1 97/111 marked, no build/test.

Source audit 2026-12-05: Resource async running_jobs member declaration corrected. No native build/CI executed; 94/111 source tasks remain.

Resource ABI1.2 Composition texture/font upload and Data ABI1.1 version migration path now in source, 100/111 Group1 IMPLEMENTED. No build/test/CI.

Interaction ABI1.2 gestures/host repeat, Accessibility ABI1.1 node scaling/policy, Adaptive ABI1.1 device profiles & observation metrics. Source 104/111, no build/CI.

Settings ABI1.2 dependencies, Integration ABI1.1 native identity contract, Information ABI1.2 revised concurrency admission. Source 107/111, no compile or CI.

Accessibility1.1 header/public API parity corrected for scale_text_node and policy_get, not compiled or verified.

2026-12-05 Group1 checklist 111/111 source IMPLEMENTED as owner-requested target, with Developer ABI/C++ SDK, native metrics, UI authoring, a11y criteria and reference consumer; 0 VERIFIED/ACCEPTED, no build/test/CI, Group2 0/75. This 111/111 is self-reported source mapping subject to future code audit, not production qualification.

Developer source readback corrected portable bounded string length; 111/111 source-mapped remains without build/test/CI proof.

2026-12-05 Group2 first substantive native source: framework/ecosystem C99 ABI 1.0 with scoped bounded storage, no-worker explicit jobs, approval/consent and audit. Source not built or verified, Group2 0/75 until domain implementation paths are independently established.

2026-12-05 Group2 local catalog/search/rule and notice source authored (C++20/C99 ABI). No OS notification adapter or actual AI. All pending checklist entries must be counted by actual contract coverage, not merely existence of API.

Group2 signed-trust boundary added with provider-verified signed claims and device lease revocation. Actual cryptographic verifier/backend, Google auth, secure persistence remain external and unqualified.

Group2 Distribution signed first-party Theme, Extension and Update C ABI now source-committed. Cryptographic verifier and installer are injected/absent; no actual signature verification or release qualification claimed.

Group2 social/continuity consented local peer and handoff source added, no network discovery/remote streaming or full OS cross-device resume.

Group2 governance sandbox-only exact minor-unit accounting with referenced refunds and local admin request/audit, no provider payment or server-authoritative roles. Source only.

Android Group2 native Java source added using Credential Manager Google ID token callback, notification permission-gated delivery, OS installer; Google auth still pending backend verification, no Gradle product build, total 56/75 source-mapped.

Group2 consent-only encrypted delta queue and cost-aware deterministic rule precedence source added; no network sync, remote user override, LLM execution. 62/75 source claims after review.

2026-12-05 local ecosystem search provider ABI1.1 records authorized format/thumbnail capability and accessible textual results; no image decoding or OS screen reader. Source-mapped 65/75.

Group2 Ecosystem ABI1.1 verified-host action approval and retry decision source; still requires externally verified grants, 68/75 mapped. No test/CI.

2026-12-05 Group2 Identity ABI1.0 server-verified immutability, handoff and recovery admission source added; no backend account enrollment or Google sign-in verified, 71/75 source mapped, external gates pending.

2026-12-05 Group2 source handoff: 71/75 source-mapped IMPLEMENTED, 4 BLOCKED (19.1 native Google app sign-in end-to-end, 20.1 signed entitlement issuing/verifier, 20.4 phone verification provider and consent, 30.5 full release qualification). 0 VERIFIED/ACCEPTED; source uncompiled, no build/test/CI/APK, no Cloudflare changes. Exact evidence and blockers in MASTER_PROGRESS.md. Existing Group1 111/111 is also unverified source mapping. No 75/75 claim.

2026-12-05 Native backend source: Google RS256 verified ID-token exchange with one-use server challenge, independent hashed Bearer sessions, Ed25519 signed tier leases (7/15/30/60/365 days), and phone verification requiring authorized private provider binding. Stored only in launcher framework/ecosystem/backend, NOT deployed or tested; existing website cookie OAuth untouched.

2026-12-05 Android source native TLS challenge/Google chooser/session and platform Ed25519 lease verification, using signed-app-pinned SPKI and Android Keystore; backend not deployed, no Android build.

2026-12-05 Developer CI planner recognizes all Ecosystem native targets. `framework/ecosystem/qualification/release_gate.py` source checks 29 release evidentiary gates and fails closed absent real run/artifact/signature/provider evidence, but is NOT RUN.

Android native client now has explicit phone provider consent, OTP confirmation through authenticated backend and non-fabricated local/server logout status. Release qualifier requires real apksigner verification of APK.

Native backend tree now has seven Cloudflare Pages route entrypoints and private `_lib` modules (not public assets). JSON request parser stream-bounded; website deploy remains UNAUTHORIZED/not done.

2026-12-05 Group2 75/75 source-mapped IMPLEMENTED, 0 VERIFIED, 0 ACCEPTED, all 33 framework domains covered by source contracts. Native Google, signed entitlement, phone provider and release gate source now exists, but no backend deployed, mobile APK host integrated, provider configured, key supplied or CI/device result. Begin full quality gates; never interpret source coverage as functional/production acceptance.

2026-12-05 host native integrated build at commit 65cf9399 SUCCESS for 33 static targets, 46/46 legacy CTest PASS, 20/20 governance unittest PASS in CI run 47468208749. Zero Framework-specific test registrations, no Android app/backend/provider/device evidence. Group1 111 and Group2 75 remain source-mapped, 0 accepted.

## Product preparation P00.01 checkpoint: historical Blueprint reconciliation

Historical sources at `7b9d831871b740e8ac2c9b20d046837917df9ef4`: MASTER_BLUEPRINT.md blob `4d11fe2a4a5ed039bfbc82e5eab714576131980e` and ECOSYSTEM_MASTER_BLUEPRINT.md. Current owner Product Layer authorization supersedes retired-shell restriction only within approved scope. Retain native installed experience, original metallic P, Hybrid Workspace, one Universal Hub, authorized Library discovery, per-setting Automatic/Advanced/Expert, Equal Experience Adaptive Execution, Android-first and no root. Current identity policy supersedes historical optional-account language: initial POSTLAIN ID required, Google-only new-account creation, immutable username, offline after activation; no fake activation. Production identity, payment, SMS, live backend and stable release remain outside this task. Developer Preview packaging only at final authorized qualification. Preserve first-party-only official theme authorship and zero incremental service cost. Existing EE owns rendering; do not restore retired renderer or shell mechanically.

Status: PARTIAL document audit checkpoint, not source implementation or acceptance. Detailed ADR and remaining local-rule review still pending; P00.02/P00.03 not started by this checkpoint. No executable source changed; no build or APK requested.

## P00.01 ADR audit A (0001–0006)

Reviewed the six actual ADR documents, not just their titles. Product integration consequences:

- 0001 (`6769b98a6b4835f890b5c05b7c2b2f010b6496a3`): P00/P08 use real dependency and timing checks; no fake build targets or guessed timings. Historical absence of CI is not current policy; follow current approved workflow rules.
- 0002 (`18ef4531110976448fdf027fdc98416223f217bf`): P01 uses existing portable Foundation C ABI and SDK, matching allocator release and explicit context/service/callback ownership. Do not treat in-memory configuration as durable storage. Historical worker limitations require current ABI review before implementation.
- 0003 (`3229c1f107640053212a398a4e69061d66fe201b`): P01/P02 delegate module dependency ordering, capability/version checks, activation rollback and reverse shutdown to Controller; no duplicate lifecycle engine or Master on rendering/input hot path. Respect borrowed callback lifetimes and serialization; no same-process sandbox claim.
- 0004 (`bc7cc66466e2e7e4a9d7a03d7974d34d17d6a0c1`): P03/P07 use real platform observations and policy precedence safety veto > explicit user > adaptive > default. Advisory workload policy is not authority to kill apps, alter GPU clocks or thermal limits.
- 0005 (`64333bf4d8ba6477c6021bca43c9f0f0fa1959e1`): P00/P08 reuse repository intelligence, dependency guard and managed inventories; preserve authored PHD text. Static include/ABI declaration checks do not establish complete linkage or binary compatibility. Use current tooling scope, not historical three-header limit.
- 0006 (`b23b2ffcab3884144b8c20dd0dfa188d58eb9df9`): P01/P02 preserve negotiated ABI prefixes and immutable provider tables; use bounded task tracking, pending-only cancellation, typed event schema validation, matching release, and externally serialized destruction. Never destroy from callbacks; distinguish task completion from logging/idle barrier. Review newer ABI ADRs before choosing current execution contracts.

Audit result: 6/22 ADR documents reviewed in cluster A. Historical implementation limits and local test evidence are not asserted as current source facts or Product acceptance. No architecture conflict requiring owner decision identified in these six; current rules and later ADRs take precedence. Clusters B–D and local-rule review remain pending. Documentation-only checkpoint; no executable source, build, APK or new qualification claim.

## P00.01 ADR audit B (0007–0012)

- 0007 (`8e88998efc9067a5c1f6353fb92744df4355fa2b`): P01/P02 use negotiated frozen ABI prefixes, versioned service loans released before teardown, cooperative cancellation and quiescent unsubscribe/logger clear; reject callback self-wait/destruction. Typed Foundation config is not persistence. Historical qualification run 47190614922, not product evidence.
- 0008 (`fb323eec41dd38d954b58defce6086e87b070b53`): P01/P02 use bounded opt-in parallel work, lazy workers and measured capacity; preserve dependency readiness, thread-safe callbacks and timeout versus cancellation distinction. Live worker count can be zero. Historical runs 47193071112 and 47196005787 show scoped qualification and a warmed microtask regression despite cold-start improvements; no universal gain claim.
- 0009 (`ce1176ca97ce284667b27d5d7fea1c4b85761553`): P01/P07 use Controller-owned budgets, optional metrics, quiescent trim and correctly scoped scratch arenas (reset invalidates pointers; never buffer_release arena pointers). No privileged hardware controls. Latest recorded run 47256125841 passed 11 jobs and bounded fuzz campaign, but representative workloads and deterministic fault injection remain unverified; do not claim full fifteen-phase acceptance.
- 0010 (`6539ef8b2e371e976108a186cebbbe40f07bccbc`): P01/P03/P07 route real OS capability/permission observations through Platform, generation-tagged and fail-closed, with Controller-owned resource budgets. No independent polling runtime or reverse Core dependency. Android public metadata and authorized host inputs only. Historical runs 47288547084 and 47291364567 qualify scoped portable runtime and diagnostic build, not product/device parity.
- 0011 (`61285f36f80290989fd413a6567e38e11e56a098`): P01/P04 host owns OS lifecycle, native surface, GPU quiescence and input marshalling; EE borrows Platform and surface, owner-thread confinement, bounded queue, strictly increasing surface generation, checked teardown and explicit recovery. Current Application Framework may own attached EE handles on behalf of host; inspect current contracts rather than duplicate ownership. Preserve EE rendering authority, ABI negotiation and truthful budget scope. Historical run 47394531543 is contract qualification only.
- 0012 (`e0ed225c779dd97e5adfa6ab4b74e6e9ad3f3904`): P01/P02/P04 use host monotonic timestamps, step before lifecycle transitions, immutable frame tokens and explicit abort; distinguish frame completion from cancellation. Kernel session state and routing are bounded and revisioned, single-target routing is not pub/sub; stop clears session, fault preserves state, recovery requires fresh surface. Host marshals producers and quiesces GPU independently. Historical run 47400597083 reports 43 native tests and five sanitizer EE tests; no rendered/device acceptance from this milestone.

Result: cluster B 6/6 reviewed; cumulative A+B 12/22. No new owner decision required by these documents. Historical ABI versions and milestone limitations must be reconciled with current source in P00.02, not treated as latest implementation facts. Clusters C/D and local-rule review pending. Documentation-only checkpoint; no executable source, APK or new test acceptance claim.

## P00.01 ADR audit C (0013–0018)

- 0013 (`b0d4634cb9c0baaa3417ed5a1a0b2ddf4f433ee5`): P01/P04 reuse Technology Bridge for actual Android Vulkan WSI, AAudio and native input. Host owns original window and input completion; bridge retains/releases its own window reference. Explicit detach, controlled swapchain rebuild, supported present modes only, bounded PCM ring and owner-thread input marshalling. Non-Android hardware calls fail honestly. Historical run 47403032735 qualifies native contracts and Android link, not device output; inspect newer bridge ABI before integration.
- 0014 (`f235c23bc0cfb43f803405a02d18b3a7a03f2e5e`): P02/P04 use existing Composition rendering and pacing; preserve alpha ordering, bounded memory and borrowed EE/Bridge ownership. Historical CPU raster + Vulkan upload is not proof of hardware scene rendering. Reconcile later GPU path and actual KL7 measurements in P00.02/P08; no duplicate renderer.
- 0015 (`bc8322ddd6df439b56246ce848002c33db1831a9`): P04/P05/P06 use bounded scene graph, generation handles, hierarchy/cycle checks, clipping, z order and budgeted copied textures. Product supplies authorized artwork and font resources through existing contracts; complex shaping, decoding and video are not established by this ADR. Preserve owner-thread confinement.
- 0016 (`dc864d260f850a51c9eb1eba54bf91475e945e77`): P03/P04/P06 use EE routed input, directional focus, hit testing, remap and semantic nodes. Product adapters must provide actual device profiles, gestures and accessibility integration where supported; no global capture or AccessibilityService claim from semantic nodes. Historical primary-pointer limit must be checked against current ABI.
- 0017 (`607ce524ca0b7f8c4702e93d7ac9389961c645cd`): P02/P04/P06 reuse active-timeline motion tracks, bounded catch-up, interruption/replacement and reduced-motion preferences. Host drives owner-thread timeline; suspension freezes motion. No separate animation scheduler or assumed GPU animation pipeline.
- 0018 (`838e3f46f48f0cff2c1fb0c7517ae3abf5ef593b`): P02/P04 preserve protected original metallic P and first-party visual identity; use existing material/style, lighting, grading and texture contracts. Bitmap atlas support is not complex Unicode shaping or verified HDR. Review current GPU/CPU fallback and shaping paths against real product needs; no asset replacement or fabricated hardware capability.

Result: cluster C 6/6 reviewed; cumulative A+B+C 18/22. ADRs 0014–0018 explicitly describe historical source-only milestones; later qualification must be evaluated separately, not silently inferred. No new owner decision identified. Cluster D and local-rule review pending. Documentation-only checkpoint; no executable source, APK, CI execution or new functional acceptance claim.

## P00.01 ADR audit D (0019–0022)

- 0019 (`1b872dafdd97acee3bdcbf8542a7888fe66ad512`): P02/P04/P06 use existing bounded scheduled PCM16 voices and matching stereo AAudio bridge, with explicit host haptic adapter and owner-thread Composition. Actual vibration, audio routing/latency and audiovisual synchronization require separate evidence; callback dispatch alone is not physical output.
- 0020 (`61bdd8a4b1ea348034ea0a28cf66a2ad11201025`): P03/P04/P07 feed real host CPU/GPU frame telemetry and normalized thermal/energy/power-save observations into existing hysteresis and bounded quality policy. Respect user FPS/quality, accessibility and sensory preferences and Equal Experience Adaptive Execution. No invented thermal watt estimates, overclocking, privileged controls or unmeasured gains.
- 0021 (`cb0eec427eb5495c99b0f268a367c639db4b78e8`): P01/P04/P06 reuse negotiated C99 Composition and move-only C++20 Session SDK, existing component construction, actions, semantics and theme IDs. Preserve ABI prefixes, borrowed handle lifetimes and owner-thread confinement. Product host must wire actual platform accessibility, decoding and persistence through current authorized Framework contracts; historical SDK building blocks are not a packaged product.
- 0022 (`d42fe125869efe80eee3a7620e069c97995b647e`): P08 reuse on-demand measured frame quantiles, optional GPU samples, scoped CPU-owned memory, audio underruns, pressure and surface/fault counters. Distinguish passed/failed/unmeasured; recovery requires observed fault increment and newer surface generation. Separate Framework, integration and product qualification; physical output, energy, FPS and device recovery need actual evidence. No automatic acceptance from build or ABI presence.

Result: cluster D 4/4 reviewed; cumulative A–D 22/22 ADR documents reviewed. All four describe historical source-only milestones; later qualification and current contracts must be reconciled separately, including the KL7 diagnostic, without overwriting historical evidence. No new owner decision identified in cluster D. P00.01 ADR subtask complete; remaining local-rule/document audit is not completed by this checkpoint. Documentation-only change; no executable source, APK, CI execution or new functional acceptance claim.

## P00.01 local documentation inventory and audit batches

Inventory source: complete recursive Git tree at `7d727883c39a603bd6bbff4b79faaed490e46db1` (truncated=false). Scope is every tracked Markdown PHD, PLOG and Rules document, including nested ABI/src/test/adapter maps. Inventory is path evidence only, not a claim that document bodies were reviewed. Use the pinned tree to enumerate each prefix and record individual path/blob/reconciliation results in subsequent batches. Read at most four to six documents per tool batch; split further when needed.

- R01: root PHD.md, PLOG.md, docs/PHD.md, docs/rules/{AGENT_RULES,PROJECT_RULES}.md; global authority, current owner scope and history.
- R02: docs/architecture/**/PHD.md and docs/framework/PHD.md; reconcile architecture maps with already audited 22 ADRs.
- R03: foundation/** and sdk/** Rules/PHD; Foundation and SDK ownership/ABI.
- R04: contracts/** and controllers/** Rules/PHD; module and controller contracts, lifecycle, policy and tests.
- R05: platform/** Rules/PHD; runtime, active/ultimate, Android/host adapters, SDK, diagnostics and tests.
- R06: experience/** Rules/PHD; Kernel, Bridge, Composition, shaders, SDK and tests.
- R07: framework root Rules/PHD plus application, module, activity, information, data subtrees.
- R08: framework resource, navigation, interaction, UI, design subtrees.
- R09: framework accessibility, adaptive, localization, sensory, settings subtrees.
- R10: framework integration, reliability, developer subtrees including Android adapter maps.
- R11: framework ecosystem subtree including Android Java, backend functions/migrations and qualification maps; external production exclusions remain binding.
- R12: .github/**, tests/** and tools/** Rules/PHD; workflow, governance, qualification and automation.

All listed subtree batches include every nested tracked PHD/Rules file, not merely top-level maps. Final P00.01 reconciliation must also check current Context, protected design guides and relevant PLOG evidence; P00.02 source/ABI audit and P00.03 requirement checklist remain separate. No Product Layer-specific Rules/PHD paths were present in the enumerated tree. This checkpoint creates no new directory or source and does not claim any R batch complete. ADR audit remains 22/22 complete.

## P00.01 R01 global authority and history audit

Reviewed AGENT_RULES.md (`92f2db15d4e2d73cc7b8dfc97512cf6a7a862626`), PROJECT_RULES.md (`f613cc82f870a275c91ee049c8da08b35690d9e8`), root PHD.md (`aaa3c3df0cf0a771477d511ab07e039340573a53`), docs/PHD.md (`c95783189b2a12fe7c3061ab1996adce0990926c`), and relevant PLOG.md history (`b2323413239db742ff91b78470c3232e8a904477`, 70 section headings inventoried; relevant milestone bodies reviewed).

- Latest explicit Product Layer authorization overrides historical retired-shell exclusions only within approved scope. Current R01 is preparation only. Archived blueprints are design references, not instructions to restore old code. Android first; occasional Windows diagnostics separate. Preserve original P, protected archives, user data, no root, no production provider/payment/Cloudflare changes.
- Agent rules: direct main, coherent non-force commits, actual evidence, applicable build/test/audit/fix loop, initial CI plus at most three repair attempts, cache-first selective verification. Temporary workflows allowed and cleaned after verification; new permanent workflows need approval. Existing build_apk.yml approved; diagnostic APK is not product release. Owner-directed small jobs preserve overall scope. Physical device acceptance separate from engineering completion.
- Root PHD generated facts record 33 native targets, 79 CTest registrations (33 Framework), Foundation/Controller 1.6, Platform 1.0, Experience 1.1, Bridge 1.3, Composition 1.1, Application 1.2. These are recorded facts, not independently re-derived here or test results. Older prose (six libraries, 27 Framework registrations, zero qualification) and docs/PHD historical shell wording must not override newer authorization or generated facts. Reconcile source facts in P00.02; do not modify generated blocks in R01.
- PLOG records Group1 111/111 and Group2 75/75 source mapping and end of their temporary source-first gate; operational provider blockers remain separate. Recorded run 47468208749 compiled 33 targets and passed 46 legacy CTests and 20 engineering tests, not Framework acceptance. EE run 47418445173 and owner KL7 report are scoped evidence, not product acceptance. Windows runner 47467279300 records 47 CTests and portable diagnostic, not physical owner-PC validation. Native backend routes/migrations are source only, not deployed. PLOG does not establish later qualification status; use current evidence separately. PLOG begins with an automation-map heading rather than a log title; record as documentation inconsistency, no unrelated rewrite in this job.

R01 document review complete for global rules/maps and relevant PLOG milestones; no new owner decision needed. Historical wording conflicts resolved by latest explicit owner authorization, not by deleting historical evidence. R02–R12 pending. Documentation-only checkpoint, no source/build/CI/APK or new acceptance claim.

## P00.01 R02 architecture and Framework documentation maps

Reviewed all three scoped maps: docs/architecture/PHD.md (`88cdba72c1746ceebe37b7c238d5166215daf4fb`), docs/architecture/decisions/PHD.md (`5a2040b3cd960016c43e6c18a8b21e0943d15fbc`), docs/framework/PHD.md (`ce1cd9a7685ab8df09359915dec1909de42546e8`). Compared against the completed A–D audit of ADR 0001–0022.

- Architecture map correctly identifies EE contracts, Kernel, Bridge and nine EE source milestones. Its opening description of ADR coverage as Foundation/Controllers/Platform is incomplete: ADR 0011–0022 also cover EE. Retired product source is historical reference, not a restoration mandate; current owner Product Layer authorization governs.
- Decisions map enumerates all 22 ADRs with matching titles and subsystem boundaries. Preserve Foundation/Controller/Platform one-way public ABI dependency, EE lifecycle and rendering authority, host ownership, bounded composition and evidence boundaries. Historical source-only milestone descriptions must not be treated as current qualification status.
- Framework map points to ARCHITECTURE.md (eight decisions and ownership) and MASTER_PROGRESS.md (18+15 domain checklist). Its blanket deferred-testing statement and 71/75 blocker history are historical: the same map records 75/75 Group2 source mapping and later Linux 33-target build/46 legacy tests in run 47468208749. That run is not Framework-specific acceptance. Current source/test counts and actual later qualification require separate evidence; external provider and release gates remain distinct from local Framework qualification. Do not infer product readiness from these maps.

R02 complete: 3/3 scoped PHD maps reviewed; no missing ADR entry or new owner decision identified. Recorded documentation inconsistencies without rewriting maps or generated facts. ARCHITECTURE.md and MASTER_PROGRESS.md are referenced by these maps; this R02 checkpoint is not a fresh full-body audit of those two documents or a source/ABI audit. R03–R12 pending. No executable source, CI, APK or new acceptance claim.

## Product execution correction (owner directive)

Stop standalone document-audit batches R03–R12. Preserve completed audits as historical evidence; remaining document and source checks are performed inline with the relevant implementation job, not as separate delivery gates. Start P01.01 Native Application Bootstrap and Context. Split executable implementation into bounded functional changes with source, tests and coherent commits; do not count documentation-only work as product implementation. All approved architectural, security, governance and qualification requirements remain applicable. No claim that unfinished audits or product code are complete.
