# Rendering layers

The renderer has explicit ownership boundaries. A host may use any supported
backend without allowing one layer to overwrite another:

1. **Host scene** — owned and cleared/presented by the host application.
2. **Cyber Background** — optional, cached geometry drawn before UI; its 0956
   projection remains isolated in `src/cyber.c`.
3. **UI content** — panels, widgets, text, data and floating windows, drawn by
   the `psomenu` library with the current six-layer `PsoTheme`.
4. **Pointer overlay** — optional PSO pointer, drawn after UI and never stored
   in visual profiles.
5. **Post-processing** — Legacy UI layer or GLES transparent overlay; it
   preserves host pixels outside the UI alpha layer.

Theme files affect layer 3 only. They do not change Cyber geometry, host
content, the Dogway shaders, Retro FX or CRT parameters.

The demo additionally maps each bundled UI preset to a `PsoCyberPalette` for
layer 2. That color-only API updates Cyber background, grid and glyph tint
without invalidating its geometry cache; custom hosts can retain the canonical
palette or choose their own independently.
