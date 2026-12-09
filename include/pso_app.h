#ifndef PSO_APP_H
#define PSO_APP_H
#include "psomenu.h"
#ifdef __cplusplus
extern "C" {
#endif
/* A standalone application owns SDL for the duration of pso_app_run.
 * Strings are borrowed until run returns. Coordinates are 1920x1080 logical.
 * draw is called between pso_begin and pso_end. It must not present or clear.
 * Return false from draw to exit normally. Runtime calls stay on main thread. */
typedef struct {
 const char *id, *title, *organization, *assets, *font;
 int width, height, font_size, fps, cyber_alpha;
 bool sweetspot, desktop_alpha, cyber, native_window, remember_window;
 bool force_software, require_gles, hidden;
 unsigned frame_limit; /* 0 = unlimited duration; useful for smoke tests */
} PsoAppConfig;
typedef bool (*PsoAppDraw)(Pso *ui, void *userdata);
PsoAppConfig pso_app_defaults(void);
int pso_app_run(const PsoAppConfig *config,PsoAppDraw draw,void *userdata);
#ifdef __cplusplus
}
#endif
#endif
