# Static audit — [PSO-MENU][0920]

This audit was performed against reference commit `80c18c3` before the library
foundation changes.

## Fixed

- Factory values were duplicated in `demo/menu.c` and disagreed with the frozen
  preset (gamma was 115 rather than 130, and several enabled Retro FX values
  were omitted). The demo now reads `presets/sweetspot.conf`; restore uses the
  same path. Configuration parsing/writing is reusable in `pso_config`.
- The previous build required GLES development files, even though the SDL UI
  and Legacy CRT are independently usable. `-Dgles=disabled` now produces a
  link-compatible GLES stub and the complete software/Legacy library.
- `pso_create` no longer calls `TTF_Quit` when SDL_ttf was initialized by the
  host. The context only releases an SDL_ttf initialization it owns.
- Regression tests protect the canonical preset and both shader sources by
  their current Git blob IDs. They also parse the preset and assert key values.

## Deliberately preserved compatibility code

- `src/crt.c`, `include/pso_crt.h`, and all `pso_post_*` APIs remain supported.
  They are the Legacy SDL CRT/overlay path, not dead code.
- `PsoCrt.flicker` remains ABI-compatible although procedural panel drawing
  currently uses jitter only; display flicker belongs to `PsoPostSettings` or
  GLES tuning. Do not remove the field without an ABI-breaking major release.
- Original and Tunable Dogway sources, their separate fallback paths, and the
  Cool Retro FX multipass implementation remain byte-preserved.
- Existing immediate-mode layout, focus and pointer APIs remain available.

## Remaining work / limitations

- The original code still has a compact, order-based focus model. Standard
  controls now support disabled state and directional focus skips disabled
  rows. Dropdowns are deferred to a foreground layer and suppress underlying
  clicks. Stable IDs, scopes, general modal foreground deferral and
  clipping-aware pointer capture are not yet complete.
- The layout helpers cover boxes, grids, overlays, insets, weighted linear
  allocation and clamped scroll geometry. `PsoScrollView` adds renderer-side
  vertical clipping, clipped standard-widget pointer hits, wheel scrolling and
  a draggable scrollbar; automatic keyboard focus reveal and measured text
  wrapping are still pending.
- The UTF-8 text buffer safely handles selection, insertion, deletion,
  clipboard and SDL text/IME composition events. `pso_text_entry` now renders
  a single-line immediate-mode entry, and the demo routes its raw events and
  exposes the virtual keyboard; text areas, horizontal scrolling,
  selection painting, advanced data widgets, dialogs/notifications, GPU
  diagnostics and a complete gallery are pending. A reusable QWERTY, AZERTY
  and numeric virtual keyboard is now available; integrate it with a host's
  active text-entry state as appropriate.
- GLES feature tests require a real EGL/GLES environment. No CHiQ U43H7L or
  Mali-470 validation has been performed.
- The project has no established project-wide license. Dogway copyright and
  GPL notices must be retained; a distribution license decision is outstanding.
