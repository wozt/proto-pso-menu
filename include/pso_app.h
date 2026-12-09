#ifndef PSO_APP_H
#define PSO_APP_H
#include "psomenu.h"
#include <stddef.h>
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
/* Extended callbacks use a borrowed context, valid until shutdown returns.
 * init and shutdown run outside a frame; draw runs inside begin/end.
 * shutdown runs once even if init fails, with resources still available.
 * event sees raw SDL events before UI input; true consumes application input,
 * not mandatory window-close, focus-loss or controller bookkeeping. */
typedef struct PsoApp PsoApp;
typedef enum { PSO_APP_SOFTWARE, PSO_APP_GLES } PsoAppBackend;
typedef struct {
 bool (*init)(PsoApp *app,void *userdata);
 bool (*event)(PsoApp *app,const SDL_Event *event,void *userdata);
 bool (*draw)(PsoApp *app,void *userdata);
 void (*shutdown)(PsoApp *app,void *userdata);
} PsoAppCallbacks;
int pso_app_run_ex(const PsoAppConfig *config,const PsoAppCallbacks *callbacks,void *userdata);
Pso *pso_app_ui(PsoApp *app);
SDL_Window *pso_app_window(PsoApp *app);
SDL_Renderer *pso_app_renderer(PsoApp *app);
PsoAppBackend pso_app_backend(const PsoApp *app);
bool pso_app_has_alpha(const PsoApp *app);
void pso_app_quit(PsoApp *app);
/* Relative resource paths are rooted in the SDK asset directory. Absolute
 * paths are allowed for application-owned resources. No parent components. */
bool pso_app_asset_path(const PsoApp *app,const char *name,char *out,size_t cap);
/* Borrowed textures: stable until shutdown, never destroy them yourself. */
SDL_Texture *pso_app_texture(PsoApp *app,const char *name);
bool pso_app_font(PsoApp *app,const char *name);
/* One bounded integer per preference key, stored atomically under SDL's
 * per-application preference directory. Hidden runs never write preferences. */
bool pso_app_pref_read_int(PsoApp *app,const char *key,int *out);
bool pso_app_pref_write_int(PsoApp *app,const char *key,int value);

#ifdef __cplusplus
}
#endif
#endif
