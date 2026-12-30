# Browser design prototype map

- `index.html`: single-file, interactive Console Home design-gate prototype. Uses remote Steam library artwork as sample visual fixtures and explicitly labels the library data as sample.
- The prototype demonstrates the PS5-inspired Home composition, selected-game artwork transition, controller/keyboard/touch selection with a linear non-wrapping focus path with Library only at the rail end (not duplicated in the header), contextual Options, a true no-recent-games state (no Play/Options or sample artwork), empty-state query mode and reduced-motion CSS.
- Play, Library, Search, Settings, Profile and game-management destinations are design-only notices. They are not connected to the Android host and must never be represented as working product capabilities.
- This directory is not Android product source. Owner design acceptance is still pending; no production Android implementation is authorized by this prototype alone.

- `entry.html`: console-first Startup preview with first-run identity → verified profile → press-to-enter and a returning-user path that skips sign-in. Uses the protected app icon, real HTTPS legal links, explicit keyboard/controller focus and reduced-motion support. Google authentication and native navigation are not simulated; the verified-state control is preview-only. Owner acceptance remains pending.
