# 0949 — Experimental perspective cyber projections

Display > Cyber grid settings > Projection settings contains reversible
experiments for the Cyber Background only. **Legacy 0948** remains the default
and uses its existing signed 2D projection unchanged. Flat, Spherical and
Cylindrical project a common 3D surface through a perspective camera. The
vertical FOV is authoritative; horizontal geometry follows the 16:9 logical
canvas aspect ratio.

Sphere radius is intentionally not exposed: it cancels from a perspective
projection when camera depth is expressed as a percentage of that radius.
Keeping it would falsely imply a visual degree of freedom. Existing V6 profile
values are retained for backward compatibility but have no rendering effect.

Spherical uses an inward-facing sphere, Cylindrical uses a curved horizontal
surface, and both reject points behind or too near the camera. Grid lines and
glyph quads use the same projected vertices; SDL_RenderGeometry preserves the
complete projected quad on SDL 2.0.18 and newer. Glyph scale is independent of
lattice spacing in experimental modes. The seven presets only alter Cyber
settings, and Restore Legacy 0948 restores the documented reference defaults.

Profiles now write V6. V1-V5 remain readable; V5 and earlier receive
experimental defaults and therefore retain Legacy 0948 rendering. No shader,
Sweet Spot CRT setting, terminal, keyboard, or foreground widget changed.

For identical-phase background captures, run `pso-demo --cyber-capture name.bmp
--cyber-projection spherical` (or `legacy`, `flat`, `cylindrical`). The command
uses the software renderer and captures before any foreground UI is drawn.
Use `--cyber-preset 0` through `--cyber-preset 6` to capture each documented
preset with the same deterministic phase.
