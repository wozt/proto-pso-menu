# 0981c — Visible CRT frame and resize

Accepts 0981 or 0981b. Stronger 20 logical pixel Silver ring. Native mouse cursor
is explicitly selected and polled once per frame; resize and move are handled
with SDL mouse capture and desktop coordinates, independent of SDL hit-test
cursor handling. A 10 window-pixel minimum band follows the CRT distance field. The Silver
frame is composed after retro FX; in transparent mode the final alpha is clipped
with the same signed contour. The rounded/warped mask and hitbox share the
analytic derivatives in output pixels.
The original rectangular API remains unchanged. The final frame is stable even
when dynamic CRT effects move the content. KDE/X11 runtime verification is
required. No changes to the original opaque shader or Sweet Spot.
