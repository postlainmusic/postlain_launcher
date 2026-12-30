# POSTLAIN Console — Color System

## Palette architecture
The palette is a neutral ink foundation plus one semantic highlight family. The game artwork supplies contextual color, but must never redefine system semantics. Do not make every screen purple simply because the existing demo used blue-violet.

## Foundation tokens (initial proposal)
- `ink-0`: #05070D, deepest scene / backdrop.
- `ink-1`: #0A0F1A, primary application field.
- `ink-2`: #111A29, raised structural surface.
- `ink-3`: #1A2638, selected/interactive surface.
- `text-primary`: #F4F6FB.
- `text-secondary`: #B7C1D1.
- `text-muted`: #8491A5.
- `line-subtle`: rgba(221,231,248,.14).
- `focus-core`: #F4F7FF, high-visibility focus outline.
- `accent-spectral`: #AFC6FF, restrained POSTLAIN interaction accent proposal.

## Usage rules
- 75–85% neutral dark field; accent is used for focus, active state and selected system actions, not decorative glow.
- Text contrast is checked against the actual composite background, not the nominal surface token.
- Game artwork is allowed to be colorful; text and controls receive a local contrast scrim only where needed.
- Error, warning and success colors are semantic, never chosen for visual decoration. Never rely on color alone.
- High-contrast mode increases separation and outline clarity. Reduced-transparency mode replaces blur with opaque surfaces.
- Colorblind-safe states use shape, label, icon and state text in addition to hue.

## Surface/material rules
Use three levels: scene, structural surface, transient overlay. Cards are not a default container. Blur is reserved for small/fixed overlays; large scrolling regions use solid surfaces to protect GPU budget. Borders are quiet except focus/selection. Focus ring sits outside clipping.

## Validation
Check contrast with WCAG methods, real artwork underlays, 100%/115%/130% UI scale and high-contrast preference. Tokens are proposed and need owner approval before production lock.