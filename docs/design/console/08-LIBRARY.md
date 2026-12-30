# POSTLAIN Console — Library Specification

## Job
One unified, searchable catalog of content that POSTLAIN can actually identify, organize or launch. Platform is metadata/filter context, not a separate shell.

## Information architecture
Header/title + search. State filters: All, Installed, Available. Optional platform/category filters and sort. Main content: adaptive grid/list. Detail experience: identity/artwork, platform/source, installed/available state, storage/update facts when known, supported actions.

## Default ordering
Installed and playable content first, then available content. Keep sort explicit and user-controllable. Favorites/pins may be a secondary view, not a duplicate library silo.

## Content truth
Distinguish local app/game, account-owned cloud content, downloadable item, unsupported item and unavailable source. Never label a platform as playable merely because metadata was discovered. Unsupported launch actions are disabled with an explanation.

## Interaction
D-pad navigates rows/columns predictably; shoulders may switch filter tabs if indicated; confirm opens detail or launches according to item type and product contract; long-press/options opens management. Search preserves filters. Back returns to prior selection and scroll position.

## States
Loading skeleton only when actual load is pending; empty-all, empty-installed, empty-available, no-search-results, offline, permission-denied, stale-index and provider-error each have a distinct next action.

## Layout
Wide display uses balanced grid with adequate artwork ratio and clear metadata below/outside tile. Phone landscape uses 3–5 columns depending on safe width and scale; avoid microscopic cards. List mode is a first-class alternative. Do not show ratings or metadata not provided by source.