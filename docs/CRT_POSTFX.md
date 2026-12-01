# CRT post-processing v0.5

PSO panel material texture is fixed and independent from the display filter.
`PsoPostFx` is optional and renderer-owned resources are released before the host renderer.
The SDL2 implementation uses a cached RGB modulation texture, with a sinusoidal beam,
RGB stripe mask, vignette and independent low-amplitude brightness modulation.
It is an approximation, not the RetroArch zfast-crt shader: no sampling blur, bloom,
curvature or phosphor persistence. The mask is generated in logical canvas pixels.

## Host usage

Draw scene normally. For menu-only filtering, call `pso_post_begin_ui` before drawing
any UI. If it returns false, draw the UI directly and skip `pso_post_end_ui`.
Otherwise end the UI frame, then call `pso_post_end_ui` before present. The layer uses
premultiplied-alpha composition; unsupported custom blends fall back to unfiltered UI.
For explicit full-frame preview, call `pso_post_apply` after drawing scene and menu.
Do not use full-frame filtering for calibration. Hide the menu to bypass all effects.
The host owns the renderer and present. Use a full-canvas viewport, no clip, and
matching logical dimensions. Recreate the effect if the logical resolution changes.

Demo: F2 toggles effect, F3 switches scope; Options > CRT filter settings edits mask,
beam, pitch, vignette and flicker. Default is menu-only, no full-frame fallback.
The old PsoCrt scanlines/flicker fields remain ABI-compatible but no longer affect
panel rendering; jitter remains available. Use PsoPostSettings for display effects.

Reference: https://github.com/libretro/glsl-shaders/blob/master/crt/shaders/zfast_crt.glsl
A future GLES backend can replace the modulation texture with a real sampling shader.
