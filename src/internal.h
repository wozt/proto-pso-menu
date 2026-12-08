#ifndef PSO_INTERNAL_H
#define PSO_INTERNAL_H
#include "psomenu.h"
#include <SDL_ttf.h>
struct Pso {
 SDL_Renderer *r; TTF_Font *font; PsoTheme theme; PsoCrt crt; bool ttf_owned;
 char *font_path; int font_size, canvas_w, canvas_h; float ui_scale, ui_offset_x, ui_offset_y;
 PsoPanelMaterial material; bool material_set;
 PsoFrameMaterial frame_material; bool frame_material_set;
 double time, next_glitch, glitch_until; unsigned rng; int glitch_dx; int dx, focus, count, previous_count, open, pointer_capture, scope_start; unsigned actions; PsoInputSource action_sources[6]; int pointer_x,pointer_y; bool pointer_pending,pointer_click,pointer_down,pointer_hover_valid,enabled,input_clip_enabled,focus_restore_pending; SDL_Rect input_clip, rects[128], previous_rects[128]; PsoWidgetId next_widget_id, focused_id, pointer_capture_id, ids[128], previous_ids[128]; PsoFocusScope *scope; bool focusable[128],previous_focusable[128]; unsigned nav_axes[128],previous_nav_axes[128]; int wheel, wheel_x, wheel_y; int slider_grab_offset;
 struct { PsoModal *owner; unsigned actions; int wheel; bool click, down, pending, hover; bool foreground, restore; int saved_focus; PsoWidgetId saved_id; } modal;
 bool focus_navigated;
 SDL_Color old_color; SDL_BlendMode old_blend;
 struct { bool pending; SDL_Rect rect; const char *const *items; const char **owned_items; SDL_Texture *const *images; int count, selected; } popup;
 struct { char *key; SDL_Texture *texture; int w,h; } cache[128]; unsigned next;
};
/* Internal logical-to-UI mapping.  Widgets retain unscaled logical bounds so
 * focus navigation and callers' layouts do not drift when the scale changes. */
SDL_Rect pso_ui_rect(const Pso *p, SDL_Rect rect);
void pso_ui_point(const Pso *p, int x, int y, int *out_x, int *out_y);
void pso_ui_inverse_point(const Pso *p, int x, int y, int *out_x, int *out_y);
int pso_ui_font_height(const Pso *p);
int pso_ui_font_line_skip(const Pso *p);
void pso_ui_text_size(const Pso *p, const char *text, int *w, int *h);
void pso_color(Pso *p, SDL_Color c);
void pso_fill(Pso *p, SDL_Rect r, SDL_Color c);
void pso_key_label(Pso *p,SDL_Rect r,const char *s,SDL_Color c);
void pso_label(Pso *p,int x,int y,const char *s,SDL_Color c);
bool pso_has(Pso *p,PsoAction a);
bool pso_input_contains(Pso *p, SDL_Rect rect, int x, int y);
bool pso_row(Pso *p,SDL_Rect r,const char *label,int *id);
void pso_register_focusable(Pso *p,int id);
void pso_register_widget(Pso *p,int id,SDL_Rect rect);
void pso_focus_widget(Pso *p,int id);
void pso_reserve_navigation(Pso *p,int id,unsigned axes);
enum { PSO_NAV_HORIZONTAL=1, PSO_NAV_VERTICAL=2, PSO_NAV_UP=4, PSO_NAV_DOWN=8 };
void pso_draw_deferred(Pso *p);
#endif
