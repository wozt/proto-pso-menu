# UI use-case modules

The SDK remains an immediate-mode library: the host owns state, calls
`pso_begin`/`pso_end`, and decides application navigation.  This document gives
each recurrent product use case a stable public entry point so an integration
does not have to treat the whole library as one undifferentiated widget set.

`psomenu.h` remains the backwards-compatible umbrella.  New code may include
`pso_ui.h`, or one of the focused entry headers below.  The focused headers
currently retain the same ABI and renderer ownership rules as the umbrella;
they are an API and source-organisation boundary, not separate shared objects.

| Use case | Public entry | Implementation ownership | Typical composition |
| --- | --- | --- | --- |
| Main menu, tabs and catalog browsing | `pso_ui_navigation.h` | `src/ui_navigation.c` | `PsoNav`, `PsoList`, tabs, scrollbar |
| Preferences and settings pages | `pso_settings.h` | `src/ui_settings.c` | `PsoSettingsView`, toggle/number/choice/action rows |
| Desktop-like floating tools | `pso_window.h` | `src/ui_window.c` | `PsoWindow`, title-bar drag, edge/corner resize, PSO pointer |
| Visual UI themes | `pso_theme_file.h` | `src/theme_file.c`, `themes/` | six complete live UI color layers |
| Direct controls | `pso_ui_controls.h` | `src/widgets.c` | button, slider, stepper, choice, toggle, radio |
| Forms and credential entry | `pso_ui_forms.h` | `src/widgets.c`, `src/text.c` | text entry, password-safe virtual-keyboard session, textarea |
| Read-only content | `pso_ui_content.h` | `src/widgets.c` | aligned/wrapped/ellipsized text, image, status, scroll view |
| Data browsing and monitoring | `pso_ui_data.h` | `src/extra.c`, `src/filter.c` | tables, trees, graphs, icons, filtered lists, files |
| Feedback and confirmation | `pso_ui_feedback.h` | `src/ui_feedback.c`, `src/extra.c` | badge, confirmation, message/progress dialogs, toasts |
| Local remote administration | `pso_terminal.h` | `src/terminal.c` | PTY, bounded scrollback, terminal modal hosted by the app |
| Visual host layer | `pso_cyber.h`, `pso_crt.h`, `pso_gles.h` | dedicated render modules | frozen Cyber layer, Legacy/GLES UI composition |

## Settings page module

`PsoSettingsView` is intended for preference pages such as audio, accessibility,
network, controller and application options.  The caller declares a fixed array
of settings and owns every bound value.  `pso_settings_view` supplies consistent
focus, pointer, remote/controller navigation and clipped scrolling; an action
row records its zero-based index in `view.activated` for the host to dispatch.

```c
bool captions = true;
int ui_scale = 100;
PsoSetting settings[] = {
  { PSO_SETTING_TOGGLE, "Captions", "", {.toggle = &captions} },
  { PSO_SETTING_NUMBER, "UI scale", "", {.number = {&ui_scale, 50, 200, 10}} },
  { PSO_SETTING_ACTION, "Restore defaults", "" },
};
PsoSettingsView view;
pso_settings_view_init(&view);
/* In a frame: */
pso_settings_view(ui, bounds, &view, settings, 3);
if (view.activated == 2) { /* restore host-owned defaults */ }
```

## Boundaries

The modules do not mutate a host scene, poll events, own textures or present a
frame.  They preserve the established focus/modal rules, SDL clipping and UI
scale transforms.  No existing demo screen is automatically migrated: this
keeps the approved Cyber Background, Sweet Spot, panel and virtual-keyboard
appearance intact while hosts can adopt the modules incrementally.

`PsoWindow` uses the same logical coordinates and UI-scale transform as the
rest of the SDK. Its bounds are caller-owned, which makes several independent
floating tools possible; call the active/front window last to establish the
desired visual z-order. The demo's **Show PSO pointer** preference is enabled
by default and is intentionally demo-only, persisted beside the FPS/scale
preferences rather than in V1–V10 profiles.

The next safe extractions are internal-only: direct controls, forms and content
will move out of `src/widgets.c` once the module boundaries have had a release
cycle.  Their public names are established now, so that extraction does not
break consumers.
