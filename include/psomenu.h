#ifndef PSOMENU_H
#define PSOMENU_H
#include <SDL.h>
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct Pso Pso;
typedef struct { SDL_Color fill, edge, inner, text, selected, track; } PsoTheme;
typedef struct { float scanlines, flicker, jitter; } PsoCrt;
typedef enum { PSO_UP, PSO_DOWN, PSO_LEFT, PSO_RIGHT, PSO_OK, PSO_BACK } PsoAction;
/* Renderer and font path are supplied by host. Renderer remains host-owned. */
Pso *pso_create(SDL_Renderer *renderer, const char *font_path, int font_size);
void pso_destroy(Pso *p);
void pso_theme(Pso *p, PsoTheme theme);
void pso_crt(Pso *p, PsoCrt crt);
/* Coordinates use host renderer logical space. No clear/present/event polling. */
void pso_begin(Pso *p, double seconds);
void pso_end(Pso *p);
void pso_action(Pso *p, PsoAction action);
void pso_focus_reset(Pso *p);
void pso_panel(Pso *p, SDL_Rect r, const char *title);
void pso_text(Pso *p, int x, int y, const char *text);
void pso_bar(Pso *p, SDL_Rect r, float fraction, SDL_Color color);
void pso_separator(Pso *p, SDL_Rect r);
void pso_key_value(Pso *p, SDL_Rect r, const char *key, const char *value);
bool pso_stepper(Pso *p, SDL_Rect r, const char *label, int *value, int min, int max, int step);
void pso_get_theme(Pso *p, PsoTheme *out);
void pso_tooltip(Pso *p, SDL_Rect r, const char *text);
bool pso_button(Pso *p, SDL_Rect r, const char *label);
bool pso_toggle(Pso *p, SDL_Rect r, const char *label, bool *value);
bool pso_slider(Pso *p, SDL_Rect r, const char *label, int *value, int min, int max);
bool pso_choice(Pso *p, SDL_Rect r, const char *label, const char *const *items, int count, int *selected);
#ifdef __cplusplus
}
#endif
#endif
