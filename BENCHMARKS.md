# Benchmark results

## Scope and environment

Presented-frame results below were collected from commit `4ba48e9` on
2026-12-02. Host: Debian GNU/Linux 13, AMD Ryzen 7 5700G (16 logical CPUs),
78 GiB RAM, SDL 2.32.4 and Mesa 25.0.7. The accelerated Xvfb renderer reports
`Mesa llvmpipe (LLVM 19.1.7, 256 bits)`: it is a CPU rasterizer, **not** the
owner PC's Radeon RX 6600. No hardware RX 6600 context was available here.

Each result has a 30-frame warm-up, then 30 frames × 2 repetitions at 480p,
720p, 1080p and 1440p. `pso-benchmark` creates a hidden window and calls
`SDL_RenderPresent` per sample. CPU submission and presentation are measured
separately with `SDL_GetPerformanceCounter`; SDL exposes no portable GPU timer,
so GPU time is `not measured`.

## Presented results

| Mode | Resolution | CPU ms | Present ms | Mean ms | Median / P95 / P99 ms | FPS |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Software Cyber, VSync off | 480p | 0.430 | 4.003 | 4.433 | 4.404 / 4.592 / 4.799 | 225.60 |
| Software Cyber, VSync off | 720p | 0.498 | 8.866 | 9.364 | 9.334 / 9.642 / 9.684 | 106.79 |
| Software Cyber, VSync off | 1080p | 0.566 | 18.879 | 19.446 | 19.268 / 20.182 / 20.955 | 51.43 |
| Software Cyber, VSync off | 1440p | 1.065 | 32.677 | 33.741 | 33.711 / 34.407 / 34.672 | 29.64 |
| Software UI + Legacy CRT, VSync off | 1080p | 0.782 | 20.419 | 21.201 | 21.190 / 21.680 / 21.753 | 47.17 |
| llvmpipe UI, VSync off | 1080p | 0.912 | 7.474 | 8.385 | 8.310 / 9.216 / 9.447 | 119.25 |
| llvmpipe UI + Legacy CRT, VSync on | 1080p | 0.944 | 14.789 | 15.733 | 16.092 / 16.521 / 16.731 | 63.56 |

Cyber's draw/cache counters in every measured row were 1,956 draw calls,
652 glyph draws, 366,500 cached bytes and one geometry build after warm-up.

## 0969 UI Scale smoke benchmark

The following single-run Software UI measurements were collected on 2026-12-02
from commit `6fbceaf`, at 1080p with 60 measured frames after the built-in
30-frame warm-up, VSync off, no CRT and the same local reference glyph atlas.
They are full demo-loop timings, not an isolated GPU measurement.

| UI Scale | CPU ms | Present ms | Mean ms | Median / P95 / P99 ms | FPS |
| --- | ---: | ---: | ---: | ---: | ---: |
| 50% | 1.185 | 4.509 | 5.694 | 5.518 / 7.219 / 7.285 | 175.61 |
| 100% | 1.813 | 9.043 | 10.856 | 10.804 / 11.403 / 11.519 | 92.11 |
| 150% | 2.689 | 9.395 | 12.084 | 12.038 / 12.563 / 12.774 | 82.76 |
| 200% | 3.393 | 12.011 | 15.404 | 15.334 / 15.910 / 16.321 | 64.92 |

The new runner accepts `--ui-scale 50|100|150|200` for a reproducible full
matrix. Its accelerated and overlay rows are marked not applicable to UI Scale
unless their host draws this UI context.

## Historical submission-only results

The pre-0960 figures in `docs/PATCH_0957.md` used a software surface without
`SDL_RenderPresent`. They remain useful only for CPU submission comparisons;
they are not displayed FPS and must not be compared directly with this table.

## GLES and overlay

Original GLES2, Tunable, Retro FX and transparent-overlay paths pass their
Mesa smoke/pixel regressions. They are not assigned GPU performance figures in
this report because the available accelerated context is llvmpipe. Run these
commands on the owner PC after confirming the RX 6600 renderer:

```sh
glxinfo -B
xvfb-run -a ./build/pso-gles-overlay-example --smoke
./build/pso-demo --backend gles --resolution 1080p
```

For SDL paths, reproduce with:

```sh
SDL_VIDEODRIVER=dummy ./build/pso-benchmark --frames 240 --repetitions 3 --backend software --mode cyber --crt off --vsync off
xvfb-run -a ./build/pso-benchmark --frames 240 --repetitions 3 --backend accelerated --mode ui --crt legacy --vsync on
```

Use the demo's **Frame rate limit → Unlimited** for interactive maximum-rate
checks. Do not compare different renderers, VSync settings or GPU drivers as
optimisation gains.

## 0967 local hardware measurements

The new runner exercises the actual demo's Software, Legacy, GLES copy,
Original, Tunable and Retro FX presentation paths, with/without Cyber, plus
the transparent-overlay example and SDL accelerated representative benchmark.
Run it from the real graphical session, not Xvfb, when measuring the RX 6600.

```sh
meson compile -C build
python3 tools/benchmark_pc.py --build-dir build --resolution 1080p --frames 120 --repetitions 3
python3 tools/benchmark_pc.py --build-dir build --resolution 1080p --ui-scale 200 --frames 120 --repetitions 3
python3 tools/benchmark_pc.py --build-dir build --resolution all --vsync both --frames 120 --repetitions 3
```

The runner replaces only its delimited local-results section. Existing historical
measurements remain intact. GPU-pass timer queries are not implemented; results
are full-loop wall times, not isolated GPU execution or physical scanout FPS.
No hardware measurements were run by the 0967 patch itself.
