# POSTLAIN Android Product Host
- `build.gradle`, `settings.gradle`, `CMakeLists.txt`: Android Product build, Java/JNI/arm64 integration and native Product linkage.
- `src/main/AndroidManifest.xml`: Product capabilities/permissions and launcher activity/installer receiver.
- `PostlainActivity.java`: owner-thread lifecycle, Product navigation/input, POSTLAIN ID gate, signed-lease unlock/restore, permission bootstrap, QR transfer UX, launcherdata/SAF integration and diagnostics.
- `PostlainPermissionCenter.java`: runtime + special-access capability orchestration with explicit Retry/Later behavior after denial.
- `PostlainQrScanner.java`: lifecycle-aware CameraX + ML Kit QR scanner for device transfer.
- `ApkUpdater.java`, `Distribution*.*`, `ReleaseCatalogTrust.java`: authenticated catalog/artifact staging and Android package-install handoff.
- `InstalledAppStore.java`, `LauncherdataStore.java`: Android-side persistence for consented installed-app and launcherdata integration.
- `src/main/cpp/product_android.cpp`: JNI Product bootstrap, native navigation/state, retained ANativeWindow lease, input bridge and verified-identity native gate.
- `ANDROID_PRODUCT_RULES.md`: current Surface, identity, permission and safety invariants.

Current behavior:
- Startup v21 is signed inside the APK at `src/main/assets/postlain_startup.json`; no catalog or remote Startup dependency. Independent optional modules remain unchanged. Rendering uses native surface dimensions up to 3.2 MP and a 4096-pixel long edge, and unchanged frames are not posted again.
- Production admission is POSTLAIN ID gated. Credential Manager token is server verified; native unlock occurs only downstream of signed entitlement verification. Offline restore verifies the stored signed JWS again.
- Universal Library combines explicit SAF content with approved/consented source types; no automatic protected-data scan is authorized.
- Personal/Console settings, accessibility, Universal Search, Game Hub/Quick Play, specialized-space infrastructure, notifications, module/update controls and identity lifecycle are connected to the Android host.
- Device transfer uses target-bound versioned QR payloads plus a one-time backend token; completion re-locks the new device until Google reauthentication establishes its session.
- Permission Center requests the broad user-grantable Android capability envelope approved for deep configuration. Denials remain incomplete and retry is user initiated; system-only capabilities are reported unavailable.
- CI Java/JNI/arm64 compile/link evidence is distinct from physical TECNO KL7 validation and production backend deployment evidence.

- Product stops requesting display callbacks after the initial recovery window and focus animation settle. Input, identity, app selection and surface/foreground changes wake presentation.
- Both modes expose Search. Library, Workspace and Game Hub have page controls. Installed apps are selected through an explicit launcher-intent query. A successful Android launch handoff stores the latest selected package locally.
- Android Back traverses native history before leaving the Activity. Search resolves all eight registered destinations, including Notifications (8).

- `src/main/cpp/product_scene.hpp` shares actual Product scene construction, controller commands and presentation with `product_scene_test.cpp`. The test runs the five bundled states and all eight destinations in both modes using host composition. It does not verify Android surfaces, real login, font fidelity or physical input.
- Recreating a sized surface restores an authenticated, already-open destination within the same Activity. The route is never an identity credential and is cleared on logout. Reduced motion stops continuous redraw on untimed startup states.
- Host scene tests use the JNI composition action dispatcher with simulated pointer events across five sizes in both orientations. Geometry checks cover sibling overlap and clipping. Rendering on physical devices remains a separate check.
- Home supports Android HOME selection, a searchable system app list, Game Hub pin management and Android document picker import of up to 256 direct children. Folder metadata is loaded off the main thread, only under a user-selected tree. Android role selection stays with the user.
- Sign-in uses optional view haptics. Provider failure keeps the identity gate locked and permits a retry.
- The first four Game Hub pins have direct Home shortcuts. Icons are resolved through PackageManager and uploaded to bounded native texture slots. Library supports type and order controls. Only accepted file intents update Continue. Account display data is stored with its matching server subject.

Home uses an installed game rail in Console. Personal hosts Android AppWidget views and device-local app and folder preferences above the native dock. Widget IDs are allocated only on user selection.

POSTLAIN Android 148 scans launcher-visible game packages after authentication, handles user exclusions and supports a locked Personal layout. The unified Library uses one filtered index for rendering and activation.

The optional Gaming Overlay runs in the launcher process, requires explicit Android draw-over permission and stops on logout, activity destruction or user dismissal. APK updates use app-private cache and Android installer consent.

## Android 152 · Studio
Home invokes Studio in both modes. Android owns consent-based media, Notes and system sharing, native composition applies four palettes. The journey checks the four actions, upgrade baseline 151. Controller pairing, live identity and physical playback require separate evidence.

## Android 153 · Odyssey
The authenticated Android UI reads the reconciled native bounds and focus. Android draws full-resolution text, the landscape, application icons and adaptive controls above the startup surface. Console and Personal share navigation and grouped settings. The release journey captures both settings orientations and upgrades from signed 152. Live account and physical device behavior remain separate from emulator evidence.

## Android 154 · Discovery and continuity
Android now searches the authenticated library, local apps, system actions and account notes, with a games-only scope in Console. Imported game formats carry platform hints. Opening them requires a compatible installed handler and a user-granted URI. No emulator or firmware is bundled. Home supports moving groups while unlocked. Studio restores the local media queue. The friends client uses the online POSTLAIN session and one-use invitation codes. Sharing uses Android's explicit chooser. Physical controller, provider, friend and codec compatibility are separate from the signed 153 upgrade journey.
