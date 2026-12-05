# Demo glyph atlas

`pso-glyph-demo-atlas.bmp` is an original procedural 192×192 BMP generated
from `tools/generate_demo_glyph_atlas.c`. It contains 36 distinct 32×32
abstract glyphs in a 6×6 grid and is licensed as project code under GPL-3.0-only.
It is not extracted PSO art and is safe to redistribute with the demo.

For private visual comparison, a user may place a separately acquired reference
atlas at `assets/local/pso-glyph-reference-0948.bmp`. That directory is ignored
by Git. `PSO_GLYPH_ATLAS=/path/to/atlas.bmp` always takes precedence.

## Bundled Latin fonts

`fonts/` contains three optional, unmodified Latin UI fonts: Oxanium (futuristic
HUD), Rajdhani (condensed UI), and Share Tech Mono (technical terminal). They
are all under SIL OFL-1.1; each retains a separate upstream `OFL-*.txt` notice.
Use them with `pso-demo --font oxanium`, `--font rajdhani`, or `--font
share-tech-mono`. They are not original PSO font files.

`fonts/Unifont-18.0.02.otf` is an optional Unicode glyph source for the Cyber
Background selector. It is not used for the UI typeface. Its SIL OFL-1.1 notice
is retained as `fonts/OFL-Unifont.txt`; it provides the shipped representative
sets for Latin, Cyrillic, Greek, Japanese, Chinese, Korean, Thai, Arabic,
Hebrew, Devanagari, Armenian, Georgian, Ethiopic and Runic.
