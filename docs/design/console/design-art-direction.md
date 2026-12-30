# POSTLAIN Console — Art Direction & Motion Design

**Document:** Design presentation / visual direction proposal  
**Scope:** POSTLAIN Launcher · Console mode · Landscape-first  
**Status:** Proposed art direction for owner review. Not yet owner-approved and not an implementation specification.  
**UX authority:** `docs/ux/POSTLAIN_UX_UI_FOUNDATION.md` and `docs/ux/UI_SEMANTIC_CONTRACT.md`  
**Reference authority:** `docs/design/console/00-REFERENCE-STRATEGY.md`

---

## 01. The creative idea

### A game console that feels like entering a world, not opening an app

POSTLAIN Console should feel like a premium gaming environment with the restraint and clarity of a modern console interface. The player arrives in a quiet, dark space. The selected game becomes the dominant world in that space. Artwork, light, depth and interface respond to the player's focus, while navigation remains immediate and predictable.

The visual identity is not built from neon outlines, random particles or layers of glass panels. It is built from **large-scale game imagery, controlled darkness, precise typography, deliberate negative space and a small number of carefully composed spatial layers**.

The interface should have presence without competing with the game. The game owns the emotion; POSTLAIN owns the frame, the transitions and the quality of the experience.

### Creative keywords

- **Immersive:** the selected game's environment occupies the screen as a real visual world.
- **Composed:** every element has a clear position, scale and reason to exist.
- **Tactile:** focus and selection feel physical through shape, scale, contrast and motion.
- **Quietly luxurious:** premium through proportion, image quality, restraint and finish, not ornament.
- **Responsive:** the interface reacts immediately; animation never holds an action hostage.
- **Continuous:** screens belong to one visual environment and transition through shared spatial logic.

### What this direction is not

- Not a generic Android launcher or SaaS dashboard.
- Not a wall of equally weighted cards.
- Not a cyberpunk theme made from purple neon, glowing borders and floating particles.
- Not a literal imitation of PlayStation branding, icons, proprietary artwork or protected assets.
- Not a cinematic intro that makes the player wait before using the console.
- Not a fixed visual treatment for every game. The selected game's artwork remains the source of the environment.

---

## 02. Reference and design philosophy

POSTLAIN learns from established console conventions before differentiating its visual identity.

1. **PlayStation 5 is the primary reference:** game-led Home, continuity between game and system surfaces, direct primary action, contextual quick access and strong visual hierarchy.
2. **Xbox is the secondary reference:** predictable focus movement, navigation consistency, readable system surfaces, library organization and game management.
3. **Nintendo is the tertiary reference:** direct launch, low decision count, recognizable affordances and compact high-frequency system controls.

The goal is to reproduce proven experience mechanics where they help the player, not to copy protected brand expression.

Sony's published PS5 design story is particularly relevant because it describes a coherent design universe spanning hardware, system UI and communication. POSTLAIN should apply the same principle at its own scale: Home, Library, game information, Settings and Overlay should feel related even when their layouts and purposes differ.

**Reference material**
- [Sony Design — PlayStation 5 Design Story](https://www.sony.com/en/SonyInfo/design/stories/PS5/)
- [PlayStation Blog — First look at PS5's next-generation user experience](https://blog.playstation.com/2020/10/15/first-look-playstation-5s-next-generation-user-experience/)
- [PlayStation Support — Customize the PS5 Control Center](https://www.playstation.com/en-us/support/games/customize-ps5-control-center/)
- [Xbox Accessibility Guideline 112 — UI Navigation](https://docs.xbox.com/build/game-principles/accessibility/xag-deep-dives/xag-112-ui-navigation)
- [Nintendo Support — Switch 2 HOME Menu](https://support.nintendo.com/sg/switch2/play/use/homemenu)

These sources inform the interaction and composition principles. The visual direction below is a POSTLAIN proposal, not a claim that these platforms use the same art direction.

---

## 03. Visual world

### 3.1 Composition

The screen is treated as one large environment, not a collection of UI cards.

- **Background plane:** full-bleed selected-game landscape artwork. It should retain the artwork's important subject and original atmosphere.
- **Atmosphere plane:** restrained tonal treatment that supports legibility without flattening the image. Prefer carefully shaped dark gradients and local contrast over a uniform black veil.
- **Content plane:** game title, short supporting information and the primary action. This plane is editorial and stable, not scattered across the screen.
- **Navigation plane:** the horizontal game rail and quiet system navigation. It is clear and tactile, with focus unmistakable from shape, scale, position and contrast.
- **Context plane:** temporary surfaces such as Options and system status. They appear only when relevant and should not permanently occupy the Home composition.

The layers should have visible separation, but not look like unrelated floating windows. Their alignment, light response and motion should make them feel like parts of one composed scene.

### 3.2 Palette and light

The foundation is near-black and charcoal, with neutral whites and controlled cool undertones. The selected game's artwork supplies most of the color.

- Deep charcoal and near-black establish visual quiet.
- Warm or cool highlights may come from the game artwork, not from a mandatory global neon accent.
- White is reserved for high-priority text, focus and primary actions.
- Secondary text is muted but remains readable at television distance.
- Avoid excessive saturation, bloom, chromatic aberration and permanently glowing edges.

The theme must remain adaptable to bright, warm, low-contrast or visually busy game artwork. A single global gradient must not be assumed to work for every title.

### 3.3 Material and depth

Use a small material vocabulary:

- **Environment:** photographic or rendered game artwork, full-bleed and high-resolution.
- **Navigation:** clean, mostly opaque content tiles with precise edges and a clear focus state.
- **Context surfaces:** dark, solid or subtly translucent surfaces with enough opacity to preserve text clarity.
- **Light:** soft environmental spill, restrained shadow and local contrast.
- **Depth:** created primarily by image scale, crop, parallax and controlled foreground/background separation.

Do not use blur as a substitute for depth. Do not put glass on every surface. Material treatment should communicate hierarchy and context.

### 3.4 Typography

Typography should feel contemporary, confident and highly legible at a distance.

- Large game titles use a strong display scale with controlled tracking and compact line-height.
- Supporting copy stays short and secondary.
- Navigation labels use restrained size and deliberate letter spacing.
- System information uses clear numeric alignment and stable labels.
- Avoid overly thin fonts, extreme tracking on long text, and tiny all-caps labels for essential actions.

Long titles, localization and accessibility scaling must be considered from the beginning. Typography may adapt to available width without pushing primary actions off-screen.

### 3.5 Image direction

The selected game's key art is not a decorative wallpaper. It is the central content of the scene.

- Prefer genuine, licensed or otherwise authorized landscape artwork.
- Preserve the focal subject and meaningful composition when cropping.
- Use the strongest available resolution; do not upscale small thumbnails as if they were hero assets.
- Artwork transitions should feel like a change of environment, not a slideshow.
- If artwork is missing, use a designed neutral fallback that does not fabricate game imagery or ownership.
- Sample fixtures in prototypes must remain visibly identified as sample data.

---

## 04. Console Home — hero scene

### Scene intention

The player enters directly into the game-selection environment. The currently focused game owns the background and gives the Home screen its identity. The player can understand the current selection and launch or resume it without entering a mandatory detail page.

### Composition

**Upper area**
- A quiet POSTLAIN wordmark and a small CONSOLE mode label sit at the top-left.
- Search, Settings and Profile remain secondary system destinations at the top-right.
- System chrome is visually quiet and must not compete with game artwork.

**Main content area**
- The selected game's title is the strongest text element.
- A short description or useful contextual detail may sit below it when real data is available.
- Play or Resume is the primary action.
- Options is secondary and opens a contextual quick surface.
- The action area stays in a stable region as game focus changes, avoiding unnecessary layout jumps.

**Game rail**
- A horizontal Recently Played rail is the main navigation surface.
- The focused tile is clearly larger or more prominent through a controlled combination of scale, elevation, opacity and contrast.
- Adjacent tiles remain visible as context.
- Library is the terminal item in this rail. It is not duplicated as a header destination.
- The rail must remain legible and controllable at the target landscape viewport.

**Lower chrome**
- The deliberate Personal mode control remains secondary and separated from the game rail.
- Controller hints appear only when useful and should not become a permanent decorative footer.

### Background behavior

The background belongs to the selected game. It may use a slow, low-amplitude camera drift or layered parallax when the source artwork supports it. The motion should be subtle enough that the screen still feels settled. No constant zoom loop, random particle field or obvious wallpaper animation.

When the player moves focus to another game, the background transitions to that game's artwork with a controlled crossfade and depth shift. The incoming artwork should be recognizable early in the transition; the UI should not disappear for dramatic effect.

### Home motion sequence

1. **Initial ready state:** Home is already prepared before press-to-enter is presented, according to the locked Entry contract. No progress bar, percentage or spinner is introduced.
2. **Enter Console:** the existing scene resolves into the Home composition. Background establishes first; navigation and content settle into their stable positions. The transition is short and does not delay input.
3. **Move game focus:** the rail responds immediately to directional input. The focused tile gains prominence; adjacent tiles gently rebalance. The hero content updates with the selected item.
4. **Change game environment:** outgoing and incoming artwork overlap briefly in a controlled crossfade. A small scale or depth offset differentiates the layers. Text updates after the new artwork has become identifiable.
5. **Activate Play/Resume:** the action receives immediate visual feedback. Launch state is handed to the host without waiting for decorative animation to finish.
6. **Open Options:** a contextual surface forms near the selected game/action area. It should feel attached to the current context, not like an unrelated full-screen dialog.
7. **Return from a surface:** the surface dissolves or retracts; the exact invoking focus and selected game are restored.

---

## 05. Scene direction — screen by screen

The following are visual proposals for the Console experience. They do not change the semantic regions, navigation graph or product behavior defined by the UX contracts.

### 05.1 Entry / System Arrival

**Purpose:** establish readiness and hand control to the player without turning startup into a long cinematic.

**Visual**
- Begin from a calm, near-black field.
- POSTLAIN identity is presented with precise scale and high contrast.
- The transition into Console should reveal the prepared game environment, not build an elaborate abstract logo animation.
- Avoid fake system diagnostics, decorative loading percentages or a progress indicator that does not represent real work.

**Motion**
- Use a brief opacity and spatial reveal, with a slight depth settle.
- The Home environment may become visible behind the identity as the entry layer recedes.
- Keep the press-to-enter interaction available as soon as Home is ready.
- Returning users resume directly according to the Entry contract; do not replay first-run theatrics.

### 05.2 Console Home

**Purpose:** choose and launch a game immediately.

**Visual**
- Full-bleed selected-game artwork.
- Quiet upper navigation.
- Strong title and Play/Resume action in the hero zone.
- Horizontal Recently Played rail with Library at its end.
- No permanent telemetry dashboard, duplicated Library tab or unnecessary status widgets.

**Motion**
- Low-amplitude background drift only when it adds depth.
- Focus uses a crisp, physical change in tile scale, position and contrast.
- Hero content changes in coordination with artwork.
- All focus movement remains deterministic and immediate.

### 05.3 Game Focus / Game-to-Game Transition

**Purpose:** make a new selection feel like a new game environment while keeping the player oriented.

**Visual**
- The new artwork takes over the environment.
- The selected tile becomes the visual anchor in the rail.
- The title and primary action update in a stable hero region.
- Do not add a second competing hero panel or a pile of floating metadata.

**Motion**
- Incoming artwork fades in over the outgoing artwork.
- A subtle scale differential or directional drift creates depth.
- The outgoing image recedes; it must not smear or blur into an unreadable color wash.
- The rail tile responds immediately; the artwork transition may continue independently.
- Text should not jump through multiple positions. Use a short, coordinated replacement.

### 05.4 Options / Contextual Quick Surface

**Purpose:** expose a small set of actions relevant to the currently selected game.

**Visual**
- A compact dark surface with a clear title and readable action rows.
- The surface is visually attached to the selected game's context.
- Use restrained translucency only if the background cannot compromise readability.
- Avoid a giant centered modal for a small contextual action set.

**Motion**
- The surface forms from its anchor using a short position/opacity transition.
- Focus enters the first valid action predictably.
- Back dismisses the surface and restores focus to the invoking game tile or control.
- Opening and closing should feel like one reversible motion.

### 05.5 Game Information

**Purpose:** provide deeper information without interrupting the direct launch path from Home.

**Visual**
- Expand the game's identity into a dedicated information composition.
- Use a strong artwork region, a clear title and a structured information hierarchy.
- Separate primary action from secondary facts and metadata.
- Show only information actually available from the host or a verified provider.

**Motion**
- Transition from Home by carrying the selected game's artwork and identity forward.
- Expand the content plane while the Home rail recedes.
- Returning collapses the information plane back into the same selected game and focus state.
- Avoid a hard cut to an unrelated app-like page.

### 05.6 Unified Library

**Purpose:** browse the complete gaming collection with predictable filtering and return behavior.

**Visual**
- Shift from the single-game hero composition to a collection-first layout.
- Use a clear hierarchy for All, Installed and Available states.
- Platform is filter metadata, not a separate navigation silo.
- Artwork tiles should be consistent enough to scan, but not forced into an equal-weight dashboard grid.
- Search and filters should remain easy to locate without dominating the collection.

**Motion**
- The Home rail expands or recedes into the broader collection space.
- The selected game context may be retained as a subtle continuity cue.
- Filter changes update content without rebuilding the entire screen unnecessarily.
- Back returns to Home with the previous selection and scroll/focus context preserved.

### 05.7 Game Management

**Purpose:** manage only operations the current host actually supports.

**Visual**
- Use a clear operational hierarchy: game identity, current state, available operations and operation feedback.
- Status and progress are tied to the relevant game.
- Destructive or irreversible actions must be clearly distinguished and confirmed according to product rules.

**Motion**
- Progress changes are calm and data-driven, not decorative.
- A completed or failed operation changes state with concise feedback.
- Do not imply install, update, storage or ownership capabilities that are not connected.

### 05.8 Search

**Purpose:** find games and gaming actions quickly.

**Visual**
- A focused search surface with a clear input, useful result hierarchy and visible playable-now priority when backed by real state.
- Keep the game environment as a restrained context layer where appropriate.
- Avoid turning Search into a generic web-search dashboard.

**Motion**
- Search surface appears quickly and accepts input immediately.
- Results update without unnecessary page-wide movement.
- Focus moves predictably between input, results and filters.
- Back returns to the prior game context.

### 05.9 Settings

**Purpose:** expose system configuration through a familiar, consistent console navigation model.

**Visual**
- Category navigation is stable and easy to scan.
- Settings content uses clear labels, current values and understandable consequences.
- Controls have visible focus, selected, disabled and changed states.
- Avoid decorative background effects behind dense settings content.

**Motion**
- Category changes use restrained lateral or crossfade transitions.
- Setting changes respond immediately and provide concise confirmation when needed.
- Back restores the previous category and focus.
- Motion intensity is lower than Home's game-environment transitions.

### 05.10 Gaming Overlay

**Purpose:** provide POSTLAIN system capabilities over a running game without making the player feel they have left it.

**Visual**
- This is the most distinctive POSTLAIN surface.
- Its spatial language is an organic, soft ribbon-like interaction field, not a row of rigid mechanical panels.
- The ribbon is a motion and behavior metaphor: it may gather, stretch, bend, separate and dissolve around relevant content.
- Focus targets and controls remain geometrically clear and deterministic.
- Contextual information is prioritized; the overlay does not become a permanent long menu.

**Motion**
- The overlay appears as though a POSTLAIN layer becomes visible within the current game context.
- It forms around the relevant action group rather than always sliding from a fixed screen edge.
- Focus movement may cause the field to stretch or reshape subtly.
- Dismissal dissolves the field and returns to the exact game context.
- The game continues behind it by default, according to the UX contract.
- Reduced-motion mode preserves clear state changes while minimizing deformation and travel.

### 05.11 Personal Mode Transition

**Purpose:** make the deliberate transition between persistent modes feel connected without designing Personal Home in this Console-first phase.

**Visual**
- The transition should retain POSTLAIN's material and spatial identity.
- Console's game-led environment recedes; the Personal mode environment takes ownership.
- Do not show a competing Personal dashboard inside Console Home.

**Motion**
- Use a clear, reversible handoff between landscape Console and portrait Personal contexts.
- Respect device rotation and safe-area changes.
- Do not silently switch mode because of rotation or controller connection.
- Personal Home itself remains outside this document's detailed visual scope.

---

## 06. Motion language

### 6.1 Motion principles

Motion communicates focus, context, hierarchy and continuity. It is not decoration.

1. **Input first:** focus and action feedback begin immediately.
2. **Short travel:** UI surfaces should not travel long distances without a clear spatial reason.
3. **Depth over spectacle:** use scale, parallax and layered opacity sparingly.
4. **One choreography:** related elements move as one composition, not as independent animations.
5. **Stable destination:** every transition lands in a clear, still state.
6. **Reversible interaction:** opening and closing a contextual surface should feel like opposite directions of the same movement.
7. **Adaptive quality:** reduce secondary effects under load while preserving core identity and navigation.
8. **Reduced motion:** provide an accessible low-motion expression without changing semantics.

### 6.2 Motion vocabulary

| Motion | Meaning | Typical use |
|---|---|---|
| Reveal | A scene becomes available | Entry, new surface |
| Settle | Elements reach their resting position | Home arrival |
| Crossfade | One visual environment replaces another | Game artwork change |
| Depth shift | Foreground/background relationship changes | Game focus, scene transition |
| Expand | A context becomes a deeper surface | Game Information, Library |
| Form | A contextual surface takes shape | Options, Overlay |
| Dissolve | A temporary layer recedes | Dismissal, return |
| Rebalance | Related elements adjust around focus | Game rail |
| Pulse | Brief confirmation of a state change | Action acknowledgement only |

Avoid spring/bounce motion by default. If used, it must be subtle and must not make system navigation feel playful or imprecise.

### 6.3 Timing and easing — initial design targets

These are starting ranges for prototype exploration, not final measured values or a mandate to delay interaction.

| Motion class | Initial target | Easing intent |
|---|---:|---|
| Input/focus acknowledgement | 80–140 ms | Immediate, controlled ease-out |
| Tile focus change | 140–220 ms | Smooth ease-out, no overshoot |
| Text/content replacement | 140–220 ms | Short crossfade with minimal travel |
| Context surface open/close | 160–240 ms | Ease-out on entry, ease-in on exit |
| Game artwork transition | 350–600 ms | Layered crossfade and restrained depth |
| Scene-level transition | 250–450 ms | Spatially coherent, no long cinematic hold |
| Ambient drift | 8–20 s per subtle cycle, if used | Continuous and low amplitude |

Actual timings must be tested on target hardware and tuned by perceived responsiveness. A ready action must not wait for a visual transition to finish.

### 6.4 Focus motion

Focus must be recognizable without relying on glow alone.

Use a coordinated combination of:
- tile scale and position;
- crisp edge or shape change;
- contrast and opacity;
- a small elevation or shadow change where it helps;
- optional restrained highlight treatment.

Do not let the focus ring clip at screen edges. Do not animate every neighboring tile independently. Keep the selected state stable when the user changes input device.

### 6.5 Ambient motion

Ambient motion is optional and subordinate to content.

- Use only when the artwork has enough depth or a suitable source for layered movement.
- Keep movement slow and low amplitude.
- Avoid constant particles, scanning lines, floating dust, fake lens flares and repeating zoom loops.
- Stop or reduce ambient effects when they distract from input, reduce legibility or consume excessive resources.

---

## 07. Sound direction

Sound should make interaction feel precise and premium without turning Home into a soundtrack player.

- **Focus:** quiet, short, consistent feedback.
- **Confirm:** a more definite but restrained response.
- **Back/dismiss:** a softer return cue.
- **Context surface:** a subtle formation cue only if it improves clarity.
- **Scene transition:** a short tonal or spatial cue that supports continuity.
- **Ambient:** optional and very low in prominence; never compete with game audio.

No sound should be required to understand state. Provide system-level mute/volume behavior and respect user settings. Avoid generic sci-fi beeps, loud whooshes and repeated sounds on every frame of focus animation.

---

## 08. State and accessibility expression

The art direction must cover real states rather than only the ideal screenshot.

- **No recent games:** no invented hero artwork or Play action. Present a clear Library route and an intentional empty composition.
- **Missing artwork:** use a neutral fallback with the game's real identity; never fabricate key art.
- **Unavailable game:** show the actual unavailable state and valid next action.
- **Launching:** communicate launch state only when the host reports it.
- **Suspended or retained game:** reveal status only when useful.
- **Download/update:** attach progress to the relevant game and let transient status recede when resolved.
- **Network/system issue:** show contextual status only when it matters.
- **Error:** concise explanation and a valid recovery action.
- **Reduced motion:** replace large travel and deformation with quick fades and clear state changes.
- **Low performance/thermal pressure:** reduce parallax, blur, layered effects and ambient motion before reducing legibility or focus clarity.

Accessibility is part of the visual system: controller-first focus, keyboard and touch parity, readable contrast, localization, text scaling and predictable Back behavior.

---

## 09. Adaptive visual quality

The Console should retain its identity across effect budgets.

| Quality level | Visual expression |
|---|---|
| Full | Complete supported artwork layering, subtle parallax, material depth and scene transitions |
| Balanced | Reduced parallax and secondary effects; retain artwork, focus and primary transitions |
| Essential | Static or minimally moving artwork, clear focus changes and short fades |
| Reduced motion | Minimal non-essential movement; immediate state feedback and deterministic navigation |

The renderer may reduce visual complexity under CPU/GPU pressure, thermal constraints or user preference. It must not silently change navigation semantics or delay an otherwise ready action.

---

## 10. What the design presentation should show

For each scene, the eventual visual review artifact should contain:

1. **Key frame:** a full landscape composition showing the intended resting state.
2. **Annotated composition:** background, atmosphere, content, navigation and context layers.
3. **Focus state:** default, focused and pressed/selected appearance.
4. **Motion storyboard:** 3–6 sequential frames showing entrance, change and settled state.
5. **Transition pair:** the outgoing and incoming scenes with the shared visual element identified.
6. **State variation:** empty, unavailable, loading or error state where relevant.
7. **Motion notes:** direction, relative scale, timing range, easing intent and what must remain responsive.
8. **Sound note:** the role of any interaction sound.

This document defines the intended art direction in words. It does not claim that the above key frames have already been rendered, that animation has been implemented, or that the owner has approved the visual result.

---

## 11. Design guardrails

Reject the design if it:
- reads as a generic dashboard or a collection of cards;
- relies on purple/blue neon as a substitute for composition;
- uses blur, glass or bloom everywhere;
- uses low-resolution or fabricated game artwork;
- hides the selected game or primary action behind decoration;
- makes every scene a copy of the Home layout;
- creates unrelated screens with abrupt visual resets;
- uses motion that delays focus, confirm, launch or Back;
- invents host state, game ownership, install status or system capability;
- makes the Gaming Overlay a fixed mechanical panel;
- sacrifices legibility or accessibility for atmosphere.

A successful result should be recognizable as a premium POSTLAIN Console environment even when the game artwork changes completely.

---

## 12. Acceptance boundary

This proposal is ready for owner visual review as a written direction. It is **not** approval to begin native Android implementation and is not evidence of a finished visual design.

The next design gate should validate, in this order:

1. Console Home key visual and composition.
2. Game focus and game-to-game artwork transition.
3. Options contextual surface.
4. Library composition and return transition.
5. Gaming Overlay's distinct organic spatial language.
6. Remaining Console surfaces and their transitions.

After the owner approves the key visual and motion direction, the approved rules can be translated into a high-fidelity interactive prototype and then into the native implementation contract.
