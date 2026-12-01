# 0942 — Images and icons

`-Dpng=auto` uses SDL2_image when available; `-Dpng=enabled` requires it and
`-Dpng=disabled` leaves BMP loading available. No SDL_image initialization is
required for IMG_Load's dynamically loaded formats. PNG availability reports
build capability, not a guarantee of any specific file decoding successfully.

The renderer owns texture compatibility. Direct loads are caller-owned; cache
entries are borrowed, have no eviction, and live until clear/destroy. Destroy
cache before renderer. Cache capacity is bounded; failed loads are not cached.
The original demo PNG has a transparent background. Set PSO_DEMO_PNG to a local
PNG path before launching to preview a different image. No external artwork
is bundled. Gallery > Advanced widgets > Images and icons.

Existing pso_image stretch semantics remain unchanged. The new fit API centers
images without distortion. The icon button uses the normal focus/activation
mechanism. Text remains readable if PNG support is unavailable.

Inline icons in tables and lists can use the existing texture-based icon grid;
a dedicated icon+text list API is not included in this patch.
