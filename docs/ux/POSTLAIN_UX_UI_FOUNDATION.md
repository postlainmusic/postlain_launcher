# POSTLAIN UX/UI Foundation

Status: LOCKED UX FOUNDATION
Scope: Product experience behavior and visual-system constraints. This document does not lock a theme.

## 1. Product hierarchy

POSTLAIN has two persistent modes.

### Console
Console is the primary gaming experience.
- Landscape-first and controller-first.
- Gaming is the dominant task.
- The current mode persists across relaunches.
- Rotation or controller connection must never silently switch modes.
- Console -> Personal is a deliberate action through the mode control at the bottom-right.

### Personal
Personal is a secondary, full-capability daily Android launcher.
- Portrait-first and touch-first.
- It supports normal phone use without pretending to be a vertical Console.
- Personal -> Console is exposed directly on Personal Home.
- The current mode persists across relaunches.
- Home is adaptive by default, but the user can override, arrange and lock the layout.

Both modes share POSTLAIN ID, library, data, module infrastructure and continuity state while retaining independent navigation state.

## 2. Entry and continuity

First run follows the approved product onboarding: Welcome -> language/region -> mandatory POSTLAIN ID -> device configuration -> mode selection -> permissions/default launcher -> personalization -> Preparing -> Home.

Normal launch prepares Home before presenting entry. No percentage, progress bar or spinner is part of the intended experience. Press-to-enter is shown only after Home is ready. Normal resume returns directly to the active mode.

Switching modes is seamless. A running game does not define the mode. POSTLAIN decides whether background games remain running or are suspended based on resources, thermal state, battery and workload. Returning to Console prioritizes immediate continuation of the active game.

Only one game is foreground. Multiple games may be retained. Runtime decides whether each retained game is running, suspended or evicted. These states stay visually quiet by default and become visible on focus or when relevant.

## 3. Console Home

Console Home is intentionally sparse.

Primary rail:
1. Recently Played
2. Recent games
3. Library entry at the end of the rail

Primary game activation launches the game immediately. It does not insert a mandatory detail screen.

Options opens a contextual quick surface. Deeper Game Info / Manage actions may enter a full game-management experience.

System information is event-driven rather than permanently occupying Home. Network problems, active downloads, updates, thermal/performance events and other meaningful state may surface when relevant and recede when resolved.

Game hero/background is a semantic presentation region, not a hard-coded visual. Themes may render it dynamically, statically, minimally or with other supported treatments.

## 4. Unified Library

Library is unified across gaming platforms.

Default behavior prioritizes installed/playable content. It supports:
- All / Installed / Available state filtering.
- Platform filtering without creating separate UX silos.
- Search.
- Locally installed games, account-owned games and downloadable/available games.

Platform is metadata and filtering context, not a separate product shell.

## 5. Search

### Console Search
Console Search is gaming-only but ecosystem-wide. It may resolve installed games, owned games, available games, platform/module capabilities and gaming actions. Playable-now results receive priority.

### Personal Universal Search
Personal Search is an action engine, not only an app list. It may resolve apps, games, settings, files, contacts, POSTLAIN content, modules and system actions. Search providers may be extended through modules.

Results are context-aware and can prioritize likely intent, but the user remains able to choose any result.

## 6. Downloads and updates

Download/update UI is transient and contextual.
- Progress may attach lightly to the relevant game.
- Active transfers may create temporary Home/Overlay presence.
- Transfer UI recedes when no longer relevant.
- A full management surface remains available without permanently consuming Home space.

## 7. POSTLAIN Gaming Overlay

The Gaming Overlay is a core POSTLAIN experience and must not be designed as a copy of PlayStation, Xbox, Steam, Android quick settings or conventional fixed-panel overlays.

It is intended to be callable over every game as a POSTLAIN system capability. Game-specific cooperation is not part of the UX contract.

Opening the Overlay does not pause the game by default. The game continues running behind it.

### Organic interaction language
The Overlay is not a collection of rigid mechanical rectangles. Its primary spatial metaphor is an organic, soft, ribbon-like interaction field:
- It has no mandatory fixed origin edge.
- It appears as though an existing POSTLAIN layer becomes visible and forms around relevant content.
- It can gather, stretch, bend, separate and dissolve.
- Visual geometry may float and feel fluid while focus targets and input behavior remain deterministic.
- The system must remain readable and controllable under controller and touch input.

The ribbon metaphor is a behavior and motion language, not a single literal graphic asset.

### Context intelligence
Overlay composition is adaptive. It does not expose one permanent long menu.

POSTLAIN may prioritize and act on current conditions including game state, performance, thermal pressure, battery, background workload, downloads, connectivity and notifications.

Adaptive Intelligence may proactively optimize background work, downloads, performance policy and resources. User-visible interventions must be explainable and overridable when they materially change experience.

Notifications are context-aware. Low-value interruptions may be retained for later. Important communication or system events may surface lightly through POSTLAIN's interaction language. Priority people/apps can be user-configurable.

Home from the Overlay returns to Console without requiring the game to close. Runtime chooses keep-running versus suspend according to current constraints.

## 8. Personal Home

Personal is a premium daily launcher, not a generic Android launcher with gaming decoration.

It must support the expected launcher primitives such as apps, folders and widgets while applying POSTLAIN's adaptive organization.

Default:
- POSTLAIN may adapt ordering/presence to context and habits.
- The user can freely override placement.
- The user can lock a preferred layout.
- Console access is a first-class Home action.
- Gaming remains one action away without dominating ordinary phone use.

## 9. POSTLAIN ID presence

POSTLAIN ID is an identity layer, not a permanently repeated avatar button.

Identity becomes visible when meaningful: profile, cloud state, activity, social, device or synchronization contexts. It recedes when it adds no value.

## 10. Spatial and motion language

All POSTLAIN surfaces share one spatial/motion language.

Intensity differs by context:
- Gaming Overlay: strongest and most expressive.
- Console: expressive, immersive and game-centric.
- Personal: restrained, practical and comfortable for daily use.

Transitions between Console, Personal, Home, Library, game and Overlay should feel spatially continuous rather than like unrelated Android activities opening and closing.

The system may use formation, dissolution, depth, flow, soft deformation and continuity. It must not require every surface to be a literal ribbon.

## 11. Perceived-instant performance

Responsiveness outranks decorative completion.

- Input receives immediate feedback.
- Animation must not block an interaction whose destination is ready.
- Motion can continue around an already-responsive interaction.
- Visual complexity scales down automatically under constrained GPU/CPU/thermal/workload conditions.
- Reduced complexity must preserve POSTLAIN's motion identity rather than abruptly becoming a different UI.
- Hit targets, focus movement and controller navigation remain deterministic regardless of visual deformation.

## 12. Theme boundary

UX contracts behavior, hierarchy, semantic regions, focus and motion intent.

Theme controls visual expression such as palette, material treatment, hero/background rendering, typography choices within readability constraints, effects and supported motion styling.

A theme must not change:
- primary activation semantics;
- mode persistence;
- navigation meaning;
- accessibility/focus correctness;
- safety-critical or permission behavior;
- the rule that animation never blocks ready interaction.

## 13. Initial UI implementation target

The first concrete UI surface is Console Home.

Its implementation contract:
- landscape;
- controller-first;
- Recently Played rail;
- Library at rail end;
- primary activation launches immediately;
- Options exposes contextual actions;
- bottom-right deliberate Personal-mode control;
- event-driven system state only;
- semantic game hero/background region;
- focus and layout independent from theme;
- perceived-instant input;
- scalable motion/effects.

Visual design may now iterate without reopening these UX decisions unless a product requirement changes.
