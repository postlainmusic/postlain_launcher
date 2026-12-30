# POSTLAIN Console — Interface Design System

## Foundations
Typography uses a distinctive, highly legible sans family with clear Vietnamese glyph coverage. Establish display/title/body/metadata/action roles; do not use arbitrary font sizes per screen. Titles are strong but not oversized to the point of hiding actions. Use tabular numerals for system metrics and timestamps.

## Component families
- Global shell: brand, system actions, mode switch, transient status.
- Navigation: primary destinations, category rail, breadcrumbs/back, tabs.
- Content: artwork tile, game row, metadata block, empty state, search result.
- Actions: primary launch, secondary contextual action, destructive action, toggle, slider, segmented filter.
- Feedback: toast, inline notice, progress, error/retry, permission explanation.
- Overlay: contextual quick surface, control center, detail sheet.

## Component state matrix
Every interactive component defines default, focused, pressed, selected, disabled, loading and error states where applicable. Focus and selected are distinct: focus is current input target; selected is persisted choice/current page. Press is immediate and brief.

## Game tile
Use genuine app icon or verified artwork. Never place a text label inside a visual-only card if the approved Home rail is icon-only. Title is exposed in the hero/adjacent metadata on selection. Focus outline is external to clip, with subtle scale and lighting. No icon enlargement/blur to simulate key art.

## Surfaces
A surface exists to group related information or express a transient layer. Avoid card soup. Use open layout, separators and spacing where elevation does not communicate hierarchy.

## Controls
Primary button is reserved for the dominant action. Secondary actions are quiet. Destructive actions are visually distinct and require confirmation only when the consequence is irreversible. Toggles state their effect. Sliders show exact value and support directional increments.

## Localization
Vietnamese labels must fit at UI scale 130%; no clipped diacritics. Keep terminology consistent: Console, Personal, Thư viện, Hệ thống, Studio, Chơi, Tùy chọn. Avoid technical implementation terms in end-user copy.