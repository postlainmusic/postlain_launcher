# POSTLAIN distribution architecture

Root on Android: `/storage/emulated/0/POSTLAIN_LAUNCHER/launcherdata`.

## Rule
Only Android components that must be installed with the application belong to the APK: Activity/manifest/resources required before external data exists, JNI bootstrap/native libraries required by Android packaging/loading, security/update verifier and minimal recovery/readiness path.

Android storage policy: prefer user-granted All files access (`MANAGE_EXTERNAL_STORAGE`) for direct launcherdata transactions; if unavailable, fall back to a persisted SAF document tree. The broad permission is scoped by Product policy to POSTLAIN_LAUNCHER/launcherdata and is not authorization for arbitrary storage discovery.\n\nEverything safely replaceable at runtime is a signed downloadable package. Cloudflare R2 is the artifact origin. A signed manifest is authoritative for id, type, version, channel, ABI compatibility, object key, byte size and cryptographic digest/signature. The client downloads to a staging file, verifies before activation, atomically swaps the package, retains a bounded previous version for rollback, and never executes an unverified payload.

APK update is a distinct package type: download verified APK to local Updates staging and hand installation to Android's user-controlled package installer. The app never silently installs an APK.

## launcherdata ownership
Cloudflare-distributed: Analyzer, Artwork, Cinema, Config, Drivers, Languages, Manifests, Media, Mods, Modules, Music, Runtimes, Themes.
Local/device-owned: Backups, Cache, Logs, Profiles, Saves, Screenshots, Updates staging.
APK-owned code is not mirrored into launcherdata merely to avoid rebuilding.

Executable payloads (Drivers/Mods/Modules/Runtimes) require stricter ABI/capability/signature policy before activation. Content/config packages remain signed and integrity checked.

Cloudflare never overwrites user-owned folders. Download/update operations are explicit Product lifecycle operations and must be crash-safe.
