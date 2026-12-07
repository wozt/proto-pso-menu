# 0975 — Desktop alpha SDK and TV settings

The TV launcher uses the shared `pso_desktop_alpha_*` API in libpso-gles.
Call init_hints before SDL_Init, prepare before window creation, request 8 alpha bits,
then check after context creation. Unsupported systems retain opaque rendering.
Use alpha-aware CRT assets and pso_gles_present_alpha_fx with a premultiplied RGBA surface.
The demo exposes Desktop transparency under Appearance. It is off by default.
TV settings are manually saved and loaded, and automatically loaded at startup.
The settings file is independent of demo profiles; invalid files leave state unchanged.
Headless smoke tests do not read or write user preferences.
