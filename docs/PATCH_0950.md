# 0950 — PSO Cyber reference projection

The Cyber Background has one deliberately constrained projection instead of a
projection laboratory. It retains the 0948 signed PSO mapping: dense centre,
inward-bending verticals near top and bottom, a fixed 2:1 grid/glyph lattice,
and glyph quads projected with the grid. The only UI controls are density,
horizontal and vertical curvature, glyph size, intensities, centre visibility,
timing and reset. Since 0951 both curvature controls display 0–100%, in internal units 0–400
(one displayed percent equals four internal units). The original projection
is unchanged through internal 250; above it a continuous screen-space
extension strengthens the deformation without crossing a spherical pole.
Since 0952, settings through 70% retain their exact prior projection.
Above 70%, an oval screen-space field strengthens the reference sphere
without the separable cross-shaped amplification. The two controls remain
independent; equal controls share the same normalized radial scale.
Since 0953 the horizontal projection above 80% is anchored to its 80%
geometry and increases inward bow monotonically. The vertical projection
and controls remain unchanged.
V8 profiles retain their actual internal values; existing values are not
rescaled. The frozen Sweet Spot remains unchanged.

V6 profiles remain readable. Their experimental projection fields are retained
in the configuration structure for compatibility but ignored by rendering.
`--cyber-capture file.bmp` produces the background alone at a fixed animation
phase for comparison. Calibration against the original screenshot remains
pending until that image is supplied with measurable coordinates.
