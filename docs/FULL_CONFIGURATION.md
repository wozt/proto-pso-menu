# Full configuration (V2)

Save full configuration writes `retro-preset-v2.conf` in SDL_GetPrefPath("wozt", "proto-pso-menu"). It includes every persistent Display, Appearance, CRT and Retro FX setting, including profile and CRT enable state, pattern, grid and signal level. Gallery demo counters, focus, menu visibility and transient animation state are not settings.

Load full configuration reads V2, or falls back to V1 if V2 does not exist. V1 remains untouched. For migration, load V1 then save V2. Missing V1 display/profile fields retain current values. Invalid files are rejected without modifying state. Shader loading failures keep the original profile. Startup still uses the Sweet Spot; loading is manual.

Mouse wheel adjusts steppers/sliders, scrolls lists and changes dropdown selection. Click dropdown items to select; click outside to dismiss. Click slider track or stepper arrows to adjust.
