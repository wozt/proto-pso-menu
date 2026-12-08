#ifndef PSO_NATIVE_WINDOW_H
#define PSO_NATIVE_WINDOW_H
#include "psomenu.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Caller-owned state: keep alive until detach, before destroying SDL_Window. */
typedef struct {
 SDL_Window *window;
 int canvas_w,canvas_h,title_height,button_width,resize_border,pressed;
 bool active;
} PsoNativeWindow;
void pso_native_window_init(PsoNativeWindow *n,SDL_Window *window,int width,int height);
bool pso_native_window_set(PsoNativeWindow *n,bool enabled);
void pso_native_window_detach(PsoNativeWindow *n);
/* Native window coordinates, not SDL logical renderer coordinates. */
SDL_HitTestResult pso_native_window_hit(int width,int height,int canvas_w,int canvas_h,int title_height,int button_width,int edge,bool maximized,SDL_Point point);
bool pso_native_window_hover(const PsoNativeWindow *n);
bool pso_native_window_event(PsoNativeWindow *n,const SDL_Event *event,bool *running);
/* Draw after application content, before presentation. Does not register widgets. */
void pso_native_window_draw(Pso *p,const PsoNativeWindow *n,const char *title);
#ifdef __cplusplus
}
#endif
#endif
