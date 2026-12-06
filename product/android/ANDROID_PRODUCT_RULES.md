# Android Product Runtime Rules
- All native Product Host, Experience, UI and Surface calls are owner-thread serialized.
- Start once at the first nonzero surfaceChanged, never on surfaceCreated. Recreate on size changes.
- Release each acquired ANativeWindow only after Experience surface detach, including failed startup.
- Presentation is direct CPU RGBA8 lock/unlockAndPost; never simultaneously draw Android Canvas onto the same Surface.
- Clamp render resolution by display aspect to bound CPU/RAM. UI input coordinates must scale with render dimensions.
- Provide visible error state and Android log for startup, attach, frame and lifecycle failures; never silently close.
- Developer Preview entry is session-local and never persisted as identity activation. Production entry requires verified POSTLAIN ID; no fake sign-in or root.
- External file access is explicitly initiated by the user through Android's document picker; do not request broad storage access or automatically scan.
- Visual contrast is resolved through Settings Framework and persisted as a local preference only; no identity or entitlement value may use this preference mechanism.
