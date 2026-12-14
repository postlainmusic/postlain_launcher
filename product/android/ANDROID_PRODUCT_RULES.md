# Android Product Runtime Rules
- All native Product Host, Experience, UI and Surface calls are owner-thread serialized.
- Start once at the first nonzero surfaceChanged, never on surfaceCreated. Recreate on size changes.
- Release each acquired ANativeWindow only after Experience surface detach, including failed startup.
- Presentation is direct CPU RGBA8 lock/unlockAndPost; never simultaneously draw Android Canvas onto the same Surface.
- Clamp render resolution by display aspect to bound CPU/RAM. UI input coordinates must scale with render dimensions.
- Provide visible error state and Android log for startup, attach, frame and lifecycle failures; never silently close.
- Production entry requires a verified POSTLAIN ID. POSTLAIN ID is the persistent account identity created server-side on first verified Google signup/sign-in and reused for that Google account. Entitlement/lease is a separate authorization layer and must only gate features, distribution or tiers that explicitly require entitlement; it must never define, create, replace or block the POSTLAIN ID account identity itself. No Guest bypass, fake sign-in, root or client-minted identity.
- Android capability policy is broad but consent-bound: the Product may declare and orchestrate the user-grantable permission/special-access envelope required for deep device configuration, including runtime permissions, All Files, overlay, unknown-app install, battery optimization exemption, Usage Access and exact-alarm access when supported. Android Settings/system UI remains authoritative.
- Permission possession is capability only. It must not itself start microphone/location/media collection, background surveillance, file scanning or another sensitive feature. Feature/module code must still have an approved purpose and use the least data necessary.
- A denied permission remains visibly incomplete. Permission bootstrap must not spin or repeatedly force prompts; retry is explicit user action and the Product may continue with unavailable capabilities where safe.
- Signature, privileged, device-owner and system-only permissions unavailable to a normal APK must be reported unavailable, never simulated or bypassed.
- User-selected external documents continue to use SAF grants where that is the correct scoped mechanism. Broad storage access must never be used to scan protected/user data automatically or touch POSTLAIN Games without an explicit approved feature.
- Visual contrast is resolved through Settings Framework and persisted as a local preference only; no identity or entitlement value may use this preference mechanism.
- Physical-device behavior is reported separately from CI/build qualification.

- Startup is required APK-owned presentation data, never an independently downloaded module. Both historical Startup catalog IDs are ignored by current clients. Other modules remain independently delivered. Fresh offline launch reaches the identity gate without a module download; Google verification still needs network.
