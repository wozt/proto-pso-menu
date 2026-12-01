# Widget toolkit v0.4

Native logical canvas remains 1920x1080. All dimensions below are logical pixels.
The host owns the SDL renderer, event loop and scene. Draw the UI after the scene.

- `PsoNav`: initialize once, push/pop only after `pso_end`, restores parent focus.
- `PsoList`: zero initialize; left/right selects, up/down moves between widgets;
  mouse click selects and activates a visible item. Scrollbar follows selection.
- `pso_tabs`: left/right or click changes tab. Each tab strip occupies one focus slot.
- `pso_confirm`: render instead of other interactive widgets; -1 cancel, 0 pending,
  1 confirm. Reset focus upon entering, and change page after `pso_end`.
- `pso_pointer`: supply logical coordinates before `pso_begin`. SDL window apps can
  convert using SDL_RenderWindowToLogical. TV adapters may omit pointer input.
- `pso_panel_variant`, `pso_badge`, `pso_scrollbar`: decorative, no focus slot.
- `pso_checkbox`, `pso_radio`, `pso_radio_group` and `pso_icon_button` use the
  same focus/action model as buttons. `pso_image` takes a host-owned SDL texture.
- `PsoRangeSlider` controls an ordered low/high pair in one focus slot. Pointer
  clicks select and drag the nearest handle; OK switches the keyboard handle.
- `pso_next_widget_id` gives the next focusable widget a stable FNV-1a ID;
  `PsoFocusScope` restores its last stable child after optional controls change.
  Directional input chooses the nearest prior-frame focus rectangle in that
  direction, while the old vertical declaration order remains compatible.
- `pso_text_aligned`, `pso_text_ellipsis`, `pso_text_wrapped`, `pso_readonly`,
  `pso_progress_indeterminate` and `pso_status` are non-focusable display
  primitives. Ellipsis stops only at UTF-8 character boundaries.
- `pso_text_entry` binds a `PsoTextBuffer` to a single-line focusable field;
  the host passes raw SDL text/IME events to `pso_text_entry_event` while it is
  active. Numeric entries use the provided numeric validator.
- Text areas use the same controller/remote virtual-keyboard request path via
  their embedded `PsoTextEntry`; hosts can consume it with
  `pso_text_entry_take_virtual_request(&area.entry)` and use a transactional
  session. The demo applies this pattern to search, numeric, multiline and
  modal text/color inputs.
- `pso_filter_indices` matches UTF-8 case-insensitively and folds common Latin
  accents, so `cafe` finds `Café` without allocating temporary strings.
- `pso_virtual_keyboard` is one focusable, gamepad/remote-navigable keyboard
  with QWERTY, AZERTY, numeric, upper/lowercase, symbols, backspace, space,
  confirm and cancel controls.
- `PsoTerminal` is an optional Linux/libvterm PTY surface. Creating it does
  not spawn a shell; start/stop are explicit, physical SDL text and standard
  terminal keys are accepted, and `pso_terminal_poll` handles nonblocking PTY
  I/O. It is available as `pso_terminal.h` and remains stubbed out cleanly
  when the Meson `terminal` feature is unavailable.
- `PsoScrollView` owns vertical offset, renderer clipping and a draggable
  scrollbar. Initialize it once, call `pso_scroll_view_begin` before content,
  draw relative to its returned content rectangle, then always call
  `pso_scroll_view_end`. Wheel input must be submitted before `pso_begin`.
- Call `pso_widget_enabled(ui, false)` before declaring a control to render it
  as disabled; it will not consume input and focus skips it.
- `pso_back`: true when back is pressed and no dropdown is open; query before end.

Keep the widget order stable across frames. No host clear/present is performed.
The demo gallery is illustrative; it does not change TV settings. List activation
is returned to the caller, which decides what to do. Modal messages are single-line.
Mouse support covers row activation, sliders, lists, tabs and popup selection.
Sliders support pointer capture and continuous dragging when the host uses
`pso_pointer_button`.
The input adapter also supports controller D-pad/left stick navigation and
controller hotplug reporting. Scroll views currently provide vertical pointer
and wheel scrolling; automatic keyboard focus reveal remains future work.
The demo's Text Entry & Keyboard gallery page is a reference integration: it
routes raw text/IME events before navigation events and starts SDL text input
only while its field is active.
Its virtual-keyboard launch uses `PsoVirtualKeyboardSession`, so the displayed
draft is isolated until confirmation and cancellation restores the original
value and focus.
