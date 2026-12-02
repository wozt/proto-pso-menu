# PSO Menu completion checklist

This checklist reflects the current implementation state. A checked item
records implementation, demo exposure where relevant, regression coverage and
validation in its linked milestone note. Unchecked items are not claims of
completion.

## Backend and Legacy

- [x] Software backend (`demo/main.c`; software smoke tests).
- [x] Legacy SDL CRT API and backend (`src/crt.c`, `pso_post_*`; CRT test).
- [x] GLES option/fallback and GLES-disabled build (`meson_options.txt`, stubs;
  normal and Legacy-only test suites).
- [x] Command-line GPU capability diagnostic (`tools/gpu_info.c`,
  `pso-gpu-info`; manually validated on Mesa/AMD: context, shader render and
  framebuffer checks reported correctly).
- [x] Demo system capability report (`pso_gles_diagnostics` captured at startup
  and shown in the system-information panel; unavailable without GLES).
- [x] Failed GLES initialization falls back to software for normal launch
  (`demo/main.c`; behavior is documented, not hardware-validated).
- [ ] GLES/Legacy capability tests on target hardware.

## Layout

- [x] Compatible vertical layout, box/grid/overlay geometry, weighted linear
  allocation and scroll geometry (`src/layout.c`; layout test).
- [x] Nested constrained-container rendering demo (`PsoBoxLayout` plus
  `PsoSizeConstraint` in the scrollable Layout gallery; layout test).
- [x] Vertical scroll-view rendering, nested SDL clip restoration, clipped
  standard-widget pointer input, wheel scrolling and draggable scrollbar
  (`PsoScrollView`; gallery demo and widget regression test).
- [x] Minimum/preferred/maximum constrained V/H allocation with grow weights
  (`pso_box_child_constrained`; layout test and Layout gallery).
- [ ] Responsive gallery reflow for arbitrary logical canvas sizes.

## Input and focus

- [x] SDL keyboard/controller/left-stick/mouse/wheel/touch adapter and hotplug
  reporting (`src/input.c`; input test and demo integration).
- [x] Disabled standard controls, directional focus skipping, dropdown
  foreground rendering, slider pointer capture (`src/core.c`, `src/widgets.c`;
  widget regression tests).
- [x] Stable widget IDs, scoped focus restoration and nearest-rectangle
  directional navigation (`PsoWidgetId`, `PsoFocusScope`; gallery integration
  and widget regression test).
- [x] Nested foreground modal capture with topmost-only input and exact focus
  restoration to each parent (`PsoModal`; advanced-widget regression test).
- [ ] Clipped capture beyond standard scroll-view widgets.
- [x] Keyboard/remote and controller-button remapping APIs, V2 atomic
  persistence, V1 migration and demo capture controls (`PsoInput`; input test).
- [ ] Dynamic visibility tests.

## Basic widgets

- [x] Existing panel, label, button, toggle, slider, stepper, dropdown, tabs,
  list, scrollbar, progress, badge, key/value and confirmation dialog.
- [x] Checkbox, radio/group, icon button, image, readonly/aligned/wrapped/
  ellipsized text, status and indeterminate progress (`src/widgets.c`; widgets test).
- [x] Dual-handle range slider with pointer drag, wheel and keyboard control
  (`PsoRangeSlider`; extended gallery and widget regression test).
- [x] Pointer/keyboard/wheel spinner and caller-owned collapsible section
  (`pso_spinner`, `pso_collapsible`; extended gallery and widget test).
- [x] Accordion composite and numeric text entry.
- [x] Gallery integration for every public widget, including a host-owned SDL
  texture for `pso_image` (`demo/menu.c`, `demo/main.c`; all-pages smoke test).

## Text input

- [x] UTF-8 buffer, selection, delete, clipboard, numeric validation and
  SDL_TEXTINPUT/SDL_TEXTEDITING support (`src/text.c`; text test).
- [x] Single-line entry and QWERTY/AZERTY/numeric virtual keyboard widgets
  (`src/widgets.c`; widgets test).
- [x] Interactive demo text-entry/keyboard page with SDL text/IME event routing
  (`demo/menu.c`, `demo/main.c`; all-pages smoke test).
- [x] Transactional reusable virtual-keyboard sessions (`PsoVirtualKeyboardSession`;
  confirm/cancel regression coverage and Text gallery integration).
- [x] Controller/remote-origin activation for text and filtered-search fields
  (`PsoInput` provenance, `pso_text_entry_take_virtual_request`; filter test).
- [x] Search entry, textarea, scrolling, graphical selection and pointer
  cursor/selection, with field-aware transactional virtual-keyboard sessions
  for text, numeric, password, search, textarea and modal drafts.

## Advanced widgets and dialogs

- [x] Table/data grid, tree, list, dropdown, searchable combo and filtered-list
  variants with optional caller-owned SDL texture icons; original APIs remain
  visually and source compatible when no icons are supplied.
- [x] RGB/HSV/alpha color picker, hex entry and color dialogs.
- [x] Graphs, histogram, gauge and VU meter.
- [x] Information/warning/error/input/progress dialogs, context menu, toasts.
- [x] File browser, file picker and directory picker.
- [x] Optional libvterm-backed Linux PTY terminal with explicit shell launch,
  nonblocking I/O, resize, bounded scrollback, cleanup and lifecycle regression
  test.

## Configuration and gallery

- [x] Sweet Spot factory loading, V1/V2 parse, validation and atomic V2 save
  (`src/config.c`; configuration and frozen-asset tests).
- [x] Named visual profiles with path-safe names and atomic V2 save/load
  (`pso_config_*_named`; demo Player 1/2/Guest selector and configuration test).
- [ ] Import/export formats beyond V2 and app-specific settings.
- [ ] Exhaustive interactive widget/layout galleries.

## Overlay, performance and distribution

- [x] Legacy alpha-preserving UI layer (`pso_post_begin_ui/end_ui`; CRT test).
- [x] GLES overlay-only composition: `pso_gles_composite_overlay` applies the
  existing CRT only to an RGBA UI layer, never clears/swaps the host target,
  and has off-screen pixel-preservation regression coverage.
- [x] Geometry, glyph batching and GLES uniform caches; reproducible presented
  frame benchmarks with CPU/present/frame distribution diagnostics.
- [x] Static/shared libraries, headers, pkg-config, installed assets and portable
  demo asset lookup (Meson install validation).
- [x] Meson subproject consumer example and integration examples (including
  transparent GLES overlay).
- [x] Consolidated public API reference (`docs/API_REFERENCE.md`).
- [x] GitHub Actions: native, Legacy-only, GLES/Mesa original/Tunable/FX smoke,
  sanitizers and ARM64 cross-build (`.github/workflows/ci.yml`; ARM job is
  compile-only and does not claim target-device runtime validation).
- [ ] Project-wide licensing decision; Dogway notices are preserved in
  `THIRD_PARTY_NOTICES.md` and shader sources.

## Visual and hardware validation

- [x] Sweet Spot and both Dogway shader blobs protected by hash test.
- [x] Four resolution options retained by demo CLI.
- [x] Demo-only FPS counter and configurable 30/60/120/Unlimited/VSync pacing;
  preference persistence is independent of SDK profiles and captures.
- [ ] Visual golden tests and actual CHiQ/Mali-470 validation.

## Patch 0950 — PSO Cyber reference projection

- [x] One PSO reference projection, fixed 2:1 grid/glyph lattice, common
  glyph quads and deterministic background capture (`demo/cyber_math.h`,
  `demo/main.c`, cyber regression test).
- [x] Old V6 projection fields remain readable but are intentionally ignored;
  they no longer expose a user-facing mode or preset.
- [x] Cached projected geometry and reproducible Software measurements.
- [ ] Manual pixel comparison against the original supplied screenshot and
  target-device runtime validation remain release checks, not code work.

## Patch 0930 — delivered

See [implementation and limitations](docs/PATCH_0930.md). New editor, advanced
widgets, file browser and gallery source are present, with regression tests.
Native and Legacy builds plus automated tests have run successfully. Manual
host integration checks remain part of the RC checklist.

## Patch 0937 — delivered

- User-supplied V3 is the factory preset; factory reset restores frame and shadow settings.
- Histogram binning and gallery mode are covered by native SDL tests.
- General and nested modal capture, transactional dialogs, context menus and
  focus reveal are implemented and tested.

## Patches 0938–0939 — delivered and validated
- Single foreground modal, focus restoration, transactional text/color drafts,
  explicit context menu and framed graph gallery.
- Opt-in scroll focus reveal, nested pointer clip intersection, responsive column
  helper and session-only keyboard/remote key binding editor.
- Nested modal stack, virtual keyboard in modal drafts and controller-button
  remapping/persistence are complete; remaining RC work is manual validation.
