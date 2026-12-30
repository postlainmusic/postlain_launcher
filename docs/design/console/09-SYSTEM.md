# POSTLAIN Console — System Specification

## Job
Expose system configuration and device state without turning the experience into a generic Android settings clone.

## Information architecture
- Overview / Device
- Display & Appearance
- Input & Controller
- Audio
- Accessibility
- Storage & Library
- Updates
- Identity & Account
- About / Diagnostics (advanced details separated)

Only ship categories backed by actual host capability. Hide or mark unsupported capabilities honestly.

## Layout
Wide: left category rail and right detail pane. Compact landscape: category chooser then detail view. Keep title, back and category context stable. Settings with dependencies explain impact before change.

## Interaction
- Toggles update immediately only after host confirms or use optimistic UI with rollback.
- Sliders show exact values, step and reset.
- Destructive / sign-out / data-reset actions require a clear consequence and confirmation.
- Update flow distinguishes checking, available, downloading, verifying, OS installation consent, complete and failure. Android-owned installer prompts remain OS-owned.
- Mode switching is a separate explicit flow and preserves per-mode navigation state.

## Device screen
Show factual device model, OS, display, input connection and runtime capability only when supplied by trusted host. Do not infer GPU, temperature or performance from decorative mock metrics.

## Accessibility
High contrast, UI scale and reduced motion are first-class, easy to reach and usable before other customization.