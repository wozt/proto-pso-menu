# 0972 — TV launcher visual foundations

Shared Sweet Spot typography constants in `presets/sweetspot_ui.h`; existing visual preset unchanged. Fixed 4x3 card grid, native PSO frames and empty transparent card interiors; default font matches demo. GLES uses the original/tuned shader and preset retro effects, with explicit SDL fallback. No TV integration. This is the desktop prototype; icons and launch behavior remain placeholders. UI layout constants are compile-time, not runtime preset fields. The GLES path uses a full software RGBA scene before upload; GPU cyber acceleration can be optimized separately.

Validate with `meson test -C build --print-errorlogs` and `./build/pso-tv-launcher`.
