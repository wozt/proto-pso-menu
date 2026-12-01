#ifndef PSO_CRT_H
#define PSO_CRT_H
#include <SDL.h>
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct PsoPostFx PsoPostFx;
typedef struct { float scan, mask, vignette, flicker; int pitch; } PsoPostSettings;
/* Renderer remains host-owned. Coordinates are logical canvas pixels. */
PsoPostFx *pso_post_create(SDL_Renderer *r, int w, int h);
void pso_post_destroy(PsoPostFx *fx);
/* Full-frame mode: call after scene and UI, before present. */
bool pso_post_apply(PsoPostFx *fx, PsoPostSettings s, double seconds);
/* Optional alpha-preserving UI layer. If begin fails, draw directly and skip end. */
bool pso_post_begin_ui(PsoPostFx *fx);
bool pso_post_end_ui(PsoPostFx *fx, PsoPostSettings s, double seconds);
#ifdef __cplusplus
}
#endif
#endif
