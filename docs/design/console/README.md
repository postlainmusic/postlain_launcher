# POSTLAIN Console Design Blueprint

This directory contains the eleven requested design deliverables. They are design proposals for review, not production implementation instructions that override the locked UX contracts.

## Deliverables

1. [Art Direction](01-ART-DIRECTION.md)
2. [Design Thinking](02-DESIGN-THINKING.md)
3. [Layout & Composition](03-LAYOUT-COMPOSITION.md)
4. [Color System](04-COLOR-SYSTEM.md)
5. [Interface Design System](05-INTERFACE-DESIGN.md)
6. [UX / Interaction Model](06-UX-INTERACTION.md)
7. [Console Home](07-CONSOLE-HOME.md)
8. [Library](08-LIBRARY.md)
9. [System](09-SYSTEM.md)
10. [Studio](10-STUDIO.md)
11. [Other Screens & States](11-OTHER-SCREENS.md)

## Authority and boundaries

- Product behavior: `docs/ux/POSTLAIN_UX_UI_FOUNDATION.md`
- Semantic regions and behavior: `docs/ux/UI_SEMANTIC_CONTRACT.md`
- Native frontend host contract: `docs/ux/FRONTEND_HANDOFF_CONTRACT.md`
- Project scope / current phase: `AGENTS.md`, `docs/framework/MASTER_PROGRESS.md`
- This blueprint proposes visual language and screen composition. It must not change mode persistence, launch semantics, host capabilities, or native architecture.

## Research basis

- Sony Design, PlayStation 5 Design Story: https://sony.com/en/SonyInfo/design/stories/PS5
- PlayStation Blog, next-generation UX: https://blog.playstation.com/2020/10/15/first-look-playstation-5s-next-generation-user-experience
- Xbox Accessibility Guidelines v3.2: https://docs.xbox.com/build/game-principles/accessibility/xbox-accessibility-guidelines
- Xbox XAG 112, UI navigation: https://docs.xbox.com/build/game-principles/accessibility/xag-deep-dives/xag-112-ui-navigation
- Android TV focus system: https://developer.android.com/design/ui/tv/guides/styles/focus-system
- Android TV layouts: https://developer.android.com/design/ui/tv/guides/styles/layouts
- Nintendo Switch OS design, secondary CEDEC reporting: https://nintendoeverything.com/nintendo-talks-about-switchs-os-home-menu-design-resources-have-less-than-200kb

## Current research and visual review

- [Research Register](12-RESEARCH-REGISTER.md): 200 Firecrawl results across ten lanes, deduplicated and screened; 120 sources selected into the register and 23 sources inspected to varying levels, with limitations recorded.
- [Console Home — Art Direction Study 02](../../../design-demo/console-home-v2.html): interactive game-first Home study, isolated from Android product code.

## Review status

All eleven documents are proposals awaiting visual review. The interactive web demo is a design artifact only. It does not connect to native host data and must label any sample content or simulated state clearly. No Android production code is changed by this design phase.
