# 0967 — RC1 stabilization and PC validation

Baseline: `86f2a4a09ee8afa9a72a0b0bbce4a17126642817`.
The patch changes no shader, Sweet Spot preset, Cyber geometry, or SDK profile format.
It is source-checked but must be built and exercised on the owner PC.

## Automated checks

```sh
meson setup build --reconfigure
meson compile -C build
meson test -C build --print-errorlogs
```

## Manual PC checklist

- [ ] Terminal opens only after explicit Start and is a large readable popup.
- [ ] Type a command using the physical keyboard; check ANSI output, arrows and Escape.
- [ ] Virtual keyboard sends a command on OK, cancels cleanly, restores focus.
- [ ] Remote special keys, wheel, Shift+PageUp/PageDown and scrollback controls work.
- [ ] F4, Close terminal and controller Back stop the shell and return to the page.
- [ ] Stop/restart the shell and check no child remains after quitting.
- [ ] Verify popup, labels and FPS counter at 480p, 720p, 1080p, 1440p.
- [ ] Exercise frame limits 30/60/120/Unlimited/VSync, persistence and fallback messages.
- [ ] Navigate all gallery pages with mouse, keyboard and controller.
- [ ] Confirm renderer with `glxinfo -B` and the GLES benchmark report.
- [ ] Run `python3 tools/benchmark_pc.py --build-dir build --resolution all --vsync both` and review BENCHMARKS.md.
- [ ] Verify native/Legacy/GLES, optional features, sanitizers, ARM64 cross-build and installed SDK in CI on the actual candidate commit.
- [ ] Confirm distributable assets and GPL notices; tag/publish RC1 only after the owner reviews results.

Arbitrary logical-canvas gallery reflow is still open; the supported output sizes
scale the existing design canvas. CHiQ runtime validation is deferred.
