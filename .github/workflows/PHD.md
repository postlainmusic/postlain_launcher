# Actions workflows map

- `build_apk.yml`: owner-approved cache-first selective native qualification and manual-only diagnostic APK build. Its automatic push trigger is TEMPORARILY disabled during Group 1 + Group 2 framework source implementation under the 2026-12-05 owner directive; manual workflow_dispatch is reserved for later qualification after source-complete gate.
- No active temporary verification YAML exists in this directory as of the 2026-12-05 source audit. Do not claim CI PASS on newly added Framework source.
- `qualification.yml`: qualification dùng chung, chỉ `workflow_dispatch` (inputs `scope`: changed/governance/host/android/all, `base`). Tái sử dụng `ci_plan.py` và ccache; Android job chỉ biên dịch Java/JNI arm64, không upload APK; quyền `contents: read`.

- `release_cd.yml` skips automatic production publishing for commits marked `[qualify-only]`. The normal push qualification workflows remain active. Other commits retain existing release behavior.

- A native push marked `[native-sanitize]` runs the host suite under ASan, LeakSanitizer and UBSan in a separate Debug directory in the existing job. Ordinary builds do not incur this step.
- [apk-only] on a qualified main commit requests a signed APK artifact and suppresses production publication, retention and endpoint updates. [qualify-only] still skips CD entirely.
- The Foundation probe exercises two offline Google taps and verifies challenge failure and process continuity.
- UI regression uses tests/android_launcher with the emulator signing key only, including rotation, document metadata and launch intents.

Release CD stages a content-addressed Android object for website review only when [web-preview] and [apk-only] are both present. The web repository selects a qualified digest separately.

Official Android runs use the existing release and runtime workflows. [official-android] makes the runtime job check the signed artifact and the release job wait for its digest before publishing. [apk-only] suppresses automatic publication. A failed qualification leaves the live pointer alone.

## Android 152 · Studio
Home invokes Studio in both modes. Android owns consent-based media, Notes and system sharing, native composition applies four palettes. The journey checks the four actions, upgrade baseline 151. Controller pairing, live identity and physical playback require separate evidence.

Temporary Windows local qualification builds only the Windows targets on changes under product/windows. No production signing, upload to public storage, or access to secrets.

## Android 153 · Odyssey
The authenticated Android UI reads the reconciled native bounds and focus. Android draws full-resolution text, the landscape, application icons and adaptive controls above the startup surface. Console and Personal share navigation and grouped settings. The release journey captures both settings orientations and upgrades from signed 152. Live account and physical device behavior remain separate from emulator evidence.

## Android 154 · Discovery and continuity
Android now searches the authenticated library, local apps, system actions and account notes, with a games-only scope in Console. Imported game formats carry platform hints. Opening them requires a compatible installed handler and a user-granted URI. No emulator or firmware is bundled. Home supports moving groups while unlocked. Studio restores the local media queue. The friends client uses the online POSTLAIN session and one-use invitation codes. Sharing uses Android's explicit chooser. Physical controller, provider, friend and codec compatibility are separate from the signed 153 upgrade journey.

The emulator input sequence waits for a posted identity frame after the latest startup handoff. A second surface can otherwise reset the warning timeline while the process stays alive. Both offline sign-in attempts, process continuity and signed upgrades remain required.
