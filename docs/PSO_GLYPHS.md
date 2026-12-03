# Cyber background (0940)

Display > Pattern > PSO cyber grid selects a decorative background. Hidden
messages and Message speed control the animated columns. The pattern selection
is saved in V3 profiles; the two animation controls are session-only. The
canonical Sweet Spot remains unchanged and still selects Dark field.

The grid and glyphs are drawn before the menu. Software and Legacy use SDL.
On GLES, the cached grid uses one GPU line batch; when a valid local 36-cell
atlas is supplied, its animated glyph quads use one GPU triangle batch too.
The larger font fallback deliberately remains in SDL because it has no fixed
atlas layout. No new CRT shader, font file or third-party artwork is bundled.
By default glyphs use the normal Latin font. To use a separately obtained PSO
symbol font mapped to ASCII A-Z and 0-9, run with
`PSO_GLYPH_FONT=/path/to/font.ttf ./build/pso-demo`.
No authentic symbol font is bundled: the available official material does not
provide a verified redistributable PSO symbol font. The external override
remains the supported route for a lawfully obtained ASCII-mapped font.
Do not choose this decorative pattern for calibration measurements.
