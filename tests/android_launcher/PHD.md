# Android launcher journey
Offline instrumentation for a disposable API 34 emulator. Compiled outside of the Android product and signed only by the temporary test key. Checks a synthetic post-auth callback, document metadata, navigation, app chooser and orientation. No Google credential or entitlement is created.

LauncherJourney follows Play, Library to Files, Settings, Apps and Personal with a return to Console. The identity fixture tests post-auth navigation only.

The journey verifies a real attached overlay window, collapsed and dismissed states, and preserves the existing isolated identity fixture.
