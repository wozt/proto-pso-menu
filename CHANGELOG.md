# Changelog

## Unreleased

- Added a Cyber Background glyph-source selector: locally supplied original
  PSO atlas when available, the tracked generated atlas, plus fourteen
  decorative Unicode script sets backed by bundled GNU Unifont. The selector
  never changes Cyber geometry or the UI typeface.

- Normalized the Unicode font-glyph opacity against the PSO/generated atlas
  coverage, so a given Glyph intensity setting has comparable brightness.
- Added independent live Font stroke weight and Unicode gain controls for
  Unicode glyph sets; the two atlas sources retain their authored appearance.
- Calibrated Unicode centre visibility to the atlas measurement: a displayed
  value of 15 now yields the same centre falloff for both source types.

- Added three optional SIL OFL-1.1 Latin UI fonts (Oxanium, Rajdhani and Share
  Tech Mono), including installed license notices and SDL_ttf smoke coverage.
  The demo keeps its approved default face; use `--font` to opt in. A local,
  unbundled Tahoma may be selected with `--font pso` for Blue Burst
  compatibility.

- Corrected the demo software limiter's final millisecond scheduling. The
  30/60/120 FPS caps now use coarse sleeping followed by a bounded
  high-resolution wait; `--benchmark-limit` measures each cap reproducibly.

- Added a tracked, original procedural 36-cell demo glyph atlas for public
  builds. Private PSO reference art now belongs in ignored `assets/local/` and
  is preferred by the development demo without ever being committed.

- The GLES Cyber compositor now batches the local 36-cell PSO glyph atlas on
  the GPU as well as the cached grid. The font fallback remains on SDL by
  design. On the development RX 6600, the complete 1080p Cyber/UI benchmark
  measured 3.492 ms/frame (286.38 FPS, VSync disabled).

- The demo's automatic backend now selects the system hardware GPU first,
  then the Mesa PRIME alternate GPU, llvmpipe, and finally SDL Software.

- Added a GLES Cyber compositor: the cached dense grid now draws in
  one GPU line batch, while local PSO glyphs and UI remain in the transparent
  SDL layer before the existing CRT presentation pass. Added a GLES Cyber
  smoke test and cache-revision coverage.
- Replaced the malformed dotted PSO pointer with a full outlined arrow and
  directional resize cursors, with a pixel-level regression check.

- Added Forest, Matrix and Mint themes, each with a matching Cyber Background
  palette. Theme choice changes only Cyber colors, never its frozen geometry.
- Added the public color-only `PsoCyberPalette` API; palette changes preserve
  cached Cyber geometry.

- Added six complete file-backed UI themes: Silver, Gold, Crimson, Cobalt,
  Copper and Ice.

- Added versioned text theme files and atomic load/save API for all six live
  UI color layers: fill, edge, inner lines, text, selected/highlight and track.

- Added reusable bounded draggable/resizable PSO windows and a vector PSO-style
  pointer with move and resize states. The demo exposes a live window test in
  Extended controls and a default-on pointer preference that fades after five
  seconds of mouse inactivity.

- Started the use-case module layout: navigation/list/tabs now live in
  `src/ui_navigation.c`, compact feedback/confirmation in `src/ui_feedback.c`,
  and a reusable `PsoSettingsView` provides toggle, stepped-number, choice and
  action preference rows. `pso_ui.h` and focused installed headers document
  the stable adoption boundary while preserving `psomenu.h` compatibility.

## 1.0.0-rc1 — release candidate preparation

- Licensed original project code and the bundled demo icon under GPL-3.0-only;
  retained third-party GPL-2.0-or-later shader notices unchanged.

- Added transparent GLES2 UI-only CRT composition with pixel-preservation
  regression coverage and a standalone host example.
- Added nested modal input capture with parent focus restoration.
- Added bounded libvterm scrollback and controller-button binding persistence.
- Documented the V10 profile contract, optional backends and Meson subproject
  consumption.
- Completed field-aware transactional virtual-keyboard sessions and optional
  cached texture icons across data widgets.
- Added the demo-only persistent FPS/frame-time counter and corrected SDL
  benchmark methodology to include presentation and frame distribution data.
- Added configurable demo frame pacing (30/60/120, Unlimited and VSync) with
  explicit VSync fallback and regression coverage.
- Added the public 50–200% runtime UI Scale API, crisp per-scale text caches,
  inverse pointer/wheel mapping and scaled clip handling. The demo persists a
  ten-percent Display control and global Ctrl+/Ctrl-/Ctrl+wheel shortcuts.

## 0.9.0

- Established the public SDL2 UI, Cyber Background, Legacy CRT and optional
  GLES2 presenter APIs.

The 1.0 tag is intentionally not claimed yet: project-wide licensing and
manual target-hardware validation remain release gates.

## RC1 stabilization patch 0967 (validation pending)

- Dedicated large terminal popup; 40 x 16 readable cells, separated remote controls, F4 close and wheel/keyboard history navigation.
- ANSI scrollback retains cell positions and colors; terminal drawing respects host clipping.
- Wider FPS label; stable capture identity and host clipping regressions.
- Presented GLES demo/overlay benchmark modes and local Markdown report runner.
- Output-resolution smoke tests at 480p, 720p, 1080p and 1440p; terminal modal lifecycle and host-layout coverage.
