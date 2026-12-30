# POSTLAIN Console — Design Thinking

## Product-first questions
Every screen must answer: what is the player trying to do now, what is the shortest safe path, what context matters, and what can be hidden until requested?

## Lessons translated, not copied
- PlayStation: preserve play context; system controls should be callable without abandoning the game; game activities are contextual shortcuts.
- Xbox: repeated interaction patterns, consistent focus order, readable focus, accessible input and configurable contrast.
- Nintendo: reduce waiting, reduce decision count, make the next action predictable, prioritize game content over OS chrome.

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

## Non-goals
Do not recreate competitor layouts pixel-for-pixel. Do not turn the Console into an Android settings app. Do not add social, commerce or creator expansion outside the V1 lock. Do not claim support for platforms that the runtime cannot actually launch.

## Screen acceptance
A screen is not complete until primary and secondary flows, focus graph, back behavior, loading/empty/error/disabled states, responsive layouts, reduced motion and real host binding requirements are documented.