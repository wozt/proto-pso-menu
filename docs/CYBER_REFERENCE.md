# Cyber background reference tuning (0948)

Only the background is changed. The new V5 factory Sweet Spot selects display
pattern 3 and stores the cyber parameters. All existing CRT, panel and frame
values remain byte-for-byte identical as key/value entries. Both shaders stay
unchanged. Existing named profiles still take precedence at startup; select
Restore Sweet Spot to preview the new factory, then save the chosen profile
explicitly if desired. Old user profiles are never overwritten by the patch.

## Reference approximation

The supplied PSO screenshot shows a dense blue grid with its vertical lines
wider apart at mid-height and bending inward at top/bottom. The old radial
projection used the opposite cross-axis sign. The new projection uses a signed
axis expansion and opposite-axis foreshortening. The two lattices share this
transform, with every second horizontal and vertical intersection occupied by
a glyph. All half-pitch grid lines are now drawn, not just subdivided. Glyphs
are projected corner-by-corner with SDL_RenderGeometry (SDL >= 2.0.18); older
SDL uses local scale and rotation. An oversized lattice covers the corners.

The 64 px glyph pitch, -80 curvature, 65% grid, 48% glyph intensity and 4%
centre visibility are initial reference-derived estimates, not calibrated
pixel-perfect values. Grid blue fades toward the edges, glyph teal increases
smoothly. Timing remains 80/9/2/9; 320 ms is a proposed refresh interval.

## Glyph atlas

The optional local BMP contains 36 glyphs cropped from the user's supplied
low-resolution correspondence sheet (first rounded variant). Tiles are arranged
in a 6x6 lattice in A-Z, 0-9 order, white coverage on black. This is a private
reference asset, not a verified original game font or a redistribution license.
For private development it may also live at
`assets/local/pso-glyph-reference-0948.bmp`, which is ignored by Git. The
repository ships a separate original procedural replacement,
`assets/pso-glyph-demo-atlas.bmp`, for public builds; it is intentionally not
presented as original PSO artwork.

`PSO_GLYPH_FONT` still overrides the atlas; `PSO_GLYPH_ATLAS` can explicitly
point to another compatible BMP. If neither is usable, a Latin fallback is
logged. No SDL2_image dependency is needed for the BMP.
