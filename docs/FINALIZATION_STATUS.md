# SDK 1.0 finalisation status

This file is a factual hand-off log for patches 0957–0961. It records completed
work and commands that were actually run; it is not a release claim.

## Baseline

- Starting revision: `97a4f84699f21ccc320285b3610d8f320ad99cf9` (0956).
- Working tree: clean.
- Cyber reference projection: frozen by requirement; optimisation work must
  use the exact 0956 projection functions.

## 0957 — complete

- [x] Public reusable Cyber Background component and geometry cache.
- [x] GLES2 presenter uniform cache.
- [x] Reproducible Software benchmark and recorded measurements.

## 0958–0961 — in progress

- [x] GLES transparent overlay composition and pixel tests (off-screen RGBA
  framebuffer, transparent-pixel preservation, alpha blend and state restore).
- [x] UI/terminal/input finalisation: nested modal capture and focus
  restoration, bounded PTY scrollback, persistent controller remapping and
  field-aware transactional virtual-keyboard sessions are covered by tests.
- [x] Optional image variants for list, table, tree, dropdown, searchable
  combo and filtered list reuse caller-owned cached SDL textures; non-icon
  APIs retain their rendering and behavior.
- [x] Optional-feature and ARM64 build matrix: native Legacy feature-off tests,
  ARM64 Legacy compile and ARM64 GLES2 compile were run locally on 2026-12-02.
- [x] GitHub Actions revalidated on `f287fbb`: native-full, Legacy, Mesa GLES,
  sanitizers, ARM64 Legacy and ARM64 GLES all passed. Earlier native/Legacy
  failures were the fixed demo-layout assertion; sanitizers require
  `b_lundef=false` for Clang shared-library sanitizer linking. The native
  consumer test remains in `native-full`; it is excluded from sanitizers
  because an external subprocess cannot inherit the shared ASan runtime ordering.
- [x] CHANGELOG, GLES overlay documentation and Meson-subproject consumer
  example added.
- [x] 1.0.0-rc1 version/ABI preparation, consolidated public API reference and
  release checklist added. No tag or distributable release has been created.
- [x] Benchmark matrix covers Cyber-only and representative full UI paths on
  Software and accelerated SDL, with/without Legacy CRT. GLES overlay remains
  correctness-tested; portable GPU-pass timing requires a real GLES host.
- [x] Corrected presented-frame benchmark measurements are recorded with the
  actual llvmpipe renderer identified. GLES timing remains a manual real-GPU
  host measurement; GLES correctness coverage is automated.
- [x] The demo-only FPS counter measures the full rendered/presented loop,
  updates from a rolling sample window every 500 ms, persists independently of
  SDK profiles and is excluded from deterministic Cyber captures.
- [x] Demo-only frame pacing persists 30/60/120, Unlimited or VSync settings.
  It has no cumulative timing debt; unavailable VSync reports and uses a
  60 FPS software fallback. Target-selection regression coverage is included.
- [x] GPL-3.0-only licence applied to original code and bundled demo icon;
  retained GPL-2.0-or-later shader notices remain unchanged.
- [x] Runtime UI Scale API: 50–200% normalized public context scale, crisp
  per-scale text caches, inverse pointer/wheel transforms and scaled clipping.
  The demo stores its 10% scale preference independently from V1–V10 profiles.
- [x] UI Scale regression coverage includes host clipping and a live scale
  change while a slider owns pointer capture; capture remains attached to its
  stable widget ID.
- [ ] Manual release-candidate validation on a real PC GPU and owner review.

### Build commands actually run

```sh
meson setup build-legacy-0957 -Dgles=disabled -Dpng=disabled -Dterminal=disabled
meson compile -C build-legacy-0957
meson test -C build-legacy-0957 --print-errorlogs
meson setup build-arm64-0957 --cross-file cross/aarch64-linux-gnu.ini \
  -Dgles=disabled -Dpng=disabled -Dterminal=disabled
meson compile -C build-arm64-0957
meson setup build-arm64-gles-0957 --cross-file cross/aarch64-linux-gnu.ini \
  -Dgles=enabled -Dpng=disabled -Dterminal=disabled
meson compile -C build-arm64-gles-0957
meson setup build --reconfigure
meson compile -C build
meson test -C build gles-transparent-overlay --print-errorlogs
xvfb-run -a ./build/pso-gles-overlay-example --smoke
meson test -C build --print-errorlogs             # 20 passing
meson test -C build-legacy-0957 --print-errorlogs # 18 passing
CC=clang meson setup build-sanitize-clang -Dgles=disabled -Dpng=disabled \
  -Dterminal=disabled -Db_sanitize=address,undefined -Db_lundef=false
meson test -C build-sanitize-clang --no-suite install --print-errorlogs # 17 passing
```

### Latest RC1 verification

On 2026-12-03 after UI Scale, terminal and capture finalisation:

- Native full-feature build and tests: 31/31 passed.
- GLES-disabled Legacy-only build and tests: 27/27 passed.
- Clang ASan/UBSan Legacy-feature configuration: 26/26 passed.
- ARM64 Legacy and ARM64 GLES2 cross-builds completed locally.
- GitHub Actions for `c361bbd` passed native-full, Legacy-only, Mesa GLES,
  sanitizers, ARM64 Legacy and ARM64 GLES jobs.
- GCC and Clang builds completed without `-Wmisleading-indentation` warnings.

The ARM64 configurations are compilation-only. They do not validate a GPU,
runtime performance or the CHiQ hardware.

## 0967–0969 — implementation handoff (validation continues)

The patch adds a modal terminal, clipped cell rendering, stable capture/focus
regressions, wider FPS diagnostics and local benchmark entry points. Run
`meson test -C build --print-errorlogs` and the real-PC benchmark runner.
No test success or new hardware result is asserted by applying this patch.
The demo's 1920x1080 design canvas is retained; arbitrary logical-canvas reflow
remains separate from scaled output-size support. Final CI, manual review and
release publication remain owner-side actions.
