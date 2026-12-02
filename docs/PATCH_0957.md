# 0957 — Cyber cache and rendering audit

`PsoCyber` is the reusable Cyber Background SDK component. It owns its glyph
textures and cache, while the application continues to own the SDL renderer.
The demo now configures and renders this public component rather than carrying
an active Cyber renderer of its own.

The component preserves the 0956 projection, 2:1 lattice, fixed cells and
80/9/2/9 glyph phase. Grid points and projected glyph quads are rebuilt only
when logical size or a geometry field changes (`cell`, both curvatures, FOV or
glyph size). Intensity, visibility and phase affect the cached geometry at
draw time. The font fallback renders a larger ASCII repertoire; the external
PSO atlas remains a 36-cell resource and is never bundled by this project.

## Reproducible software measurement

Command run on 2026-12-02:

```sh
SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software ./build/pso-benchmark --frames 240
```

| Logical output | Before ms/frame | After ms/frame | Before/after draw calls | Cache bytes after |
| --- | ---: | ---: | ---: | ---: |
| 480p | 4.429 | 4.567 | 2602 / 1956 | 366500 |
| 720p | 9.206 | 9.376 | 2602 / 1956 | 366500 |
| 1080p | 18.923 | 18.884 | 2602 / 1956 | 366500 |
| 1440p | 32.448 | 33.082 | 2602 / 1956 | 366500 |

These are CPU timings of the SDL Software backend on the development host,
after one warm-up cache build. The post-batching run was repeated with the
same 240-frame command and local PSO atlas. Batching the 36-cell atlas reduces
glyph rendering to one geometry call and lowers the measured call count by
646 (24.8%), but does not materially improve Software CPU time: the projected
grid remains the dominant cost and 1080p is still below 60 FPS. A render-target
grid cache was measured and rejected because its full-frame Software copy was
slower. `pso-benchmark` reports its cache and draw statistics for later,
same-machine comparisons. GLES presenter uniform lookups are cached on program
creation; optional Retro FX programs still have their separate interfaces.

## RC1 measurement matrix

`pso-benchmark` now measures Cyber-only or representative full UI work with
the SDL Software or accelerated renderer. The `--crt legacy` switch includes
the Legacy SDL CRT cost. It reports elapsed CPU wall time, FPS and the Cyber
cache/draw counters; SDL does not expose portable per-pass GPU timings, so GPU
time is intentionally not inferred from these values.

Commands run on 2026-12-02 after a warm-up frame (`--frames 60`):

```sh
SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software ./build/pso-benchmark --frames 60 --backend software --mode cyber --crt off
SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software ./build/pso-benchmark --frames 60 --backend software --mode ui --crt off
SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software ./build/pso-benchmark --frames 60 --backend software --mode ui --crt legacy
xvfb-run -a ./build/pso-benchmark --frames 60 --backend accelerated --mode ui --crt off
```

| Backend / mode | 480p ms | 720p ms | 1080p ms | 1440p ms |
| --- | ---: | ---: | ---: | ---: |
| Software, Cyber | 4.554 | 9.409 | 19.010 | 33.435 |
| Software, UI, no CRT | 5.997 | 11.451 | 22.319 | 38.141 |
| Software, UI, Legacy CRT | 6.260 | 11.966 | 22.603 | 38.178 |
| Accelerated SDL, UI, no CRT | 2.039 | 2.041 | 1.124 | 6.352 |

The accelerated figures are an Xvfb/Mesa development-host result, not a target
GPU certification. GLES2 presenter and transparent-overlay correctness are
covered by their off-screen pixel regression and smoke example; their timing
requires a host application with a real EGL/GLES surface and remains a manual
integration measurement.

## Corrected presentation methodology

The earlier matrix measured SDL command submission only: its renderer was a
software surface and the loop did not call `SDL_RenderPresent`. Those numbers
remain above for historical CPU-comparison purposes only and must not be read
as displayed FPS. The current benchmark creates a hidden SDL window, warms up
30 frames, calls `SDL_RenderPresent` for every sample, and reports separate
CPU submission and present durations. It repeats each resolution and reports
mean, median, P95, P99 and full-loop FPS. `--vsync on|off` records the requested
present mode; the renderer name in the CSV identifies SDL's actual selected
driver (for example, software or Mesa/llvmpipe). Portable per-pass GPU timing
is not available through SDL and is deliberately reported as unavailable.

```sh
SDL_VIDEODRIVER=dummy ./build/pso-benchmark --frames 240 --repetitions 3 \
  --backend software --mode ui --crt legacy --vsync off
xvfb-run -a ./build/pso-benchmark --frames 240 --repetitions 3 \
  --backend accelerated --mode ui --crt off --vsync on
```

### Presented RC1 measurements

The following were run on 2026-12-02 with 30 frames × 2 repetitions after the
30-frame warm-up. SDL accelerated used Xvfb's `Mesa llvmpipe (LLVM 19.1.7,
256 bits)` OpenGL renderer, so it is explicitly a software fallback rather
than a hardware-GPU result. CPU and present columns are mean milliseconds.

| Backend / mode | 480p FPS | 720p FPS | 1080p FPS | 1440p FPS |
| --- | ---: | ---: | ---: | ---: |
| Software, Cyber, no VSync | 225.60 | 106.79 | 51.43 | 29.64 |
| Software, UI + Legacy CRT, no VSync | 184.64 | 93.32 | 47.17 | 27.35 |
| SDL accelerated llvmpipe, UI, no VSync | 81.02 | 102.07 | 119.25 | 30.14 |
| SDL accelerated llvmpipe, UI + Legacy CRT, VSync | 62.50 | 56.06 | 63.56 | 30.33 |

At 1080p, Software Cyber measured 0.566 ms CPU submission + 18.879 ms
presentation (19.446 ms mean, 19.268 ms median, 20.182 ms P95, 20.955 ms
P99). The VSync llvmpipe UI/Legacy case measured 0.944 ms CPU submission +
14.789 ms presentation (15.733 ms mean, 16.092 ms median, 16.521 ms P95,
16.731 ms P99).

GLES Original, Tunable, Retro FX and transparent-overlay paths remain covered
by Mesa smoke and pixel tests, but this tool cannot claim GPU timings for them:
the available accelerated context is llvmpipe and SDL offers no portable GPU
timer query. Measure those modes inside a real GLES host on the target PC and
record the renderer/driver before comparing results.
