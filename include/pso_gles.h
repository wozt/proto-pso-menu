#ifndef PSO_GLES_H
#define PSO_GLES_H
#include <SDL.h>
#include <stdbool.h>
typedef struct PsoGles PsoGles;
/* Owns GLES resources, not the SDL window. Surface is RGBA32, tightly packed. */
PsoGles *pso_gles_create(SDL_Window *window, const char *shader_path, int w, int h);
void pso_gles_destroy(PsoGles *g);
bool pso_gles_present(PsoGles *g, SDL_Surface *surface, bool enabled, float scan, float wx, float wy, float chroma);
void pso_gles_pointer(PsoGles *g, int x, int y, bool enabled, float wx, float wy, int *lx, int *ly);
#endif
