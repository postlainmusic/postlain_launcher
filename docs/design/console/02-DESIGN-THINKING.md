# POSTLAIN Console — Design Thinking

## Product-first questions
Every screen must answer: what is the player trying to do now, what is the shortest safe path, what context matters, and what can be hidden until requested?

## Reference strategy
The current owner direction is **copy proven console UX first, develop POSTLAIN's own visual identity later**. PS5 is the primary reference; Xbox and Nintendo are supporting references. Close imitation of familiar interaction patterns and screen composition is allowed where it improves usability. Do not force novelty into the first Console release.

See [00-REFERENCE-STRATEGY.md](00-REFERENCE-STRATEGY.md) for the screen-by-screen reference map and evidence-backed decisions.

## Lessons translated into POSTLAIN
- PlayStation: preserve play context; system controls should be callable without abandoning the game; contextual shortcuts reduce menu depth.
- Xbox: repeatable interaction patterns, consistent focus order, accessible input, readable focus and strong library/game-management conventions.
- Nintendo: reduce waiting and decision count; make the next action predictable; prioritize direct software launch and compact quick settings.

## Decision hierarchy
1. Correct action and state.
2. Fast, predictable navigation.
3. Clear content hierarchy.
4. Accessibility and legibility at distance.
5. Visual expression and motion.

## Core principles
- Game-first, not menu-first.
- Focus-first, not hover-first.
- One primary action per context.
- Progressive disclosure: show essential actions first, advanced actions in context.
- Consistent location and behavior for Back, confirm, search and system entry.
- Real state only: installed, available, unavailable, launching, suspended, error and progress must be backed by host data in production. Demo data is explicitly illustrative.
- Empty, loading, offline, permission-denied and unsupported states are designed, not patched later.
- Input mode can change between controller, keyboard and touch without losing context or focus.
- Copy proven mechanics before attempting to differentiate them.

## Non-goals
Do not force a novel layout where a proven console pattern is clearer. Do not copy protected logos, proprietary artwork, names or assets. Do not turn the Console into an Android settings app. Do not add social, commerce or creator expansion outside the V1 lock. Do not claim support for platforms that the runtime cannot actually launch.

## Screen acceptance
A screen is not complete until primary and secondary flows, focus graph, back behavior, loading/empty/error/disabled states, responsive layouts, reduced motion and real host binding requirements are documented.
