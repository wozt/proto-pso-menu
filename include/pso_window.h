#ifndef PSO_WINDOW_H
#define PSO_WINDOW_H
#include "psomenu.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef enum { PSO_CURSOR_ARROW, PSO_CURSOR_MOVE, PSO_CURSOR_RESIZE_H, PSO_CURSOR_RESIZE_V, PSO_CURSOR_RESIZE_NWSE, PSO_CURSOR_RESIZE_NESW } PsoCursor;
typedef struct { SDL_Rect bounds; SDL_Point minimum, grab_offset; int grab; PsoCursor cursor; bool dragging; } PsoWindow;
void pso_window_init(PsoWindow *window,SDL_Rect bounds,SDL_Point minimum);
/* Draws a PSO panel and updates caller-owned bounds from title-bar dragging or
 * border/corner resizing. viewport constrains the window on every frame. */
bool pso_window_begin(Pso *p,PsoWindow *window,SDL_Rect viewport,const char *title,SDL_Rect *content);
void pso_cursor_draw(Pso *p,SDL_Point point,PsoCursor cursor);
#ifdef __cplusplus
}
#endif
#endif
