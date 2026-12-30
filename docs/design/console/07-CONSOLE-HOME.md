# POSTLAIN Console — Home Screen Specification

## Job
Return the player to play immediately while making the current game feel like the center of the environment. Home is sparse by contract, not a dashboard of every feature.

## Regions
1. `game_hero`: contextual art/background and selected game identity.
2. `recently_played`: primary horizontal rail of recent games.
3. `library_entry`: terminal action at end of rail.
4. `context_status`: event-driven status only.
5. `mode_to_personal`: deliberate bottom-right mode switch.

## Default state
The most recently played game is selected. Hero shows genuine artwork if available; otherwise use a restrained atmospheric fallback tied to app identity without pretending it is promotional art. Show title and only factual metadata. Primary action is Play/Resume, adjacent Options.

## Interactions
- Confirm on selected game launches/resumes immediately. No mandatory details page.
- Options opens contextual actions: Details, Manage, pin/favorite and supported game-specific actions. Do not show unsupported actions.
- Left/right moves through recent games. Library is the last rail destination.
- System/Studio/Search remain available but do not dominate the hero.
- Personal mode switch is explicit and never triggered by rotation or controller attach.

## Responsive composition
Wide 16:9: full atmospheric hero, left editorial title, lower rail. Phone landscape: compact header, reduced game rail size, safe-area-aware mode switch, no clipped hero controls. Portrait launches Personal.

## Empty state
No recent games: show a useful invitation to Library and discovered local content. Do not fabricate recently played titles or promotional art.

## Acceptance
Play launches; Options opens correct context; Library opens a real collection; Back restores focus; game selection updates hero; status appears only when meaningful; no modal masquerades as destination.