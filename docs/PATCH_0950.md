# 0950 — PSO Cyber reference projection

The Cyber Background has one deliberately constrained projection instead of a
projection laboratory. It retains the 0948 signed PSO mapping: dense centre,
inward-bending verticals near top and bottom, a fixed 2:1 grid/glyph lattice,
and glyph quads projected with the grid. The only UI controls are density,
horizontal and vertical curvature, glyph size, intensities, centre visibility,
timing and reset. Both curvature controls reach 250%; values above 100% are
progressively compressed internally to keep the visible sphere front-facing.

V6 profiles remain readable. Their experimental projection fields are retained
in the configuration structure for compatibility but ignored by rendering.
`--cyber-capture file.bmp` produces the background alone at a fixed animation
phase for comparison. Calibration against the original screenshot remains
pending until that image is supplied with measurable coordinates.
