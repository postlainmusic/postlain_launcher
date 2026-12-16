# POSTLAIN Product Layer
- `CMakeLists.txt`: native Product Layer build and Product qualification targets.
- `application/`: Product bootstrap, lifecycle/session, Library, navigation, settings, discovery, specialized spaces, module/distribution policy, entitlement and recovery.
- `android/`: Android Product host, JNI bridge, POSTLAIN ID UX, permission/special-access orchestration, QR device transfer, distribution/update handoff and platform persistence.
- `IMPLEMENTATION_TRACKER.md`: current PF/PX/PT requirement status and qualification evidence.

Product depends on public Framework contracts. Infrastructure layers do not depend upward on Product.

Current architecture after Product Phases 01-04:
- Phase 01 Product Foundation is technically verified by host + Android compile/link qualification; physical-device validation remains separate.
- Experience/Product functionality uses the native Product application model and Android JNI host. Final visual styling remains Theme-owned.
- Universal Library accepts explicit SAF content plus consented installed-app sources; Product does not silently scan protected user data.
- Heavy replaceable functionality is module territory. Media playback is intentionally a future Media Module; Product owns only catalog/handoff infrastructure required by current scope.
- Production Product admission is POSTLAIN ID gated. Google Credential Manager obtains a token for server verification; backend session/device policy and signed entitlement determine unlock. Offline restore re-verifies the signed lease.
- One-device-per-platform transfer is explicit and target-bound; QR is transport UX, not an authority bypass.
- Android permission policy exposes a broad user-grantable capability envelope for deep configuration while sensitive feature use remains purpose/consent bound.
- Downloadable executable/update artifacts fail closed unless POSTLAIN-authentic and verified by the distribution trust path.
- CI qualification does not imply physical-device, production backend deployment or live commerce acceptance.

The product_scene CTest exercises Android scene assembly and paging against native Framework UI, Navigation, Settings and Composition on the host.
