# 0981b: native CRT contour

The alpha shader uses a signed field of warped UV and the existing corner product
mask. Its local gradient converts the field to output pixels; coverage transitions
across two output pixels, with premultiplied RGB and alpha. The native silver frame
is drawn in that field instead of the rectangular SDL source when desktop alpha
and CRT are enabled. Flat/opaque paths retain a source-space frame. Original
non-alpha CRT assets and Sweet Spot are unchanged.

The native hit test mirrors the warp and corner field in window coordinates. It
includes the frame width and at least ten window pixels of resize tolerance, and
retains the actual SDL window edges for letterbox accessibility. The title controls
are inset, and buttons are tested in warped coordinates. Maximized windows do not
resize. The alpha transition defaults to two output pixels; the public
`pso_gles_contour_smoothing` setter accepts 0..5 pixels. The two demo hosts
use default values in this revision; no settings screen is added.

The CPU calculation mirrors the base CRT warp, not later time-dependent retro FX
(e.g. jitter). Those effects may introduce small transient visual offsets. Test
KDE/X11 and both CRT profiles, with resizing, maximization and 4:3 window shapes.
