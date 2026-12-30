# Repository map | Six infrastructure libraries + two owner-approved Framework groups

- `CMakeLists.txt`: six independent native C++20 static targets, connected by one-way public C ABI dependencies.
- `foundation/`: general-purpose portable runtime, bounded task scheduling, memory and service/event mechanisms; Foundation ABI currently 1.6.
- `controllers/`: Master, Lifecycle, Capability, Policy, Resource, recovery and module orchestration; Controller ABI currently 1.6.
- `platform/`: host/OS observations and explicit, policy-bounded Controller integration, platform ABI currently 1.0; Android/host adapters and on-demand GPU test paths are not privileged controls.
- `experience/`: Experience Kernel ABI 1.1, Adaptive Technology Bridge ABI 1.3 (Vulkan RGBA8 upload and cached SPIR-V modules) and Composition Runtime ABI 1.1 (stages 04–12 scene/composition, focus, motion, visual, sonic/haptic, adaptation, SDK and qualification instrumentation). An opt-in Vulkan 1.0 graphics pipeline provides real GPU-instanced scene draw (when supported); CPU software fallback retains unsupported features. No production Launcher or release APK.
- `framework/`: owner-approved source-first C++20 Group 1 Framework runtime plus Developer authoring SDK and reference consumer, above public Platform/Foundation interfaces. Linux native compilation exists, but new 27 CTest registrations require passing CI and independently evidenced OS/provider acceptance.
- `contracts/modules/`: versioned module descriptor and callbacks.
- `sdk/cpp/`: header-only public Foundation SDK.
- `tests/engineering_quality/`, `tools/automation/`: offline governance and regression tests.
- `docs/`: global rules, ADRs, current context index, UX contracts, Console reference/design-gate documents and Group 1+2 framework source-first architecture/progress documents.
- `design-demo/`: isolated browser-based visual design prototypes; not Android product source and not evidence of native host integration.
- `PLOG.md`: dated engineering history, including retired work.
- `assets/`, `driver_build_only/`, `docs/guides/`, `VISION.md`: protected archives, not build dependencies.

No active product Launcher or device-qualified EE product release. A fully CI-qualified standalone v12 KL7 EE diagnostic APK exists for owner-only device verification; it is not a POSTLAIN Launcher product. The owner explicitly authorized the KL7 EE diagnostic test APK under `platform/tests/kl7/`; it is not an end-user Launcher product. The owner-approved permanent intelligent CI workflow validates native libraries and optionally builds the existing KL7 diagnostic APK on manual request; it is not a Launcher release. Historical pre-cleanup source: `7b9d831871b740e8ac2c9b20d046837917df9ef4`.

## Final EE engineering handoff, 2026-12-05

All six native libraries and all 46 registered CTests were compiled and executed in a single CI run; Android arm64 diagnostic v12 was built and signature-verified. See `PLOG.md` and [full run 47418445173](https://github.com/postlainmusic/postlain_launcher/actions/runs/47418445173). EE v11 physical measurements are documented; the owner has supplied a subsequent physical report: 12/12 stages and 455/455 measured gates PASS, 59.231 app-loop FPS, input P95 0.570231 ms and zero AAudio underruns. See `docs/CHATGPT_CONTEXT_INDEX.md` for provenance and limitations. Platform/Controller/Foundation public ABIs are unchanged. No product Launcher or device-validated full compositor claimed.

## Source-derived project facts
Use `python3 tools/automation/repository_intelligence.py --repo . --all --json`; these facts must be updated with `--sync-docs` after any relevant CMake/ABI change. Target and test registration are not proof of CI/test PASS.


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

- `framework/ecosystem/backend/functions/`: standalone Pages-compatible first-party native auth and signed entitlement routes. Code is **not** deployed to the protected separate website; D1 migration not applied.
- `framework/ecosystem/qualification/`: release evidence verifier, executable only once source-first gate has ended. New framework source currently 0 qualified.
