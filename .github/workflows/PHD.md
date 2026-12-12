# Actions workflows map

- `build_apk.yml`: owner-approved cache-first selective native qualification and manual-only diagnostic APK build. Its automatic push trigger is TEMPORARILY disabled during Group 1 + Group 2 framework source implementation under the 2026-12-05 owner directive; manual workflow_dispatch is reserved for later qualification after source-complete gate.
- No active temporary verification YAML exists in this directory as of the 2026-12-05 source audit. Do not claim CI PASS on newly added Framework source.
- `qualification.yml`: qualification dùng chung, chỉ `workflow_dispatch` (inputs `scope`: changed/governance/host/android/all, `base`). Tái sử dụng `ci_plan.py` và ccache; Android job chỉ biên dịch Java/JNI arm64, không upload APK; quyền `contents: read`.
- `module_publish.yml`: production publisher holds Startup candidates unless `POSTLAIN_FOUNDATION_HOST_RELEASE` meets the package's minimum release and `POSTLAIN_STARTUP_ROLLOUT_APPROVED=true`; unset values default to host 141 and no approval.
