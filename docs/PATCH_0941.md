# 0941 — Fixed-cell cyber grid

Display > Cyber grid settings previews the decorative pattern and exposes cell
size, curvature, grid and glyph intensities, minimum center visibility and
refresh interval. Glyph timing controls the hold and blank percentages; the
remaining time is split equally between fade-out and fade-in. Defaults:
80% hold, 9% fade-out, 2% blank, 9% fade-in, 120 ms per cycle. Every glyph has
an independent deterministic phase. The old glyph fades out and the next one
fades in, with no translation. Both grid axes have the same logical pitch.
The static projection is applied to grid intersections and glyph centers.

Profiles now write V4. V1/V2/V3 remain readable and obtain cyber defaults.
Factory Sweet Spot stays byte-identical V3 and selects Dark field. The new
pattern is decorative, not a calibration pattern. No CRT shader changed.

The existing PSO_GLYPH_FONT environment override is supported. Supply a
lawfully obtained ASCII-mapped symbol font locally; the bundled fallback is
still Latin. No third-party font or glyph artwork is redistributed. SDL is
used for both software and GLES presentation; a separate procedural GPU
renderer and PNG, searchable combo and PTY widgets are not part of this patch.
