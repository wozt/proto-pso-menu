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
