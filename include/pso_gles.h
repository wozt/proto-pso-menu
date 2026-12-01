#ifndef PSO_GLES_H
#define PSO_GLES_H
#include <SDL.h>
#include <stdbool.h>
#include "pso_retro_fx.h"
typedef struct PsoGles PsoGles;
void pso_gles_retro_settings(PsoGles *g,const PsoRetroFx *settings);
bool pso_gles_retro_ready(const PsoGles *g);
/* Owns GLES resources, not the SDL window. Surface is RGBA32, tightly packed. */
PsoGles *pso_gles_create(SDL_Window *window, const char *shader_path, int w, int h);
void pso_gles_destroy(PsoGles *g);
bool pso_gles_present(PsoGles *g, SDL_Surface *surface, bool enabled, float scan, float mask);
void pso_gles_pointer(PsoGles *g, int x, int y, bool enabled, int *lx, int *ly);
/* Optional profile; loading failure never replaces the original shader. */
typedef struct {
    float warp_x, warp_y, vignette, corner, gamma, sharpness;
    float phosphor, compensation, flicker, virtual_lines;
    float cross_strength, cross_frequency, cross_softness;
} PsoGlesTuning;
bool pso_gles_load_tuned(PsoGles *g, const char *shader_path);
bool pso_gles_present_tuned(PsoGles *g, SDL_Surface *surface, float scan, float mask,
                            const PsoGlesTuning *tuning);
void pso_gles_pointer_tuned(PsoGles *g, int x, int y, const PsoGlesTuning *tuning,
                            int *lx, int *ly);
#endif
