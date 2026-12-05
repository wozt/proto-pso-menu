# PSO Menu integration

The host owns the SDL window, renderer, event loop, display selection, scene
and `SDL_RenderPresent`. Create `Pso` after its renderer and destroy it before
the renderer. Every call must use the renderer thread.

```c
#include <psomenu.h>

Pso *ui = pso_create(renderer, font_path, 18);
/* May be changed between frames; valid range is 0.5f..2.0f. */
pso_set_ui_scale(ui, 1.25f);
PsoInput input;
pso_input_init(&input, NULL);

/* Event loop: convert mouse/touch coordinates to the renderer's logical space. */
pso_input_event(&input, &event, logical_x, logical_y);

/* Per frame, after the host scene and before its present. */
pso_input_apply(&input, ui, SDL_GetTicks());
pso_begin(ui, seconds);
pso_panel(ui, (SDL_Rect){20,20,350,160}, "OPTIONS");
pso_slider(ui, (SDL_Rect){32,64,320,32}, "Level", &level, 0, 100);
pso_end(ui);
```

`pso_input` accepts keyboard, gamepad D-pad/A/B, left-stick navigation, mouse,
wheel and touch. Its bindings, repeat timing and stick threshold are configurable.
Persist keyboard/remote-style bindings with `pso_input_bindings_save` and
`pso_input_bindings_load`; both reject duplicate/invalid keys and saving uses a
temporary file plus rename. The same V2 file persists six remappable SDL
controller buttons; V1 keyboard-only files remain readable and receive the
standard D-pad/A/B defaults. Use `pso_input_rebind_controller` and
`pso_input_controller_binding` for the controller half.
`pso_input_handle_event` reports controller add/remove so the host can safely
open or close its controller. Hosts can still call `pso_action`, `pso_pointer`
and `pso_wheel` directly for custom remotes.

Dropdowns are deferred automatically when `pso_end` is called, so they remain
above later widgets and consume pointer input before controls beneath them.

For slider dragging, submit primary-button down/move/up state through
`pso_pointer_button`. The existing `pso_pointer` remains an edge-click helper
for remotes and simpler pointer adapters.

Use `PsoLayout` for the compatible vertical row API. `PsoBoxLayout` adds VBox,
HBox, Grid, Overlay, padding, spacing, alignment and weighted linear children.
`pso_box_child_constrained` additionally distributes V/H space from minimum to
preferred and then maximum sizes, using each child's grow weight for surplus.
For a rendered vertical scroll view, initialize a caller-owned `PsoScrollView`
once, then bracket the clipped children with `pso_scroll_view_begin` and
`pso_scroll_view_end`. Draw children relative to the returned content rectangle.
The view handles wheel input over its viewport and thumb dragging when input is
submitted through `pso_pointer_button`; it restores the SDL clip and pointer
clip before drawing its scrollbar. `PsoScroll` remains available for hosts that
only need clamped geometry. All rectangles remain in the host logical coordinate
space. The host should perform high-DPI/letterbox coordinate conversion before
submitting input. UI Scale is then handled by the `Pso` context itself: pass
the resulting ordinary logical coordinates to `pso_pointer`,
`pso_pointer_button` and `pso_wheel` without applying the scale a second time.
`pso_set_ui_scale` rescales widgets/text/clips around the logical canvas centre
and recreates its cached font textures at the new size. It intentionally does
not scale a host scene, Cyber Background or CRT pass.

For persisted visual settings, load the bundled factory preset with
`pso_config_load_factory(asset_dir, &config)`, then try a user V10 path and
older paths in priority order. `pso_config_load_path` leaves its output unchanged on
invalid input and `pso_config_save_path` uses `path.tmp` plus rename. Keep host
application settings outside `PsoConfig`.

For selectable visual profiles, use `pso_config_save_named(directory, name,
&config)` and `pso_config_load_named`. Names are constrained to letters,
digits, spaces, `_` and `-`; the library appends `.conf` and never creates the
directory. Treat `pso_config_load_factory` as the factory-reset operation for
visual settings.

For text fields, initialize caller-owned storage with `pso_text_buffer_init`.
`pso_text_input_event` handles `SDL_TEXTINPUT`, IME composition and standard
cursor/editing keys without splitting UTF-8 sequences; use the optional numeric
validator for numeric fields. The host owns SDL text-input activation and the
`pso_text_entry` renders a single-line field; route raw events to its active
state before translating them to navigation actions. Its cursor is shown with
the PSO theme. `PsoVirtualKeyboardSession` provides a transactional virtual
keyboard: begin it with the target buffer, draw it instead of background
widgets, and commit occurs only on its `1` result. Cancellation leaves the
target unchanged; dispose an unfinished session when its owner closes.
When the host uses `PsoInput`, controller actions are tagged automatically;
focused text entries and text areas then request a virtual keyboard while
physical keyboard activation retains direct text editing. Consume the request
with `pso_text_entry_take_virtual_request`, begin a caller-owned
`PsoVirtualKeyboardSession` with the appropriate layout and validator, and
draw that session instead of the underlying controls until it closes. Use
`pso_virtual_keyboard_session_begin_entry` for a `PsoTextEntry`: it retains
password masking state and keeps the keyboard draft private until confirmation.
`pso_text_entry_keyboard_layout` selects the compact numeric keypad for the
built-in number validator. Hosts
with custom remotes can use `pso_action_from(..., PSO_SOURCE_REMOTE)` for the
same behavior.

### Optional icons in data widgets

`pso_extra.h` provides icon-capable variants for lists, tables, trees,
dropdowns, filtered lists and searchable ComboBoxes. Each accepts an optional
caller-owned array of `SDL_Texture *`, indexed exactly like its items or rows.
Pass `NULL` to preserve the non-icon rendering. The library neither loads nor
owns these textures: use `PsoImageCache` or the host's existing image cache,
then release the textures only after the widgets are no longer drawn.

### Optional PTY terminal

On Linux, configure with `-Dterminal=enabled` to build the libvterm-backed
terminal API (`pso_terminal.h`). `pso_terminal_create` only allocates an ANSI
screen; it never starts a program. Start a shell explicitly with
`pso_terminal_start`, route physical SDL text/key events through
`pso_terminal_event`, call `pso_terminal_poll` once per frame, and call
`pso_terminal_draw` inside a host UI frame. Resize with `pso_terminal_resize`.
`pso_terminal_destroy` stops and reaps its child, so call it before the host
destroys SDL. Builds without libvterm expose the same API as inert stubs and
return `false` from `pso_terminal_available`.
The demo also shows the transactional virtual keyboard as an explicit terminal
input source for controller and remote users; confirmed text is written to the
PTY followed by Enter. `pso_terminal_special` maps controller-facing controls
to Ctrl+C, Ctrl+D, Tab, Escape, Backspace, Enter and cursor-arrow sequences.
`pso_terminal_text` copies the visible emulated screen for diagnostics or
headless verification. `pso_terminal_scrollback_lines` reports retained lines;
use `pso_terminal_scrollback_scroll` with a positive delta to inspect older
output and a negative delta to return toward the live screen. The draw routine
renders that retained history while scrolled, without exposing process memory.

### Cyber Background

`pso_cyber.h` exposes the reusable 0956 Cyber Background. It owns only its
glyph textures and cache; the SDL renderer remains owned by the host. Configure
it from `PsoCyberSettings`, call `pso_cyber_render` to clear and render the
background, then draw the application UI. The projected grid and glyph geometry
are cached until logical size or a geometry setting changes; phase and opacity
continue to update per frame. `pso_cyber_set_messages` copies application-owned
hidden messages. A GLES host may obtain the immutable grid through
`pso_cyber_grid` and, when using a local 36-cell atlas, its time-varying quads
through `pso_cyber_glyph_batch`; submit them with the GLES Cyber functions.
`pso_cyber_load_glyph_set` can instead load a representative Unicode script
set from a host-owned font path. Font-backed sets deliberately stay on the SDL
glyph path; atlas-backed sets retain the optional GLES glyph batching path.
`PSO_GLYPH_FONT` and `PSO_GLYPH_ATLAS` remain optional external resources; the
project does not distribute the unlicensed PSO atlas.

The Legacy SDL path in `pso_crt.h` is available without GLES. It supports an
alpha-preserving UI target: call `pso_post_begin_ui`, draw UI only if it returns
true, then call `pso_post_end_ui`; otherwise draw UI directly. This keeps the
host scene outside the optional UI effect. Do not use full-frame post-processing
on calibration patterns. `pso_gles_composite_overlay` provides the equivalent
GLES path: render the host scene first, then pass a tightly packed RGBA32 UI
surface and perform the host swap after it returns. It preserves host pixels
under zero-alpha UI pixels and restores the active framebuffer and core GL
state. See `docs/GLES_OVERLAY.md` and `pso-gles-overlay-example`.

### Foreground modal (0938)
Call `pso_modal_begin(ui,&state)` after `pso_begin` and before background widgets,
then `pso_modal_foreground(ui)` after all background drawing. Draw modal controls
and call `pso_modal_end(ui,&state,close)` before `pso_end`. Initialize state to zero.
Calls may be nested: start and foreground the child after foregrounding its parent,
then end the child before its parent. Only the topmost modal receives actions and
pointer input; closing it restores its exact parent focus. Host routes text events
exclusively to the active draft entry. Text/color drafts are caller-owned; commit only on 1.
The context menu is explicitly opened by the host (e.g. right click or remote key).

### Layout and input (0939)
Set `view.follow_focus=true` after scroll-view initialization to reveal the
previously measured focused rectangle on directional navigation. Wheel scrolling
is not forced back to the focused control. `pso_responsive_columns` calculates
an adaptive grid column count from width and minimum cell size. The demo retains
its 1920x1080 logical canvas. `pso_input_rebind` remaps keyboard/remote keycodes
and clears held input; the demo editor is session-only and excludes F1–F4.
