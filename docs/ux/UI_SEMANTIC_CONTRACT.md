# POSTLAIN UI Semantic Contract

This contract names stable UI concepts without locking their visual representation.

## Modes
- `console`: primary landscape gaming experience.
- `personal`: secondary portrait daily launcher.

## Console Home semantic regions
- `game_hero`: theme-rendered contextual game/background presentation.
- `recently_played`: primary game rail.
- `library_entry`: terminal rail action opening Unified Library.
- `context_status`: transient system/game status, absent when irrelevant.
- `mode_to_personal`: deliberate bottom-right mode transition control.

## Game actions
- `activate`: launch or resume immediately.
- `options`: open contextual quick actions.
- `details`: deeper information.
- `manage`: install/update/storage/ownership/runtime management.

## Library states
- `all`
- `installed`
- `available`

Platform filters are extensible data, not hard-coded navigation destinations.

## Overlay primitives
Overlay implementations should compose semantic intents rather than fixed panels:
- `resume`
- `home`
- `close_game`
- `capture`
- `performance`
- `download_state`
- `connectivity`
- `notification`
- `system_action`

The renderer may form these intents into organic/ribbon-like spatial structures. Their focus graph and activation semantics must remain deterministic.

## Motion quality levels
The runtime may select an effect budget without changing navigation semantics:
- `full`: complete spatial/material expression.
- `balanced`: reduced secondary effects.
- `essential`: identity-preserving core motion only.
- `reduced_motion`: accessibility path minimizing non-essential motion.

No quality level may delay an otherwise ready interaction.

## Theme API principle
Themes consume semantic regions and state. They do not own product state, launch logic, mode persistence, install/update logic, search logic or runtime policy.
