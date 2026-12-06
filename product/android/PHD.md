# POSTLAIN Android Product Host
- `build.gradle`, `settings.gradle`, `CMakeLists.txt`: independent arm64 API26+ Product Developer Preview.
- `src/main/AndroidManifest.xml`, `src/main/res/values/styles.xml`: user-consented HOME capability.
- `src/main/java/com/postlain/launcher/PostlainActivity.java`: owner-thread lifecycle, sizing, native frame clock, input, local font atlas and error diagnostics.
- `src/main/cpp/product_android.cpp`: JNI bootstrap stage codes, retained ANativeWindow lease and CPU Composition presentation.
- `ANDROID_PRODUCT_RULES.md`: Surface and safety invariants.
This preview uses CPU RGBA8 Composition into ANativeWindow, not a Vulkan-present acceptance claim.

- Preview admission is explicitly non-authenticated and session-local; view dimensions drive resize, frame timestamps are monotonic, and system keys retain Android ownership.

- Native Navigation Framework provides Home, Library, Technology, and one Universal Hub routes; empty/unconnected source states are explicit, not simulated features.
- Technology Center contrast control resolves a typed Settings Framework value, applied directly to Composition and retained by Android private preferences. Universal Hub opens Android settings; Library explicitly invokes the Android document picker and opens only the chosen content URI using OS grants. This is not yet a persistent indexed Universal Library.

- Universal Library is now backed by the Product `ContentLibrary`: picker results are added with persistable SAF grants, persisted in private preferences (`library`), listed/paged/removed from the native Library route and reopened through the Home Continue control. Still not an indexed catalog, media player or artwork pipeline. Android arm64 compile/link and device behavior remain NOT RUN.
