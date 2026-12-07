# PSO Menu

PSO Menu is a lightweight C11 SDL2/SDL2_ttf immediate-mode UI library inspired
by Phantasy Star Online Blue Burst. The host owns the window, renderer, event
loop, scene and final present; the library draws UI into the host renderer.

## License

Original project code and the bundled demo icon are licensed under
[GPL-3.0-only](LICENSE). The existing Dogway/SoltanGris shader files retain
their GPL-2.0-or-later notices and are distributable under GPLv3. System
dependencies are not bundled. No original PSO asset is distributed; a host may
optionally supply one through `PSO_GLYPH_ATLAS`. See
[third-party notices](THIRD_PARTY_NOTICES.md).

The canonical factory appearance is [Sweet Spot](SWEETSPOT.md), loaded from
`presets/sweetspot.conf`. The existing Dogway and Cool Retro FX implementation
is intentionally preserved; this release adds library foundations rather than
new visual effects.

The demo ships an original procedural glyph atlas for a working out-of-the-box
Cyber Background. It is not PSO artwork. A separately acquired private
reference atlas may be placed at `assets/local/pso-glyph-reference-0948.bmp`
(ignored by Git) or selected with `PSO_GLYPH_ATLAS=/path/to/atlas.bmp`.

## Build

```sh
meson setup build
meson compile -C build
meson test -C build --print-errorlogs
./build/pso-demo --resolution 1080p
```

Dependencies: a C11 compiler, Meson, Ninja, SDL2 >= 2.0 and SDL2_ttf >= 2.0.
GLES2 is optional: `meson setup build-legacy -Dgles=disabled` builds the UI,
Legacy SDL CRT and a safe GLES API stub without GLES headers. `-Dgles=enabled`
requires GLES2 development files; `auto` is the default. Static and shared
libraries, public headers and `psomenu.pc` are installed by `meson install`.

The demo accepts `--resolution 480p|720p|1080p|1440p`, `--smoke`,
`--gl-smoke`, `--gl-tuned-smoke` and `--gl-fx-smoke`. Resolution selection is
runtime-only and never changes a saved visual configuration.
The approved default typeface remains unchanged. Three bundled, redistributable
Latin alternatives can be selected at startup with `--font oxanium`, `--font
rajdhani`, or `--font share-tech-mono`; a custom `.ttf` path remains accepted.
Community documentation identifies Tahoma as the PC Blue Burst default Latin
font; use `--font pso` with `PSO_TAHOMA_FONT=/path/to/tahoma.ttf` when it is
legitimately installed locally. Tahoma is not bundled because it is a Microsoft
proprietary font. See `assets/fonts/` and the third-party notices.

**Cyber Background → Glyph alphabet** switches independently between the
generated public symbol atlas, a local original PSO atlas when one is actually
present, and Unicode script collections (Latin, Cyrillic, Greek, Japanese,
Chinese, Korean, Thai, Arabic, Hebrew, Devanagari, Armenian, Georgian,
Ethiopic and Runic). It changes glyph resources only: the approved Cyber
geometry, themes and UI typeface are unaffected.
For font-backed Unicode sets, **Font stroke weight** adjusts thickness and
**Unicode gain** adjusts only brightness; both settings are stored separately
from V1–V10 visual profiles. Atlas sources keep their authored strokes.
`Center visibility` is source-calibrated too: the same displayed value now
matches the atlas falloff for a font-backed Unicode alphabet.
With its default `--backend auto`, the demo tries the system-selected hardware
GPU first (the discrete GPU on this development PC), then Mesa's PRIME
alternate GPU, then llvmpipe, and finally the SDL Software backend. Explicit
`--backend gles|legacy|software` requests keep their existing behavior.
For reproducible Cyber-only comparison images, use `--cyber-capture out.bmp`;
this renders the single PSO Cyber reference background without UI.
When GLES is active, the demo's system-information panel reports the queried
maximum texture size and texture-unit count; it is diagnostic information, not
target-device certification.
`pso-benchmark` supports reproducible `--backend software|accelerated`,
`--mode cyber|ui` and `--crt off|legacy` measurements; see
[the recorded RC1 matrix](docs/PATCH_0957.md) for commands and limits.
`pso-demo` additionally accepts `--benchmark-limit 30|60|120` with
`--benchmark-frames` to measure its own frame limiter without VSync.

## Continuous integration

GitHub Actions builds and tests the native SDL/GLES configuration, a
GLES-disabled Legacy-only configuration, software-Mesa original/Tunable/FX
smoke paths, and Address/UndefinedBehavior sanitizers. It also cross-compiles
the Legacy-only library and demo for ARM64; that job verifies artifacts, not
target-device runtime behavior.

## Integration

```c
Pso *ui = pso_create(renderer, font_path, 18);
pso_begin(ui, seconds);
pso_button(ui, (SDL_Rect){20, 20, 260, 48}, "Apply");
pso_end(ui);
/* Host presents; destroy ui before renderer. */
```

`psomenu.h` is the backwards-compatible umbrella header. `pso_ui.h` and the
focused headers documented in [UI modules](docs/UI_MODULES.md) let hosts adopt
navigation, controls, forms, data, feedback or reusable settings pages by use
case. `pso_config.h` supplies validated V1-V10
configuration I/O and atomic saves; `pso_input.h` adapts keyboard, controller,
mouse, wheel and touch events; `pso_layout.h` supplies reusable box/grid/overlay
geometry. See [integration guidance](docs/INTEGRATION.md),
[the public API reference](docs/API_REFERENCE.md), [backend notes](docs/GLES_CRT.md),
and [the audit](docs/AUDIT.md).

Fifteen complete UI themes are installed under `themes/` and can be read or written
with `pso_theme_load_file` / `pso_theme_save_file`. They control only UI colors;
the [rendering-layer contract](docs/RENDER_LAYERS.md) keeps Cyber, host content
and CRT/GLES passes separate.

## TV launcher prototype (0970)

Run `./build/pso-tv-launcher` from the repository root. See [patch 0970](docs/PATCH_0970.md) for scope and controls.

## External examples

Meson builds seven small standalone consumers alongside the demo:
`pso-minimal-example`, `pso-ui-scale-example`, `pso-legacy-overlay-example`,
`pso-cyber-background-example`, `pso-gles-example`, and
`pso-gles-overlay-example`, plus `pso-settings-example`. See `docs/GLES_OVERLAY.md` for host-owned,
transparent GLES UI composition.
Their sources in `examples/` show the ownership boundary, Legacy UI-only CRT
composition, and optional GLES fallback respectively. The first two run in the
headless test suite; the GLES sample is compile-checked because a real GLES
context is environment-dependent. Set `PSO_FONT` to a valid TTF file when
running either SDL example.

## Meson subproject

Copy `examples/subproject/` into a consumer project and place this repository
at `subprojects/proto-pso-menu` (or provide an equivalent wrap). Its
`meson.build` uses `dependency('psomenu', fallback: ['proto-pso-menu',
'pso_dep'])`, so it works with either an installed SDK or the local fallback.
See [third-party notices and 1.0 release gate](THIRD_PARTY_NOTICES.md).
The source is prepared as `1.0.0-rc1`; see the
[release-candidate checklist](docs/RELEASE_1.0_RC1.md) before tagging.

## Demo diagnostics and benchmarks

The demo has a compact top-right FPS counter (`FPS: 59.9 | 16.7 ms`) enabled
by default. Under Display, **Frame rate limit** selects 30/60/120 FPS,
Unlimited or VSync (60 FPS software fallback if VSync cannot be installed).
The default is 60 FPS. These demo-only preferences are stored separately from
V1–V10 SDK profiles and are omitted from Cyber captures.
The adjacent **UI Scale** slider covers 50–200% in ten-percent increments.
`Ctrl`+`+`, `Ctrl`+`-`, `Ctrl`+mouse wheel and `Ctrl`+`0` adjust/reset it on
every demo page, including modals and the terminal. It is stored with the
other demo-only preferences, never in a visual profile.
`pso-benchmark` creates a hidden window and includes `SDL_RenderPresent` in
each sample. Its `--vsync on|off` and `--repetitions` options report CPU
submission, presentation, mean/median/P95/P99 frame time and measured FPS.
See [BENCHMARKS.md](BENCHMARKS.md) for recorded results, renderer identity and
reproduction commands.

## Terminal popup and local GPU measurements (0967)

The terminal opens in a large foreground popup. Physical Escape is passed to
the shell; F4, controller Back or **Close terminal** closes the popup and stops
the shell. Shift+PageUp/PageDown and the mouse wheel browse retained output.
The virtual keyboard uses the existing transactional PSO keyboard.

To measure your actual graphical session and append results to the historical
[BENCHMARKS.md](BENCHMARKS.md), build and run:

```sh
python3 tools/benchmark_pc.py --build-dir build --resolution 1080p
```

Use `--resolution all --vsync both` for a full matrix. The tool does not upload
results or change saved visual profiles.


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

## 0980 — Application manager
Settings → Manage applications. Add, edit, remove (confirmation), move up/down. The last application cannot be removed; grid capacity stays at 12. Edits write an independent SDL preference-directory apps.conf (normally ~/.local/share/wozt/pso-tv-launcher/apps.conf); the factory registry is untouched. Explicit PSO_TV_APPS overrides are read-only in the manager. Existing five-field records load; new six-field records add arguments. Arguments support quotes and backslash escaping, with no shell expansion. Executables are launched using posix_spawn. Icon paths may be absolute or asset-relative. Favorites remap by ID and save automatically when the registry changes. File browser and virtual keyboard are reused from the SDK; their internal labels may remain English. Smoke tests open manager/editor without writing preferences.

## 0980b — Paginated application grid
Three pages by default, up to 16 (192 cells). Settings → Application pages adds pages or removes only an empty trailing page. Empty cells accept activation and context menus. Occupied cells have Edit, Move and Remove. Move dims the grid, carries the icon and exchanges occupied targets; cancel leaves positions intact. PageUp/PageDown, shoulder buttons and header arrows navigate pages. The header + selects the first free cell, growing the registry on save if required. The five/six-field factory and user registries migrate to a seven-field format with one-based positions and a page-count header. Positions and page count commit atomically in the same file. Favorites still use IDs. All application text fields open the SDK virtual keyboard on activation. No changes to CRT or Sweet Spot.
