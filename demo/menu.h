#ifndef PSO_DEMO_MENU_H
#define PSO_DEMO_MENU_H

#include "psomenu.h"
#include "pso_gles.h"
#include <stddef.h>

typedef struct {
    PsoNav nav;
    PsoRetroFx fx;
    PsoList list;
    PsoScrollView layout_scroll;
    bool crt, tuned, grid, visible, run;
    bool gallery_toggle;
    int pattern, brightness;
    int render_height; /* runtime only; selected on command line */
    int thickness, gap, contrast, gradient, radius;
    int opacity, red, green, blue;
    int scan, mask, jitter;
    int cross, frequency, softness, lines, sharpness;
    int warp_x, warp_y, vignette, corner, gamma, phosphor, compensation, flicker;
    int gallery_tab, gallery_choice, gallery_level, gallery_clicks;
    const char *profile_status;
    const char *dialog_status;
    const char *preset_status;
} DemoMenu;

bool demo_preset(DemoMenu *s,bool save);
bool demo_sweetspot(DemoMenu *s, bool has_gl);
bool demo_reset_appearance(DemoMenu *s);
bool demo_reset_tuning(DemoMenu *s);
bool demo_asset_path(char *out, size_t out_size, const char *relative_path);
void demo_menu_init(DemoMenu *s, bool has_gl);
void demo_menu_draw(DemoMenu *s, Pso *p, PsoGles *gl, double seconds);
bool demo_menu_profile(DemoMenu *s, PsoGles *gl, bool tuned);
PsoGlesTuning demo_menu_tuning(const DemoMenu *s);
/* Headless regression: visit every page without a GLES context. */
int demo_menu_smoke_count(void);
void demo_menu_smoke_page(DemoMenu *s, Pso *p, int index);
#endif
