# Integration contract / AI handoff

The host owns the SDL window, renderer, event loop, display resolution, and application state. The library owns its font, text cache and UI context. Call all functions on the renderer thread. Destroy the UI before the renderer. The host may supply an existing render target or draw directly onto the video/test pattern. Do not clear or present from the library. Alpha blending is supported onto an existing scene; transparent native desktop windows are not implemented. Rendering into a transparent intermediate texture may require a premultiplied-alpha composition strategy; validate this separately.

```c
Pso *ui = pso_create(renderer, font_path, 18);
/* Check ui for NULL. Each visible frame, map input events to pso_action. */
pso_begin(ui, seconds);
pso_panel(ui, (SDL_Rect){20,20,350,160}, "OPTIONS");
pso_slider(ui, (SDL_Rect){32,64,320,32}, "Level", &level, 0, 100);
pso_end(ui);
/* Host presents the frame; pso_destroy(ui) at shutdown. */
```

Widget order defines focus indices; keep order stable between frames, call pso_focus_reset on page changes. Inputs are edge actions coalesced per frame. Choice popup changes selection immediately, no rollback. Use application-owned page state for submenus; demo shows this. Tooltip is an explicit panel. Popups currently open to the right; reserve space. No mouse or remote-specific adapter yet. Host can map remote keys directly to PsoAction, without SDL event translation. Coordinates use the host's logical renderer space. The library restores draw color and blend mode, does not alter viewport, clipping or target. It uses SDL2_ttf with a bounded 128-entry texture cache. Recreate UI when renderer is reset. Provide a locally available font on embedded devices.

CRT: procedural panel scanlines, subtle luminance variation and horizontal jitter. Not a full-screen shader; no curvature, persistence, bloom or RGB separation yet. Disable all effects with pso_crt(ui, (PsoCrt){0,0,0}). Defaults are deliberately mild. Keep effects confined to the menu, never alter calibration patterns.

## Next steps

- Stable widget IDs, focus groups, scroll lists, popup clipping and deferred overlay drawing.
- Text clipping/wrapping, disabled states, mouse/touch and controller hotplug.
- Cached panel textures or batched geometry for embedded performance; measure before optimizing.
- Separate renderer-neutral draw command interface if the TV uses a non-SDL graphics stack.
- Inspect TV architecture, ABI, SDL version, available fonts, pixel formats and input device before cross-compiling. Do not assume compatibility from desktop builds.
- Add golden-image tests and explicit alpha/compositing tests on real hardware.
