# Ecosystem Android integration

- `java/com/postlain/framework/ecosystem/`: owner-wired Credential Manager Google sign-in handoff, notification permission and public SDK OS-consented APK installer. No product activity/manifest or backend deployment.

New sign-ins mark profile completion pending in encrypted storage before writing account state. A validated server profile or successful immutable username enrollment clears the marker. An interrupted enrollment cannot restore admission. Existing completed sessions without a marker remain compatible.

## Android 154 · Discovery and continuity
Android now searches the authenticated library, local apps, system actions and account notes, with a games-only scope in Console. Imported game formats carry platform hints. Opening them requires a compatible installed handler and a user-granted URI. No emulator or firmware is bundled. Home supports moving groups while unlocked. Studio restores the local media queue. The friends client uses the online POSTLAIN session and one-use invitation codes. Sharing uses Android's explicit chooser. Physical controller, provider, friend and codec compatibility are separate from the signed 153 upgrade journey.
