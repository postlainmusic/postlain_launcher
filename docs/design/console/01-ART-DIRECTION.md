# POSTLAIN Console — Art Direction

Status: Proposed visual direction for owner review. Product behavior remains governed by `docs/ux/POSTLAIN_UX_UI_FOUNDATION.md` and `docs/ux/UI_SEMANTIC_CONTRACT.md`.

## Current direction: Game-first Black Stage

The Home screen is a console surface, not a streaming-service landing page and not a dashboard. The selected game owns the environment. Its genuine key art fills the stage; the interface occupies a few deliberate zones around it.

The current study uses familiar console grammar as the foundation:
- A horizontal Recently Played rail sits in the upper portion of the screen.
- The selected game's artwork becomes the full-screen environment.
- Game identity and the primary Play action sit in the lower-left action zone.
- Options remains adjacent to Play and opens a compact contextual surface.
- Library is the terminal destination of the game rail.
- Search, Settings and identity stay in the system header.
- Personal is a deliberate mode switch, not a response to rotation or controller attachment.

This composition deliberately moves away from the previous lower-rail / large-left-hero arrangement, which read too much like a generic streaming catalogue.

## Visual character

- Cinematic First, Immersive Cinematic Minimalism.
- True black and graphite as the stable system field. No permanent purple/blue accent.
- Real game artwork supplies the color, contrast and atmosphere. POSTLAIN does not recolor or blur it into generic wallpaper.
- A restrained black scrim protects text legibility without hiding the art.
- Typography is large, compact and editorial, with strong scale contrast rather than decorative labels.
- Game covers are portrait artwork with a precise focus edge, not rounded cards.
- System UI is monochrome. Accent color is earned by the selected game's own artwork or a meaningful state.
- The protected metallic POSTLAIN P emblem remains unchanged wherever the actual brand asset is used.

## Material rules

**The game image is the material.** Do not add floating orbs, random 3D geometry, decorative ribbons, synthetic particles, blurred app icons, stock space scenes or fake key art to make the screen look expensive.

Use:
- Edge-to-edge selected-game artwork.
- A controlled left and lower scrim.
- A fine, high-contrast focus outline.
- Opaque, compact contextual surfaces only where an action requires them.
- Clean negative space around the title and action zone.

Avoid:
- Glassmorphism as a default surface.
- Repeated gradient meshes and blue-violet glow.
- Oversized shadows, decorative grain and constant parallax.
- Equal-weight cards or bento layouts on Console Home.
- Fake metadata, fake notifications or fake system states.

## Motion grammar

Motion explains selection and preserves spatial continuity:
- Focus feedback is immediate and visible.
- Moving through the rail changes the selected game and crossfades its artwork.
- The game title updates with the selected item.
- Options opens near the invoking item and returns focus to that exact item on close.
- Play never waits for a decorative transition.
- Transitions are interruptible and reduced-motion removes non-essential movement.

The prototype uses bounded opacity/transform transitions. It does not use continuous particles, large backdrop blur, or layout-affecting animation.

## Controller and accessibility rules

- Every visible action is reachable by D-pad / digital controller input.
- Focus is visible without hover.
- Left/right follows the visual rail order; Library is the terminal rail action.
- Back closes contextual surfaces and restores prior focus.
- The empty state removes game art and game actions rather than leaving fake content in place.
- Reduced motion is respected; text and focus remain legible over the art.
- The production renderer must use the semantic contract and host data, not prototype-only hard-coded game data.

## Current study

- Interactive study: [Console Home — Art Direction Study 02](../../../design-demo/console-home-v2.html)
- Research corpus: [Research Register](12-RESEARCH-REGISTER.md)
- The study is a design proposal, not an owner-approved theme or native Android implementation.

## Evidence hierarchy

1. Locked POSTLAIN UX/UI Foundation and semantic contracts.
2. Official PlayStation, Xbox, Android TV, Fire TV, Samsung TV and Steam platform documentation.
3. Credited product designer case studies and studio-authored game UI breakdowns.
4. Nielsen Norman Group and accessibility research for navigation, feedback, motion and legibility.
5. Secondary reviews and community discussion as supporting context only.

See [Research Register](12-RESEARCH-REGISTER.md) for screened sources, inspection status, synthesis and limitations.

## Approval gate

Review the Home composition, artwork treatment, material rules, motion intensity and controller focus path before this direction is carried into the complete Console visual system. No Android product source is changed by this design study.
