# Frame material (0934)

The existing panel material controls scanline pitch, gradient and corner radius.
The independent `PsoFrameMaterial` controls border style, thickness, inward
shadow depth/strength and highlight intensity. The default is identical to the
0933 double-cyan frame. Explicit `pso_panel_light` remains silver; an application
can use `pso_panel_styled` for individual panels without changing global state.

The demo exposes these controls in Appearance / Frame geometry. Original
recessed preset is an approximation of the supplied reference, not a measured
pixel-perfect match. Reset frame returns to the previous double-cyan design.
Frame controls are saved in V3 named profiles; V1/V2 files and the canonical Sweet Spot remain readable and unchanged. Restoring Sweet Spot or resetting appearance also resets the new
frame controls. All drawing uses SDL, including on Legacy builds.
