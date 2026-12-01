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
- `pso_back`: true when back is pressed and no dropdown is open; query before end.

Keep the widget order stable across frames. No host clear/present is performed.
The demo gallery is illustrative; it does not change TV settings. List activation
is returned to the caller, which decides what to do. Modal messages are single-line.
Mouse support is basic: row activation, list and tab selection; no slider drag or
popup mouse selection yet. Full clipping and responsive text layout remain future work.
