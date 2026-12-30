# POSTLAIN Frontend Handoff Contract

This contract locks the interface between the **POSTLAIN Native Module Host** (`postlainmusic/postlain_launcher`, C++20/JNI/Android) and the **Frontend / Declarative Module layer** (ChatGPT handoff). All fields below match the strict parser in `product/application/presentation_manifest.cpp` (`schema: "postlain.startup.v1"`) and `docs/ux/UI_SEMANTIC_CONTRACT.md`.

> **Rule:** Frontend manifests declare *what* to render using only the regions, bindings, actions, and primitives listed here. Unknown capabilities, malformed JSON, out-of-bounds values, or incompatible `host_abi` versions **fail closed**, retaining the last healthy module.

---

## 1. `semantic_regions`

| Screen / Flow | Allowed Regions | Allowed States / Notes |
|---|---|---|
| `startup` | `boot_logo`, `warning`, `identity`, `profile`, `entry` | `gate`: `""` \| `"timer"` \| `"host.identity.verified"` \| `"host.navigation.enter_and_ready"`; `condition`: `""` \| `"first_run"` |
| `console_home` | `game_hero`, `recently_played`, `library_entry`, `context_status`, `mode_to_personal` | Landscape / controller locked; no auto-switch on rotation or gamepad attach |
| `personal_home` | `recently_played`, `library_entry`, `context_status`, `mode_to_console` | Portrait / touch locked; independent context from `console_home` |
| `library` | `filter_bar`, `content_grid`, `empty_state`, `item_actions` | States: `all`, `installed`, `available` |
| `search` | `search_input`, `results_list`, `empty_state` | Bounded unified search across content, settings, actions |
| `studio` | `media`, `creator_analyzer`, `adaptive_sharing`, `notes`, `appearance` | No internal requirement codes (e.g. `PT-18`) in user-facing labels |
| `settings` | `category_rail`, `detail_pane`, `accessibility`, `about` | Shared mode-aware model for Personal and Console |
| `notifications` | `notice_list`, `notice_item`, `empty_state` | Renders structured localization keys (e.g. `notice.identity.connected`) |
| `game_options` | `resume`, `home`, `close_game`, `capture`, `performance`, `download_state`, `connectivity`, `notification`, `system_action` | Deterministic focus graph and activation semantics |

---

## 2. `bindings` (Readonly Host Data)

| Binding Key | Type | Null / Fallback | Source |
|---|---|---|---|
| `identity.authenticated` | `bool` | `false` | Verified `IdentityGate` / signed lease |
| `identity.username` | `string` | `""` | Backend-issued profile from signed lease (no client-generated IDs) |
| `identity.postlain_id` | `string` | `""` | Backend-issued immutable ID from signed lease |
| `identity.avatar_url` | `string` | `""` | Cached within bounded texture budget; safe fallback if empty |
| `profile.username` | `string` | `""` | Startup profile label resolved from the verified POSTLAIN ID profile |
| `profile.id` | `string` | `""` | Startup profile identifier resolved from the verified POSTLAIN ID profile |
| `input_mode` | `enum` | `"touch"` | `"touch"` \| `"gamepad"` \| `"keyboard"` |
| `entry_prompt_key` | `string` | `"entry.prompt.touch"` | `"entry.prompt.touch"` \| `"entry.prompt.controller"` \| `"entry.prompt.keyboard"` |
| `home_ready` | `bool` | `false` | `ReadinessGate`; `request_enter` only accepted when `home_ready == true` |
| `notifications.items` | `array<object>` | `[]` | `{ id: number, key: string, payload: string, priority: string, read: bool }` |
| `library.state` | `enum` | `"all"` | `"all"` \| `"installed"` \| `"available"` |
| `settings.mode` | `enum` | `"personal"` | `"console"` \| `"personal"` |
| `settings.reduced_motion` | `bool` | `false` | Persisted accessibility preference |
| `settings.high_contrast` | `bool` | `false` | Persisted accessibility preference |
| `settings.ui_scale` | `number` | `1.0` | `1.0` \| `1.15` \| `1.3` |

---

## 3. `actions` (Allowlist)

Only the following actions may be emitted from a declarative module manifest to the native host:

| Manifest Action Key | Host Action URI | Required | Description |
|---|---|---|---|
| `google_sign_in` | `host.identity.google_sign_in` | Yes | Starts native Credential Manager + backend challenge flow |
| `open_url` | `host.open_url` | Yes | Opens an HTTPS legal/support destination through the Android host; non-HTTPS URLs are rejected. |
| `enter` | `host.navigation.enter` | Yes | Requests transition from `entry` to `home` (gated by `home_ready == true`) |
| `home` | `host.navigation.home` | Yes | Navigates to active mode Home (`console_home` or `personal_home`) |

Allowed element `type` values: `text`, `button`, `image`, `container`, `list`, `overlay`, `surface`.
Allowed element `material` values: `text`, `primary`, `quiet`, `image`, `custom`.
Allowed element `layout` values: `absolute`, `column`, `row`, `grid`.
Allowed `align` values: `start`, `center`, `end`.

---

## 4. `primitives` (Host-Supported Manifest Parameters)

### `capabilities` (allowlist)
- `identity.google`
- `navigation`
- `resource.system_app_icon`
- `ui.image_texture`
- `motion`
- `semantic_input`
- `accessibility`

Any capability outside this list fails closed with `PLF_INCOMPATIBLE_SERVICE`.

### `wave_timeline` (`background` object, required when `host_abi.minimum_minor == 1`)
- `motion`: `"continuous_surreal_flow"`
- `motion_intensity`: number in `[0, 1]` (default `0.42`)
- `speed`: number in `[0, 1]` (default `0.18`)
- `palette`: array of exactly 5 `#RRGGBB` hex strings

### `audio_cue` (`sonic` object, required when `host_abi.minimum_minor == 1`)
- `enabled`: boolean (default `true`)
- `duration`: number in `[0.4, 2.0]` seconds (default `1.6`)
- `first_hz`: number in `[180, 1200]` (default `523.25`)
- `second_hz`: number in `[180, 1200]` (default `783.99`)
- `second_start`: number in `[0, 1]` and `< duration` (default `0.25`)
- `volume`: number in `[0, 0.5]` (default `0.35`)

Respects Android audio focus, mute, reduced sensory preference, and stops on background.

### `animation_curve` & layout bounds
- `transition_ms`: integer in `[0, 10000]` (default `360`)
- `duration_ms`: integer in `[0, 3600000]` (default `0`)
- `x`, `y`: `[0, 8192]` (default `0.5`)
- `w`, `h`: `[0.01, 8192]` (default `1.0` / `48.0`)
- `opacity`: `[0, 1]` (default `1.0`)
- `scale`: `[0.01, 8]` (default `1.0`)
- `rotation`: `[-360, 360]` (default `0.0`)
- `gap`, `corner_radius`: `[0, 1024]` (default `0.0`)
- `columns`: integer in `[1, 16]` (default `1`)
- `wrap`, `clip`: boolean (default `false`)

### `typography` & `system://app-icon`
- Full UTF-8 Vietnamese text supported (surrogate pairs validated; max 512 bytes per string field, 8192 bytes per JSON string).
- Official app icon exposed via `resources.app_icon`: `"system://app-icon"` (protected asset `assets/branding/appicon.png` is never modified).
- Verified account avatar exposed to Startup as `"system://profile-avatar"`; host-provided resource with a safe fallback when unavailable.

---

## 5. Compatibility & Release Safety
- `postlain.startup` (Foundation host 141): MUST keep `host_abi.major == 1`, `host_abi.minimum_minor == 0`.
- `postlain.startup.host1` (new host): `host_abi.major == 1`, `host_abi.minimum_minor == 1` (`minimum_abi = 2` in catalog).
- `activation`: must be `"next_launch"`.
- Sample schemas:
  - `modules/startup/postlain.startup.json`
  - `modules/startup/postlain.startup.host1.json`
