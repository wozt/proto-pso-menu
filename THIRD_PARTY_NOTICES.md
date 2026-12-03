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
