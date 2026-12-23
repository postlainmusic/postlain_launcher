# POSTLAIN LAUNCHER Product & Engineering Contract

> **Trạng thái hiện hành (2026-12-23):** Blueprint này được giữ để tham khảo lịch sử về quy tắc quyền sở hữu nội dung, controller contract và chất lượng hình ảnh. Nguồn sự thật điều hướng hiện hành là [POSTLAIN_UX_UI_FOUNDATION.md](../ux/POSTLAIN_UX_UI_FOUNDATION.md) (hai mode bền vững **Console** và **Personal**; Cinema/Music nằm trong **Studio**).

## Product goal
A durable Android console experience for TECNO KL7. This is a product foundation, not a visual prototype. Features must be real, persisted where appropriate, accessible by touch and controller, and tested on the target device.

## Primary information architecture *(lịch sử 4 tab)*
Exactly four primary destinations, in this order:
1. **HOME** — cinematic game showcase and recently played/favorites.
2. **CINEMA** — local movies, series and anime, with a dedicated playback experience.
3. **LIBRARY** — unified games and videos, searchable/filterable grid gallery.
4. **SYSTEM** — settings, personalization, controller, display, sources, Game Booster capability controls and diagnostics.

Quick Access is an overlay, never a fifth destination.

## Content ownership and discovery
- Installed Android apps are never silently added to the user's library.
- The user explicitly opens the Android app picker, selects entries, and confirms the selection.
- The installed-app catalog may be queried only to populate that picker. Catalog discovery is not library enrollment.
- External games and video are limited to user-granted files/folders.
- Use Android Storage Access Framework and persist URI grants. Never scan all shared storage.
- Removing a source or library entry must not delete original user files or uninstall apps.
- Respect Android scoped-storage restrictions, including protected Android/data and Android/obb locations. Never promise access the platform does not grant.
- Store selected app package IDs and source URIs persistently; handle removed/uninstalled apps and revoked permissions without crashing.

## HOME
- A selected title is the hero focus. Use genuine cover art/metadata when available.
- Never enlarge an application icon and pretend it is game artwork.
- App icons may be used as small identity markers in pickers and compact library tiles.
- Empty state guides the user to add titles.
- Keep launch action immediate and focus predictable.

## CINEMA
- Dedicated local media experience: hero, continue watching, recently added, movies, series, anime, detail pages and fullscreen playback.
- Use Android Media3/MediaCodec for playback and hardware decoding when supported.
- Persist playback position and series episode progress.
- Subtitle/audio-track selection and display controls must reflect actual player/device support.
- PanVK is a graphics driver, not a video decoder. Optional Vulkan image processing is a separate, capability-gated feature.
- Do not show fake media tiles or claim playback support before the player pipeline exists.

## LIBRARY
- Unified games and video collection.
- Filters, search, sort and categories must operate on real indexed content.
- Each content type has an explicit action: launch game or play video.
- Empty/loading/error states are designed, not left blank.

## SYSTEM
SYSTEM has five Android settings groups in this order:
- Appearance & Sound — interface scale, motion and launcher audio.
- Language & Region — interface language and read-only device region; audio and subtitle tracks belong to the active player when available.
- Device & Controllers — Android permissions, launcher mode, display and connected controllers.
- Library & Sources — select Android games and manage authorized media folders. Artwork belongs to the individual game.
- Updates & Support — current build, one check/update action, automatic updates and diagnostics. GPU reports and benchmarks live under Advanced diagnostics.

Keep the group list compact beside the selected group's settings. Distinguish focus from selection. Pickers show the current value and return focus to the invoking row when closed. Keep users in source settings after adding or removing a media folder.

Compact information and consent panels use the shared ConsoleHost panel, with content-sized height, readable text, controller focus restoration and a single clear action. Large pickers and reports remain scrollable. Remote diagnostics require opt-in. Show the result after the report request completes. Persist configurable settings and distinguish experimental capabilities. Windows uses the same group names for the controls it supports.

## Controller contract
- D-pad and analog navigation move focus predictably.
- A / Cross confirms, B / Circle backs out, Y / Triangle opens Quick Access, Options/Menu opens context/quick controls.
- Focus, selected, pressed and disabled states are visually distinct.
- Touch can perform all primary navigation and actions.
- Preserve focus and screen context when returning from detail pages and external apps where Android lifecycle allows.

## Visual direction
Premium console restraint: cinematic game-led HOME, editorial streaming layout for CINEMA, high-density but legible gallery for LIBRARY, calm hierarchical settings for SYSTEM. No generic dashboard-card pile, fake artwork, excessive gradients, placeholder metrics or decorative UI that has no function.

Use the exact canonical master P asset supplied at `appicon/appicon.png`. Never redraw or change its silhouette. Startup sequence remains separate from the console: atmospheric environment, centered P, P shifts left, combined centered identity “Welcome to POSTLAIN LAUNCHER”, segmented circular loader, original synchronized audio. No divider, horizontal bar or percentage.

## PS5 experience benchmark (implementation contract)
Use the PlayStation 5 home experience as the primary interaction and composition reference. Reproduce the high-level layout and behavior, not Sony source code, trademarks, icons, sounds, or proprietary artwork.

- HOME: full-bleed selected-title background artwork; left-aligned title/metadata/actions; restrained top navigation; horizontally browsable recent-game rail; contextual background changes with the selected title.
- Artwork: use real user-selected or properly licensed title artwork. Never use an enlarged Android launcher icon as hero art. Allow per-title artwork selection from Android's document picker and persist the URI grant.
- Navigation: four centered destinations with a clear active indicator; focus and hover states are distinct; focus transitions are animated but restrained.
- LIBRARY: responsive poster/card grid with dynamic column count derived from available display width; artwork fills card surfaces with legible title overlays. Fallback app icons remain compact and are not represented as cover art.
- Quick Access: contextual side overlay over the current destination, dismissible without losing page state. Its width must adapt to the current display.
- SYSTEM: dedicated navigable settings pages and real controls, not informational dialogs masquerading as settings.
- CINEMA: media-first hero and poster rails, with real indexed media and an actual playback engine before showing playable content.
- Display: support high-resolution source assets, including 4K artwork, and scale composition using actual window bounds, density and insets. Do not force a 4K render target on a lower-resolution panel; use the device's native display resolution and preserve high-resolution source assets.
- Responsive acceptance: no fixed six-column grid, no fixed-width overlay that clips, no content hidden by system bars, no controls crowded into the hero, and no stretched/cropped title text. Test the actual landscape window bounds on TECNO KL7.

Visual acceptance is judged against the PS5 experience: spacious composition, confident hierarchy, cinematic artwork, clear focus, minimal chrome, coherent transitions. If the result still reads as a generic Android utility screen, it fails design review even if it compiles.

## Engineering architecture target
Separate responsibilities without destabilizing the proven GPU stack:
- `:app`: Android host, lifecycle, manifest and final APK assembly.
- `:console-ui`: HOME/CINEMA/LIBRARY/SYSTEM, navigation, focus and design tokens.
- `:kl7-core`: content models, explicit library membership, settings and source contracts.
- `:gpu-native`: JNI, native Vulkan integration and shaders.
- PanVK: immutable, versioned ARM64 artifact with recorded SHA-256 and a known-good fallback.

Module extraction is incremental. Do not move all files in one risky refactor. Each extraction must compile and pass tests before the next. Frontend-only builds must restore the exact PanVK artifact and skip Mesa/PanVK compilation. APK packaging still occurs for each installable build.

## Release gates
A build is not complete merely because Gradle succeeds. Each milestone must:
1. Compile and pass automated checks.
2. Preserve the known-good PanVK binary and checksum unless driver code intentionally changes.
3. Produce an installable APK and record its SHA-256.
4. Be installed and checked on TECNO KL7.
5. Pass the relevant feature checklist with screenshots/logs.
6. Keep a rollback point to the last accepted build.

## Current implementation status
The existing single-module app is being migrated incrementally. Explicit Android app selection, the four-tab shell, media-folder permission foundation and a settings-center foundation are the first changes. The cinema playback engine, real game/media metadata and artwork pipeline, complete settings persistence, controller focus system and Gradle module extraction remain separate implementation milestones. Do not describe these as complete until they are implemented and tested.

## Current integration baseline
The PS5-inspired console experience branch has been integrated into `kl7-panvk-cloud-build-20261128`. The next APK validation must use this branch head and pass Android compilation before being installed on TECNO KL7. Visual acceptance remains separate from build success.

## Windows Experience renderer
Windows consumes the original POSTLAIN master mark, Experience layout geometry, Android navigation cue assets and Lingua catalogs. The desktop shell uses 4 centered destinations, visible build/update state, and keyboard/controller hints. Artwork-first rounded tiles retain genuine selected artwork; absent artwork uses clearly identifiable fallback tiles, never fabricated covers. Empty collections have a single primary action and filtered empty results explicitly indicate no matches. Cinema offers a compact source rail for YouTube and Local; browser handoff is explicitly labeled until a native desktop player is available. Settings use a left category rail and a dark, consistently styled control palette. Native file dialogs and local launch actions remain platform-specific. Startup centers the original P and welcome lockup; no Sony assets are used.
