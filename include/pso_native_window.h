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
 bool active, crt, gpu_contour;
 float warp_x,warp_y,corner;
 int frame_width; /* logical canvas pixels; also drives the resize band */
 SDL_Cursor *cursors[5], *previous_cursor;
 SDL_HitTestResult grab;
 SDL_Rect grab_rect;
 SDL_Point grab_mouse;
 bool cursor_owned;
} PsoNativeWindow;
void pso_native_window_init(PsoNativeWindow *n,SDL_Window *window,int width,int height);
bool pso_native_window_set(PsoNativeWindow *n,bool enabled);
void pso_native_window_detach(PsoNativeWindow *n);
/* Native window coordinates, not SDL logical renderer coordinates. */
SDL_HitTestResult pso_native_window_hit(int width,int height,int canvas_w,int canvas_h,int title_height,int button_width,int edge,bool maximized,SDL_Point point);
/* Configure once per frame before polling events. Values match the CRT shader. */
void pso_native_window_contour(PsoNativeWindow *n,bool crt,float warp_x,float warp_y,float corner,bool gpu_contour);
SDL_HitTestResult pso_native_window_hit_contour(const PsoNativeWindow *n,int width,int height,bool maximized,SDL_Point point);
/* Poll once per frame, even when SDL supplies no mouse-motion event. */
void pso_native_window_update(PsoNativeWindow *n);
bool pso_native_window_activate_pid(SDL_Window *window,long pid);
bool pso_native_window_hover(const PsoNativeWindow *n);
bool pso_native_window_event(PsoNativeWindow *n,const SDL_Event *event,bool *running);
/* Draw after application content, before presentation. Does not register widgets. */
void pso_native_window_draw(Pso *p,const PsoNativeWindow *n,const char *title);
/* Optional per-application geometry store. Zero initialize before opening.
 * Poll from the main loop, close before destroying the window. */
typedef struct {
 SDL_Window *window;
 SDL_Rect normal, saved;
 bool enabled, maximized, saved_maximized, dirty;
 Uint32 changed_at;
 char path[4096];
} PsoWindowMemory;
bool pso_window_memory_open(PsoWindowMemory *m,SDL_Window *window,const char *org,const char *app);
void pso_window_memory_poll(PsoWindowMemory *m);
void pso_window_memory_close(PsoWindowMemory *m);
/* Clamp a normal window to the usable area of a monitor. */
SDL_Rect pso_window_memory_fit(SDL_Rect rect,SDL_Rect usable);
#ifdef __cplusplus
}
#endif
#endif
