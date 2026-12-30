# POSTLAIN Console — Layout & Composition

## Canvas strategy
- Console baseline: landscape 16:9, designed first at 1920×1080 and qualified on 1080×2436 phone rotated landscape (effective 2436×1080), with safe-area support.
- Keep a 5% TV-safe margin for distant viewing where relevant; on phones use Android display cutout and system insets, not arbitrary fixed offsets.
- Use a 12-column composition grid for large screens; content max width and gutters scale with viewport. Background can bleed edge-to-edge; critical controls stay inside safe bounds.
- Phone landscape is a recomposition of the console layout: narrower navigation, compact action labels, safe-area-aware rail and no clipped cards. Portrait belongs to Personal, not a squeezed Console.

## Home composition
- Header: POSTLAIN mark/wordmark left; only high-frequency system entry points right. Avoid a crowded row of unrelated icons.
- Hero: selected game's genuine banner/key art or a deliberate non-game fallback. Text block anchored to the calmest artwork zone. Title, concise factual metadata and Play / Options form one hierarchy.
- Recently Played rail: visual-only game tiles, clear focus ring outside clipping, selected state synchronized with hero. Library is the terminal rail action.
- Mode switch: deliberate Personal control at bottom-right, consistently positioned.
- Context status: transient, only when a meaningful event exists.

## Library composition
- Stable top title and search affordance.
- Filter row: All / Installed / Available, then optional platform and category filters.
- Content region uses adaptive grid or list. Selected item opens a detail/management pane without losing collection context.
- On narrow landscape, switch to fewer columns and preserve readable labels. Portrait layout is not a breakpoint of Console.

## System composition
- Category navigation + detail pane on wide displays.
- On phone landscape, compact category rail or top-level category list with a single detail view.
- Avoid long full-width rows that waste the entire screen width for one setting. Group related settings and explain consequences inline.

## Studio composition
- Studio home presents tool destinations as purposeful workspaces, not a menu of plain text rows.
- Media, Analyzer, Adaptive Sharing and Notes each have their own content hierarchy and task flow.
- Tool workspaces prioritize the asset/canvas, then contextual controls, then metadata.

## Overlay and modal composition
Use an overlay only for quick, contextual actions. Use full-screen navigation for complex work. Dialogs must have a clear title, focused default, cancel/back path and bounded content. Avoid nested dialogs and one generic modal reused as every destination.