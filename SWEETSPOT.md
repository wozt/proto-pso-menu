# PSO Menu — canonical Sweet Spot

`presets/sweetspot.conf` is the factory visual preset. Its Git blob SHA-1 is
`64585da334f535f77f252ab698849cf34e97f35f`; automated tests reject changes
to it. It is the only factory source of these values. The active named profile takes priority at startup (V5, or compatible V1-V4).
If no valid saved configuration is available, the demo uses this factory file.
Restore Sweet Spot does not overwrite the user profile until explicitly saved.

The following transcription is documentation only. Restore Sweet Spot reloads
the complete file, including panel, profile and Cool Retro FX settings.

| Area | Values |
|---|---|
| Panel | opacity 88; RGB 5, 38, 47; thickness 3; gap 100; contrast 34; gradient 80; radius 22 |
| Frame | double cyan (0); thickness 6; shadow depth 48; inner shadow 75%; highlight 100% |
| Base CRT | scan 20; mask 10; UI jitter 22; CRT enabled; Tunable profile enabled; grid disabled |
| Tunable Dogway | cross 80; frequency 95; softness 25; virtual lines 120; sharpness 40; warp X 276; warp Y 414; vignette 100; corner 1; gamma 130; phosphor 0; compensation 60; flicker 2 |
| Host display | pattern 3 (Cyber Grid); brightness 70 |
| Cyber background | glyphs on; spacing 64; curvature -80; grid 65%; glyphs 48%; centre 4%; refresh 320 ms; hold 80%; blank 2%; messages on |
| Light | bloom 45; radius 8; threshold 15; halation 20; persistence 0; decay 350 ms; ghost 0; ghost distance 6 px |
| Noise / glow | noise 12; grain 3; rate 60; glow 2; glow speed 40; glow width 3 |
| Sync / colour | sync 10; sync rate 50; sync displacement 4 px; RGB separation 15; RGB X 9; RGB Y 9; bleed 30 |
| Signal jitter | jitter 100; displacement 3 px; duration 20 ms; rate 30 |
| Glass / raster | flicker 2; flicker rate 15; ambient 0; reflection 0; reflection size 5; extra mask 0; mask type 0; mask pitch 2; interlace 100 |
| Instability | roll 0; roll speed 1; beam breathing 5; dropout 2; dropout rate 50; quality divisor 4 |

The original Dogway shader, tunable shader, multipass implementation and panel
material are preserved. Only the decorative background and its factory parameters
were changed. See `docs/CYBER_REFERENCE.md`. No compatibility or target
hardware claim is implied by this preset.
