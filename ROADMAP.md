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
- [x] Runtime global UI Scale API (50–200%) with crisp resized font cache,
  inverse pointer/wheel transforms and scaled clipping (`pso_set_ui_scale`;
  regression and integration-example tests). The demo persists a 10% UI-scale
  control separately from visual profiles.
- [ ] Per-page semantic reflow for arbitrary host-authored canvases remains a
  host layout policy; the demo retains its 1920x1080 reference composition.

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
- [x] Host-clip hit testing and stable capture identity across standard,
  advanced and UI-scale widgets (`widgets-test`, `ui-scale-test`).
- [x] Keyboard/remote and controller-button remapping APIs, V2 atomic
  persistence, V1 migration and demo capture controls (`PsoInput`; input test).
- [x] Automated dynamic focus/capture regressions, including live UI-scale
  remapping during slider capture (`widgets-test`, `ui-scale-test`).

## Basic widgets

- [x] Public UI use-case entry points and reusable scrollable settings-page
  composition (`pso_ui.h`, `pso_settings.h`, `PsoSettingsView`; settings test).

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
- [x] V1–V10 visual profile compatibility and independent demo preferences. Arbitrary host-specific import/export is outside RC1 scope.
- [ ] Exhaustive interactive widget/layout galleries.

## Overlay, performance and distribution

- [x] Legacy alpha-preserving UI layer (`pso_post_begin_ui/end_ui`; CRT test).
- [x] GLES overlay-only composition: `pso_gles_composite_overlay` applies the
  existing CRT only to an RGBA UI layer, never clears/swaps the host target,
  and has off-screen pixel-preservation regression coverage.
- [x] Geometry, glyph batching and GLES uniform caches; reproducible presented
  frame benchmarks with CPU/present/frame distribution diagnostics.
- [x] GLES Cyber compositor: the cached projected grid is uploaded only when
  its geometry/palette changes and drawn as one hardware line batch. A local
  36-cell PSO atlas is uploaded once and its animated glyph quads are drawn in
  a single hardware batch; the font fallback remains in the SDL overlay. The
  combined scene uses the existing final CRT presenter
  (`PsoCyberGrid`, `PsoCyberGlyphBatch`, `pso_gles_cyber_begin/present`).
- [x] Static/shared libraries, headers, pkg-config, installed assets and portable
  demo asset lookup (Meson install validation).
- [x] Meson subproject consumer example and integration examples (including
  transparent GLES overlay).
- [x] Consolidated public API reference (`docs/API_REFERENCE.md`).
- [x] GitHub Actions: native, Legacy-only, GLES/Mesa original/Tunable/FX smoke,
  sanitizers and ARM64 cross-build (`.github/workflows/ci.yml`; ARM job is
  compile-only and does not claim target-device runtime validation).
- [x] GPL-3.0-only project licence; Dogway GPL-2.0-or-later notices preserved. See `LICENSE` and `THIRD_PARTY_NOTICES.md`.

## Visual and hardware validation

- [x] Sweet Spot and both Dogway shader blobs protected by hash test.
- [x] Four resolution options retained by demo CLI.
- [x] Demo-only FPS counter and configurable 30/60/120/Unlimited/VSync pacing;
  preference persistence is independent of SDK profiles and captures.
- [ ] PC manual visual validation; CHiQ/Mali-470 runtime testing is explicitly deferred.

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

## Patch 0967 — final PC validation

- Large modal terminal, readable cell grid, isolated controls and bounded ANSI scrollback implemented.
- FPS label widened; actual demo-loop GLES and overlay benchmark entry points added.
- Run all four output-size smoke tests and the new terminal/focus/clip tests before closing the RC.
- Run `python3 tools/benchmark_pc.py --build-dir build` in the real graphical session to append measured results to `BENCHMARKS.md`.
- Remaining: manual PC validation, real hardware numbers, arbitrary logical-canvas gallery reflow (not the supported output-size scaling), final CI and release publication. No TV validation in this patch.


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

## 0980 — Application manager
Settings → Manage applications. Add, edit, remove (confirmation), move up/down. The last application cannot be removed; grid capacity stays at 12. Edits write an independent SDL preference-directory apps.conf (normally ~/.local/share/wozt/pso-tv-launcher/apps.conf); the factory registry is untouched. Explicit PSO_TV_APPS overrides are read-only in the manager. Existing five-field records load; new six-field records add arguments. Arguments support quotes and backslash escaping, with no shell expansion. Executables are launched using posix_spawn. Icon paths may be absolute or asset-relative. Favorites remap by ID and save automatically when the registry changes. File browser and virtual keyboard are reused from the SDK; their internal labels may remain English. Smoke tests open manager/editor without writing preferences.

## 0980b — Paginated application grid
Three pages by default, up to 16 (192 cells). Settings → Application pages adds pages or removes only an empty trailing page. Empty cells accept activation and context menus. Occupied cells have Edit, Move and Remove. Move dims the grid, carries the icon and exchanges occupied targets; cancel leaves positions intact. PageUp/PageDown, shoulder buttons and header arrows navigate pages. The header + selects the first free cell, growing the registry on save if required. The five/six-field factory and user registries migrate to a seven-field format with one-based positions and a page-count header. Positions and page count commit atomically in the same file. Favorites still use IDs. All application text fields open the SDK virtual keyboard on activation. No changes to CRT or Sweet Spot.
