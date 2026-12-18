# Native Product Application
- `application_context.*`, `host_services.*`, `native_application_host.*`: owned Product bootstrap/context and checked shutdown.
- `experience_session.*`: owner-thread Application Framework Experience session, borrowed native-surface lifecycle and monotonic generations.
- `readiness.*`, `recovery.*`: critical readiness gate, bounded diagnostics and user-facing recovery.
- `content_library.*`, `installed_library.*`, `discovery.*`: bounded explicit Library sources, consented installed-app discovery, metadata/filter/resume contracts and atomic persistence.
- `layout.*`, `accessibility.*`, `input_mode.*`, `experience_contract.*`, `experience_flow.*`: Personal/Console layout, accessibility, touch/gamepad/keyboard adaptation, boot/onboarding/motion/discovery semantics.
- `settings_model.*`, `universal_search.*`, `universal_hub.*`, `notification_center.*`: Product settings/search/action/notification models.
- `gaming.*`, `spaces.*`, `launch_policy.*`, `session_state.*`: Game Hub/Quick Play, media/workspace infrastructure, launch policy and resumable sessions. Owned media playback remains a future Media Module.
- `module_manager.*`, `module_runtime.*`, `update_policy.*`, `distribution_*.*`, `catalog_*.*`: signed module/update planning, canonical catalog, staging/activation/rollback and Framework lifecycle bridge.
- `entitlement.*`: Product wrapper over Ecosystem signed trust/lease state. Android performs server-backed identity UX and verifies the original signed lease before native Product unlock.
- `visual_semantics.*`, `design_tokens.*`, `sonic.*`: theme-neutral semantic visual/audio contracts; final styling is Theme-owned.
- `presentation_manifest.*`, `experience_state_machine.*`: bounded strict Startup manifest parsing and first-run/verified-session gated sequence transitions.
- `*_test.cpp`: host qualification, including foundation/lifecycle stress, Phase 03 completion and Phase 04 entitlement contracts.

Key invariants:
- Product Host shutdown is checked and best-effort; cleanup does not unconditionally abort the process.
- Lifecycle admission closes before cleanup; duplicate foreground/background transitions are idempotent and accepted Surface generations stay monotonic.
- Library removal never deletes original user content.
- Input mode is wired through Android/JNI via `nativeInputSource`; physical controller mapping remains device validation, not source completion.
- Identity/entitlement is fail-closed. No local preference, preview state or UI action may mint authenticated state.
- Product executable/module distribution remains authenticated and rollback-capable.

Startup presentation host minor 1 adds bounded procedural background continuity and safe fractional layout. Catalog namespace postlain.startup.host1 uses delivery compatibility 2; legacy postlain.startup remains unchanged for existing Foundation APKs. No Foundation/Platform ABI bump. Native identity remains authoritative; profile values originate from the verified account, never the module.

Universal Search owns the ordered destination names and route mapping shared by Android navigation.

Startup v20 is bundled in Android APK rather than independently installed. The previous v17/v18 catalog artifacts are retained for existing APK compatibility; current host ignores them. The manifest parser and state/identity contracts stay unchanged.

The Home layout defines eight non-overlapping actions for each mode. Shell tests verify coverage and bounds.
- Home layout reserves a quick launch row. Wave appearance is rendered procedurally within the existing texture budget.

Home layout separates Console system controls from Personal dock actions. InstalledLibrary maintains most recently opened first, retaining all other relative positions.

## Android 152 · Studio
Home invokes Studio in both modes. Android owns consent-based media, Notes and system sharing, native composition applies four palettes. The journey checks the four actions, upgrade baseline 151. Controller pairing, live identity and physical playback require separate evidence.

## Android 153 · Odyssey
The authenticated Android UI reads the reconciled native bounds and focus. Android draws full-resolution text, the landscape, application icons and adaptive controls above the startup surface. Console and Personal share navigation and grouped settings. The release journey captures both settings orientations and upgrades from signed 152. Live account and physical device behavior remain separate from emulator evidence.

## Android 154 · Discovery and continuity
Android now searches the authenticated library, local apps, system actions and account notes, with a games-only scope in Console. Imported game formats carry platform hints. Opening them requires a compatible installed handler and a user-granted URI. No emulator or firmware is bundled. Home supports moving groups while unlocked. Studio restores the local media queue. The friends client uses the online POSTLAIN session and one-use invitation codes. Sharing uses Android's explicit chooser. Physical controller, provider, friend and codec compatibility are separate from the signed 153 upgrade journey.
