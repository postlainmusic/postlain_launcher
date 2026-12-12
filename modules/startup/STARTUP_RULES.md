# Startup module rules

- Keep presentation data declarative; do not embed executable code, credentials, identity tokens or user profile data.
- Preserve host ABI 1.x compatibility and declare the minimum Foundation host release for every capability the module consumes.
- Restrict actions to the host allowlist. Identity remains verified by the Android host; the module cannot mint identity or bypass first-run gates.
- Keep user-facing warning text intact and as one wrapping text element; do not bake text into images.
- Declare bounded background palette, wave intensity, spatial cycles and timeline speed in the module; the host renders the same monotonic ambient layer through Startup and Home.
- Never publish a candidate until its minimum host release is active for the rollout cohort and explicit rollout approval is enabled.
- Package assets only through the deterministic release tool and retain the prior published artifact for rollback.
