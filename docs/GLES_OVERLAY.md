# GLES transparent overlay

`pso_gles_composite_overlay()` applies the existing GLES CRT shader only to
an RGBA32 UI layer, then alpha-composites that result over the framebuffer
currently bound by the host. It does not clear the framebuffer and does not
swap the window. A host retains ownership of its scene, rendering loop, and
swap interval.

```c
/* Host scene is already rendered to the active framebuffer. */
pso_gles_composite_overlay(gles, ui_rgba32, true, 7.0f, 0.0f);
SDL_GL_SwapWindow(window); /* Host performs the swap. */
```

The UI surface must be tightly packed `SDL_PIXELFORMAT_RGBA32` and have the
dimensions supplied to `pso_gles_create()`. A zero-alpha UI pixel leaves every
host pixel untouched. The function restores the active framebuffer, viewport,
program, array buffer, texture bindings, unpack alignment, blend state, depth
test and scissor test before returning.

`examples/gles_overlay.c` is a standalone host. Build it with Meson and run
`./build/pso-gles-overlay-example --smoke`, or without `--smoke` for a short
visual demonstration. `gles-transparent-overlay` renders to an off-screen
RGBA framebuffer and checks unchanged transparent pixels plus alpha blending
pixel by pixel, both with and without the CRT shader.
