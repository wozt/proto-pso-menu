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

| Logical output | CPU ms/frame | Last-frame draw calls | Glyph draws | Cache bytes |
| --- | ---: | ---: | ---: | ---: |
| 480p | 4.429 | 2602 | 647 | 234524 |
| 720p | 9.206 | 2602 | 647 | 234524 |
| 1080p | 18.923 | 2602 | 647 | 234524 |
| 1440p | 32.448 | 2602 | 647 | 234524 |

These are CPU timings of the SDL Software backend on the development host,
after one warm-up cache build. They are neither GPU timings nor a comparison
against a reconstructed pre-0957 build, so no percentage improvement is
claimed. `pso-benchmark` reports its cache and draw statistics for later,
same-machine comparisons. GLES presenter uniform lookups are cached on program
creation; optional Retro FX programs still have their separate interfaces.
