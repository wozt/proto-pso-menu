# Safe menu reorganization (0.8.1)

Base: commit `c8bc1e86b9e87c5d8e2c5c39ca7dc350de930c61` (0909).
The upstream Dogway shader is preserved byte for byte (Git blob
`a7b1348da22a2afffb5466bd56072bf2142d9130`). Default startup uses that
shader and the original uniform set. The optional profile is compiled only
when requested, and cannot replace the original if compilation/linking or
uniform validation fails. F2 toggles the CRT, F3 switches profile, F1 hides
UI and bypasses the full-frame CRT. The demo still uses a 1920x1080 native
RGBA surface; this is not yet a menu-only shader compositor.

## Menu and toolkit

`demo/menu.c` owns page IDs, state, categories, breadcrumbs, resets and widget
examples. `demo/main.c` owns SDL events, window, presentation and test pattern.
The reusable library does not own application navigation policy or hardware.
`PsoLayout` places vertical rows with a bounds check. `PsoPanelMaterial` controls
thickness, proportional gap, contrast, gradient, and frame radius independently
of CRT. Gap = max(2, round(thickness*gap_percent/100)). The prior API still
works for hosts that never call `pso_panel_material`.

## Tunable Dogway

The optional `zfast_crt_geo_tuned.glsl` is a GPL-2.0-or-later derivative of the
original (copyright notices retained). The original warped source-phase
polynomial and Quilez filter are retained at CrossStrength=1, frequency=1 and
softness=0. CrossStrength blends the original warped phase and output-space
virtual phase; lowering it can reduce the moire but changes the effect.
VirtualLines affects the flat component only. D93=0 disables the color matrix;
beam compensation and gamma remain independent controls. Sharpness=100 skips
extra blur, 0 is maximum blur. Geometry changes are reflected in mouse mapping.
Original mode intentionally exposes only upstream scanline/mask controls.
Settings are session-local; no config migration or persistence is imposed.

## Validation

`meson test -C build --print-errorlogs` exercises SDL smoke, legacy CRT, and
layout/material arithmetic. `./build/pso-demo --gl-smoke` exercises original
GLSL; `./build/pso-demo --gl-tuned-smoke` exercises optional GLSL separately.
Visual comparison with F3 and testing on CHiQ are still necessary.
