# Rendering v0.2

The host owns the renderer and event loop. Panels use translucent scanline gradients and rounded double outlines. Jitter is a rare one-logical-pixel impulse, with a 25 ms duration and randomized spacing; zero disables it. Scanline and flicker strengths are independent. The demo exposes opacity, jitter and scanlines. `pso_get_theme` retrieves the current palette; `pso_key_value`, `pso_separator` and `pso_stepper` are reusable primitives. No effects are applied to the host scene. All coordinates remain in the host logical space.

Known limitations: popup layout and focus are still immediate-mode and order-dependent. Mouse support, scrolling, nested focus stack, cached panel textures and CRT shader backend remain future work.
