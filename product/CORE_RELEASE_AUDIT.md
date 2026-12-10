# Android core release readiness

Hold release. v115 exports five Activity JNI methods for bootstrap, ABI and distribution only. A successful bootstrap does not establish availability of every engine subsystem.

This branch adds a bounded Android text scene reader for previously installed private startup data on next launch. It supports static gradients, scrolling and manual progression. Identity actions stop progression. This is partial compatibility, pending Android compilation and execution.

Before freezing the host, verify

* FC, controller, platform, framework and EE entry points in the linked release binary and lifecycle. Restore surface, input, audio and rendering bridges independently of product screens.
* Define versioned scene, asset and action contracts with capability checks. Route authentication via trusted native services. Require authenticated sessions for protected operations. Support motion, controller focus, localization and accessibility.
* Preserve signed catalog checks. Verify cached bytes on reopen, repair missing files, atomically switch generations and restore last healthy generation on failure. Expose update outcomes. Current data lives in private storage. Specify shared export and private trust boundaries.
* Restore signed APK upgrade support separately from module delivery. Check package, signer and increasing version before Android installation.
* Exercise clean install, offline restart, bad signatures, rollback, unsupported contracts and two independent module upgrades on the same APK hash. Align release workflow and main branch before shipping.
