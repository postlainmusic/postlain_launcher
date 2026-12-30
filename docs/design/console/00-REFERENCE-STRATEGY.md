# POSTLAIN Console — Reference Strategy & Research Decisions

Status: Active design direction, supersedes conflicting visual-learning limits in earlier proposal docs.
Owner direction: Console first. Copy proven console UX patterns first; develop POSTLAIN's distinctive visual identity after the experience is strong.

## 1. Reference hierarchy

### Primary: PlayStation 5
Use PS5 as the main reference for:
- Home composition centered on the active/recent game.
- Strong continuity between game context and system UI.
- A focused, immediate primary action.
- A system Control Center that can be called without leaving the game.
- Contextual Activities / shortcuts rather than forcing the player through deep menu trees.
- Cinematic visual hierarchy and a coherent platform universe.

### Secondary: Xbox
Use Xbox to strengthen:
- Predictable, repeatable navigation patterns.
- Clear focus movement and consistent prompts.
- Accessibility and multi-input behavior.
- Library organization, filters, game management and system surfaces.
- Efficient return-to-game behavior and persistent task context.

### Tertiary: Nintendo Switch / Switch 2
Use Nintendo to strengthen:
- Immediate software launch from Home.
- Low decision count and low visual friction.
- Simple, recognizable system affordances.
- Quick Settings that expose only high-frequency controls.
- Clear separation between software launch, account, controller and system utilities.

## 2. Copy-first policy

The first Console implementation may closely follow the proven composition and interaction grammar of these platforms, including familiar placement and hierarchy where it improves usability. Do not force novelty for novelty's sake.

Copy the *experience mechanics* accurately:
- focus behavior;
- navigation graph;
- selection and activation;
- contextual options;
- quick system access;
- library organization;
- return/back behavior;
- game continuity.

Do not copy protected logos, proprietary artwork, names, icons or assets. Use POSTLAIN identity and licensed/real game artwork. Where a competitor interaction depends on a capability POSTLAIN does not have, do not imitate it as a fake affordance.

This direction supersedes the earlier blanket instruction in 02-DESIGN-THINKING.md that said not to recreate competitor layouts closely. Visual differentiation is a later phase, not a prerequisite for this first Console UX pass.

## 3. Screen-by-screen reference map

| POSTLAIN surface | Primary reference | Secondary learning | What to reproduce in behavior |
|---|---|---|---|
| Console Home | PS5 | Nintendo | Active-game hero, recent-game rail, immediate Play/Resume, low chrome |
| Game Detail | PS5 | Xbox | Strong game identity, clear Play and contextual management actions |
| Library | Xbox | Nintendo + PS5 | Collection hierarchy, Installed/Available, filters, search, stable return context |
| Game Management | Xbox | PS5 | Install state, storage/add-on actions only when actually supported, clear operation status |
| Control Center | PS5 | Nintendo | Fast overlay over game, quick controls, contextual status, return to exact game context |
| System Settings | PS5 | Xbox | Category navigation, consistent focus, concise settings groups and reversible changes |
| Search | PS5 + Xbox | Nintendo | Fast discovery, playable-now priority, keyboard/controller-friendly results |
| Navigation / focus | Xbox | Nintendo + PS5 | Explicit focus graph, visible focus, predictable Back and confirm |
| Studio | POSTLAIN product requirements | Console conventions | Task-first workspaces, not a copied competitor shell |
| Personal | Deferred | Android launcher conventions | Do not design or implement in this phase |

## 4. Evidence translated into product decisions

### PlayStation
Sony's published PS5 UX description says Control Center is available with one PlayStation-button press without leaving the game. Activities are surfaced as cards and can take the player directly to relevant gameplay opportunities. Sony also frames reduced waiting and rapid interaction as part of the player-first experience.

POSTLAIN decision:
- Keep the active game context alive behind quick system access.
- Make the overlay a genuinely fast layer, not a new destination.
- Surface only relevant actions and states.
- Never force a game detail screen before Play/Resume.

Sources:
- https://blog.playstation.com/2020/10/15/first-look-playstation-5s-next-generation-user-experience

### Sony design process
Sony describes designing PS5 as a coherent universe spanning hardware, system UI and communication, rather than treating each as an unrelated deliverable. Its design narrative links the player's world and the game world through one consistent experience.

POSTLAIN decision:
- Console screens must share one material and spatial logic.
- Screen transitions should preserve context and feel related.
- The active game's artwork is content, not decorative wallpaper.
- Premium comes from coherence, hierarchy and material craft, not a pile of effects.

Source:
- https://sony.com/en/SonyInfo/design/stories/PS5

### Xbox
Xbox Accessibility Guideline 112 requires predictable focus movement, consistent navigation order and prompts, full digital-controller and keyboard navigation, and persistent ways back. It distinguishes linear menu looping from multidirectional grids, which should not unexpectedly wrap.

POSTLAIN decision:
- Controller navigation is designed before touch adaptation.
- Focus graph is explicit and testable.
- Focus is visually unmistakable and never clipped.
- Back restores the invoking item and prior collection state.
- Linear rails may loop only where expected; grids do not wrap.

Source:
- https://docs.xbox.com/build/game-principles/accessibility/xag-deep-dives/xag-112-ui-navigation

### Nintendo
Nintendo's official Switch 2 HOME Menu documentation describes direct software launch, dedicated system/account/controller destinations, persistent connection/battery indicators, and a HOME-button quick settings surface for sleep, brightness, volume and Bluetooth audio.

POSTLAIN decision:
- Keep direct game launch obvious.
- Put frequent device controls in a compact quick surface.
- Keep account/system utilities distinct from the game rail.
- Do not overload Home with every platform feature.

Source:
- https://support.nintendo.com/sg/switch2/play/use/homemenu

## 5. Console Home design gate

The first visual artifact is Console Home only. It must be a high-fidelity, interactive landscape composition, not a dashboard wireframe.

Required:
1. Full-bleed, genuine game artwork or a clearly identified neutral fallback.
2. A dominant selected-game identity and immediate Play/Resume action.
3. A horizontal Recently Played rail with visual-only tiles and a clear external focus treatment.
4. Library as the terminal rail destination.
5. Options as a contextual action surface, not a mandatory detail step.
6. Quiet system chrome and event-driven status only.
7. Deliberate Personal mode entry, present only as a secondary mode control.
8. Controller-first focus and Back behavior, with touch as a parallel input.
9. A screen transition that preserves the selected game and focus.
10. Landscape phone safe-area handling at 2436×1080 effective resolution, plus 16:9 reference composition.

Review states:
- Home with recent games.
- Home with no recent games.
- Focus moved across recent games.
- Options opened and dismissed.
- Library entry focused and activated.
- Context status visible and cleared.
- Reduced-motion mode.

No production Android implementation begins from a low-fidelity mockup. The Home artifact is reviewed first; once approved, its rules propagate to the remaining Console surfaces.

## 6. Quality bar

Reject:
- generic SaaS/dashboard layout;
- equal-weight card grids on Home;
- blurred app icons used as fake key art;
- invented game titles or false installed/owned state;
- fake functionality presented as real;
- permanent rows of status widgets;
- glow-only focus;
- motion that delays input;
- random neon trim and decorative particles without interaction meaning.

Success means the player knows what to do immediately, can operate the whole surface with a controller, and feels they are inside one coherent premium gaming environment.
