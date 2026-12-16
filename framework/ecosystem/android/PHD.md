# Ecosystem Android integration

- `java/com/postlain/framework/ecosystem/`: owner-wired Credential Manager Google sign-in handoff, notification permission and public SDK OS-consented APK installer. No product activity/manifest or backend deployment.

New sign-ins mark profile completion pending in encrypted storage before writing account state. A validated server profile or successful immutable username enrollment clears the marker. An interrupted enrollment cannot restore admission. Existing completed sessions without a marker remain compatible.
