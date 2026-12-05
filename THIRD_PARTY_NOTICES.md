# Third-party notices

Original project code and `assets/pso-demo-icon.png` are GPL-3.0-only; see
`LICENSE` and `REUSE.toml`. This licence choice is compatible with inclusion of
the shader sources below because their notice permits GPL-2.0-or-later, hence
GPLv3. This is a source-distribution compatibility statement, not legal advice.

The original and tunable `zfast_crt_geo` shader sources retain their embedded
copyright notices for Greg Hogan (SoltanGris42) and Jose Linares (Dogway), and
their GPL-2.0-or-later notice. Do not remove or replace those headers.

SDL2, SDL2_ttf, SDL2_image, Mesa/GLES2 and libvterm are system dependencies;
they are not bundled by this repository. Distributors must satisfy the terms
of the copies they package.

The project does not install or redistribute a verified original PSO glyph
atlas. `PSO_GLYPH_ATLAS` is an optional host-local path. The installed
`pso-glyph-demo-atlas.bmp` is instead an original procedural GPL-3.0-only
replacement generated from `tools/generate_demo_glyph_atlas.c`; it is not
represented as an original game asset.

## Bundled Latin fonts

`assets/fonts/Oxanium-Variable.ttf` (Severin Meyer),
`assets/fonts/Rajdhani-Regular.ttf` (Indian Type Foundry), and
`assets/fonts/ShareTechMono-Regular.ttf` (Carrois Type Design / Ralph du
Carrois) are unmodified upstream fonts from the Google Fonts repository. Each
is licensed under the SIL Open Font License 1.1; its corresponding complete
license text is installed alongside the font. They are PSO-compatible
alternatives, not extracted PSO assets.

Community documentation identifies Tahoma as the local default Latin font for
Phantasy Star Online Blue Burst, but Tahoma is a proprietary Microsoft font.
It is neither included nor installed by this project. The `--font pso`
convenience selector uses only a user-supplied path in `PSO_TAHOMA_FONT`.

`assets/fonts/Unifont-18.0.02.otf` is an unmodified GNU Unifont release from
Unifoundry. It is dual-licensed under SIL OFL-1.1 and GPL-2.0-or-later with
the GNU font embedding exception; this repository distributes it under the
included SIL OFL-1.1 option (`OFL-Unifont.txt`). It supplies decorative
Unicode glyphs for the Cyber Background only, not translated UI text.
