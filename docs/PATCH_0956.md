# 0956 — Restore the PSO reference projection

The 0955 ellipsoid renderer is replaced by the 0954 reference at zero diagonal
morph, capped at 280 internal units (formerly 70%). Both curvature controls
now display 0–100%, mapping to 0–280. V10 profiles retain their stored values;
values above 280 are clamped at render time and in the UI, not rescaled.
FOV 85 degrees is neutral; smaller FOV zooms in, larger FOV zooms out.
The FOV is a focal-length multiplier on the restored reference projection,
not a new camera model. Camera depth and diagonal morph are no longer active.
The V10 profile layout remains unchanged. The Sweet Spot and CRT assets are
untouched. Visual verification is required on the target renderer.
