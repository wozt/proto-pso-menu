# Patch 0979

## 0979 — SDK consolidation

- `pso_i18n.h`: caller-owned catalogs, strict UTF-8 TSV parsing, atomic load and fallback lookup. No global SDK state. The TV launcher retains its language IDs and catalog storage.
- `pso_set_font_path`: replaces the UI font at current scale, keeping widget state; failure leaves the previous font active.
- `pso_control_icons.h`: reusable renderer-owned prompt bank; destroy before the renderer.
- `pso_desktop_alpha_init_hints`, `prepare`, `check`, `reset` in `pso_gles.h`: call hints before SDL initialization, prepare before window creation, request 8 alpha bits, then check the current context. Use the alpha-aware shaders and premultiplied RGBA with `pso_gles_present_alpha_fx`.
- `./build/pso-desktop-alpha-example` from the repository root demonstrates native desktop alpha. Esc closes. Exit 77 means no composited X11 support.
- `-Ddesktop_x11_alpha=disabled` disables native X11 alpha; `-Dgles=disabled` keeps Legacy support.
- Demo transparency is saved in its existing V1 preferences, not SDK visual profiles. TV settings remain V2 with V1 migration.
- `tv-settings-registry` tests round-trip, reordered registry, missing IDs, V1 migration, malformed input and disabled alpha fallback without writing user settings.
- Full native/Legacy/GLES CI and manual desktop validation remain required.
