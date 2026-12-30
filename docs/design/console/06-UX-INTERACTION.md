# POSTLAIN Console — UX / Interaction Model

## Input priority
The same screen supports gamepad, keyboard and touch. Controller is the default design path in Console; touch is optimized for phone landscape. Keyboard mirrors directional navigation and activation. Switching input source must not reset the active route or selected content.

## Navigation graph
- Home → Library, Search, System, Studio, Personal.
- Home selected game → Play immediately; Options → contextual surface; Details/Manage → dedicated game experience.
- Library → filter/search → selected item → detail/manage → Back returns to same filter, scroll position and focus.
- System → category → detail → change setting → immediate feedback/undo where possible.
- Studio → tool → workspace → output/result → return preserving task state.

## Focus contract
- Exactly one active focus target in each active focus scope.
- Directional movement follows visual grouping and preserves predictable order.
- Focus is never hidden, clipped, or indicated by subtle glow alone.
- Entering a screen places focus on its meaningful primary element; Back restores the invoking element.
- Linear lists may loop only where it is expected and safe; grids do not wrap unexpectedly.
- Focus graph is explicit, not accidental DOM order.

## Input mapping
D-pad / left stick: move focus. A / Enter: confirm. B / Escape: Back or dismiss. X/Y and shoulders are optional accelerators only when shown in the legend. Long-press opens contextual options only where consistently available. Touch tap mirrors confirm; touch back uses visible back control and system back.

## Feedback and timing
Input acknowledgement is immediate. Ready actions are never held behind transitions. Motion is interruptible. Avoid repeated toasts for state already visible. Errors explain what happened and give the next safe action.

## State and recovery
Maintain route, selection, scroll, filters, focused item and pending operation. A failed launch returns to a stable screen with retry and details. Permission-denied states explain why and offer OS-owned permission path. Offline state does not pretend cloud-owned content is installed or available locally.

## Accessibility
High contrast, UI scale, reduced motion, captions/narration where supported, sound controls, input remapping and non-color-only state. Every screen is usable with digital D-pad and keyboard alone.