# Public API reference

Include `psomenu.h` for the core immediate-mode UI. Optional feature families
are declared in their corresponding installed headers; all types use
caller-owned SDL renderers, textures, windows and event loops.

| Header | Scope |
| --- | --- |
| `psomenu.h` | UI context, widgets, text buffers, virtual keyboard, focus, modal and scrolling |
| `pso_ui.h` | use-case umbrella for controls, forms, navigation, content, data and feedback |
| `pso_ui_controls.h`, `pso_ui_forms.h`, `pso_ui_navigation.h`, `pso_ui_content.h` | focused API entry points for those UI responsibilities |
| `pso_settings.h` | reusable focus-aware and scrollable settings/preferences pages |
| `pso_ui_data.h`, `pso_ui_feedback.h` | focused entry points for data browsing and user feedback |
| `pso_config.h` | V1–V10 compatible profile I/O and the V10 configuration contract |
| `pso_input.h` | keyboard, remote and persistent V2 controller bindings |
| `pso_extra.h` | data views, optional image icons, dialogs, filtering, files and graphs |
| `pso_image.h` | optional SDL_image cache and image widget helpers |
| `pso_terminal.h` | optional libvterm PTY terminal and bounded scrollback |
| `pso_cyber.h` | reusable frozen 0956 Cyber Background component |
| `pso_gles.h` | optional GLES2 CRT presenter and transparent UI overlay |
| `pso_crt.h`, `pso_retro_fx.h` | Legacy and optional Retro FX controls |
| `pso_layout.h`, `pso_text.h` | layout primitives and UTF-8 text-buffer helpers |

## Ownership and frame contract

Create one `Pso` with a host-owned `SDL_Renderer`, call `pso_begin` before
declaring widgets and `pso_end` afterwards. The host clears, renders its own
scene and presents. No public drawing API polls events or presents frames.
Textures supplied to image/icon widgets remain host-owned. `PsoImageCache`
provides optional decoding/caching but never changes that ownership boundary.

## Global UI scale

`pso_set_ui_scale(ui, scale)` changes the context scale at runtime, without a
window or renderer recreation. `pso_get_ui_scale` returns its normalized value.
The supported inclusive range is `0.5f` through `2.0f`; NaN and infinity are
normalized to `1.0f`. The context rebuilds its text cache at the matching font
size, maps panels/widgets/clipping around the host logical-canvas centre, and
inverts pointer and wheel coordinates before hit testing. Host scene rendering,
Cyber Background rendering and CRT/GLES passes are not affected.

Use normal host logical coordinates with `pso_pointer`, `pso_pointer_button`
and `pso_wheel`; do not pre-scale them. Hosts with dense layouts should combine
the scale API with their existing `PsoLayout`/`PsoScrollView` policy so the
desired content remains reachable at larger scales. See `examples/ui_scale.c`
for a minimal live-scale host.
When scale exceeds 100%, directional focus automatically reveals the focused
widget within the logical canvas; hosts may still provide semantic page reflow
or a scroll view for broader layout changes.

## Input and editable fields

Route SDL text/key events to an active `PsoTextEntry` or `PsoTextArea` before
converting events to actions. Controller/remote activation requests the
virtual keyboard. Start a transactional `PsoVirtualKeyboardSession` with
`pso_virtual_keyboard_session_begin_entry`; commit happens only on result `1`,
and result `-1` leaves the caller buffer unchanged. Password sessions retain
their masked state and never render their draft on the keyboard surface.

## UI use-case modules

The source layout now separates navigation (`src/ui_navigation.c`) and compact
feedback (`src/ui_feedback.c`) from the generic widgets. `PsoSettingsView`
adds a reusable settings-page composition for toggle, stepped-number, choice
and action rows without taking ownership of host values. See
[`UI_MODULES.md`](UI_MODULES.md) for module selection and an example.

## Optional icons

`pso_list_icons`, `pso_table_icons`, `pso_tree_icons`,
`pso_choice_icons`, `pso_filtered_icon_list` and
`pso_search_combo_icon_button` accept optional caller-owned texture arrays.
Pass `NULL` to preserve the non-icon rendering of the original APIs.

## Cyber glyph sources

`pso_cyber_load_atlas(cyber, path)` remains the opt-in route for a host-local
192×192, 36-cell atlas. `pso_cyber_load_font` loads the Latin fallback, while
`pso_cyber_load_glyph_set(cyber, set, font_path)` loads one of the fourteen
`PsoCyberGlyphSet` Unicode script collections. The API renders representative
characters, not localized UI strings, and skips code points absent from the
supplied font. A successful glyph-set load requires at least sixteen glyphs.

The demo bundles GNU Unifont for these sets; SDK hosts may instead provide a
font of their choice. Changing a glyph resource invalidates only glyph cache
resources. It never changes the frozen Cyber projection or any UI font.
`pso_cyber_load_glyph_set_tuned` additionally accepts an independent 0–100
stroke weight and 100–300 Unicode gain, matching the live demo controls.

## Demo-only diagnostics

The `pso-demo` FPS counter is not an SDK widget or profile field. It samples
the complete demo loop after the renderer/GLES presentation stage with
`SDL_GetPerformanceCounter`, maintains a 120-frame rolling window and updates
its text every 500 ms. Its separate preference file does not affect hosts,
saved V1–V10 profiles or deterministic Cyber captures.

The same Display page controls the demo-only frame pacing mode: 30, 60, 120,
Unlimited or VSync. Numeric modes use a post-presentation SDL performance
counter budget without accumulated catch-up debt. Unlimited requests VSync off;
VSync requests the backend swap interval and visibly reports a 60 FPS software
fallback when it cannot be enabled.
It also persists a 50–200% UI Scale independently of V1–V10 profiles; Ctrl+/
Ctrl-/ and Ctrl+wheel are consumed before text fields and the terminal.

## Backends and installation

Software and Legacy SDL paths are always available. GLES2, PNG and PTY
terminal support are Meson options and retain safe APIs when disabled. Install
with `meson install`, then consume `psomenu` through pkg-config or the Meson
subproject example. See `INTEGRATION.md`, `GLES_OVERLAY.md` and
`THIRD_PARTY_NOTICES.md` for integration and release constraints.


## 0979 — SDK consolidation

- `pso_i18n.h`: caller-owned catalogs, strict UTF-8 TSV parsing, atomic load and fallback lookup. No global SDK state. The TV launcher retains its language IDs and catalog storage.
- `pso_set_font_path`: replaces the UI font at current scale, keeping widget state; failure leaves the previous font active.
- `pso_control_icons.h`: reusable renderer-owned prompt bank; destroy before the renderer.
- `pso_desktop_alpha_init_hints`, `prepare`, `check`, `reset` in `pso_gles.h`: call hints before SDL initialization, prepare before window creation, request 8 alpha bits, then check the current context. Use the alpha-aware shaders and premultiplied RGBA with `pso_gles_present_alpha_fx`.
- `./build/pso-desktop-alpha-example` from the repository root demonstrates native desktop alpha. Esc closes. Exit 77 means no composited X11 support.
- `-Ddesktop_x11_alpha=disabled` disables native X11 alpha; `-Dgles=disabled` keeps Legacy support.
- Demo transparency is saved in its existing V1 preferences, not SDK visual profiles. TV settings remain V2 with V1 migration.
- `tv-settings-registry` tests round-trip, reordered registry, missing IDs, V1 migration, malformed input and disabled alpha fallback without writing user settings.
- Full native/Legacy/GLES CI and manual desktop validation remain required.
