# 0954 — Diagonal Cyber morph

Cyber Background > Diagonal morph % is a signed control (-100..100).
Zero preserves the 0953 projection exactly. Positive values pull diagonal
sectors inward; negative values expand them. The horizontal and vertical
midlines stay fixed. This is a bounded screen-space morph composed with the
existing sphere projection, not a new sphere or a new CRT effect.
The grid, glyph quads and older SDL affine fallback share the same transform.
The animation toggle and refresh interval move to Glyph timing to keep the
main Cyber page compact. V9 profiles add the signed value; V1-V8 default to 0.
The factory Sweet Spot and CRT shaders are unchanged. Visual calibration
remains a manual task. Rebuild consumers of the public configuration struct.
